#pragma once

#include "App/Scene/Gameplay/Pause/BasePauseState.h"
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
    // ポーズメニューを初期状態に戻す。
    void Reset();
    void UpdateSettingsTransition(float deltaTimeSeconds);
    float GetSettingsTransitionProgress() const { return settingsTransitionProgress_; }
    // 入力を処理する。
    PauseMenuAction HandleInput(const Input& input);
    // 表示を更新する。
    void UpdateDisplay(const Input* input, float mouseSensitivity,
        const CameraPreferences& cameraPreferences, bool cameraSaveSucceeded);
    // スプライトを描画する。
    void DrawSprites() const;
    // テキストを描画する。
    void DrawText() const;

private:
    // 状態を切り替える。
    void ChangeState(PauseViewState state, int selection);
    // 行動を選ぶ。
    void ChooseAction(PauseMenuAction action);
    // 実際のカーソル位置を描画と同じ論理座標へ変換する。
    bool HandleMouseInput(const Input& input);

    int selection_ = 0;
    const BasePauseState* state_ = &GetPauseState(PauseViewState::Menu);
    PauseStateContext context_ { selection_ };
    PauseMenuAction pendingAction_ = PauseMenuAction::None;
    float settingsTransitionProgress_ = 1.0f;
    std::unique_ptr<Sprite> backdropSprite_;
    std::unique_ptr<Sprite> settingsSweepSprite_;
    std::unique_ptr<Sprite> settingsSweepEdgeSprite_;
    std::vector<std::unique_ptr<Sprite>> panelSprites_;
    std::unique_ptr<Sprite> selectionSprite_;
    std::unique_ptr<Sprite> dividerSprite_;
    std::unique_ptr<Text> headingText_;
    std::unique_ptr<Text> hintText_;
    std::array<std::unique_ptr<Sprite>, 4> rowSprites_;
    std::array<std::unique_ptr<Text>, 4> rowTexts_;
    std::array<std::unique_ptr<Sprite>, 4> detailSprites_;
    std::array<std::unique_ptr<Text>, 4> detailTexts_;
    std::array<std::unique_ptr<Sprite>, 8> adjustmentSprites_;
    std::array<std::unique_ptr<Text>, 8> adjustmentTexts_;
};
