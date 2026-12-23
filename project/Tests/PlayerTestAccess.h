#pragma once
#include "App/Game/Player/Player.h"
#include "Engine/Input/Input.h"

// 統合前の独立テストから、Player内の対応する処理を検証するための窓口。
struct PlayerTestAccess {
    static bool IsEntry(const Player& player) { return player.GetState() == Player::State::Entry; }
    static bool IsBattle(const Player& player) { return player.GetState() == Player::State::Battle; }
    static void UpdateEntry(Player& player) { player.UpdateEntry(); }
    static EulerTransform& Transform(Player& player) { return player.transform_; }
    static void InitializeAim(Player& player) { player.InitializeAim(); }
    static void InitializeMovement(Player& player) { player.movement_.InitializeMovement(player.transform_); }
    static void UpdateInvincibility(Player& player, float deltaTimeSeconds = 1.0f / 60.0f) { player.health_.UpdateInvincibility(deltaTimeSeconds); }
    static void UpdateDeathAnimation(Player& player, EulerTransform& transform, float deltaTimeSeconds) { player.deadState_.UpdateAnimation(transform, deltaTimeSeconds); }
    static bool IsAlive(const Player& player) { return player.IsAlive(); }
    static bool IsFalling(const Player& player) { return player.IsFalling(); }
    static bool ShouldDraw(const Player& player) { return player.ShouldDraw(); }
    static void UpdateSteering(Player& player, const Vector2& position, const Vector2& screenSize,
        bool isAllRangeMode, float deltaTimeSeconds, bool isGamepad = false) { player.UpdateSteering(position, screenSize, isAllRangeMode, deltaTimeSeconds, isGamepad); }
    static void ResetSteering(Player& player) { player.ResetSteering(); }
    static void UpdateMovement(Player& player, Input* input) { player.UpdateMovement(input); }
    static void StopMovement(Player& player) { player.StopMovement(); }
    static void UpdateFlightActions(Player& player, Input* input, bool isDebugMode, float deltaTimeSeconds = 1.0f / 60.0f)
    {
        if (input == nullptr) { return; }
        player.isDebugMode_ = isDebugMode;
        player.UpdateShieldInput(*input, deltaTimeSeconds);
    }
    static Vector2 ReadKeyboardSteering(const Input& input) { return PlayerInput::ReadKeyboardSteering(input); }
    static auto ReadFlightActions(const Input& input, bool isEnabled) { return PlayerInput::ReadFlightActions(input, isEnabled); }
    static void UpdateShield(Player& player, bool shouldActivate, float deltaTimeSeconds) { player.shield_.Update(shouldActivate, deltaTimeSeconds); }
    static void ApplyRailPosition(Player& player) { player.ApplyRailPosition(); }
    static void SynchronizePosition(Player& player) { player.SynchronizePosition(); }
    static void SynchronizeOrientation(Player& player) { player.SynchronizeOrientation(); }
    static Vector3 ClampRailOffsetToScreen(const Player& player, const Vector3& offset) { return player.ClampRailOffsetToScreen(offset); }
    static Vector3 CalculateRailWorldPosition(const Player& player, const Vector3& offset) { return player.CalculateRailWorldPosition(offset); }
    static bool IsGamepadControl(const Player& player, const Input& input) { return player.controls_.GetControlInputType(input) == PlayerInput::ControlInputType::Gamepad; }
    static bool IsMouseControl(const Player& player, const Input& input) { return player.controls_.GetControlInputType(input) == PlayerInput::ControlInputType::Mouse; }
    static bool IsKeyboardControl(const Player& player, const Input& input) { return player.controls_.GetControlInputType(input) == PlayerInput::ControlInputType::Keyboard; }
    static Vector2 GetControlSteering(Player& player, const Input& input, const Vector2& screenSize,
        bool isAllRangeMode, float deltaTimeSeconds) { return player.controls_.GetControlInput(input, screenSize, isAllRangeMode, deltaTimeSeconds).steering; }
    static float GetControlRailResponse(Player& player, const Input& input, const Vector2& screenSize,
        bool isAllRangeMode, float deltaTimeSeconds) { return player.controls_.GetControlInput(input, screenSize, isAllRangeMode, deltaTimeSeconds).railResponse; }
};
