// ポーズ画面の状態ごとに、選択操作と決定・キャンセル時の動作を分ける。
#pragma once
#include "App/Scene/Gameplay/Pause/PauseMenuSettings.h"
#include <array>
#include <functional>
#include <string>

namespace BasePauseStateTuning {
// Named tuning values; keep literals and their types unchanged.
inline constexpr float kDefaultsCameraDistanceDefault = 35.0f;
inline constexpr int kDefaultGifRecordingSeconds = 5;
inline constexpr float kDefaultCameraFovDegrees = 25.783f;
}

enum class PauseViewState { Menu, Settings, Camera, Graphics, Controller, Audio };
struct PauseStateInput {
    bool up = false, down = false, left = false, right = false;
    bool back = false, confirm = false;
    bool settings = false, retry = false, title = false;
};
struct PauseStateContext {
    static constexpr std::size_t kMenuActionCount = 4;
    int& selection;
    std::array<std::function<void()>, kMenuActionCount> menuActions;
    std::function<void(PauseViewState, int)> changeState;
    std::function<void(float)> adjustPad;
    std::function<void(float)> adjustMouse;
    std::function<void(float)> adjustBgm;
    std::function<void(float)> adjustSe;
    std::function<void()> togglePitch;
    std::function<void()> toggleControl;
    std::function<void(int)> cycleCameraPreset;
    std::function<void(float)> adjustCameraDistance;
    std::function<void(float)> adjustCameraFov;
    std::function<void(int)> cycleAntiAliasing;
    std::function<void(int)> cycleRenderQuality;
    std::function<void()> exitGame;
};
struct PauseDisplayInput {
    bool gamepad;
    bool invertedPitch;
    float padSensitivity;
    float mouseSensitivity;
    float bgmVolume = 1.0f;
    float seVolume = 1.0f;
    int gifRecordingSeconds = BasePauseStateTuning::kDefaultGifRecordingSeconds;
    std::string cameraPreset = "標準";
    float cameraDistance = BasePauseStateTuning::kDefaultsCameraDistanceDefault;
    float cameraFovDegrees = BasePauseStateTuning::kDefaultCameraFovDegrees;
    bool cameraSaveSucceeded = true;
    std::string antiAliasing = "OFF";
    std::string renderQuality = "カスタム";
    std::string dlaaStatus;
};
struct PauseDisplay {
    std::string title;
    std::array<std::string, PauseMenuRowLayout::kRowCount> rows;
    std::string hint;
    std::array<std::string, PauseMenuRowLayout::kRowCount> rowDetails {};
};

class BasePauseState {
public:
    static constexpr int kDefaultRowCount = 4;
    // 基準ポーズの状態のインスタンスを破棄する。
    virtual ~BasePauseState() = default;
    // 種類を返す。
    virtual PauseViewState GetType() const = 0;
    // 行の数を返す。
    virtual int GetRowCount() const { return kDefaultRowCount; }
    // 基準ポーズの状態に入るときの処理を行う。
    virtual void Enter(PauseStateContext& context) const { context.selection = 0; }
    // この実装では終了を行わない。
    virtual void Exit(PauseStateContext&) const {}
    // 入力を処理する。
    virtual void HandleInput(PauseStateContext& context, const PauseStateInput& input) const = 0;
    // 基準ポーズの状態を有効にする。
    virtual void Activate(PauseStateContext& context) const = 0;
    // この実装ではAdjust感度を行わない。
    virtual void AdjustSensitivity(PauseStateContext&, float) const {}
    // 感度操作があるかを返す。
    virtual bool HasSensitivityControls(int) const { return false; }
    // この実装では処理操作切り替えを行わない。
    virtual void HandleControlToggle(PauseStateContext&, bool) const {}
    // 表示を返す。
    virtual PauseDisplay GetDisplay(const PauseDisplayInput& input) const = 0;
protected:
    // 上下入力で選択位置を移動し、決定・キャンセルを現在のポーズ状態へ渡す。
    void Navigate(PauseStateContext& context, const PauseStateInput& input) const;
};

// Shared by drawing and mouse picking in the 1280 x 720 UI coordinate system.
struct PauseButtonRect {
    float x, y, width, height;
    // ポーズボタン矩形を含むかを返す。
    bool Contains(float px, float py) const {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
};
struct PauseMouseHit { int row = -1; int adjustment = 0; };
inline constexpr Vector2 kPauseSlashCenterPixels { 574.0f, 302.0f };
// 斜めの飾り線に沿って、指定した高さでの項目の左端を求める。
float CalculatePauseAlignedX(float yPixels, const PauseMenuRowLayout& layout);
// ポーズ行矩形を返す。
PauseButtonRect GetPauseRowRect(PauseViewState page, int row, const PauseMenuRowLayout& layout = kDefaultPauseMenuRowLayout);
// ポーズ詳細矩形を返す。
PauseButtonRect GetPauseDetailRect(PauseViewState page, int row, const PauseMenuRowLayout& layout = kDefaultPauseMenuRowLayout);
// ポーズ調整矩形を返す。
PauseButtonRect GetPauseAdjustmentRect(int row, int direction, const PauseMenuRowLayout& layout = kDefaultPauseMenuRowLayout);
// カーソル位置にあるポーズメニューの行や調整ボタンを探す。
PauseMouseHit HitTestPauseButtons(const BasePauseState& page, float x, float y,
    const PauseMenuRowLayout& layout = kDefaultPauseMenuRowLayout);

// メニューか設定かに応じて、共有のポーズ状態オブジェクトを返す。
const BasePauseState& GetPauseState(PauseViewState state);
