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
    PauseMenu() = default;
    PauseMenu(const PauseMenu&) = delete;
    PauseMenu& operator=(const PauseMenu&) = delete;

    void Initialize(const char* fontPath, PauseMenuSettingsActions settingsActions);
    static PauseRequest GetPauseRequest(const Input* input);
    void Reset();
    PauseMenuAction HandleInput(const Input& input);
    void UpdateDisplay(const Input* input, float mouseSensitivity,
        const CameraPreferences& cameraPreferences, bool cameraSaveSucceeded);
    void DrawSprites() const;
    void DrawText() const;

private:
    void ChangeState(PauseViewState state, int selection);
    void ChooseAction(PauseMenuAction action);
    bool HandleMouseInput(const Input& input);

    int selection_ = 0;
    const BasePauseState* state_ = &GetPauseState(PauseViewState::Menu);
    PauseStateContext context_ { selection_ };
    PauseMenuAction pendingAction_ = PauseMenuAction::None;
    std::unique_ptr<Sprite> backdropSprite_;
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
