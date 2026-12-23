// Development / Debug ビルド用の独立 Win32 操作ウィンドウ実装。
#include "Engine/Development/DevelopmentToolWindow.h"

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <utility>
#include <windowsx.h>

namespace {
constexpr const wchar_t* kToolWindowClassName = L"KohakuDevToolWindowClass";
constexpr const wchar_t* kToolWindowTitle = L"KohakuEngine - Dev Tools (F2)";
constexpr int kLeftPanelWidth = 326;
constexpr int kWindowClientWidth = 780;
constexpr int kWindowClientHeight = 682;
constexpr float kStatusRefreshIntervalSeconds = 0.2f;

enum ControlId : WORD {
    kBtnScale100 = 1001,
    kBtnScale050 = 1002,
    kBtnScale025 = 1003,
    kBtnPauseToggle = 1004,
    kBtnStepFrame = 1005,
    kBtnReloadJson = 1006,
    kBtnAutopilot = 1007,
    kBtnToggleDebugUi = 1008,
    kBtnGifDurationDown = 1009,
    kBtnGifDurationUp = 1010,
    kBtnGifRecord = 1011,
    kBtnScreenshot = 1012,
    kBtnScreenshotPng = 1013,
    kBtnOpenWebPanel = 1014,
    kBtnOpenArchMap = 1015,
    kStaticStatus = 1016,
    kBtnSplineViewTop = 1017,
    kBtnSplineViewSide = 1018,
    kStaticSplineStatus = 1019,
    kBtnCombatInvincible = 1020,
    kBtnCombatHealFull = 1021,
    kBtnCombatClearEnemies = 1022,
    kBtnCombatDefeatBoss = 1023,
    kComboStageSelect = 1024,
    kBtnStageJump = 1025,
    kBtnReturnTitle = 1026,
    kBtnEditJson = 1027,
};
} // namespace

DevelopmentToolWindow& DevelopmentToolWindow::GetInstance()
{
    static DevelopmentToolWindow instance;
    return instance;
}

DevelopmentToolWindow::~DevelopmentToolWindow()
{
    Finalize();
}

void DevelopmentToolWindow::Initialize(HWND gameHwnd, DevelopmentToolCallbacks callbacks)
{
    gameHwnd_ = gameHwnd;
    callbacks_ = std::move(callbacks);
    if (hwnd_ != nullptr) {
        return;
    }

    HINSTANCE hInstance = GetModuleHandleW(nullptr);
    if (!isClassRegistered_) {
        WNDCLASSW wc {};
        wc.lpfnWndProc = &DevelopmentToolWindow::WindowProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = kToolWindowClassName;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        RegisterClassW(&wc);
        isClassRegistered_ = true;
    }

    RECT rect { 0, 0, kWindowClientWidth, kWindowClientHeight };
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&rect, style, FALSE);

    hwnd_ = CreateWindowExW(
        WS_EX_TOOLWINDOW,
        kToolWindowClassName,
        kToolWindowTitle,
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        gameHwnd_,
        nullptr,
        hInstance,
        this);

    if (hwnd_ == nullptr) {
        return;
    }

    font_ = CreateFontW(
        -14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Meiryo UI");
    smallFont_ = CreateFontW(
        -12, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Meiryo UI");

    CreateControls();
    RefreshStageOptions();
    RefreshStatusText();
    RefreshSplineData();
}

void DevelopmentToolWindow::Finalize()
{
    jsonEditor_.Finalize();
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    statusLabelHwnd_ = nullptr;
    webPanelButtonHwnd_ = nullptr;
    autopilotButtonHwnd_ = nullptr;
    invincibleButtonHwnd_ = nullptr;
    stageComboHwnd_ = nullptr;
    stageOptions_.clear();
    splineViewTopBtnHwnd_ = nullptr;
    splineViewSideBtnHwnd_ = nullptr;
    splineStatusHwnd_ = nullptr;
    splineOwner_ = nullptr;
    splineDataGetter_ = nullptr;
    splineWarpCallback_ = nullptr;
    combatOwner_ = nullptr;
    combatCallbacks_ = {};
    splineData_ = {};
    tagHitBoxes_.clear();
    renderedPoints_.clear();
    isAutopilotEnabled_ = false;
    if (font_ != nullptr) {
        DeleteObject(font_);
        font_ = nullptr;
    }
    if (smallFont_ != nullptr) {
        DeleteObject(smallFont_);
        smallFont_ = nullptr;
    }
    if (isClassRegistered_) {
        UnregisterClassW(kToolWindowClassName, GetModuleHandleW(nullptr));
        isClassRegistered_ = false;
    }
}

void DevelopmentToolWindow::Show()
{
    if (hwnd_ == nullptr) {
        return;
    }
    PositionNextToGameWindow();
    RefreshStageOptions();
    RefreshStatusText();
    RefreshCombatButtons();
    RefreshSplineData();
    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    SetWindowPos(hwnd_, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    UpdateWindow(hwnd_);
}

void DevelopmentToolWindow::Hide()
{
    jsonEditor_.Hide();
    if (hwnd_ == nullptr) {
        return;
    }
    const bool wasVisible = IsVisible();
    ShowWindow(hwnd_, SW_HIDE);
    if (wasVisible) {
        SetAutopilotEnabled(false);
        if (webPanelButtonHwnd_ != nullptr) {
            SetWindowTextW(webPanelButtonHwnd_, L"Web開発パネルを起動して開く");
        }
        if (callbacks_.onClose) {
            callbacks_.onClose();
        }
    }
}

bool DevelopmentToolWindow::ShouldBlockGameMouseInput() const
{
    if (!IsVisible() || gameHwnd_ == nullptr) {
        return false;
    }
    const HWND foreground = GetForegroundWindow();
    if (foreground == hwnd_ || foreground != gameHwnd_) {
        return true;
    }
    POINT pt {};
    if (!GetCursorPos(&pt)) {
        return false;
    }
    ScreenToClient(gameHwnd_, &pt);
    RECT clientRect {};
    if (!GetClientRect(gameHwnd_, &clientRect)) {
        return false;
    }
    return pt.x < 0 || pt.y < 0 || pt.x >= clientRect.right || pt.y >= clientRect.bottom;
}

void DevelopmentToolWindow::SetAutopilotEnabled(bool enabled)
{
    isAutopilotEnabled_ = enabled;
    if (autopilotButtonHwnd_ != nullptr) {
        SetWindowTextW(autopilotButtonHwnd_, isAutopilotEnabled_ ? L"自動操縦: ON" : L"自動操縦: OFF");
    }
}

bool DevelopmentToolWindow::Toggle()
{
    if (IsVisible()) {
        Hide();
        return false;
    }
    Show();
    return true;
}

bool DevelopmentToolWindow::IsVisible() const
{
    return hwnd_ != nullptr && IsWindowVisible(hwnd_) != FALSE;
}

void DevelopmentToolWindow::SetSplineWarpProvider(
    const void* owner,
    std::function<DevelopmentSplineMapData()> dataGetter,
    std::function<void(float)> warpCallback)
{
    splineOwner_ = owner;
    splineDataGetter_ = std::move(dataGetter);
    splineWarpCallback_ = std::move(warpCallback);
    lastWarpMessage_.clear();
    RefreshSplineData();
}

void DevelopmentToolWindow::ClearSplineWarpProvider(const void* owner)
{
    if (splineOwner_ != owner) {
        return;
    }
    splineOwner_ = nullptr;
    splineDataGetter_ = nullptr;
    splineWarpCallback_ = nullptr;
    splineData_ = {};
    tagHitBoxes_.clear();
    renderedPoints_.clear();
    hoveredTagIndex_ = -1;
    hasHoverPoint_ = false;
    lastWarpMessage_.clear();
    if (hwnd_ != nullptr && IsVisible()) {
        const RECT rc = GetSplineCanvasRect();
        InvalidateRect(hwnd_, &rc, FALSE);
        if (splineStatusHwnd_ != nullptr) {
            SetWindowTextW(splineStatusHwnd_, L"ゲームプレイ中にスプラインが表示されます");
        }
    }
}

void DevelopmentToolWindow::SetCombatCallbacks(const void* owner, DevelopmentCombatCallbacks callbacks)
{
    combatOwner_ = owner;
    combatCallbacks_ = std::move(callbacks);
    RefreshCombatButtons();
}

void DevelopmentToolWindow::ClearCombatCallbacks(const void* owner)
{
    if (combatOwner_ != owner) {
        return;
    }
    combatOwner_ = nullptr;
    combatCallbacks_ = {};
    RefreshCombatButtons();
}

void DevelopmentToolWindow::Update(float unscaledDeltaTimeSeconds, uint32_t worldRecalcCount, uint32_t worldSkipCount)
{
    const float clampedDt = (std::max)(0.0001f, unscaledDeltaTimeSeconds);
    latestFrameMs_ = clampedDt * 1000.0f;
    frameMsHistory_[frameHistoryWriteIndex_] = latestFrameMs_;
    frameHistoryWriteIndex_ = (frameHistoryWriteIndex_ + 1) % kFrameHistoryCapacity;
    if (frameHistoryCount_ < kFrameHistoryCapacity) {
        ++frameHistoryCount_;
    }
    latestWorldRecalc_ = worldRecalcCount;
    latestWorldSkip_ = worldSkipCount;

    if (!IsVisible()) {
        return;
    }
    statusRefreshTimer_ += (std::max)(0.0f, unscaledDeltaTimeSeconds);
    if (statusRefreshTimer_ >= kStatusRefreshIntervalSeconds) {
        statusRefreshTimer_ = 0.0f;
        RefreshStatusText();
        RefreshCombatButtons();
        RefreshSplineData();
        const RECT perfRc = GetPerfGraphRect();
        InvalidateRect(hwnd_, &perfRc, FALSE);
    }
}

void DevelopmentToolWindow::CreateControls()
{
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    auto makeLabel = [&](const wchar_t* text, int x, int y, int w, int h, WORD id = 0) -> HWND {
        HWND ctrl = CreateWindowExW(
            0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT,
            x, y, w, h, hwnd_, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), hInst, nullptr);
        if (font_) { SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE); }
        return ctrl;
    };
    auto makeButton = [&](const wchar_t* text, int x, int y, int w, int h, WORD id) -> HWND {
        HWND ctrl = CreateWindowExW(
            0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            x, y, w, h, hwnd_, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)), hInst, nullptr);
        if (font_) { SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE); }
        return ctrl;
    };

    const int margin = 12;
    const int fullWidth = kLeftPanelWidth - margin * 2;
    int y = 10;

    makeLabel(L"■ 時間コントロール (F3 / F6 / Shift+F7)", margin, y, fullWidth, 20);
    y += 24;
    const int thirdWidth = (fullWidth - 12) / 3;
    makeButton(L"1.0x", margin, y, thirdWidth, 30, kBtnScale100);
    makeButton(L"0.5x", margin + thirdWidth + 6, y, thirdWidth, 30, kBtnScale050);
    makeButton(L"0.25x", margin + (thirdWidth + 6) * 2, y, thirdWidth, 30, kBtnScale025);
    y += 38;
    const int halfWidth = (fullWidth - 8) / 2;
    makeButton(L"一時停止 / 再開 (F6)", margin, y, halfWidth, 30, kBtnPauseToggle);
    makeButton(L"+1F 送り (Shift+F7)", margin + halfWidth + 8, y, halfWidth, 30, kBtnStepFrame);
    y += 42;

    makeLabel(L"■ 機体・設定・デバッグ表示", margin, y, fullWidth, 20);
    y += 24;
    autopilotButtonHwnd_ = makeButton(L"自動操縦: OFF", margin, y, halfWidth, 32, kBtnAutopilot);
    makeButton(L"デバッグUI切替 (F10)", margin + halfWidth + 8, y, halfWidth, 32, kBtnToggleDebugUi);
    y += 38;
    makeButton(L"JSON リロード (F5)", margin, y, halfWidth, 30, kBtnReloadJson);
    makeButton(L"JSON 編集...", margin + halfWidth + 8, y, halfWidth, 30, kBtnEditJson);
    y += 38;

    makeLabel(L"■ 戦闘テスト支援（ゲームプレイ中）", margin, y, fullWidth, 20);
    y += 22;
    invincibleButtonHwnd_ = makeButton(L"無敵: OFF", margin, y, halfWidth, 28, kBtnCombatInvincible);
    makeButton(L"HP 全回復", margin + halfWidth + 8, y, halfWidth, 28, kBtnCombatHealFull);
    y += 34;
    makeButton(L"通常敵 全滅", margin, y, halfWidth, 28, kBtnCombatClearEnemies);
    makeButton(L"ボス 即撃破", margin + halfWidth + 8, y, halfWidth, 28, kBtnCombatDefeatBoss);
    y += 38;

    makeLabel(L"■ ステージ即切替", margin, y, fullWidth, 20);
    y += 22;
    const int comboW = fullWidth - 134;
    stageComboHwnd_ = CreateWindowExW(
        0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
        margin, y, comboW, 200,
        hwnd_, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(kComboStageSelect)), hInst, nullptr);
    if (font_ && stageComboHwnd_) {
        SendMessageW(stageComboHwnd_, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
    }
    makeButton(L"移動", margin + comboW + 6, y - 1, 56, 26, kBtnStageJump);
    makeButton(L"タイトル", margin + comboW + 68, y - 1, 66, 26, kBtnReturnTitle);
    y += 34;

    makeLabel(L"■ 撮影・GIF録画 (F7 / F8 / F9 / F12)", margin, y, fullWidth, 20);
    y += 22;
    makeButton(L"GIF -秒 (F7)", margin, y, thirdWidth, 28, kBtnGifDurationDown);
    makeButton(L"GIF +秒 (F8)", margin + thirdWidth + 6, y, thirdWidth, 28, kBtnGifDurationUp);
    makeButton(L"GIF 録画 (F9)", margin + (thirdWidth + 6) * 2, y, thirdWidth, 28, kBtnGifRecord);
    y += 34;
    makeButton(L"スクショ (F12)", margin, y, halfWidth, 28, kBtnScreenshot);
    makeButton(L"PNG保存 (Shift+F12)", margin + halfWidth + 8, y, halfWidth, 28, kBtnScreenshotPng);
    y += 38;

    makeLabel(L"■ 外部ツール", margin, y, fullWidth, 20);
    y += 22;
    webPanelButtonHwnd_ = makeButton(L"Web開発パネルを起動して開く", margin, y, fullWidth, 30, kBtnOpenWebPanel);
    y += 34;
    makeButton(L"クラス図・依存マップを開く (Web)", margin, y, fullWidth, 30, kBtnOpenArchMap);
    y += 38;

    makeLabel(L"■ ステータス", margin, y, fullWidth, 20);
    y += 20;
    statusLabelHwnd_ = makeLabel(L"-", margin, y, fullWidth, 64, kStaticStatus);

    // 右カラム：上段スプライン・ワープマップ ＋ 下段FPS/最適化グラフ
    const int rx = kLeftPanelWidth + 8;
    const int rw = kWindowClientWidth - rx - 12;
    makeLabel(L"■ スプライン・ワープマップ", rx, 12, rw - 178, 22);
    splineViewTopBtnHwnd_ = makeButton(L"上空 (X-Z)", rx + rw - 172, 8, 82, 26, kBtnSplineViewTop);
    splineViewSideBtnHwnd_ = makeButton(L"側面 (高さ)", rx + rw - 84, 8, 84, 26, kBtnSplineViewSide);
    splineStatusHwnd_ = makeLabel(L"ゲームプレイ中にスプラインが表示されます", rx, 474, rw, 22, kStaticSplineStatus);
    makeLabel(L"■ リアルタイム FPS / Object3d DirtyFlag 最適化", rx, 502, rw, 20);
}

void DevelopmentToolWindow::PositionNextToGameWindow()
{
    if (hwnd_ == nullptr || gameHwnd_ == nullptr) {
        return;
    }

    RECT gameRect {};
    RECT toolRect {};
    if (!GetWindowRect(gameHwnd_, &gameRect) || !GetWindowRect(hwnd_, &toolRect)) {
        return;
    }

    const int toolWidth = toolRect.right - toolRect.left;
    const int toolHeight = toolRect.bottom - toolRect.top;
    int x = gameRect.right + 12;
    int y = gameRect.top;

    HMONITOR monitor = MonitorFromWindow(gameHwnd_, MONITOR_DEFAULTTONEAREST);
    MONITORINFO monitorInfo { sizeof(MONITORINFO) };
    if (GetMonitorInfoW(monitor, &monitorInfo)) {
        const RECT& work = monitorInfo.rcWork;
        if (x + toolWidth > work.right) {
            x = (std::max)(static_cast<int>(work.left), static_cast<int>(work.right - toolWidth));
        }
        if (y + toolHeight > work.bottom) {
            y = (std::max)(static_cast<int>(work.top), static_cast<int>(work.bottom - toolHeight));
        }
        if (y < work.top) {
            y = work.top;
        }
    }

    SetWindowPos(hwnd_, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void DevelopmentToolWindow::HandleCommand(WORD controlId)
{
    switch (controlId) {
    case kBtnScale100:
        if (callbacks_.setDebugTimeScale) { callbacks_.setDebugTimeScale(1.0f); }
        break;
    case kBtnScale050:
        if (callbacks_.setDebugTimeScale) { callbacks_.setDebugTimeScale(0.5f); }
        break;
    case kBtnScale025:
        if (callbacks_.setDebugTimeScale) { callbacks_.setDebugTimeScale(0.25f); }
        break;
    case kBtnPauseToggle:
        if (callbacks_.toggleDebugPause) { callbacks_.toggleDebugPause(); }
        break;
    case kBtnStepFrame:
        if (callbacks_.stepOneFrame) { callbacks_.stepOneFrame(); }
        break;
    case kBtnEditJson:
        jsonEditor_.Show(hwnd_, font_, callbacks_.reloadAllSettings);
        break;
    case kBtnReloadJson:
        if (callbacks_.reloadAllSettings) { callbacks_.reloadAllSettings(); }
        break;
    case kBtnAutopilot:
        SetAutopilotEnabled(!isAutopilotEnabled_);
        break;
    case kBtnToggleDebugUi:
        if (callbacks_.toggleDebugUi) { callbacks_.toggleDebugUi(); }
        break;
    case kBtnGifDurationDown:
        if (callbacks_.changeGifDuration) { callbacks_.changeGifDuration(-1); }
        break;
    case kBtnGifDurationUp:
        if (callbacks_.changeGifDuration) { callbacks_.changeGifDuration(1); }
        break;
    case kBtnGifRecord:
        if (callbacks_.toggleGifRecording) { callbacks_.toggleGifRecording(); }
        break;
    case kBtnScreenshot:
        if (callbacks_.captureScreenshot) { callbacks_.captureScreenshot(false); }
        break;
    case kBtnScreenshotPng:
        if (callbacks_.captureScreenshot) { callbacks_.captureScreenshot(true); }
        break;
    case kBtnOpenWebPanel:
        if (callbacks_.openWebPanel) {
            if (callbacks_.openWebPanel() && webPanelButtonHwnd_ != nullptr) {
                SetWindowTextW(webPanelButtonHwnd_, L"Web開発パネル起動済み");
            }
        }
        break;
    case kBtnOpenArchMap:
        if (callbacks_.openArchitectureMap) { callbacks_.openArchitectureMap(); }
        break;
    case kBtnSplineViewTop:
        isSplineSideView_ = false;
        hoveredTagIndex_ = -1;
        hasHoverPoint_ = false;
        if (hwnd_ != nullptr) {
            const RECT rc = GetSplineCanvasRect();
            InvalidateRect(hwnd_, &rc, FALSE);
        }
        break;
    case kBtnSplineViewSide:
        isSplineSideView_ = true;
        hoveredTagIndex_ = -1;
        hasHoverPoint_ = false;
        if (hwnd_ != nullptr) {
            const RECT rc = GetSplineCanvasRect();
            InvalidateRect(hwnd_, &rc, FALSE);
        }
        break;
    case kBtnCombatInvincible:
        if (combatCallbacks_.toggleInvincible) {
            combatCallbacks_.toggleInvincible();
            RefreshCombatButtons();
        }
        break;
    case kBtnCombatHealFull:
        if (combatCallbacks_.healPlayerFull) {
            combatCallbacks_.healPlayerFull();
            lastWarpMessage_ = L"HP 全回復";
            RefreshSplineData();
        }
        break;
    case kBtnCombatClearEnemies:
        if (combatCallbacks_.clearNormalEnemies) {
            combatCallbacks_.clearNormalEnemies();
            lastWarpMessage_ = L"通常敵を全滅";
            RefreshSplineData();
        }
        break;
    case kBtnCombatDefeatBoss:
        if (combatCallbacks_.defeatActiveBoss) {
            combatCallbacks_.defeatActiveBoss();
            lastWarpMessage_ = L"ボス撃破を実行";
            RefreshSplineData();
        }
        break;
    case kBtnStageJump:
        if (stageComboHwnd_ != nullptr && callbacks_.jumpToStage) {
            const LRESULT sel = SendMessageW(stageComboHwnd_, CB_GETCURSEL, 0, 0);
            if (sel >= 0 && static_cast<size_t>(sel) < stageOptions_.size()) {
                callbacks_.jumpToStage(stageOptions_[static_cast<size_t>(sel)].id);
                lastWarpMessage_ = stageOptions_[static_cast<size_t>(sel)].label + L" へ遷移";
            }
        }
        break;
    case kBtnReturnTitle:
        if (callbacks_.returnToTitle) {
            callbacks_.returnToTitle();
            lastWarpMessage_ = L"タイトルへ戻る";
        }
        break;
    default:
        break;
    }
    // ボタン押下後もツールウィンドウ本体へフォーカスを戻し、ファンクションキーショートカットを受けられるようにする。
    SetFocus(hwnd_);
    RefreshStatusText();
}

void DevelopmentToolWindow::HandleKeyDown(WPARAM vkCode)
{
    const bool shiftHeld = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    switch (vkCode) {
    case VK_F2:
        Hide();
        return;
    case VK_F3:
        if (callbacks_.cycleDebugTimeScale) { callbacks_.cycleDebugTimeScale(); }
        break;
    case VK_F5:
        if (callbacks_.reloadAllSettings) { callbacks_.reloadAllSettings(); }
        break;
    case VK_F6:
        if (callbacks_.toggleDebugPause) { callbacks_.toggleDebugPause(); }
        break;
    case VK_F7:
        if (shiftHeld) {
            if (callbacks_.stepOneFrame) { callbacks_.stepOneFrame(); }
        } else if (callbacks_.changeGifDuration) {
            callbacks_.changeGifDuration(-1);
        }
        break;
    case VK_F8:
        if (callbacks_.changeGifDuration) { callbacks_.changeGifDuration(1); }
        break;
    case VK_F9:
        if (callbacks_.toggleGifRecording) { callbacks_.toggleGifRecording(); }
        break;
    case VK_F10:
        if (callbacks_.toggleDebugUi) { callbacks_.toggleDebugUi(); }
        break;
    case VK_F12:
        if (callbacks_.captureScreenshot) { callbacks_.captureScreenshot(shiftHeld); }
        break;
    default:
        return;
    }
    RefreshStatusText();
}

void DevelopmentToolWindow::RefreshStatusText()
{
    if (statusLabelHwnd_ == nullptr || !callbacks_.buildStatusText) {
        return;
    }
    const std::wstring text = callbacks_.buildStatusText();
    SetWindowTextW(statusLabelHwnd_, text.c_str());
}

void DevelopmentToolWindow::RefreshStageOptions()
{
    if (stageComboHwnd_ == nullptr || !callbacks_.getStageOptions) {
        return;
    }
    if (!stageOptions_.empty()) {
        return;
    }
    stageOptions_ = callbacks_.getStageOptions();
    SendMessageW(stageComboHwnd_, CB_RESETCONTENT, 0, 0);
    for (const auto& opt : stageOptions_) {
        SendMessageW(stageComboHwnd_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(opt.label.c_str()));
    }
    if (!stageOptions_.empty()) {
        SendMessageW(stageComboHwnd_, CB_SETCURSEL, 0, 0);
    }
}

void DevelopmentToolWindow::RefreshCombatButtons()
{
    if (invincibleButtonHwnd_ == nullptr) {
        return;
    }
    const bool inv = combatCallbacks_.isInvincible && combatCallbacks_.isInvincible();
    SetWindowTextW(invincibleButtonHwnd_, inv ? L"無敵: ON" : L"無敵: OFF");
}

RECT DevelopmentToolWindow::GetSplineCanvasRect() const
{
    return RECT { kLeftPanelWidth + 8, 40, kWindowClientWidth - 12, 468 };
}

RECT DevelopmentToolWindow::GetPerfGraphRect() const
{
    return RECT { kLeftPanelWidth + 8, 524, kWindowClientWidth - 12, kWindowClientHeight - 12 };
}

void DevelopmentToolWindow::RefreshSplineData()
{
    if (splineDataGetter_) {
        splineData_ = splineDataGetter_();
    } else {
        splineData_ = {};
    }
    if (hwnd_ != nullptr && IsVisible()) {
        const RECT rc = GetSplineCanvasRect();
        InvalidateRect(hwnd_, &rc, FALSE);
        if (splineStatusHwnd_ != nullptr) {
            if (splineData_.points.size() < 2) {
                SetWindowTextW(splineStatusHwnd_, L"ゲームプレイ中にスプラインが表示されます");
            } else {
                const float span = (std::max)(1.0f, splineData_.totalLength - splineData_.startDistance);
                const int pct = std::clamp(
                    static_cast<int>(std::round(((splineData_.currentDistance - splineData_.startDistance) / span) * 100.0f)),
                    0, 100);
                std::wstring status = splineData_.stageLabel + L" | 現在: "
                    + std::to_wstring(static_cast<int>(std::round(splineData_.currentDistance))) + L"m / "
                    + std::to_wstring(static_cast<int>(std::round(splineData_.totalLength))) + L"m ("
                    + std::to_wstring(pct) + L"%)";
                if (!lastWarpMessage_.empty()) {
                    status += L"  |  " + lastWarpMessage_;
                }
                SetWindowTextW(splineStatusHwnd_, status.c_str());
            }
        }
    }
}

void DevelopmentToolWindow::PaintSplineCanvas(HDC hdc)
{
    const RECT canvas = GetSplineCanvasRect();
    const int width = canvas.right - canvas.left;
    const int height = canvas.bottom - canvas.top;
    if (width <= 0 || height <= 0) {
        return;
    }

    // ダブルバッファリングでチラつき防止
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, width, height);
    HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

    // 背景と外枠
    HBRUSH bgBrush = CreateSolidBrush(RGB(12, 18, 30));
    RECT localRc { 0, 0, width, height };
    FillRect(memDC, &localRc, bgBrush);
    DeleteObject(bgBrush);

    // 薄いグリッド線
    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(24, 36, 54));
    HGDIOBJ oldPen = SelectObject(memDC, gridPen);
    for (int gx = 48; gx < width; gx += 48) {
        MoveToEx(memDC, gx, 0, nullptr);
        LineTo(memDC, gx, height);
    }
    for (int gy = 48; gy < height; gy += 48) {
        MoveToEx(memDC, 0, gy, nullptr);
        LineTo(memDC, width, gy);
    }
    SelectObject(memDC, oldPen);
    DeleteObject(gridPen);

    SetBkMode(memDC, TRANSPARENT);
    HGDIOBJ oldFont = SelectObject(memDC, smallFont_ ? smallFont_ : font_);

    tagHitBoxes_.clear();
    renderedPoints_.clear();

    if (splineData_.points.size() < 2) {
        SetTextColor(memDC, RGB(148, 163, 184));
        DrawTextW(memDC, L"ゲームプレイ開始後にスプライン曲線とワープタグが表示されます",
            -1, &localRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else {
        const float padX = 38.0f;
        const float padTop = 52.0f;
        const float padBottom = 42.0f;
        const float availW = (std::max)(1.0f, width - padX * 2.0f);
        const float availH = (std::max)(1.0f, height - padTop - padBottom);
        float minU = (std::numeric_limits<float>::max)();
        float maxU = (std::numeric_limits<float>::lowest)();
        float minV = (std::numeric_limits<float>::max)();
        float maxV = (std::numeric_limits<float>::lowest)();

        auto getUV = [&](float d, float x, float y, float z, float& u, float& v) {
            if (!isSplineSideView_) {
                u = z;
                v = -x;
            } else {
                u = d;
                v = -y;
            }
        };

        for (const auto& pt : splineData_.points) {
            float u = 0.0f, v = 0.0f;
            getUV(pt.distance, pt.x, pt.y, pt.z, u, v);
            minU = (std::min)(minU, u);
            maxU = (std::max)(maxU, u);
            minV = (std::min)(minV, v);
            maxV = (std::max)(maxV, v);
        }
        const float rawSpanU = (std::max)(1.0f, maxU - minU);
        const float rawSpanV = (std::max)(1.0f, maxV - minV);
        const float midU = (minU + maxU) * 0.5f;
        const float midV = (minV + maxV) * 0.5f;

        // 極端な縦引き伸ばしを防ぎ、リアルな勾配・カーブ比率に寄せる
        float scaleU = availW / rawSpanU;
        float scaleV = availH / rawSpanV;
        if (!isSplineSideView_) {
            // 上空ビュー: 縦横の歪みを最大2.5倍までに抑えてリアルなコース形状を保つ
            const float uniformScale = (std::min)(scaleU, scaleV);
            scaleU = uniformScale;
            scaleV = (std::min)(scaleV, uniformScale * 2.5f);
        } else {
            // 側面ビュー: 垂直の壁に見えないよう高さ方向の誇張を最大4倍までに制限
            scaleV = (std::min)(scaleV, scaleU * 4.0f);
        }

        const float centerX = padX + availW * 0.5f;
        const float centerY = padTop + availH * 0.5f;
        auto project = [&](float d, float x, float y, float z) -> POINT {
            float u = 0.0f, v = 0.0f;
            getUV(d, x, y, z, u, v);
            return POINT {
                static_cast<LONG>(std::round(centerX + (u - midU) * scaleU)),
                static_cast<LONG>(std::round(centerY + (v - midV) * scaleV))
            };
        };

        std::vector<POINT> polyAll;
        std::vector<POINT> polyPassed;
        polyAll.reserve(splineData_.points.size());
        renderedPoints_.reserve(splineData_.points.size());
        for (const auto& pt : splineData_.points) {
            const POINT sp = project(pt.distance, pt.x, pt.y, pt.z);
            polyAll.push_back(sp);
            renderedPoints_.push_back({ POINT { sp.x + canvas.left, sp.y + canvas.top }, pt.distance });
            if (pt.distance <= splineData_.currentDistance) {
                polyPassed.push_back(sp);
            }
        }

        // 全体スプライン曲線（未通過）
        HPEN basePen = CreatePen(PS_SOLID, 3, RGB(64, 86, 114));
        oldPen = SelectObject(memDC, basePen);
        Polyline(memDC, polyAll.data(), static_cast<int>(polyAll.size()));
        SelectObject(memDC, oldPen);
        DeleteObject(basePen);

        // 通過済みスプライン曲線（シアン）
        if (polyPassed.size() >= 2) {
            HPEN passPen = CreatePen(PS_SOLID, 3, RGB(56, 189, 248));
            oldPen = SelectObject(memDC, passPen);
            Polyline(memDC, polyPassed.data(), static_cast<int>(polyPassed.size()));
            SelectObject(memDC, oldPen);
            DeleteObject(passPen);
        }

        // ホバー中の曲線ワーププレビュー
        if (hasHoverPoint_ && hoveredTagIndex_ < 0) {
            const int hx = hoverPoint_.x - canvas.left;
            const int hy = hoverPoint_.y - canvas.top;
            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(56, 189, 248));
            HBRUSH hBrush = CreateSolidBrush(RGB(255, 255, 255));
            oldPen = SelectObject(memDC, hPen);
            HGDIOBJ oldBrush = SelectObject(memDC, hBrush);
            Ellipse(memDC, hx - 5, hy - 5, hx + 5, hy + 5);
            SelectObject(memDC, oldBrush);
            SelectObject(memDC, oldPen);
            DeleteObject(hBrush);
            DeleteObject(hPen);

            std::wstring tip = std::to_wstring(static_cast<int>(std::round(hoverDistance_))) + L"m へワープ";
            SetTextColor(memDC, RGB(224, 242, 254));
            RECT tipRc { hx - 50, hy - 22, hx + 50, hy - 6 };
            DrawTextW(memDC, tip.c_str(), -1, &tipRc, DT_CENTER | DT_SINGLELINE | DT_NOCLIP);
        }

        // タグピンとラベル配置（重なり回避オフセット付き）
        std::vector<RECT> placedLocalBoxes;
        const int candidates[] = { -26, 26, -50, 50, -74, 74, -98, 98 };
        for (size_t i = 0; i < splineData_.tags.size(); ++i) {
            const auto& tag = splineData_.tags[i];
            const POINT pin = project(tag.distance, tag.x, tag.y, tag.z);
            SIZE textSize {};
            GetTextExtentPoint32W(memDC, tag.label.c_str(), static_cast<int>(tag.label.size()), &textSize);
            const int boxW = (std::max)(44, static_cast<int>(textSize.cx) + 12);
            const int boxH = 19;

            int chosenY = pin.y + candidates[i % 2];
            for (int off : candidates) {
                const int cy = std::clamp(static_cast<int>(pin.y) + off, 36, height - 16);
                const int bx = std::clamp(static_cast<int>(pin.x) - boxW / 2, 4, width - boxW - 4);
                RECT candRc { bx, cy - boxH / 2, bx + boxW, cy + boxH / 2 };
                bool clash = false;
                for (const RECT& prev : placedLocalBoxes) {
                    if (candRc.left < prev.right + 4 && candRc.right + 4 > prev.left &&
                        candRc.top < prev.bottom + 3 && candRc.bottom + 3 > prev.top) {
                        clash = true;
                        break;
                    }
                }
                if (!clash) {
                    chosenY = cy;
                    break;
                }
            }

            const int bx = std::clamp(static_cast<int>(pin.x) - boxW / 2, 4, width - boxW - 4);
            const int by = std::clamp(chosenY - boxH / 2, 26, height - boxH - 4);
            RECT boxRc { bx, by, bx + boxW, by + boxH };
            placedLocalBoxes.push_back(boxRc);

            const bool isHovered = (static_cast<int>(i) == hoveredTagIndex_);
            const COLORREF borderColor = isHovered ? RGB(255, 255, 255) : tag.color;

            // 引き出し線
            HPEN linePen = CreatePen(PS_DOT, 1, tag.color);
            oldPen = SelectObject(memDC, linePen);
            MoveToEx(memDC, pin.x, pin.y, nullptr);
            LineTo(memDC, pin.x, by + boxH / 2);
            SelectObject(memDC, oldPen);
            DeleteObject(linePen);

            // ピン丸
            const int r = isHovered ? 6 : 4;
            HPEN pinPen = CreatePen(PS_SOLID, 1, RGB(12, 18, 30));
            HBRUSH pinBrush = CreateSolidBrush(tag.color);
            oldPen = SelectObject(memDC, pinPen);
            HGDIOBJ oldBrush = SelectObject(memDC, pinBrush);
            Ellipse(memDC, pin.x - r, pin.y - r, pin.x + r, pin.y + r);
            SelectObject(memDC, oldBrush);
            SelectObject(memDC, oldPen);
            DeleteObject(pinBrush);
            DeleteObject(pinPen);

            // ラベル角丸ボックス
            HPEN boxPen = CreatePen(PS_SOLID, isHovered ? 2 : 1, borderColor);
            HBRUSH boxBrush = CreateSolidBrush(isHovered ? RGB(30, 52, 82) : RGB(19, 30, 48));
            oldPen = SelectObject(memDC, boxPen);
            oldBrush = SelectObject(memDC, boxBrush);
            RoundRect(memDC, boxRc.left, boxRc.top, boxRc.right, boxRc.bottom, 8, 8);
            SelectObject(memDC, oldBrush);
            SelectObject(memDC, oldPen);
            DeleteObject(boxBrush);
            DeleteObject(boxPen);

            SetTextColor(memDC, RGB(241, 245, 249));
            DrawTextW(memDC, tag.label.c_str(), -1, &boxRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            // ウィンドウ座標系のヒットボックスを保存
            RECT winBox { boxRc.left + canvas.left, boxRc.top + canvas.top, boxRc.right + canvas.left, boxRc.bottom + canvas.top };
            tagHitBoxes_.push_back({ winBox, POINT { pin.x + canvas.left, pin.y + canvas.top }, tag.distance, tag.label });
        }

        // 現在の自機位置マーカー
        const POINT curPt = project(splineData_.currentDistance, splineData_.currentX, splineData_.currentY, splineData_.currentZ);
        HPEN pPen = CreatePen(PS_SOLID, 3, RGB(56, 189, 248));
        HBRUSH pBrush = CreateSolidBrush(RGB(255, 255, 255));
        oldPen = SelectObject(memDC, pPen);
        HGDIOBJ oldBrush = SelectObject(memDC, pBrush);
        Ellipse(memDC, curPt.x - 6, curPt.y - 6, curPt.x + 6, curPt.y + 6);
        SelectObject(memDC, oldBrush);
        SelectObject(memDC, oldPen);
        DeleteObject(pBrush);
        DeleteObject(pPen);

        // 左上に現在のビューモード表示
        SetTextColor(memDC, RGB(148, 163, 184));
        RECT modeRc { 10, 6, 180, 24 };
        DrawTextW(memDC, isSplineSideView_ ? L"側面ビュー (距離 - 高さ)" : L"上空ビュー (X - Z)",
            -1, &modeRc, DT_LEFT | DT_SINGLELINE);
    }

    // 外枠線
    HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(51, 74, 102));
    oldPen = SelectObject(memDC, borderPen);
    HGDIOBJ oldNullBrush = SelectObject(memDC, GetStockObject(NULL_BRUSH));
    Rectangle(memDC, 0, 0, width, height);
    SelectObject(memDC, oldNullBrush);
    SelectObject(memDC, oldPen);
    DeleteObject(borderPen);

    SelectObject(memDC, oldFont);

    BitBlt(hdc, canvas.left, canvas.top, width, height, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

void DevelopmentToolWindow::PaintPerfGraph(HDC hdc)
{
    const RECT area = GetPerfGraphRect();
    const int width = area.right - area.left;
    const int height = area.bottom - area.top;
    if (width <= 0 || height <= 0) {
        return;
    }

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBmp = CreateCompatibleBitmap(hdc, width, height);
    HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

    HBRUSH bgBrush = CreateSolidBrush(RGB(12, 18, 30));
    RECT localRc { 0, 0, width, height };
    FillRect(memDC, &localRc, bgBrush);
    DeleteObject(bgBrush);

    SetBkMode(memDC, TRANSPARENT);
    HGDIOBJ oldFont = SelectObject(memDC, smallFont_ ? smallFont_ : font_);

    const int graphTop = 26;
    const int graphBottom = height - 8;
    const int graphHeight = (std::max)(1, graphBottom - graphTop);
    const float maxMs = 40.0f;

    auto msToY = [&](float ms) -> int {
        const float ratio = std::clamp(ms / maxMs, 0.0f, 1.0f);
        return graphBottom - static_cast<int>(std::round(ratio * graphHeight));
    };

    // 60FPS (16.67ms) & 30FPS (33.33ms) 基準線
    const int y60 = msToY(16.67f);
    const int y30 = msToY(33.33f);
    HPEN pen60 = CreatePen(PS_DOT, 1, RGB(52, 211, 153));
    HGDIOBJ oldPen = SelectObject(memDC, pen60);
    MoveToEx(memDC, 4, y60, nullptr);
    LineTo(memDC, width - 4, y60);
    SelectObject(memDC, oldPen);
    DeleteObject(pen60);

    HPEN pen30 = CreatePen(PS_DOT, 1, RGB(250, 204, 21));
    oldPen = SelectObject(memDC, pen30);
    MoveToEx(memDC, 4, y30, nullptr);
    LineTo(memDC, width - 4, y30);
    SelectObject(memDC, oldPen);
    DeleteObject(pen30);

    SetTextColor(memDC, RGB(100, 116, 139));
    RECT l60 { width - 64, y60 - 13, width - 4, y60 + 2 };
    DrawTextW(memDC, L"16.7ms", -1, &l60, DT_RIGHT | DT_SINGLELINE);
    RECT l30 { width - 64, y30 - 13, width - 4, y30 + 2 };
    DrawTextW(memDC, L"33.3ms", -1, &l30, DT_RIGHT | DT_SINGLELINE);

    // フレーム時間折れ線グラフ
    if (frameHistoryCount_ >= 2) {
        const size_t startIdx = (frameHistoryCount_ == kFrameHistoryCapacity) ? frameHistoryWriteIndex_ : 0;
        const float stepX = static_cast<float>(width - 12) / static_cast<float>(kFrameHistoryCapacity - 1);
        for (size_t i = 1; i < frameHistoryCount_; ++i) {
            const float ms0 = frameMsHistory_[(startIdx + i - 1) % kFrameHistoryCapacity];
            const float ms1 = frameMsHistory_[(startIdx + i) % kFrameHistoryCapacity];
            const int x0 = 6 + static_cast<int>(std::round(static_cast<float>(i - 1) * stepX));
            const int x1 = 6 + static_cast<int>(std::round(static_cast<float>(i) * stepX));
            const int y0 = msToY(ms0);
            const int y1 = msToY(ms1);
            COLORREF segColor = RGB(56, 189, 248);
            if (ms1 > 33.3f) { segColor = RGB(248, 113, 113); }
            else if (ms1 > 18.0f) { segColor = RGB(251, 146, 60); }
            HPEN segPen = CreatePen(PS_SOLID, 2, segColor);
            oldPen = SelectObject(memDC, segPen);
            MoveToEx(memDC, x0, y0, nullptr);
            LineTo(memDC, x1, y1);
            SelectObject(memDC, oldPen);
            DeleteObject(segPen);
        }
    }

    // 上部サマリー（FPS / ms / DirtyFlag スキップ率）
    const float fps = (latestFrameMs_ > 0.01f) ? (1000.0f / latestFrameMs_) : 0.0f;
    const uint32_t totalObj = latestWorldRecalc_ + latestWorldSkip_;
    const float skipPct = (totalObj > 0) ? (100.0f * static_cast<float>(latestWorldSkip_) / static_cast<float>(totalObj)) : 0.0f;
    wchar_t headerBuf[160] {};
    swprintf_s(
        headerBuf,
        L"FPS: %.1f (%.1fms)  |  DirtyFlag Skip: %.1f%% (%u/%u)",
        fps,
        latestFrameMs_,
        skipPct,
        latestWorldSkip_,
        totalObj);
    SetTextColor(memDC, RGB(224, 242, 254));
    RECT headRc { 8, 5, width - 8, 22 };
    DrawTextW(memDC, headerBuf, -1, &headRc, DT_LEFT | DT_SINGLELINE);

    HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(51, 74, 102));
    oldPen = SelectObject(memDC, borderPen);
    HGDIOBJ oldNullBrush = SelectObject(memDC, GetStockObject(NULL_BRUSH));
    Rectangle(memDC, 0, 0, width, height);
    SelectObject(memDC, oldNullBrush);
    SelectObject(memDC, oldPen);
    DeleteObject(borderPen);

    SelectObject(memDC, oldFont);

    BitBlt(hdc, area.left, area.top, width, height, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBmp);
    DeleteObject(memBmp);
    DeleteDC(memDC);
}

void DevelopmentToolWindow::HandleSplineMouseMove(int x, int y)
{
    const RECT canvas = GetSplineCanvasRect();
    const POINT pt { x, y };
    if (!PtInRect(&canvas, pt) || splineData_.points.size() < 2) {
        if (hoveredTagIndex_ != -1 || hasHoverPoint_) {
            hoveredTagIndex_ = -1;
            hasHoverPoint_ = false;
            InvalidateRect(hwnd_, &canvas, FALSE);
        }
        return;
    }

    int newHoveredTag = -1;
    for (int i = static_cast<int>(tagHitBoxes_.size()) - 1; i >= 0; --i) {
        const auto& tb = tagHitBoxes_[static_cast<size_t>(i)];
        const int dx = x - tb.pin.x;
        const int dy = y - tb.pin.y;
        if (PtInRect(&tb.box, pt) || (dx * dx + dy * dy <= 64)) {
            newHoveredTag = i;
            break;
        }
    }

    bool newHasHoverPt = false;
    POINT newHoverPt {};
    float newHoverDist = 0.0f;
    if (newHoveredTag < 0 && !renderedPoints_.empty()) {
        int bestDistSq = 28 * 28;
        for (const auto& rp : renderedPoints_) {
            const int dx = x - rp.pt.x;
            const int dy = y - rp.pt.y;
            const int d2 = dx * dx + dy * dy;
            if (d2 < bestDistSq) {
                bestDistSq = d2;
                newHasHoverPt = true;
                newHoverPt = rp.pt;
                newHoverDist = rp.distance;
            }
        }
    }

    if (newHoveredTag != hoveredTagIndex_ || newHasHoverPt != hasHoverPoint_ ||
        (newHasHoverPt && (newHoverPt.x != hoverPoint_.x || newHoverPt.y != hoverPoint_.y))) {
        hoveredTagIndex_ = newHoveredTag;
        hasHoverPoint_ = newHasHoverPt;
        hoverPoint_ = newHoverPt;
        hoverDistance_ = newHoverDist;
        InvalidateRect(hwnd_, &canvas, FALSE);
    }
}

void DevelopmentToolWindow::HandleSplineClick(int x, int y)
{
    if (!splineWarpCallback_ || splineData_.points.size() < 2) {
        return;
    }
    const RECT canvas = GetSplineCanvasRect();
    const POINT pt { x, y };
    if (!PtInRect(&canvas, pt)) {
        return;
    }

    // 1. まずタグ（ラベル or ピン）のクリックを優先判定
    for (int i = static_cast<int>(tagHitBoxes_.size()) - 1; i >= 0; --i) {
        const auto& tb = tagHitBoxes_[static_cast<size_t>(i)];
        const int dx = x - tb.pin.x;
        const int dy = y - tb.pin.y;
        if (PtInRect(&tb.box, pt) || (dx * dx + dy * dy <= 64)) {
            splineWarpCallback_(tb.distance);
            lastWarpMessage_ = tb.label + L" (" + std::to_wstring(static_cast<int>(std::round(tb.distance))) + L"m) へ移動";
            RefreshSplineData();
            SetFocus(hwnd_);
            return;
        }
    }

    // 2. スプライン曲線上の最寄り点へワープ
    if (!renderedPoints_.empty()) {
        int bestDistSq = 32 * 32;
        bool found = false;
        float targetDist = 0.0f;
        for (const auto& rp : renderedPoints_) {
            const int dx = x - rp.pt.x;
            const int dy = y - rp.pt.y;
            const int d2 = dx * dx + dy * dy;
            if (d2 < bestDistSq) {
                bestDistSq = d2;
                found = true;
                targetDist = rp.distance;
            }
        }
        if (found) {
            splineWarpCallback_(targetDist);
            lastWarpMessage_ = std::to_wstring(static_cast<int>(std::round(targetDist))) + L"m へ移動";
            RefreshSplineData();
            SetFocus(hwnd_);
        }
    }
}

LRESULT CALLBACK DevelopmentToolWindow::WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    auto* self = reinterpret_cast<DevelopmentToolWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* createStruct = reinterpret_cast<CREATESTRUCTW*>(lparam);
        self = static_cast<DevelopmentToolWindow*>(createStruct->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }

    if (self != nullptr) {
        if (msg == WM_PAINT) {
            PAINTSTRUCT ps {};
            HDC hdc = BeginPaint(hwnd, &ps);
            self->PaintSplineCanvas(hdc);
            self->PaintPerfGraph(hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        if (msg == WM_MOUSEMOVE) {
            self->HandleSplineMouseMove(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
            return 0;
        }
        if (msg == WM_LBUTTONDOWN) {
            self->HandleSplineClick(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
            return 0;
        }
        if (msg == WM_COMMAND && HIWORD(wparam) == BN_CLICKED) {
            self->HandleCommand(LOWORD(wparam));
            return 0;
        }
        if (msg == WM_KEYDOWN) {
            self->HandleKeyDown(wparam);
            return 0;
        }
        if (msg == WM_CLOSE) {
            self->Hide();
            return 0;
        }
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}
#endif
