#include "DevelopmentJsonEditor.h"
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
#include "externals/json.hpp"
#include <algorithm>
#include <cmath>
#include <commctrl.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <vector>
#pragma comment(lib, "Comctl32.lib")

namespace {
namespace fs = std::filesystem;
using Json = nlohmann::ordered_json;
using Values = std::vector<std::string>;
const fs::path kRoot = "resources/SettingsJson";

std::wstring Wide(const std::string& text)
{
    int count = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    std::wstring result(count, L'\0');
    if (count > 0) {
        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, result.data(), count);
        result.pop_back();
    }
    return result;
}

bool ReadBytes(const fs::path& path, std::string& bytes)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream) { return false; }
    bytes.assign(std::istreambuf_iterator<char>(stream), {});
    return !stream.bad();
}

struct Field {
    std::wstring label;
    std::wstring comment;
    bool isInteger;
    size_t begin = 0;
    size_t end = 0;
};

std::wstring Comment(const Json& object, const std::string& key, const std::string& path)
{
    for (const auto* name : {"_field_comments", "_comment"}) {
        auto entry = object.find(name);
        if (entry == object.end()) { continue; }
        if (key.empty() && entry->is_string()) { return Wide(entry->get<std::string>()); }
        if (!entry->is_object()) { continue; }
        for (const auto& candidate : {path, key}) {
            auto value = entry->find(candidate);
            if (value != entry->end() && value->is_string()) { return Wide(value->get<std::string>()); }
        }
    }
    return {};
}

class Document {
    std::string original_;
    std::string saved_;
    struct ChangeEntry {
        size_t index;
        std::string value;
    };
    Values initial_;
    Values current_;
    std::vector<std::vector<ChangeEntry>> history_;
    size_t cursor_ = 0;

    void Collect(const Json& root, const Json& node, const std::string& path, std::wstring note)
    {
        if (node.is_number()) {
            fields_.push_back({Wide(path), note, node.is_number_integer()});
        } else if (node.is_array()) {
            for (size_t index = 0; index < node.size(); ++index) {
                Collect(root, node[index], path + "[" + std::to_string(index) + "]", note);
            }
        } else if (node.is_object()) {
            auto group = Comment(node, "", "");
            if (!group.empty() && !path.empty()) { note = group; }
            for (auto it = node.begin(); it != node.end(); ++it) {
                std::string child = path;
                if (!child.empty()) { child += "."; }
                child += it.key();
                auto description = Comment(node, it.key(), child);
                if (description.empty()) { description = Comment(root, it.key(), child); }
                if (description.empty()) { description = note; }
                Collect(root, it.value(), child, description);
            }
        }
    }

    // Walk the validated source in ordered_json order. Keep whitespace, comments and
    // the exact spelling of every untouched number, including exponents.
    bool LocateNumbers()
    {
        size_t index = 0;
        for (size_t pos = 0; pos < original_.size();) {
            char ch = original_[pos++];
            if (ch == '"') {
                while (pos < original_.size()) {
                    char next = original_[pos++];
                    if (next == '"') { break; }
                    if (next == '\\') { ++pos; }
                }
            } else if (ch == '/') {
                if (original_[pos] == '/') {
                    pos = original_.find_first_of("\r\n", pos);
                } else {
                    pos = original_.find("*/", pos) + 2;
                }
            } else if (ch == '-' || (ch >= '0' && ch <= '9')) {
                if (index >= fields_.size()) { return false; }
                auto& field = fields_[index++];
                field.begin = pos - 1;
                pos = original_.find_first_not_of("0123456789.eE+-", pos);
                if (pos == std::string::npos) { pos = original_.size(); }
                field.end = pos;
                initial_.push_back(original_.substr(field.begin, pos - field.begin));
            }
        }
        return index == fields_.size();
    }

    void Swap(size_t step)
    {
        for (auto& entry : history_[step]) { current_[entry.index].swap(entry.value); }
    }

    void Push(std::vector<ChangeEntry> changes)
    {
        if (changes.empty()) { return; }
        history_.resize(cursor_);
        history_.push_back(std::move(changes));
        Swap(cursor_++);
    }

public:
    std::vector<Field> fields_;
    std::wstring description_;
    size_t selected_ = 0;
    const Values& Current() const { return current_; }
    const Values& Initial() const { return initial_; }
    bool CanUndo() const { return cursor_ > 0; }
    bool CanRedo() const { return cursor_ < history_.size(); }
    void Undo() { if (CanUndo()) { Swap(--cursor_); } }
    void Redo() { if (CanRedo()) { Swap(cursor_++); } }
    void Reset()
    {
        std::vector<ChangeEntry> changes;
        for (size_t i = 0; i < current_.size(); ++i) {
            if (current_[i] != initial_[i]) { changes.push_back({i, initial_[i]}); }
        }
        Push(std::move(changes));
    }

    bool Load(const fs::path& path)
    {
        if (!ReadBytes(path, original_)) { return false; }
        auto root = Json::parse(original_, nullptr, false, true);
        if (root.is_discarded()) { return false; }
        description_ = Comment(root, "", "");
        Collect(root, root, "", {});
        if (!LocateNumbers()) { return false; }
        current_ = initial_;
        saved_ = original_;
        return true;
    }

    bool Change(std::string value)
    {
        if (value == Current()[selected_]) { return true; }
        if (value.find_first_not_of("0123456789.eE+-") != std::string::npos) { return false; }
        auto number = Json::parse(value, nullptr, false);
        if (!number.is_number()) { return false; }
        if (fields_[selected_].isInteger) {
            if (!number.is_number_integer() || number.get<double>() < INT_MIN || number.get<double>() > INT_MAX) {
                return false;
            }
        } else {
            if (!std::isfinite(number.get<float>())) { return false; }
            if (number.is_number_integer()) { value += ".0"; }
        }
        if (value != current_[selected_]) { Push({{selected_, value}}); }
        return true;
    }

    std::string Serialize() const
    {
        std::string result;
        size_t start = 0;
        for (size_t i = 0; i < fields_.size(); ++i) {
            result.append(original_, start, fields_[i].begin - start);
            result += Current()[i];
            start = fields_[i].end;
        }
        result.append(original_, start);
        return result;
    }

    bool IsDirty() const { return Serialize() != saved_; }

    bool Save(const fs::path& path)
    {
        auto bytes = Serialize();
        auto temp = path;
        temp += L".editing";
        HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) { return false; }
        DWORD written = 0;
        bool isComplete = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr)
            && written == bytes.size() && FlushFileBuffers(file);
        CloseHandle(file);
        std::string disk;
        if (!isComplete || !ReadBytes(path, disk) || disk != saved_ ||
            !MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            DeleteFileW(temp.c_str());
            return false;
        }
        saved_ = std::move(bytes);
        return true;
    }
};

enum Control { kFiles = 101, kRead, kDescription, kFields, kNote, kValue, kApply, kUndo, kRedo, kReset, kSave, kStatus };
}

class DevelopmentJsonEditor::Panel {
    HWND window_ = nullptr;
    HFONT font_ = nullptr;
    std::function<void()> reload_;
    std::vector<fs::path> paths_;
    std::map<int, Document> drafts_;
    Document* document_ = nullptr;
    int fileIndex_ = -1;
    bool hasInput_ = false;

    HWND Item(int id) const { return GetDlgItem(window_, id); }
    void Set(int id, const std::wstring& value) { SetWindowTextW(Item(id), value.c_str()); }

    static LRESULT CALLBACK InputProc(HWND control, UINT message, WPARAM key, LPARAM data, UINT_PTR, DWORD_PTR context)
    {
        auto* panel = reinterpret_cast<Panel*>(context);
        if (message == WM_CHAR) {
            int command = 0;
            switch (key) {
            case 13: command = kApply; break;
            case 26: command = kUndo; break;
            case 25: command = kRedo; break;
            case 19: command = kSave; break;
            }
            if (command) {
                panel->Command(command, 0);
                return 0;
            }
        }
        return DefSubclassProc(control, message, key, data);
    }

    void Add(int id, LPCWSTR type, LPCWSTR text, DWORD style, int x, int y, int width, int height)
    {
        auto child = CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style, x, y, width, height,
            window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
        SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
        if (id == kValue) { SetWindowSubclass(child, InputProc, 1, reinterpret_cast<DWORD_PTR>(this)); }
    }

    void Build()
    {
        Add(kFiles, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 14, 12, 544, 360);
        Add(kRead, L"BUTTON", L"再読込", 0, 566, 10, 120, 30);
        constexpr DWORD kText = ES_MULTILINE | ES_READONLY | WS_VSCROLL;
        Add(kDescription, L"EDIT", L"", kText, 14, 48, 672, 50);
        Add(kFields, L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_NODATA |
            LBS_OWNERDRAWFIXED | LBS_NOINTEGRALHEIGHT, 14, 104, 672, 254);
        SendMessageW(Item(kFields), LB_SETITEMHEIGHT, 0, 25);
        Add(kNote, L"EDIT", L"", kText, 14, 366, 672, 74);
        Add(kValue, L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL, 14, 448, 240, 28);
        SendMessageW(Item(kValue), EM_SETLIMITTEXT, 64, 0);
        Add(kApply, L"BUTTON", L"確定 (Enter)", 0, 262, 446, 124, 32);
        Add(kUndo, L"BUTTON", L"Undo", 0, 394, 446, 142, 32);
        Add(kRedo, L"BUTTON", L"Redo", 0, 544, 446, 142, 32);
        Add(kReset, L"BUTTON", L"このファイルを初期値に戻す", 0, 14, 488, 306, 36);
        Add(kSave, L"BUTTON", L"保存して全設定をリロード (Ctrl+S)", 0, 328, 488, 358, 36);
        Add(kStatus, L"STATIC", L"", 0, 14, 534, 672, 42);

        std::error_code error;
        for (fs::recursive_directory_iterator it(kRoot, error), end; !error && it != end; it.increment(error)) {
            if (it->path().extension() == ".json" && it->is_regular_file(error)) { paths_.push_back(it->path()); }
        }
        std::sort(paths_.begin(), paths_.end());
        int first = 0;
        for (const auto& path : paths_) {
            auto label = path.lexically_relative(kRoot).generic_wstring();
            auto index = SendMessageW(Item(kFiles), CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
            if (path.filename() == L"WingPods.json") { first = static_cast<int>(index); }
        }
        if (!paths_.empty()) { Open(first); }
        else { Set(kStatus, L"SettingsJson にファイルがありません。"); }
    }

    void DrawRow(const DRAWITEMSTRUCT& row)
    {
        if (!document_ || row.itemID >= document_->fields_.size()) { return; }
        int background = COLOR_WINDOW;
        int foreground = COLOR_WINDOWTEXT;
        if (row.itemState & ODS_SELECTED) {
            background = COLOR_HIGHLIGHT;
            foreground = COLOR_HIGHLIGHTTEXT;
        }
        FillRect(row.hDC, &row.rcItem, GetSysColorBrush(background));
        SetTextColor(row.hDC, GetSysColor(foreground));
        SetBkMode(row.hDC, TRANSPARENT);
        auto bounds = row.rcItem;
        bounds.left += 6;
        bounds.right -= 156;
        constexpr UINT kStyle = DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS;
        DrawTextW(row.hDC, document_->fields_[row.itemID].label.c_str(), -1, &bounds, kStyle);
        bounds.left = bounds.right;
        bounds.right = row.rcItem.right - 8;
        DrawTextW(row.hDC, Wide(document_->Current()[row.itemID]).c_str(), -1, &bounds, kStyle | DT_RIGHT);
    }

    void Refresh()
    {
        bool hasFields = document_ && !document_->fields_.empty();
        for (int id : {kApply, kValue, kReset, kSave}) { EnableWindow(Item(id), hasFields); }
        EnableWindow(Item(kUndo), hasFields && document_->CanUndo());
        EnableWindow(Item(kRedo), hasFields && document_->CanRedo());
        if (!hasFields) {
            Set(kValue, L"");
            Set(kNote, L"");
            Set(kStatus, L"編集できる数値がありません。");
        } else {
            auto index = document_->selected_;
            auto& field = document_->fields_[index];
            std::wstring kind = L"数値";
            if (field.isInteger) { kind = L"整数"; }
            Set(kNote, field.label + L"   [" + kind + L"]   初期値 " + Wide(document_->Initial()[index]) + L"\r\n" + field.comment);
            Set(kValue, Wide(document_->Current()[index]));
            SendMessageW(Item(kFields), LB_SETCURSEL, index, 0);
            InvalidateRect(Item(kFields), nullptr, FALSE);
            if (document_->IsDirty()) { Set(kStatus, L"未保存  ・  保存するまでゲームには反映されません。"); }
            else { Set(kStatus, L"ファイルと一致  ・  初期値は最初に開いた時点の値です。"); }
        }
        hasInput_ = false;
    }

    void Open(int index, bool shouldRead = false)
    {
        if (index < 0 || index >= static_cast<int>(paths_.size())) { return; }
        SendMessageW(Item(kFiles), CB_SETCURSEL, index, 0);
        if (shouldRead || !drafts_.contains(index)) {
            Document fresh;
            if (!fresh.Load(paths_[index])) {
                SendMessageW(Item(kFiles), CB_SETCURSEL, fileIndex_, 0);
                Set(kStatus, L"読み込めません。ファイルと JSON の構文を確認してください。");
                return;
            }
            drafts_[index] = std::move(fresh);
        }
        fileIndex_ = index;
        document_ = &drafts_.at(index);
        Set(kDescription, document_->description_);
        SendMessageW(Item(kFields), LB_SETCOUNT, document_->fields_.size(), 0);
        Refresh();
    }

    bool Commit()
    {
        if (!hasInput_) { return true; }
        wchar_t buffer[66]{};
        GetWindowTextW(Item(kValue), buffer, 66);
        std::wstring value(buffer);
        std::string number;
        if (value.find_first_not_of(L"0123456789.eE+-") == std::wstring::npos) {
            for (wchar_t ch : value) { number.push_back(static_cast<char>(ch)); }
        }
        if (number.empty() || !document_->Change(number)) {
            Set(kStatus, L"数値の形式または範囲が不正です。Undo で入力を取り消せます。");
            SetFocus(Item(kValue));
            return false;
        }
        hasInput_ = false;
        return true;
    }

    void Command(int id, int event)
    {
        if (id == kFiles && event == CBN_SELCHANGE) {
            if (Commit()) { Open(static_cast<int>(SendMessageW(Item(kFiles), CB_GETCURSEL, 0, 0))); }
            else { SendMessageW(Item(kFiles), CB_SETCURSEL, fileIndex_, 0); }
            return;
        }
        if (!document_) { return; }
        if (id == kRead) {
            if (MessageBoxW(window_, L"このファイルの編集履歴を破棄し、ディスクの内容を新しい初期値にしますか？",
                L"再読込", MB_YESNO | MB_DEFBUTTON2) == IDYES) { Open(fileIndex_, true); }
            return;
        }
        if (document_->fields_.empty()) { return; }
        if (id == kValue && event == EN_CHANGE) {
            hasInput_ = true;
            EnableWindow(Item(kUndo), TRUE);
            EnableWindow(Item(kRedo), FALSE);
            Set(kStatus, L"入力中  ・  Enter で確定、Ctrl+Z で取消、Ctrl+Y でやり直し");
            return;
        }
        if (id == kFields && event == LBN_SELCHANGE) {
            auto index = SendMessageW(Item(kFields), LB_GETCURSEL, 0, 0);
            if (index >= 0 && Commit()) {
                document_->selected_ = static_cast<size_t>(index);
                Refresh();
            } else { SendMessageW(Item(kFields), LB_SETCURSEL, document_->selected_, 0); }
            return;
        }
        if (event != BN_CLICKED || id < kApply || id > kSave) { return; }
        if (id == kUndo && hasInput_) {
            auto previous = document_->Current()[document_->selected_];
            if (Commit() && previous != document_->Current()[document_->selected_]) { document_->Undo(); }
            Refresh();
            return;
        }
        if (id == kRedo && hasInput_) { return; }
        if (!Commit()) { return; }
        if (id == kUndo) { document_->Undo(); }
        if (id == kRedo) { document_->Redo(); }
        if (id == kReset) { document_->Reset(); }
        Refresh();
        if (id == kSave) {
            if (!document_->Save(paths_[fileIndex_])) {
                Set(kStatus, L"保存できません。外部で変更されたか、書き込みできません。再読込は編集履歴を破棄します。");
                return;
            }
            if (reload_) { reload_(); }
            Set(kStatus, L"保存・再読込しました。一部の設定はステージ開始時に反映されます。");
        }
    }

    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM key, LPARAM data)
    {
        auto* self = reinterpret_cast<Panel*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            self = static_cast<Panel*>(reinterpret_cast<CREATESTRUCTW*>(data)->lpCreateParams);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            self->window_ = window;
        }
        if (self) {
            switch (message) {
            case WM_DRAWITEM: self->DrawRow(*reinterpret_cast<DRAWITEMSTRUCT*>(data)); return TRUE;
            case WM_COMMAND: self->Command(LOWORD(key), HIWORD(key)); return 0;
            case WM_CLOSE: self->Hide(); return 0;
            case WM_NCDESTROY: self->window_ = nullptr; break;
            }
        }
        return DefWindowProcW(window, message, key, data);
    }

public:
    ~Panel() { if (window_) { DestroyWindow(window_); } }
    void Hide() { if (window_) { ShowWindow(window_, SW_HIDE); } }
    void Show(HWND owner, HFONT font, const std::function<void()>& reload)
    {
        reload_ = reload;
        if (!window_) {
            font_ = font;
            WNDCLASSW descriptor{};
            descriptor.hInstance = GetModuleHandleW(nullptr);
            descriptor.lpfnWndProc = WindowProc;
            descriptor.lpszClassName = L"KohakuJsonEditor";
            descriptor.hCursor = LoadCursorW(nullptr, IDC_ARROW);
            descriptor.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
            RegisterClassW(&descriptor);
            constexpr DWORD kStyle = WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
            RECT bounds{0, 0, 700, 580};
            AdjustWindowRect(&bounds, kStyle, FALSE);
            if (!CreateWindowExW(0, descriptor.lpszClassName, L"JSON 編集  |  SettingsJson", kStyle,
                CW_USEDEFAULT, CW_USEDEFAULT, bounds.right - bounds.left, bounds.bottom - bounds.top,
                owner, nullptr, descriptor.hInstance, this)) { return; }
            Build();
        }
        ShowWindow(window_, SW_SHOW);
        SetForegroundWindow(window_);
    }
};

DevelopmentJsonEditor::DevelopmentJsonEditor() = default;
DevelopmentJsonEditor::~DevelopmentJsonEditor() = default;

void DevelopmentJsonEditor::Show(HWND owner, HFONT font, const std::function<void()>& reload)
{
    if (!panel_) { panel_ = std::make_unique<Panel>(); }
    panel_->Show(owner, font, reload);
}

void DevelopmentJsonEditor::Hide()
{
    if (panel_) { panel_->Hide(); }
}

void DevelopmentJsonEditor::Finalize()
{
    panel_.reset();
}
#endif
