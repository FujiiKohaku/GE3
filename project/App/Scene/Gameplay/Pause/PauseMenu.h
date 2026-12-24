#pragma once

#include "App/Scene/Gameplay/Pause/BasePauseState.h"
#include "App/Scene/Gameplay/Pause/PauseMenuSettings.h"
#include "App/Scene/Gameplay/Pause/PauseMenuTransition.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <array>
#include <functional>
#include <memory>
#include <vector>

class CameraPreferences;
class Input;

enum class PauseRequest { None, Toggle, ControllerDisconnected };
enum class PauseMenuAction { None, Resume, Retry, ReturnToTitle };

struct PauseMenuSettingsActions {
    std::function<void(float)> adjustMouseSensitivity;
    std::function<void()> toggleControlMode;
    std::function<void(int)> cycleCameraPreset;
    std::function<void(float)> adjustCameraDistance;
    std::function<void(float)> adjustCameraFov;
};

class PauseMenu {
public:
    // ポーズメニューのインスタンスを作る。
    PauseMenu() = default;
    // コピー構築を禁止する。
    PauseMenu(const PauseMenu&) = delete;
    // コピー代入を禁止する。
    PauseMenu& operator=(const PauseMenu&) = delete;

    // ポーズメニューを初期化する。
    void Initialize(const char* fontPath, PauseMenuSettingsActions settingsActions);
    // ポーズ要求を返す。
    static PauseRequest GetPauseRequest(const Input* input);
    static float GetSharedMouseSensitivity();
    static void SetSharedMouseSensitivity(float sensitivity);
    static float AdjustSharedMouseSensitivity(float amount);
    // ポーズメニューを初期状態に戻す。
    void Reset(bool animateOpening = false);
    void UpdateSettingsTransition(float deltaTimeSeconds, float verticalFov);
    float GetSettingsTransitionProgress() const { return transition_.GetProgress(); }
    float GetSettingsAnimationProgress() const;
    bool IsSettingsAnimationActive() const;
    void SetSettingsWingScreenMatch(const std::array<Vector2, 2>& points) { transition_.SetWingScreenMatch(points); }
    // 入力を処理する。
    PauseMenuAction HandleInput(const Input& input);
    // 表示を更新する。
    void UpdateDisplay(const Input* input, float mouseSensitivity,
        const CameraPreferences& cameraPreferences, bool cameraSaveSucceeded);
    // スプライトを描画する。
    void DrawSprites() const;
    // テキストを描画する。
    void DrawText() const;
    void DrawSettingsTransition() const;

private:
    // 状態を切り替える。
    void ChangeState(PauseViewState state, int selection);
    // 行動を選ぶ。
    void ChooseAction(PauseMenuAction action);
    // 実際のカーソル位置を描画と同じ論理座標へ変換する。
    bool HandleMouseInput(const Input& input);
    void TriggerSelectionReaction(const PauseButtonRect& rowRect, bool strong);
    void UpdateSelectionBurst();

    int selection_ = 0;
    const BasePauseState* state_ = &GetPauseState(PauseViewState::Menu);
    PauseStateContext context_ { selection_ };
    PauseMenuAction pendingAction_ = PauseMenuAction::None;
    PauseMenuSettings settings_;
    PauseMenuTransition transition_;
    static constexpr float kMinimumSelectionIdleTimeSeconds = 10.0f;
    float selectionIdleTimeSeconds_ = kMinimumSelectionIdleTimeSeconds;
    float selectionReactTimeSeconds_ = kMinimumSelectionIdleTimeSeconds;
    bool selectionReactStrong_ = false;
    bool controlsRevealed_ = false;
    Vector2 selectionReactOrigin_ {};
    static constexpr std::size_t kSettingsAccentSpriteCount = 3;
    std::unique_ptr<Sprite> settingsBackdropSprite_;
    std::array<std::unique_ptr<Sprite>, kSettingsAccentSpriteCount> settingsAccentSprites_;
    std::unique_ptr<Sprite> selectedRowFlashSprite_;
    std::unique_ptr<Sprite> selectedRowFeatherSprite_;
    std::array<std::unique_ptr<Sprite>, PauseMenuSelectionSettings::kBurstFeatherCount> selectionBurstSprites_;
    std::unique_ptr<Sprite> dividerSprite_;
    std::unique_ptr<Text> headingText_;
    std::unique_ptr<Text> hintText_;
    std::array<std::unique_ptr<Sprite>, PauseMenuRowLayout::kRowCount> rowSprites_;
    std::array<std::unique_ptr<Text>, PauseMenuRowLayout::kRowCount> rowTexts_;
    std::array<std::unique_ptr<Sprite>, PauseMenuRowLayout::kRowCount> detailSprites_;
    std::array<std::unique_ptr<Text>, PauseMenuRowLayout::kRowCount> detailTexts_;
    std::array<std::vector<std::unique_ptr<Sprite>>, PauseMenuRowLayout::kRowCount> sensitivityGaugeSprites_;
    std::array<bool, PauseMenuRowLayout::kRowCount> rowHasGauge_ {};
    std::array<std::unique_ptr<Sprite>, PauseMenuRowLayout::kAdjustmentButtonCount> adjustmentSprites_;
    std::array<std::unique_ptr<Text>, PauseMenuRowLayout::kAdjustmentButtonCount> adjustmentTexts_;
};
