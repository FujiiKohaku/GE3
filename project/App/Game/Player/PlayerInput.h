#pragma once
#include "Engine/math/MathStruct.h"

class PlayerAim;
class PlayerMovement;
class Input;

// 操作方式ごとの入力を共通の操舵値に変換する。
class PlayerInput {
public:
    PlayerInput(PlayerAim& aim, PlayerMovement& movement) : aim_(aim), movement_(movement) {}
    enum class ControlMode { KeyboardAndMouse, Controller };
    // 入力方式はパッドを優先し、その他は設定された操作方式を使う。
    enum class ControlInputType { Keyboard, Mouse, Gamepad };
    struct ControlInput {
        Vector2 steering;
        float railResponse;
    };
    struct FlightActionInput {
        bool shouldActivateShield = false;
    };
    // キーボード操舵を読み取る。
    static Vector2 ReadKeyboardSteering(const Input& input);
    // 飛行行動を読み取る。
    static FlightActionInput ReadFlightActions(const Input& input, bool isEnabled);
    // 使用中のパッドを優先し、パッドでなければ設定された操作方式を選ぶ。
    ControlInputType GetControlInputType(const Input& input) const;
    // 選択された操作方式に合わせて、マウスまたはパッドの照準を更新する。
    // キーボード・マウス・パッドの違いを、移動処理が共通に扱える入力へまとめる。
    ControlInput GetControlInput(const Input& input, const Vector2& screenSizePixels, bool isAllRangeMode, float deltaTimeSeconds);
    void SetControlMode(ControlMode mode);
    ControlMode GetControlMode() const { return controlMode_; }
    bool IsUsingDirectGamepadControl() const { return isUsingDirectGamepadControl_; }
    bool SynchronizeGamepadControlStyle(const Input& input);

private:
    // 照準の画面位置を機体の左右・上下の操舵入力へ変換する。
    ControlInput UpdateAimSteering(const Vector2& screenSizePixels, bool isAllRangeMode, float deltaTimeSeconds);
    // 直接ゲームパッド操作を返す。
    ControlInput GetDirectGamepadControl(const Input& input, float deltaTimeSeconds);
    PlayerAim& aim_;
    PlayerMovement& movement_;
    ControlMode controlMode_ = ControlMode::Controller;
    bool isUsingDirectGamepadControl_ = false;
};
