#pragma once
#include "Engine/Winapp/WinApp.h"
#include <dinput.h>
#include <xinput.h>
#include <array>
#include <cstdint>
#include <memory>
#include <wrl.h>

enum class MouseButton {
    Left = 0,
    Right = 1,
};

class Input {
public:
    static Input* GetInstance();

    bool Initialize(WinApp* winApp);
    void Update();
    void Finalize();

    bool IsKeyPressed(BYTE keyCode) const; // 押されているか

    bool IsMousePressed(MouseButton button) const; // 押されているか

    bool IsKeyTrigger(BYTE keyCode) const; // 一回だけ押されたか
    bool IsMouseTrigger(MouseButton button) const; // 一回だけ押されたか
    LONG GetMouseDeltaX() const;
    LONG GetMouseDeltaY() const;
    LONG GetMouseWheel() const;
    void ResetMouseDelta();

    bool IsGamepadConnected() const;
    bool IsGamepadButtonPressed(WORD button) const;
    bool IsGamepadButtonTrigger(WORD button) const;
    float GetGamepadLeftStickX() const;
    float GetGamepadLeftStickY() const;
    bool IsGamepadRightTriggerPressed() const;
    bool IsGamepadRightTriggerTrigger() const;
    bool IsUsingGamepad() const { return isUsingGamepad_; }
    bool WasActiveGamepadDisconnected() const { return activeGamepadDisconnected_; }
    bool IsGameWindowActive() const { return isForeground_; }
    uint64_t GetFocusLossCount() const { return focusLossCount_; }
    bool IsGamepadPitchInverted() const { return gamepadPitchInverted_; }
    void ToggleGamepadPitchInverted() { gamepadPitchInverted_ = !gamepadPitchInverted_; }
    float GetGamepadAimSensitivity() const { return gamepadAimSensitivity_; }
    void SetGamepadAimSensitivity(float sensitivity);
    void SetGamepadVibration(float leftMotor, float rightMotor);
    void StopGamepadVibration();

public:
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class Input;
    };

    Input(ConstructorKey) { }
    ~Input() = default;

private:
    friend struct InputTestAccess;
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;
    void LogGamepadDiagnostics(const XINPUT_STATE& polledState, const DWORD* pollResults, bool isForeground);

private:
    static std::unique_ptr<Input> instance_;

    WinApp* winApp_ = nullptr;

    Microsoft::WRL::ComPtr<IDirectInput8> directInput_;
    Microsoft::WRL::ComPtr<IDirectInputDevice8> keyboard_;
    Microsoft::WRL::ComPtr<IDirectInputDevice8> mouse_;


    BYTE preKeys_[256] = {};
    DIMOUSESTATE2 preMouseState_ = {};

    BYTE keys_[256] = {};
    DIMOUSESTATE2 mouseState_ = {};
    XINPUT_STATE preGamepadState_ = {};
    XINPUT_STATE gamepadState_ = {};
    std::array<DWORD, XUSER_MAX_COUNT> lastSlotPacketNumbers_ = {};
    std::array<bool, XUSER_MAX_COUNT> slotConnected_ = {};
    bool isGamepadConnected_ = false;
    DWORD gamepadIndex_ = XUSER_MAX_COUNT;
    bool isUsingGamepad_ = false;
    bool activeGamepadDisconnected_ = false;
    bool gamepadButtonsReady_ = false;
    bool isForeground_ = true;
    uint64_t focusLossCount_ = 0;
    bool gamepadPitchInverted_ = false;
    float gamepadAimSensitivity_ = 1.0f;
    ULONGLONG lastGamepadDiagnosticsTimeMs_ = 0;
    int gamepadDiagnosticsPeakLeftX_ = 0;
    int gamepadDiagnosticsPeakLeftY_ = 0;
    unsigned int gamepadDiagnosticsDisconnectedFrames_ = 0;
    WORD currentLeftVibration_ = 0;
    WORD currentRightVibration_ = 0;
};
