#include "Input.h"
#include "Engine/Logger/Logger.h"
#include <cassert>
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "xinput.lib")

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <sstream>

namespace {
constexpr float kMaxXInputVibrationMotorSpeed = 65535.0f;
constexpr float kMaxXInputThumbStickMagnitude = 32767.0f;
constexpr BYTE kDirectInputPressedMask = 0x80;
}

std::unique_ptr<Input> Input::instance_ = nullptr;

Input* Input::GetInstance()
{
    if (!instance_) {
        instance_ = std::make_unique<Input>(ConstructorKey());
    }
    return instance_.get();
}

void Input::SetGamepadAimSensitivity(float sensitivity)
{
    if (std::isfinite(sensitivity)) {
        gamepadAimSensitivity_ = std::clamp(sensitivity, 0.5f, 2.0f);
    }
}

void Input::SetGamepadVibration(float leftMotor, float rightMotor)
{
    if (!isGamepadConnected_ || gamepadIndex_ >= XUSER_MAX_COUNT || !isForeground_ || !isUsingGamepad_) {
        StopGamepadVibration();
        return;
    }

    const float clampedLeft = std::isfinite(leftMotor) ? std::clamp(leftMotor, 0.0f, 1.0f) : 0.0f;
    const float clampedRight = std::isfinite(rightMotor) ? std::clamp(rightMotor, 0.0f, 1.0f) : 0.0f;
    const WORD leftValue = static_cast<WORD>(std::lround(clampedLeft * kMaxXInputVibrationMotorSpeed));
    const WORD rightValue = static_cast<WORD>(std::lround(clampedRight * kMaxXInputVibrationMotorSpeed));
    if (leftValue == currentLeftVibration_ && rightValue == currentRightVibration_) {
        return;
    }

    XINPUT_VIBRATION vibration = {};
    vibration.wLeftMotorSpeed = leftValue;
    vibration.wRightMotorSpeed = rightValue;
    if (XInputSetState(gamepadIndex_, &vibration) == ERROR_SUCCESS) {
        currentLeftVibration_ = leftValue;
        currentRightVibration_ = rightValue;
    }
}

void Input::StopGamepadVibration()
{
    if (currentLeftVibration_ == 0 && currentRightVibration_ == 0) {
        return;
    }

    if (gamepadIndex_ < XUSER_MAX_COUNT) {
        XINPUT_VIBRATION vibration = {};
        XInputSetState(gamepadIndex_, &vibration);
    }
    currentLeftVibration_ = 0;
    currentRightVibration_ = 0;
}

bool Input::Initialize(WinApp* winApp)
{
    HRESULT result;

    winApp_ = winApp;

    result = DirectInput8Create(
        winApp_->GetHinstance(),
        DIRECTINPUT_VERSION,
        IID_IDirectInput8,
        reinterpret_cast<void**>(directInput_.ReleaseAndGetAddressOf()),
        nullptr);
    assert(SUCCEEDED(result));

    result = directInput_->CreateDevice(
        GUID_SysKeyboard,
        keyboard_.ReleaseAndGetAddressOf(),
        nullptr);
    assert(SUCCEEDED(result));

    result = keyboard_->SetDataFormat(&c_dfDIKeyboard);
    assert(SUCCEEDED(result));

    result = keyboard_->SetCooperativeLevel(
        winApp_->GetHwnd(),
        DISCL_FOREGROUND | DISCL_NONEXCLUSIVE | DISCL_NOWINKEY);
    assert(SUCCEEDED(result));

    result = directInput_->CreateDevice(
        GUID_SysMouse,
        mouse_.ReleaseAndGetAddressOf(),
        nullptr);
    assert(SUCCEEDED(result));

    result = mouse_->SetDataFormat(&c_dfDIMouse2);
    assert(SUCCEEDED(result));

    result = mouse_->SetCooperativeLevel(
        winApp_->GetHwnd(),
        DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
    assert(SUCCEEDED(result));

    return true;
}

void Input::Update()
{
    memcpy(preKeys_, keys_, sizeof(keys_));
    preMouseState_ = mouseState_;
    preGamepadState_ = gamepadState_;
    const DWORD previousGamepadIndex = gamepadIndex_;
    activeGamepadDisconnected_ = false;
    std::memset(keys_, 0, sizeof(keys_));
    mouseState_ = {};

    HRESULT result;

    result = keyboard_->Acquire();
    if (SUCCEEDED(result)) {
        result = keyboard_->GetDeviceState(sizeof(keys_), keys_);
        if (FAILED(result)) {
            keyboard_->Acquire();
        }
    }

    result = mouse_->Acquire();
    if (SUCCEEDED(result)) {
        result = mouse_->GetDeviceState(sizeof(mouseState_), &mouseState_);
        if (FAILED(result)) {
            mouse_->Acquire();
        }
    }

    std::array<XINPUT_STATE, XUSER_MAX_COUNT> polledStates {};
    std::array<DWORD, XUSER_MAX_COUNT> gamepadPollResults {};
    gamepadPollResults.fill(ERROR_NOT_READY);

    auto hasGamepadActivity = [](const XINPUT_STATE& state) {
        if (state.Gamepad.wButtons != 0 ||
            state.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD ||
            state.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) {
            return true;
        }
        return std::abs(static_cast<int>(state.Gamepad.sThumbLX)) > XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE ||
            std::abs(static_cast<int>(state.Gamepad.sThumbLY)) > XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE ||
            std::abs(static_cast<int>(state.Gamepad.sThumbRX)) > XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE ||
            std::abs(static_cast<int>(state.Gamepad.sThumbRY)) > XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE;
    };

    DWORD firstConnectedIndex = XUSER_MAX_COUNT;
    DWORD activeInputIndex = XUSER_MAX_COUNT;
    DWORD packetChangedIndex = XUSER_MAX_COUNT;
    for (DWORD index = 0; index < XUSER_MAX_COUNT; ++index) {
        gamepadPollResults[index] = XInputGetState(index, &polledStates[index]);
        const bool isConnected = gamepadPollResults[index] == ERROR_SUCCESS;
        if (isConnected) {
            if (firstConnectedIndex == XUSER_MAX_COUNT) {
                firstConnectedIndex = index;
            }
            const bool packetChanged = slotConnected_[index] &&
                polledStates[index].dwPacketNumber != lastSlotPacketNumbers_[index];
            if (hasGamepadActivity(polledStates[index])) {
                if (activeInputIndex == XUSER_MAX_COUNT || index == gamepadIndex_) {
                    activeInputIndex = index;
                }
            } else if (packetChanged && packetChangedIndex == XUSER_MAX_COUNT) {
                packetChangedIndex = index;
            }
            lastSlotPacketNumbers_[index] = polledStates[index].dwPacketNumber;
        } else {
            lastSlotPacketNumbers_[index] = 0;
        }
        slotConnected_[index] = isConnected;
    }

    DWORD nextGamepadIndex = XUSER_MAX_COUNT;
    if (activeInputIndex < XUSER_MAX_COUNT) {
        nextGamepadIndex = activeInputIndex;
    } else if (packetChangedIndex < XUSER_MAX_COUNT) {
        nextGamepadIndex = packetChangedIndex;
    } else if (gamepadIndex_ < XUSER_MAX_COUNT && slotConnected_[gamepadIndex_]) {
        nextGamepadIndex = gamepadIndex_;
    } else {
        nextGamepadIndex = firstConnectedIndex;
    }

    XINPUT_STATE nextGamepadState = {};
    if (nextGamepadIndex < XUSER_MAX_COUNT) {
        nextGamepadState = polledStates[nextGamepadIndex];
    }

    isGamepadConnected_ = nextGamepadIndex < XUSER_MAX_COUNT;
    if (!isGamepadConnected_) {
        StopGamepadVibration();
        gamepadState_ = {};
        gamepadIndex_ = XUSER_MAX_COUNT;
    } else {
        if (gamepadIndex_ != nextGamepadIndex) {
            StopGamepadVibration();
            preGamepadState_ = nextGamepadState;
            // 入力検知で別スロットへ切り替えた直後はそのまま操作を受け付ける。
            gamepadButtonsReady_ = (activeInputIndex == nextGamepadIndex);
        }
        gamepadState_ = nextGamepadState;
        gamepadIndex_ = nextGamepadIndex;
    }

    activeGamepadDisconnected_ = isUsingGamepad_ &&
        previousGamepadIndex < XUSER_MAX_COUNT && previousGamepadIndex != gamepadIndex_;
    if (!isGamepadConnected_) {
        gamepadButtonsReady_ = false;
        isUsingGamepad_ = false;
    } else if (gamepadState_.Gamepad.wButtons == 0 &&
        gamepadState_.Gamepad.bRightTrigger <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD &&
        gamepadState_.Gamepad.bLeftTrigger <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD) {
        // 接続直後に押されていたボタンは、一度離すまで受け付けない。
        gamepadButtonsReady_ = true;
    }

    const bool isForeground = GetForegroundWindow() == winApp_->GetHwnd();
    if (isForeground_ && !isForeground) {
        ++focusLossCount_;
    }
    isForeground_ = isForeground;
    if (!isForeground) {
        StopGamepadVibration();
        std::memset(keys_, 0, sizeof(keys_));
        mouseState_ = {};
        gamepadState_ = {};
        gamepadButtonsReady_ = false;
        LogGamepadDiagnostics(nextGamepadState, gamepadPollResults.data(), isForeground);
        return;
    }

    // IMEなどのキー状態でパッド操作を解除しないよう、ゲームの操作キーだけを調べる。
    constexpr BYTE kControlKeys[] = {
        DIK_W, DIK_A, DIK_S, DIK_D,
        DIK_SPACE, DIK_LSHIFT, DIK_LCONTROL, DIK_RCONTROL,
        DIK_1, DIK_2, DIK_3, DIK_4,
        DIK_UP, DIK_DOWN, DIK_LEFT, DIK_RIGHT,
        DIK_TAB, DIK_RETURN, DIK_ESCAPE, DIK_BACK,
        DIK_LBRACKET, DIK_RBRACKET, DIK_R, DIK_T, DIK_C
    };
    bool hasKeyboardActivity = false;
    for (const BYTE keyCode : kControlKeys) {
        if (IsKeyPressed(keyCode)) {
            hasKeyboardActivity = true;
            break;
        }
    }
    const bool gamepadActivity = gamepadButtonsReady_ &&
        (gamepadState_.Gamepad.wButtons != 0 || IsGamepadRightTriggerPressed() ||
         GetGamepadLeftStickX() != 0.0f || GetGamepadLeftStickY() != 0.0f);
    const bool mouseActivity = mouseState_.lX != 0 || mouseState_.lY != 0 ||
        mouseState_.lZ != 0 || IsMousePressed(MouseButton::Left) || IsMousePressed(MouseButton::Right);
    if (hasKeyboardActivity) {
        isUsingGamepad_ = false;
    } else if (gamepadActivity) {
        isUsingGamepad_ = true;
    } else if (mouseActivity) {
        isUsingGamepad_ = false;
    }
    LogGamepadDiagnostics(nextGamepadState, gamepadPollResults.data(), isForeground);
}

// 入力を変更せず、取得値と操作方式の判定を約1秒ごとに記録する。
void Input::LogGamepadDiagnostics(const XINPUT_STATE& polledState, const DWORD* pollResults, bool isForeground)
{
    constexpr ULONGLONG kLogIntervalMs = 1000;
    if (isGamepadConnected_) {
        gamepadDiagnosticsPeakLeftX_ = (std::max)(gamepadDiagnosticsPeakLeftX_,
            std::abs(static_cast<int>(polledState.Gamepad.sThumbLX)));
        gamepadDiagnosticsPeakLeftY_ = (std::max)(gamepadDiagnosticsPeakLeftY_,
            std::abs(static_cast<int>(polledState.Gamepad.sThumbLY)));
    } else {
        ++gamepadDiagnosticsDisconnectedFrames_;
    }
    const ULONGLONG currentTimeMs = GetTickCount64();
    if (lastGamepadDiagnosticsTimeMs_ != 0 && currentTimeMs - lastGamepadDiagnosticsTimeMs_ < kLogIntervalMs) {
        return;
    }
    lastGamepadDiagnosticsTimeMs_ = currentTimeMs;

    std::ostringstream message;
    message << std::boolalpha << "[GamepadDiagnostics] connected=" << isGamepadConnected_
        << " slot=" << gamepadIndex_ << " foreground=" << isForeground
        << " usingGamepad=" << isUsingGamepad_ << " buttonsReady=" << gamepadButtonsReady_
        << " disconnectedFrames=" << gamepadDiagnosticsDisconnectedFrames_ << " pollResults=[";
    for (DWORD index = 0; index < XUSER_MAX_COUNT; ++index) {
        if (index != 0) { message << ','; }
        message << pollResults[index];
    }
    message << "] packet=" << polledState.dwPacketNumber
        << " rawLeft=(" << polledState.Gamepad.sThumbLX << ',' << polledState.Gamepad.sThumbLY << ')'
        << " peakAbsLeft=(" << gamepadDiagnosticsPeakLeftX_ << ',' << gamepadDiagnosticsPeakLeftY_ << ')'
        << " normalizedLeft=(" << GetGamepadLeftStickX() << ',' << GetGamepadLeftStickY() << ')'
        << " rawRight=(" << polledState.Gamepad.sThumbRX << ',' << polledState.Gamepad.sThumbRY << ')'
        << " buttons=" << polledState.Gamepad.wButtons
        << " triggers=(" << static_cast<int>(polledState.Gamepad.bLeftTrigger)
        << ',' << static_cast<int>(polledState.Gamepad.bRightTrigger) << ") keyboardScanCodes=[";
    bool hasPressedKey = false;
    for (int keyIndex = 0; keyIndex < 256; ++keyIndex) {
        if ((keys_[keyIndex] & kDirectInputPressedMask) == 0) { continue; }
        if (hasPressedKey) { message << ','; }
        message << keyIndex;
        hasPressedKey = true;
    }
    message << "] mouseDelta=(" << mouseState_.lX << ',' << mouseState_.lY << ')';
    Logger::Log(message.str());
    Logger::Flush();
    gamepadDiagnosticsPeakLeftX_ = 0;
    gamepadDiagnosticsPeakLeftY_ = 0;
    gamepadDiagnosticsDisconnectedFrames_ = 0;
}

bool Input::IsKeyPressed(BYTE keyCode) const
{
    return (keys_[keyCode] & kDirectInputPressedMask) != 0;
}

bool Input::IsMousePressed(MouseButton mouseButton) const
{
    const int button = static_cast<int>(mouseButton);
    if (button < 0) {
        return false;
    }

    if (button >= 8) {
        return false;
    }

    return (mouseState_.rgbButtons[button] & kDirectInputPressedMask) != 0;
}
bool Input::IsKeyTrigger(BYTE keyCode) const
{
    bool isNowPressed = (keys_[keyCode] & kDirectInputPressedMask) != 0;

    bool wasPressed = (preKeys_[keyCode] & kDirectInputPressedMask) != 0;

    return isNowPressed && !wasPressed;
}
bool Input::IsMouseTrigger(MouseButton mouseButton) const
{
    const int button = static_cast<int>(mouseButton);
    if (button < 0) {
        return false;
    }

    if (button >= 8) {
        return false;
    }

    bool isNowPressed = (mouseState_.rgbButtons[button] & kDirectInputPressedMask) != 0;

    bool wasPressed = (preMouseState_.rgbButtons[button] & kDirectInputPressedMask) != 0;

    return isNowPressed && !wasPressed;
}
LONG Input::GetMouseDeltaX() const
{
    return mouseState_.lX;
}

LONG Input::GetMouseDeltaY() const
{
    return mouseState_.lY;
}

LONG Input::GetMouseWheel() const
{
    return mouseState_.lZ;
}

void Input::Finalize()
{
    if (!instance_) {
        return;
    }

    instance_->StopGamepadVibration();
    instance_->mouse_.Reset();
    instance_->keyboard_.Reset();
    instance_->directInput_.Reset();
    instance_.reset();
}
void Input::ResetMouseDelta()
{
    mouseState_.lX = 0;
    mouseState_.lY = 0;
}

bool Input::IsGamepadConnected() const
{
    return isGamepadConnected_;
}

bool Input::IsGamepadButtonPressed(WORD button) const
{
    return isGamepadConnected_ && gamepadButtonsReady_ &&
        (gamepadState_.Gamepad.wButtons & button) != 0;
}

bool Input::IsGamepadButtonTrigger(WORD button) const
{
    const bool isPressed = (gamepadState_.Gamepad.wButtons & button) != 0;
    const bool wasPressed = (preGamepadState_.Gamepad.wButtons & button) != 0;
    return isGamepadConnected_ && gamepadButtonsReady_ && isPressed && !wasPressed;
}

bool Input::IsGamepadRightTriggerPressed() const
{
    return isGamepadConnected_ && gamepadButtonsReady_ &&
        gamepadState_.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
}

bool Input::IsGamepadRightTriggerTrigger() const
{
    return IsGamepadRightTriggerPressed() &&
        preGamepadState_.Gamepad.bRightTrigger <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
}

namespace {
float NormalizeStickAxis(SHORT value, SHORT otherAxis, SHORT deadZone)
{
    const float x = static_cast<float>(value);
    const float y = static_cast<float>(otherAxis);
    const float magnitude = std::sqrt(x * x + y * y);

    if (magnitude <= static_cast<float>(deadZone)) {
        return 0.0f;
    }

    const float clampedMagnitude = (std::min)(magnitude, kMaxXInputThumbStickMagnitude);
    const float normalizedMagnitude =
        (clampedMagnitude - static_cast<float>(deadZone)) /
        (kMaxXInputThumbStickMagnitude - static_cast<float>(deadZone));
    return (x / magnitude) * normalizedMagnitude;
}
}

float Input::GetGamepadLeftStickX() const
{
    if (!isGamepadConnected_) {
        return 0.0f;
    }

    return NormalizeStickAxis(
        gamepadState_.Gamepad.sThumbLX,
        gamepadState_.Gamepad.sThumbLY,
        XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
}

float Input::GetGamepadLeftStickY() const
{
    if (!isGamepadConnected_) {
        return 0.0f;
    }

    return NormalizeStickAxis(
        gamepadState_.Gamepad.sThumbLY,
        gamepadState_.Gamepad.sThumbLX,
        XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
}
