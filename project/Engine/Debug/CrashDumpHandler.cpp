// 未処理例外発生時に MiniDump (.dmp) と簡易レポート (.txt) を自動保存する実装。
#include "Engine/Debug/CrashDumpHandler.h"
#include "Engine/Logger/Logger.h"

#include <Windows.h>
#include <DbgHelp.h>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>

#pragma comment(lib, "dbghelp.lib")

namespace {
std::mutex gContextMutex;
char gContextBuffer[512] = "Startup";

const char* ExceptionCodeToName(DWORD code)
{
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:         return "EXCEPTION_ACCESS_VIOLATION";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:    return "EXCEPTION_ARRAY_BOUNDS_EXCEEDED";
    case EXCEPTION_DATATYPE_MISALIGNMENT:    return "EXCEPTION_DATATYPE_MISALIGNMENT";
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:       return "EXCEPTION_FLT_DIVIDE_BY_ZERO";
    case EXCEPTION_INT_DIVIDE_BY_ZERO:       return "EXCEPTION_INT_DIVIDE_BY_ZERO";
    case EXCEPTION_ILLEGAL_INSTRUCTION:      return "EXCEPTION_ILLEGAL_INSTRUCTION";
    case EXCEPTION_STACK_OVERFLOW:           return "EXCEPTION_STACK_OVERFLOW";
    default:                                 return "UNKNOWN_EXCEPTION";
    }
}

LONG WINAPI OnUnhandledException(EXCEPTION_POINTERS* exceptionPointers)
{
    Logger::Flush();

    SYSTEMTIME st {};
    GetLocalTime(&st);

    wchar_t timestamp[64] {};
    swprintf_s(
        timestamp,
        L"%04u%02u%02u_%02u%02u%02u",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    std::error_code ec;
    const std::filesystem::path dumpDir = std::filesystem::path(L"generated") / L"CrashDumps";
    std::filesystem::create_directories(dumpDir, ec);

    const std::filesystem::path dumpPath = dumpDir / (std::wstring(L"KohakuEngine_") + timestamp + L".dmp");
    const std::filesystem::path reportPath = dumpDir / (std::wstring(L"KohakuEngine_") + timestamp + L".txt");

    bool dumpWritten = false;
    HANDLE dumpFile = CreateFileW(
        dumpPath.c_str(),
        GENERIC_WRITE,
        0,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    if (dumpFile != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION mei {};
        mei.ThreadId = GetCurrentThreadId();
        mei.ExceptionPointers = exceptionPointers;
        mei.ClientPointers = FALSE;

        const MINIDUMP_TYPE dumpType = static_cast<MINIDUMP_TYPE>(
            MiniDumpNormal | MiniDumpWithIndirectlyReferencedMemory | MiniDumpScanMemory);
        dumpWritten = MiniDumpWriteDump(
            GetCurrentProcess(),
            GetCurrentProcessId(),
            dumpFile,
            dumpType,
            exceptionPointers ? &mei : nullptr,
            nullptr,
            nullptr) != FALSE;
        CloseHandle(dumpFile);
    }

    // 簡易テキストレポートも同時出力
    std::ofstream report(reportPath, std::ios::out | std::ios::trunc);
    if (report) {
        const DWORD code = (exceptionPointers && exceptionPointers->ExceptionRecord)
            ? exceptionPointers->ExceptionRecord->ExceptionCode : 0;
        const void* addr = (exceptionPointers && exceptionPointers->ExceptionRecord)
            ? exceptionPointers->ExceptionRecord->ExceptionAddress : nullptr;
        char header[256] {};
        snprintf(
            header,
            sizeof(header),
            "ExceptionCode: 0x%08lX (%s)\nExceptionAddress: %p\nMiniDumpWritten: %s\n",
            code,
            ExceptionCodeToName(code),
            addr,
            dumpWritten ? "true" : "false");
        report << "=== KohakuEngine Crash Report ===\n";
        report << header;
        report << "Context: " << gContextBuffer << "\n";
        report.flush();
    }

    return EXCEPTION_EXECUTE_HANDLER;
}
} // namespace

void CrashDumpHandler::Install()
{
    SetUnhandledExceptionFilter(&OnUnhandledException);
}

void CrashDumpHandler::SetContextInfo(const std::string& contextInfo)
{
    std::lock_guard<std::mutex> lock(gContextMutex);
    const size_t copyLen = (contextInfo.size() < sizeof(gContextBuffer) - 1)
        ? contextInfo.size() : (sizeof(gContextBuffer) - 1);
    std::memcpy(gContextBuffer, contextInfo.data(), copyLen);
    gContextBuffer[copyLen] = '\0';
}
