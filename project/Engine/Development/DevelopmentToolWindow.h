// Development / Debug ビルド用の独立 Win32 操作ウィンドウ。
// F2 でゲーム画面の横に開き、時間操作・JSONリロード・スクショ・Web開発パネル起動などをリアルタイム操作する。
#pragma once

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
#include <Windows.h>
#include "DevelopmentJsonEditor.h"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

struct DevelopmentStageOption {
    std::string id;
    std::wstring label;
};

struct DevelopmentSplinePoint {
    float distance = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct DevelopmentSplineTag {
    std::wstring label;
    float distance = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    COLORREF color = RGB(56, 189, 248);
};

struct DevelopmentSplineMapData {
    std::wstring stageLabel;
    float startDistance = 0.0f;
    float totalLength = 1.0f;
    float currentDistance = 0.0f;
    float currentX = 0.0f;
    float currentY = 0.0f;
    float currentZ = 0.0f;
    std::vector<DevelopmentSplinePoint> points;
    std::vector<DevelopmentSplineTag> tags;
};

struct DevelopmentCombatCallbacks {
    std::function<bool()> isInvincible;
    std::function<void()> toggleInvincible;
    std::function<void()> healPlayerFull;
    std::function<void()> clearNormalEnemies;
    std::function<void()> defeatActiveBoss;
};

struct DevelopmentToolCallbacks {
    std::function<void(float)> setDebugTimeScale;
    std::function<void()> cycleDebugTimeScale;
    std::function<void()> toggleDebugPause;
    std::function<void()> stepOneFrame;
    std::function<void()> reloadAllSettings;
    std::function<void()> toggleDebugUi;
    std::function<void(int)> changeGifDuration;
    std::function<void()> toggleGifRecording;
    std::function<void(bool)> captureScreenshot;
    std::function<bool()> openWebPanel;
    std::function<void()> openArchitectureMap;
    std::function<void()> onClose;
    std::function<std::wstring()> buildStatusText;
    std::function<std::vector<DevelopmentStageOption>()> getStageOptions;
    std::function<void(const std::string&)> jumpToStage;
    std::function<void()> returnToTitle;
};

class DevelopmentToolWindow {
public:
    static DevelopmentToolWindow& GetInstance();

    void Initialize(HWND gameHwnd, DevelopmentToolCallbacks callbacks);
    void Finalize();

    // 表示・非表示を切り替える（開く直前にゲーム画面の右横へ自動配置）。
    void Show();
    void Hide();
    bool Toggle();
    bool IsVisible() const;

    // 状態ラベル・グラフを一定間隔で更新する。
    void Update(float unscaledDeltaTimeSeconds, uint32_t worldRecalcCount = 0, uint32_t worldSkipCount = 0);

    // 案A：ツールウィンドウがアクティブ、またはカーソルがゲーム画面外にある間はゲーム側のマウス操縦・射撃をロックする。
    bool ShouldBlockGameMouseInput() const;
    // 自動操縦モードの取得・設定。
    bool IsAutopilotEnabled() const { return isAutopilotEnabled_; }
    void SetAutopilotEnabled(bool enabled);

    // ゲームプレイシーン等からスプライン・ワープマップのデータ供給元とワープ処理を登録する。
    void SetSplineWarpProvider(
        const void* owner,
        std::function<DevelopmentSplineMapData()> dataGetter,
        std::function<void(float)> warpCallback);
    void ClearSplineWarpProvider(const void* owner);

    // ゲームプレイシーンから戦闘テスト支援コールバック（無敵・回復・敵全滅・ボス撃破）を登録する。
    void SetCombatCallbacks(const void* owner, DevelopmentCombatCallbacks callbacks);
    void ClearCombatCallbacks(const void* owner);

private:
    struct RenderedTagHitBox {
        RECT box {};
        POINT pin {};
        float distance = 0.0f;
        std::wstring label;
    };
    struct RenderedSplinePoint {
        POINT pt {};
        float distance = 0.0f;
    };

    DevelopmentToolWindow() = default;
    ~DevelopmentToolWindow();

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
    void CreateControls();
    void PositionNextToGameWindow();
    void HandleCommand(WORD controlId);
    void HandleKeyDown(WPARAM vkCode);
    void RefreshStatusText();
    void RefreshStageOptions();
    void RefreshCombatButtons();
    void RefreshSplineData();
    void PaintSplineCanvas(HDC hdc);
    void PaintPerfGraph(HDC hdc);
    void HandleSplineMouseMove(int x, int y);
    void HandleSplineClick(int x, int y);
    RECT GetSplineCanvasRect() const;
    RECT GetPerfGraphRect() const;

    HWND gameHwnd_ = nullptr;
    HWND hwnd_ = nullptr;
    HWND statusLabelHwnd_ = nullptr;
    HWND webPanelButtonHwnd_ = nullptr;
    HWND autopilotButtonHwnd_ = nullptr;
    HWND invincibleButtonHwnd_ = nullptr;
    HWND stageComboHwnd_ = nullptr;
    HWND splineViewTopBtnHwnd_ = nullptr;
    HWND splineViewSideBtnHwnd_ = nullptr;
    HWND splineStatusHwnd_ = nullptr;
    DevelopmentJsonEditor jsonEditor_;
    HFONT font_ = nullptr;
    HFONT smallFont_ = nullptr;
    DevelopmentToolCallbacks callbacks_ {};
    std::vector<DevelopmentStageOption> stageOptions_;
    const void* splineOwner_ = nullptr;
    std::function<DevelopmentSplineMapData()> splineDataGetter_;
    std::function<void(float)> splineWarpCallback_;
    const void* combatOwner_ = nullptr;
    DevelopmentCombatCallbacks combatCallbacks_ {};
    DevelopmentSplineMapData splineData_ {};
    std::vector<RenderedTagHitBox> tagHitBoxes_;
    std::vector<RenderedSplinePoint> renderedPoints_;
    int hoveredTagIndex_ = -1;
    bool hasHoverPoint_ = false;
    POINT hoverPoint_ {};
    float hoverDistance_ = 0.0f;
    bool isSplineSideView_ = false;
    std::wstring lastWarpMessage_;
    static constexpr size_t kFrameHistoryCapacity = 120;
    float frameMsHistory_[kFrameHistoryCapacity] {};
    size_t frameHistoryWriteIndex_ = 0;
    size_t frameHistoryCount_ = 0;
    float latestFrameMs_ = 16.6f;
    uint32_t latestWorldRecalc_ = 0;
    uint32_t latestWorldSkip_ = 0;
    float statusRefreshTimer_ = 0.0f;
    bool isClassRegistered_ = false;
    bool isAutopilotEnabled_ = false;
};
#endif
