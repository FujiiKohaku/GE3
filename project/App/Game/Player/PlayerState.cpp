#include "App/Game/Player/PlayerState.h"
#include "App/Game/Player/Player.h"
#include "App/Game/Common/GameTiming.h"
#include "Engine/Input/Input.h"
#include "Engine/Time/TimeManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>

// PlayerEntryState
void PlayerEntryState::Update(Player& player)
{
    player.ChangeState(Player::State::Battle);
}

// PlayerBattleState
void PlayerBattleState::Update(Player& player)
{
    Input* input = Input::GetInstance();
    if (input == nullptr) {
        return;
    }
    player.UpdateInvincibility(TimeManager::GetInstance()->GetDeltaTime());
    player.SynchronizeGamepadControlStyle(*input);
    if (player.isUsingDirectGamepadControl_ && !player.isDebugMode_) {
        // 新方式ではスティックで機体を動かし、照準と発射はカメラ確定後に行う。
        player.UpdateMovement(input);
        player.ApplyRailPosition();
        player.shouldUpdateWeaponsAfterCamera_ = true;
        return;
    }
    if (!player.isDebugMode_) {
        // 照準を先に確定してから操舵し、発射と表示で参照する位置を揃える。
        // 使用中の入力機器から照準を取得し、操舵とレティクル表示に使う。
        player.UpdateMouseAim();
        player.ClampAimScreenPosition();
        player.UpdateMovement(input);
    }
    player.ApplyRailPosition();
    if (!player.isDebugMode_) {
        if (player.camera_ != nullptr) {
            // マウス照準から、発射に使う奥行きを確定する。
            player.UpdateAim(*player.camera_, TimeManager::GetInstance()->GetDeltaTime());
        }
    }
    player.ApplyTransform();
    // 最新の照準と移動後の銃口から発射し、弾はこの後で1回だけ更新する。
    player.weaponController_.UpdateInput(input, player.isDebugMode_);
    player.weaponController_.UpdateBullets();
    player.object_->Update();
#ifdef _DEBUG
    player.weaponController_.DrawAimDebugLines();
#endif
}

// PlayerDeadState
void PlayerDeadState::Enter(Player& player)
{
    deathTimerSeconds_ = 0.0f;
    isExplosionReady_ = false;
    EulerTransform& transform = player.transform_;
    if (player.flightVisual_) {
        transform.rotate.x = Player::CalculateFlightVisualPitch(transform.rotate.x);
        transform.rotate.z += player.flightVisualBank_;
    }
    initialPitchRadians_ = transform.rotate.x;

    const Vector3 flightVelocityPerFrame = player.GetAutomaticMovementVelocity();
    constexpr float kForwardSpeedRetention = 0.65f;
    constexpr float kMinimumForwardSpeedPerSecond = 8.0f;
    const float flightSpeedPerSecond = GameTiming::CalculateReferenceStep(1.0f) *
        std::hypot(flightVelocityPerFrame.x, flightVelocityPerFrame.z);
    const float forwardSpeedPerSecond = (std::max)(
        kMinimumForwardSpeedPerSecond, flightSpeedPerSecond * kForwardSpeedRetention);
    const float yawRadians = transform.rotate.y;
    forwardVelocityPerSecond_ = {
        -std::sin(yawRadians) * forwardSpeedPerSecond,
        0.0f,
        std::cos(yawRadians) * forwardSpeedPerSecond,
    };

    player.StopMovement();
    player.weaponController_.ResetHomingLock();
}

void PlayerDeadState::Update(Player& player)
{
    if (!isExplosionReady_) {
        UpdateAnimation(player.transform_, TimeManager::GetInstance()->GetDeltaTime());
        player.ApplyTransform();
    }
    // 発射済みの弾は死亡後も更新する。
    player.weaponController_.UpdateBullets();
    player.object_->Update();
}

// 前進の勢いを落としながら降下し、機首を滑らかに下げる。
void PlayerDeadState::UpdateAnimation(EulerTransform& transform, float deltaTimeSeconds)
{
    if (isExplosionReady_ || deltaTimeSeconds <= 0.0f) {
        return;
    }

    constexpr float kInitialFallSpeedPerSecond = 0.65f;
    constexpr float kFallAccelerationPerSecondSquared = 2.0f;
    constexpr float kFinalForwardSpeedRatio = 0.70f;
    constexpr float kPitchBlendSeconds = 0.70f;
    constexpr float kDivePitchRadians = 25.0f * std::numbers::pi_v<float> / 180.0f;
    const float previousTimeSeconds = deathTimerSeconds_;
    deathTimerSeconds_ = (std::min)(previousTimeSeconds + deltaTimeSeconds, kDeathFallDurationSeconds);
    const float stepSeconds = deathTimerSeconds_ - previousTimeSeconds;
    const float midpointSeconds = (previousTimeSeconds + deathTimerSeconds_) * 0.5f;
    const float forwardSpeedRatio = std::lerp(1.0f, kFinalForwardSpeedRatio,
        midpointSeconds / kDeathFallDurationSeconds);
    transform.translate += forwardVelocityPerSecond_ * (forwardSpeedRatio * stepSeconds);
    const float fallSpeedPerSecond = kInitialFallSpeedPerSecond +
        kFallAccelerationPerSecondSquared * midpointSeconds;
    transform.translate.y -= fallSpeedPerSecond * stepSeconds;

    const float pitchProgress = (std::min)(deathTimerSeconds_ / kPitchBlendSeconds, 1.0f);
    const float pitchBlend = pitchProgress * pitchProgress * (3.0f - 2.0f * pitchProgress);
    transform.rotate.x = std::lerp(initialPitchRadians_, (std::max)(initialPitchRadians_, kDivePitchRadians), pitchBlend);

    if (deathTimerSeconds_ >= kDeathFallDurationSeconds) {
        isExplosionReady_ = true;
    }
}
