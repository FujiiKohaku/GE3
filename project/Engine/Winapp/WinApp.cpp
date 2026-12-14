#include "WinApp.h"
#include "imgui/imgui.h" // ImGui 本体
#include "imgui/imgui_impl_dx12.h" // DirectX12 連携
#include "imgui/imgui_impl_win32.h" // Win32 連携
#include <Windows.h>
#include <cstdint>


std::unique_ptr<WinApp> WinApp::instance_ = nullptr;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {
constexpr DWORD kWindowStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
}


WinApp* WinApp::GetInstance()
{
    if (!instance_) {
        instance_ = std::make_unique<WinApp>(ConstructorKey());
    }

    return instance_.get();
}

void WinApp::FinalizeInstance()
{
    if (!instance_) {
        return;
    }

    instance_->Finalize();
    instance_.reset();
}






//==================================================================
//  ウィンドウプロシージャ
//  Windowsからのメッセージを処理する
//==================================================================
LRESULT CALLBACK WinApp::WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (instance_ != nullptr && instance_->hwnd_ == hwnd && !instance_->isCursorVisible_) {
        if (msg == WM_SETCURSOR) {
            if (LOWORD(lparam) == HTCLIENT) {
                SetCursor(nullptr);
                return TRUE;
            }
            return DefWindowProc(hwnd, msg, wparam, lparam);
        }
        if (msg == WM_SETFOCUS) { instance_->ApplyCursorState(); }
        if (msg == WM_KILLFOCUS) { ClipCursor(nullptr); }
        if ((msg == WM_SIZE || msg == WM_MOVE) && GetForegroundWindow() == hwnd) {
            instance_->ApplyCursorState();
        }
    }

    // ImGui用メッセージ処理（優先）
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
        return true;
    }

    // メッセージに応じた固有処理
    switch (msg) {
    case WM_DESTROY: // ウィンドウが破棄された
        PostQuitMessage(0); // OSにアプリ終了を通知
        return 0;
    }

    // 標準のメッセージ処理を実行
    return DefWindowProc(hwnd, msg, wparam, lparam);
}

//==================================================================
//  メッセージ処理関数
//  戻り値 true: 終了メッセージを受け取った
//==================================================================
bool WinApp::ProcessMessage()
{
    MSG msg {};
    if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // 終了メッセージを検出
    if (msg.message == WM_QUIT) {
        return true;
    }

    return false;
}

int32_t WinApp::GetClientWidth() const
{
    if (hwnd_ == nullptr) {
        return kClientWidth;
    }

    RECT clientRect {};
    if (!GetClientRect(hwnd_, &clientRect)) {
        return kClientWidth;
    }
    // サイズを取得できない間も、呼び出し側に正の幅を返す。
    const int32_t width = clientRect.right - clientRect.left;
    return width > 0 ? width : kClientWidth;
}

int32_t WinApp::GetClientHeight() const
{
    if (hwnd_ == nullptr) {
        return kClientHeight;
    }

    RECT clientRect {};
    if (!GetClientRect(hwnd_, &clientRect)) {
        return kClientHeight;
    }
    // サイズを取得できない間も、呼び出し側に正の高さを返す。
    const int32_t height = clientRect.bottom - clientRect.top;
    return height > 0 ? height : kClientHeight;
}

int32_t WinApp::GetRenderWidth() const
{
    if (isBorderlessFullscreen_) {
        return kFullscreenWidth;
    }
    return kClientWidth;
}

int32_t WinApp::GetRenderHeight() const
{
    if (isBorderlessFullscreen_) {
        return kFullscreenHeight;
    }
    return kClientHeight;
}

Vector2 WinApp::ClientToUi(const Vector2& clientPosition) const
{
    const int32_t clientWidth = GetClientWidth();
    const int32_t clientHeight = GetClientHeight();
    if (clientWidth <= 0 || clientHeight <= 0) {
        return {};
    }
    return { clientPosition.x * kClientWidth / clientWidth, clientPosition.y * kClientHeight / clientHeight };
}

Vector2 WinApp::UiToClient(const Vector2& uiPosition) const
{
    return { uiPosition.x * GetClientWidth() / kClientWidth, uiPosition.y * GetClientHeight() / kClientHeight };
}

bool WinApp::SetBorderlessFullscreen(bool isEnabled)
{
    if (hwnd_ == nullptr) {
        return false;
    }
    if (isEnabled == isBorderlessFullscreen_) {
        return true;
    }
    POINT cursorPosition {};
    GetCursorPos(&cursorPosition);
    ScreenToClient(hwnd_, &cursorPosition);
    const Vector2 uiCursorPosition = ClientToUi({ static_cast<float>(cursorPosition.x), static_cast<float>(cursorPosition.y) });
    const bool hasFocus = GetForegroundWindow() == hwnd_;
    const bool isWindowVisible = IsWindowVisible(hwnd_) != FALSE;
    DWORD visibilityStyle = 0;
    if (isWindowVisible) { visibilityStyle = WS_VISIBLE; }
    if (hasFocus && !isCursorVisible_) { ClipCursor(nullptr); }
    if (isEnabled) {
        MONITORINFO monitorInfo { sizeof(MONITORINFO) };
        if (!GetWindowPlacement(hwnd_, &windowPlacement_) ||
            !GetMonitorInfo(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &monitorInfo)) {
            return false;
        }
        SetWindowLongPtr(hwnd_, GWL_STYLE, WS_POPUP | visibilityStyle);
        if (!SetWindowPos(hwnd_, HWND_TOP, monitorInfo.rcMonitor.left, monitorInfo.rcMonitor.top,
            monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
            monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
            SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOACTIVATE)) {
            SetWindowLongPtr(hwnd_, GWL_STYLE, kWindowStyle | visibilityStyle);
            WINDOWPLACEMENT placement = windowPlacement_;
            if (!isWindowVisible) { placement.showCmd = SW_HIDE; }
            SetWindowPlacement(hwnd_, &placement);
            return false;
        }
    } else {
        SetWindowLongPtr(hwnd_, GWL_STYLE, kWindowStyle | visibilityStyle);
        WINDOWPLACEMENT placement = windowPlacement_;
        if (isWindowVisible && placement.showCmd == SW_HIDE) { placement.showCmd = SW_SHOWNORMAL; }
        if (!isWindowVisible) { placement.showCmd = SW_HIDE; }
        SetWindowPlacement(hwnd_, &placement);
        UINT frameFlags = SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE;
        if (isWindowVisible) { frameFlags |= SWP_SHOWWINDOW; }
        SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0, frameFlags);
    }
    isBorderlessFullscreen_ = isEnabled;
    if (hasFocus) {
        const Vector2 clientCursorPosition = UiToClient(uiCursorPosition);
        cursorPosition = { static_cast<LONG>(clientCursorPosition.x), static_cast<LONG>(clientCursorPosition.y) };
        ClientToScreen(hwnd_, &cursorPosition);
        SetCursorPos(cursorPosition.x, cursorPosition.y);
    }
    return true;
}

void WinApp::SetCursorVisible(bool isVisible)
{
    isCursorVisible_ = isVisible;
    if (ImGui::GetCurrentContext() != nullptr) {
        ImGuiIO& io = ImGui::GetIO();
        if (isVisible) { io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange; }
        else { io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange; }
    }
    if (hwnd_ != nullptr && GetForegroundWindow() == hwnd_) { ApplyCursorState(); }
}

void WinApp::ApplyCursorState() const
{
    if (isCursorVisible_) {
        ClipCursor(nullptr);
        SetCursor(wc_.hCursor);
        return;
    }

    if (!isBorderlessFullscreen_) {
        // ウィンドウモード時は画面外やタイトルバーへ自由に出られるようクリップしない。
        ClipCursor(nullptr);
        POINT cursorPos {};
        RECT clientRect {};
        if (GetCursorPos(&cursorPos) && ScreenToClient(hwnd_, &cursorPos) &&
            GetClientRect(hwnd_, &clientRect) && PtInRect(&clientRect, cursorPos)) {
            SetCursor(nullptr);
        } else {
            SetCursor(wc_.hCursor);
        }
        return;
    }

    SetCursor(nullptr);
    RECT clientRect {};
    if (!GetClientRect(hwnd_, &clientRect)) { return; }
    POINT upperLeft { clientRect.left, clientRect.top };
    POINT lowerRight { clientRect.right, clientRect.bottom };
    if (ClientToScreen(hwnd_, &upperLeft) && ClientToScreen(hwnd_, &lowerRight)) {
        const RECT cursorBounds { upperLeft.x, upperLeft.y, lowerRight.x, lowerRight.y };
        if (cursorBounds.left < cursorBounds.right && cursorBounds.top < cursorBounds.bottom) {
            ClipCursor(&cursorBounds);
        }
    }
}

//==================================================================
//  初期化処理
//  ウィンドウクラス登録・生成・表示
//==================================================================
void WinApp::initialize()
{
    // DPI
    SetProcessDPIAware();

    // COMライブラリ初期化（マルチスレッド対応）
    CoInitializeEx(0, COINIT_MULTITHREADED);

    // ウィンドウクラス設定
    wc_.lpfnWndProc = WindowProc; // ウィンドウプロシージャ
    wc_.lpszClassName = L"CG2WindowClass"; // クラス名
    wc_.hInstance = GetModuleHandle(nullptr); // インスタンスハンドル
    wc_.hCursor = LoadCursor(nullptr, IDC_ARROW); // カーソル設定

    // ウィンドウクラスを登録
    wc_.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    RegisterClass(&wc_);

    // クライアント領域を元にウィンドウサイズを調整
    RECT wrc = { 0, 0, kClientWidth, kClientHeight };
    AdjustWindowRect(&wrc, kWindowStyle, false);

    // ウィンドウ生成
    hwnd_ = CreateWindow(
        wc_.lpszClassName, // クラス名
        L"OVERFLOW", // タイトル
        kWindowStyle, // スタイル
        CW_USEDEFAULT, CW_USEDEFAULT, // 位置（自動）
        wrc.right - wrc.left, // 幅
        wrc.bottom - wrc.top, // 高さ
        nullptr, nullptr, wc_.hInstance, nullptr);

}

void WinApp::Show()
{
    // ウィンドウ表示
    ShowWindow(hwnd_, SW_SHOW);
}

//==================================================================
//  終了処理
//  ウィンドウ破棄とCOM解放
//==================================================================
void WinApp::Finalize()
{
    ClipCursor(nullptr);
    CloseWindow(hwnd_);
    CoUninitialize();
}
