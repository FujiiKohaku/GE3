#include "App/Game/Player/PlayerInput.h"
#include "App/Game/Player/Aim/PlayerAim.h"
#include "App/Game/Player/PlayerMovement.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/Input/Input.h"
#include "Engine/Development/DevelopmentToolWindow.h"

// 使用中のパッドを優先し、パッドでなければ設定された操作方式を選ぶ。
PlayerInput::ControlInputType PlayerInput::GetControlInputType(const Input& input) const
{
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    if (DevelopmentToolWindow::GetInstance().IsAutopilotEnabled()) {
        return ControlInputType::Mouse;
    }
#endif
    if (input.IsUsingGamepad()) {
        return ControlInputType::Gamepad;
    }
    if (controlMode_ == ControlMode::Controller) { return ControlInputType::Mouse; }
    return ControlInputType::Keyboard;
}

// キーボード操舵を読み取る。
Vector2 PlayerInput::ReadKeyboardSteering(const Input& input)
{
    Vector2 steering = {};
    if (input.IsKeyPressed(DIK_A)) { steering.x -= 1.0f; }
    if (input.IsKeyPressed(DIK_D)) { steering.x += 1.0f; }
    if (input.IsKeyPressed(DIK_W)) { steering.y += 1.0f; }
    if (input.IsKeyPressed(DIK_S)) { steering.y -= 1.0f; }
    return steering;
}

// 照準の画面位置を機体の左右・上下の操舵入力へ変換する。
PlayerInput::ControlInput PlayerInput::UpdateAimSteering(const Vector2& screenSizePixels,
    bool isAllRangeMode, float deltaTimeSeconds)
{
    movement_.UpdateSteering(aim_.GetAimScreenPosition(), screenSizePixels, isAllRangeMode, deltaTimeSeconds, false);
    return { movement_.GetSteeringInput(), GetPlayerSettingsConfig().core.aimRailResponse };
}

// キーボード・マウス・パッドの違いを、移動処理が共通に扱える入力へまとめる。
PlayerInput::ControlInput PlayerInput::GetControlInput(const Input& input, const Vector2& screenSizePixels,
    bool isAllRangeMode, float deltaTimeSeconds)
{
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    if (DevelopmentToolWindow::GetInstance().IsAutopilotEnabled()) {
        movement_.ResetSteering();
        return { {}, 1.0f };
    }
#endif
    const ControlInputType inputType = GetControlInputType(input);
    if (inputType == ControlInputType::Gamepad) {
        return GetDirectGamepadControl(input, deltaTimeSeconds);
    }
    if (inputType == ControlInputType::Mouse) {
        return UpdateAimSteering(screenSizePixels, isAllRangeMode, deltaTimeSeconds);
    }
    if (isAllRangeMode) { UpdateAimSteering(screenSizePixels, true, deltaTimeSeconds); }
    return { ReadKeyboardSteering(input), 1.0f };
}

// ゲームパッド操作スタイルを同期する。
bool PlayerInput::SynchronizeGamepadControlStyle(const Input& input)
{
    const bool shouldUseDirectControl = GetControlInputType(input) == ControlInputType::Gamepad;
    if (isUsingDirectGamepadControl_ == shouldUseDirectControl) { return false; }
    isUsingDirectGamepadControl_ = shouldUseDirectControl;
    aim_.ResetDirectGamepadAim();
    movement_.ResetSteering();
    aim_.Initialize();
    return true;
}

// 直接ゲームパッド操作を返す。
PlayerInput::ControlInput PlayerInput::GetDirectGamepadControl(const Input& input, float deltaTimeSeconds)
{
    const Vector2 steering = aim_.UpdateDirectGamepadControl(input, deltaTimeSeconds);
    movement_.SetSteeringInput(steering);
    return { steering, GetPlayerSettingsConfig().visual.directMovementResponse };
}

// 使用クラス：GamePlayScene。キーボード移動とマウス操舵を切り替える。
void PlayerInput::SetControlMode(ControlMode mode)
{
    if (controlMode_ != mode) {
        // 操作方式を変えた直後に、前のマウス操舵が残らないようにする。
        movement_.ResetSteering();
    }
    controlMode_ = mode;
}
// 飛行行動を読み取る。
PlayerInput::FlightActionInput PlayerInput::ReadFlightActions(const Input& input, bool isEnabled)
{
    FlightActionInput flightInput;
    if (!isEnabled) {
        return flightInput;
    }
    flightInput.shouldActivateShield = input.IsKeyPressed(DIK_LSHIFT) || input.IsMousePressed(MouseButton::Right) ||
        input.IsGamepadButtonPressed(XINPUT_GAMEPAD_X);
    return flightInput;
}
