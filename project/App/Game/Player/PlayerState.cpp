#include "App/Game/Player/PlayerState.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Math/Easing.h"
#include <algorithm>
#include <cmath>

void PlayerDeadState::Enter(const EulerTransform& transform, const Vector3& flightVelocityPerFrame)
{
    deathTimerSeconds_ = 0.0f;
    phase_ = Phase::Falling;
    initialPitchRadians_ = transform.rotate.x;

    const auto& core = GetPlayerSettingsConfig().core;
    const float flightSpeedPerSecond = GameTiming::CalculateReferenceStep(1.0f) *
        std::hypot(flightVelocityPerFrame.x, flightVelocityPerFrame.z);
    const float forwardSpeedPerSecond = (std::max)(
        core.deathMinimumForwardSpeedPerSecond, flightSpeedPerSecond * core.deathForwardSpeedRetention);
    const float yawRadians = transform.rotate.y;
    forwardVelocityPerSecond_ = {
        -std::sin(yawRadians) * forwardSpeedPerSecond,
        0.0f,
        std::cos(yawRadians) * forwardSpeedPerSecond,
    };
}

// 前進の勢いを落としながら降下し、機首を滑らかに下げる。
void PlayerDeadState::UpdateAnimation(EulerTransform& transform, float deltaTimeSeconds)
{
    if (!IsFalling() || deltaTimeSeconds <= 0.0f) {
        return;
    }

    const auto& core = GetPlayerSettingsConfig().core;
    const float deathDuration = core.deathFallDurationSeconds;
    const float previousTimeSeconds = deathTimerSeconds_;
    deathTimerSeconds_ = (std::min)(previousTimeSeconds + deltaTimeSeconds, deathDuration);
    const float stepSeconds = deathTimerSeconds_ - previousTimeSeconds;
    const float midpointSeconds = (previousTimeSeconds + deathTimerSeconds_) * 0.5f;
    const float forwardSpeedRatio = std::lerp(1.0f, core.deathFinalForwardSpeedRatio, midpointSeconds / deathDuration);
    transform.translate += forwardVelocityPerSecond_ * (forwardSpeedRatio * stepSeconds);
    const float fallSpeedPerSecond = core.deathInitialFallSpeedPerSecond + core.deathFallAccelerationPerSecondSquared * midpointSeconds;
    transform.translate.y -= fallSpeedPerSecond * stepSeconds;

    const float pitchProgress = deathTimerSeconds_ / core.deathPitchBlendSeconds;
    const float pitchBlend = Easing::SmoothStep(pitchProgress);
    transform.rotate.x = std::lerp(initialPitchRadians_, (std::max)(initialPitchRadians_, core.deathDivePitchRadians), pitchBlend);

    if (deathTimerSeconds_ >= deathDuration) {
        phase_ = Phase::ReadyToExplode;
    }
}

// 落下完了後に一度だけ爆発を再生する。
bool PlayerDeadState::TryPlayExplosion(const Vector3& position)
{
    if (phase_ != Phase::ReadyToExplode) { return false; }

    phase_ = Phase::Exploded;
    auto* effectManager = EffectManager::GetInstance();
    for (const auto& effectName : GetPlayerSettingsConfig().core.deathExplosionEffects) {
        effectManager->PlayEffect(effectName, position);
    }
    return true;
}

float PlayerDeadState::GetFallProgress() const
{
    const float deathDuration = GetPlayerSettingsConfig().core.deathFallDurationSeconds;
    if (deathDuration <= 0.0f) { return 1.0f; }
    return std::clamp(deathTimerSeconds_ / deathDuration, 0.0f, 1.0f);
}
