#include "CodexEditorClient.h"

#if defined(ENABLE_DEVELOPMENT_TOOLS)
#include "externals/json.hpp"
#include <Windows.h>
#include <appmodel.h>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <memory>
#include <sstream>
#include <utility>
#include <vector>

namespace {
using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;

std::filesystem::path FindCodex()
{
    wchar_t configured[32768];
    const DWORD configuredSize = GetEnvironmentVariableW(L"KOH_CODEX_EXE", configured, ARRAYSIZE(configured));
    if (configuredSize && configuredSize < ARRAYSIZE(configured)) return configured;

    wchar_t resolved[32768];
    const DWORD size = SearchPathW(nullptr, L"codex.exe", nullptr, ARRAYSIZE(resolved), resolved, nullptr);
    if (size && size < ARRAYSIZE(resolved)) return resolved;

    constexpr auto family = L"OpenAI.Codex_2p2nqsd0c76g0";
    UINT32 count = 0;
    UINT32 length = 0;
    if (GetPackagesByPackageFamily(family, &count, nullptr, &length, nullptr) != ERROR_INSUFFICIENT_BUFFER) return {};
    std::vector<PWSTR> names(count);
    std::vector<wchar_t> buffer(length);
    if (GetPackagesByPackageFamily(family, &count, names.data(), &length, buffer.data()) != ERROR_SUCCESS) return {};
    for (UINT32 i = 0; i < count; ++i) {
        UINT32 pathLength = ARRAYSIZE(resolved);
        if (GetPackagePathByFullName(names[i], &pathLength, resolved) != ERROR_SUCCESS) continue;
        const auto path = std::filesystem::path(resolved) / L"app/resources/codex.exe";
        std::error_code error;
        if (std::filesystem::is_regular_file(path, error)) return path;
    }
    return {};
}

std::string ReadLastMessage(const std::string& events)
{
    std::istringstream stream(events);
    std::string line;
    std::string output;
    bool completed = false;
    while (std::getline(stream, line)) {
        const auto event = nlohmann::json::parse(line, nullptr, false);
        if (!event.is_object()) continue;
        const auto type = event.value("type", std::string());
        if (type == "turn.completed") completed = true;
        if (type != "item.completed") continue;
        const auto item = event.find("item");
        if (item == event.end() || !item->is_object() || item->value("type", std::string()) != "agent_message") continue;
        output = item->value("text", std::string());
    }
    return completed ? output : std::string();
}

CodexEditorClient::Result RunCodex(const std::string& prompt, std::stop_token stop)
{
    const auto executable = FindCodex();
    if (executable.empty()) return {{}, "Codex CLI が見つかりません。KOH_CODEX_EXE に codex.exe の絶対パスを設定できます。"};
    constexpr auto schema = L"resources/Development/codex-placement-response.schema.json";
    if (!std::filesystem::exists(schema)) return {{}, "Codex の応答スキーマが見つかりません。"};

    SECURITY_ATTRIBUTES attributes{sizeof(attributes), nullptr, TRUE};
    HANDLE inputReadRaw{}, inputWriteRaw{}, outputReadRaw{}, outputWriteRaw{};
    const bool inputCreated = CreatePipe(&inputReadRaw, &inputWriteRaw, &attributes, 65536) != FALSE;
    Handle inputRead(inputReadRaw, CloseHandle), inputWrite(inputWriteRaw, CloseHandle);
    const bool outputCreated = CreatePipe(&outputReadRaw, &outputWriteRaw, &attributes, 65536) != FALSE;
    Handle outputRead(outputReadRaw, CloseHandle), outputWrite(outputWriteRaw, CloseHandle);
    if (!inputCreated || !outputCreated ||
        !SetHandleInformation(inputWrite.get(), HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(outputRead.get(), HANDLE_FLAG_INHERIT, 0)) {
        return {{}, "Codex との入出力を準備できませんでした。"};
    }

    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = inputRead.get();
    startup.StartupInfo.hStdOutput = outputWrite.get();
    startup.StartupInfo.hStdError = outputWrite.get();
    SIZE_T attributeSize = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attributeSize);
    std::vector<unsigned char> attributeBuffer(attributeSize);
    auto* list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributeBuffer.data());
    if (!InitializeProcThreadAttributeList(list, 1, 0, &attributeSize)) return {{}, "Codex の起動を準備できませんでした。"};
    const auto deleteAttributes = [](void* attributes) {
        DeleteProcThreadAttributeList(static_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributes));
    };
    const std::unique_ptr<void, decltype(deleteAttributes)> attributeList(list, deleteAttributes);
    startup.lpAttributeList = list;
    HANDLE inherited[] = {inputRead.get(), outputWrite.get()};
    if (!UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherited, sizeof(inherited), nullptr, nullptr)) {
        return {{}, "Codex の入出力を設定できませんでした。"};
    }

    std::wstring command = L"\"" + executable.wstring() +
        L"\" --ask-for-approval never exec --sandbox read-only --ignore-user-config --ephemeral --json --output-schema \"";
    command += schema;
    command += L"\" -";
    PROCESS_INFORMATION processInfo{};
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, TRUE,
        CREATE_NO_WINDOW | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &startup.StartupInfo, &processInfo)) {
        return {{}, "Codex CLI を起動できませんでした。"};
    }
    Handle process(processInfo.hProcess, CloseHandle), thread(processInfo.hThread, CloseHandle);
    Handle job(CreateJobObjectW(nullptr, nullptr), CloseHandle);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION jobLimits{};
    jobLimits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (job && (!SetInformationJobObject(job.get(), JobObjectExtendedLimitInformation, &jobLimits, sizeof(jobLimits)) ||
        !AssignProcessToJobObject(job.get(), process.get()))) job.reset();
    inputRead.reset();
    outputWrite.reset();
    if (ResumeThread(thread.get()) == static_cast<DWORD>(-1)) {
        TerminateProcess(process.get(), 1);
        return {{}, "Codex CLI を開始できませんでした。"};
    }

    DWORD written = 0;
    const bool sent = WriteFile(inputWrite.get(), prompt.data(), static_cast<DWORD>(prompt.size()), &written, nullptr) &&
        written == prompt.size();
    inputWrite.reset();
    if (!sent) {
        TerminateProcess(process.get(), 1);
        return {{}, "Codex に入力を送れませんでした。"};
    }

    constexpr size_t maxOutputBytes = 2 * 1024 * 1024;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes(3);
    std::string events;
    char buffer[4096];
    for (;;) {
        if (stop.stop_requested() || std::chrono::steady_clock::now() >= deadline || events.size() > maxOutputBytes) {
            if (job) TerminateJobObject(job.get(), 1);
            else TerminateProcess(process.get(), 1);
            return {{}, stop.stop_requested() ? "Codex への依頼を中止しました。" : "Codex の応答が上限に達しました。"};
        }
        DWORD available = 0;
        if (PeekNamedPipe(outputRead.get(), nullptr, 0, nullptr, &available, nullptr) && available) {
            DWORD count = 0;
            if (ReadFile(outputRead.get(), buffer, (std::min)(static_cast<DWORD>(sizeof(buffer)), available), &count, nullptr)) {
                events.append(buffer, count);
                continue;
            }
        }
        if (WaitForSingleObject(process.get(), 20) == WAIT_OBJECT_0) {
            if (!PeekNamedPipe(outputRead.get(), nullptr, 0, nullptr, &available, nullptr) || !available) break;
        }
    }

    DWORD exitCode = 1;
    GetExitCodeProcess(process.get(), &exitCode);
    if (exitCode != 0) return {{}, "Codex の実行に失敗しました。CLI のログイン状態と接続を確認してください。"};
    auto output = ReadLastMessage(events);
    if (output.empty()) return {{}, "Codex から編集用の返答を受け取れませんでした。"};
    return {std::move(output), {}};
}
}

bool CodexEditorClient::Start(std::string prompt)
{
    if (prompt.empty() || prompt.size() > 32768 || IsBusy()) return false;
    if (worker_.joinable()) worker_.join();
    {
        std::scoped_lock lock(mutex_);
        result_.reset();
        busy_ = true;
    }
    worker_ = std::jthread([this, prompt = std::move(prompt)](std::stop_token stop) {
        Result result;
        try {
            result = RunCodex(prompt, stop);
        } catch (const std::exception&) {
            result.error = "Codex の応答を処理できませんでした。";
        }
        std::scoped_lock lock(mutex_);
        result_ = std::move(result);
        busy_ = false;
    });
    return true;
}

void CodexEditorClient::Cancel()
{
    worker_.request_stop();
}

bool CodexEditorClient::IsBusy() const
{
    std::scoped_lock lock(mutex_);
    return busy_;
}

std::optional<CodexEditorClient::Result> CodexEditorClient::TakeResult()
{
    std::scoped_lock lock(mutex_);
    return std::exchange(result_, std::nullopt);
}
#endif
