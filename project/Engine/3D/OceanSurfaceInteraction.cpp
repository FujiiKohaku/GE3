#include "OceanSurface.h"
#include "OceanSurfaceMath.h"
#include "Engine/Effect/EffectManager.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kSprayCooldownBaseSeconds = 0.085f;
constexpr float kSprayCooldownStrengthBias = 0.4f;
constexpr float kSprayCooldownStrengthScale = 0.6f;
constexpr float kMinWakeStrength = 0.005f;
constexpr float kWakeStrengthFollowRate = 12.0f;
constexpr float kWakeTargetStopThreshold = 0.001f;
constexpr float kWakeStrengthStopThreshold = 0.01f;
constexpr float kWakeTeleportResetDistanceSquared = 1600.0f;
constexpr float kPlayerWakeMinSpacingSquared = 2.25f;
constexpr float kPlayerWakeMaxIntervalSeconds = 0.12f;
constexpr float kBoostWakeScale = 1.45f;
constexpr float kHorizontalDirectionEpsilon = 0.001f;
constexpr float kWakeHeadingMinSpeedSquared = 0.25f;
constexpr float kWakeHeadingFollowTimeSeconds = 0.18f;
constexpr float kWakeHeadingMaxTurnRateRadians = 2.5f;
constexpr float kWakeLeadSpeedFactor = 0.30f;
constexpr float kWakeLeadMinDistance = 9.0f;
constexpr float kWakeLeadMaxDistance = 16.0f;
constexpr float kWakeProximityMaxClearance = 6.0f;
constexpr float kWakeProximityRange = 5.5f;
constexpr float kWakeStrengthReferenceSpeed = 30.0f;
}

void OceanSurface::UpdatePlayerWake(const Vector3& position, const Vector3& flightForward,
    bool isPlayerAlive, float deltaTimeSeconds)
{
    constexpr float kMaxFrameTravelDistance = 40.0f;
    constexpr float kWakeDepthTolerance = 2.0f;
    constexpr bool kIsOceanSprayEnabled = false;
    constexpr float kSprayStrengthThreshold = 0.04f;
    constexpr float kSprayPositionYOffset = 0.12f;

    const Vector3 movement = position - previousPlayerPosition_;
    const float distance = std::sqrt(movement.x * movement.x + movement.z * movement.z);
    if (isPlayerAlive && position.y >= height_ - kWakeDepthTolerance &&
        hasPlayerPosition_ && deltaTimeSeconds > 0.0f && distance < kMaxFrameTravelDistance) {
        if (!hasPlayerWakeForward_) {
            playerWakeForward_ = HorizontalDirection(flightForward);
            hasPlayerWakeForward_ = true;
        }
        const Vector3 velocity{ movement.x / deltaTimeSeconds, 0.0f, movement.z / deltaTimeSeconds };
        playerWakeForward_ = FollowWakeDirection(playerWakeForward_, velocity, deltaTimeSeconds);
        const float speed = distance / deltaTimeSeconds;
        const float strength = EmitPlayerWake(position, playerWakeForward_, speed, false, deltaTimeSeconds);

        // 海面の航跡を確認できるよう、水しぶきは無効にしている。
        if constexpr (kIsOceanSprayEnabled) {
            sprayCooldownSeconds_ = (std::max)(0.0f, sprayCooldownSeconds_ - deltaTimeSeconds);
            if (strength > kSprayStrengthThreshold && sprayCooldownSeconds_ <= 0.0f) {
                Vector3 sprayPosition = CalculateWakeSourcePosition(position, playerWakeForward_, speed);
                sprayPosition.y = GetHeightAt(sprayPosition.x, sprayPosition.z) + kSprayPositionYOffset;
                auto* effects = EffectManager::GetInstance();
                const auto handle = effects->PlayEffect("OceanSpray", sprayPosition);
                effects->SetEffectDirection(handle, playerWakeForward_);
                effects->SetEffectVelocity(handle, { 0.0f, strength, 0.0f });
                sprayCooldownSeconds_ = kSprayCooldownBaseSeconds / (kSprayCooldownStrengthBias + strength * kSprayCooldownStrengthScale);
            }
        }
    } else {
        ResetPlayerWake();
    }
    previousPlayerPosition_ = position;
    hasPlayerPosition_ = isPlayerAlive;
}

void OceanSurface::ResetPlayerWake()
{
    EndWakeEmission();
    hasPlayerPosition_ = false;
    hasPlayerWakeForward_ = false;
    sprayCooldownSeconds_ = 0.0f;
}

float OceanSurface::GetHeightAt(float worldX, float worldZ) const
{
    Vector3 wake{};
    for (uint32_t i = 0; i < wakeCount_; ++i) {
        const auto& stamp = wakes_[i];
        const auto wave = OceanSurfaceMath::EvaluateOceanWakeProfile(worldX - stamp.positionTimeStrength.x,
            worldZ - stamp.positionTimeStrength.y, time_ - stamp.positionTimeStrength.z,
            stamp.positionTimeStrength.w, stamp.directionSize.z, stamp.directionSize.x, stamp.directionSize.y,
            stamp.directionSize.w);
        wake.x += wave.x; wake.y += wave.y; wake.z += wave.z;
    }
    return GetNaturalHeightAt(worldX, worldZ) + OceanSurfaceMath::LimitOceanWake(wake).y;
}

float OceanSurface::GetNaturalHeightAt(float worldX, float worldZ) const
{
    return OceanSurfaceMath::Height(worldX, worldZ, time_, height_, waveAmplitude_, waveFrequency_,
        &interactionFocus_, &waveView_);
}

bool OceanSurface::Contains(float worldX, float worldZ) const
{
    return std::abs(worldX) <= width_ * 0.5f && worldZ >= startZ_ && worldZ <= startZ_ + length_;
}

bool OceanSurface::AddWake(const Vector3& position, const Vector3& direction, float strength, float scale,
    WakeType wakeType, WakeSource wakeSource, float ageSeconds)
{
    if (!Contains(position.x, position.z) || !std::isfinite(strength) || !std::isfinite(scale)
        || !std::isfinite(ageSeconds) || ageSeconds < 0.0f || ageSeconds >= kMaxWakeLifeSeconds
        || strength < kMinWakeStrength || scale <= 0.0f) {
        return false;
    }
    constexpr uint32_t kMaxBossWakePoints = 16;
    uint32_t sourceCount = 0;
    uint32_t oldestSourceIndex = kMaxWakePoints;
    for (uint32_t wakeIndex = 0; wakeIndex < wakeCount_; ++wakeIndex) {
        if (wakeSources_[wakeIndex] == wakeSource) {
            if (oldestSourceIndex == kMaxWakePoints) {
                oldestSourceIndex = wakeIndex;
            }
            ++sourceCount;
        }
    }
    uint32_t writeIndex = wakeCount_;
    if (wakeSource == WakeSource::Boss && sourceCount >= kMaxBossWakePoints) {
        // Keep existing impacts alive instead of visibly deleting a moving crest.
        return false;
    }
    if (wakeSource == WakeSource::Boss && wakeCount_ == kMaxWakePoints) {
        // Reserve at least thirty-two slots for player waves, retaining all forty-eight when alone.
        if (sourceCount < kMaxBossWakePoints) {
            for (uint32_t wakeIndex = 0; wakeIndex < wakeCount_; ++wakeIndex) {
                if (wakeSources_[wakeIndex] == WakeSource::Player) {
                    oldestSourceIndex = wakeIndex;
                    break;
                }
            }
        }
        writeIndex = oldestSourceIndex;
    } else if (wakeCount_ == kMaxWakePoints) {
        writeIndex = oldestSourceIndex;
    }
    if (writeIndex < wakeCount_) {
        for (uint32_t wakeIndex = writeIndex + 1; wakeIndex < wakeCount_; ++wakeIndex) {
            wakes_[wakeIndex - 1] = wakes_[wakeIndex];
            wakeSources_[wakeIndex - 1] = wakeSources_[wakeIndex];
        }
        --wakeCount_;
    }
    Vector3 forward = HorizontalDirection(direction);
    float waveKind = 0.0f;
    if (wakeType == WakeType::Radial) {
        waveKind = 1.0f;
        // Radial waves do not need heading: save the upload delay for a smooth reveal.
        forward.x = ageSeconds;
        forward.z = 0.0f;
    }
    wakes_[wakeCount_] = {{position.x, position.z, time_ - ageSeconds, strength}, {forward.x, forward.z, scale, waveKind}};
    wakeSources_[wakeCount_] = wakeSource;
    ++wakeCount_;
    return true;
}

void OceanSurface::EndWakeEmission()
{
    hasWakePosition_ = false;
    interactionStrength_ = 0.0f;
}

float OceanSurface::EmitPlayerWake(const Vector3& position, const Vector3& forward,
    float speed, bool isBoosting, float deltaTimeSeconds)
{
    if (deltaTimeSeconds <= 0.0f) {
        return interactionStrength_;
    }
    interactionFocus_ = position;
    const Vector3 source = CalculateWakeSourcePosition(position, forward, speed);
    const float clearance = position.y - 1.0f - GetHeightAt(source.x, source.z);
    const float target = CalculateWakeStrength(clearance, speed);
    interactionStrength_ += (target - interactionStrength_) * (1.0f - std::exp(-kWakeStrengthFollowRate * deltaTimeSeconds));
    if (target <= kWakeTargetStopThreshold && interactionStrength_ < kWakeStrengthStopThreshold) {
        EndWakeEmission();
        return 0.0f;
    }
    const float dx = position.x - lastWakePosition_.x, dz = position.z - lastWakePosition_.z;
    const float distanceSquared = dx * dx + dz * dz;
    if (hasWakePosition_ && distanceSquared > kWakeTeleportResetDistanceSquared) {
        // Scene jumps must not leave a line connecting unrelated positions.
        EndWakeEmission();
        return 0.0f;
    }
    if (!hasWakePosition_ || distanceSquared >= kPlayerWakeMinSpacingSquared || time_ - lastPlayerWakeTime_ >= kPlayerWakeMaxIntervalSeconds) {
        float scale = 1.0f;
        if (isBoosting) {
            scale = kBoostWakeScale;
        }
        AddWake(source, forward, interactionStrength_, scale, WakeType::Directional, WakeSource::Player);
        lastWakePosition_ = position;
        lastPlayerWakeTime_ = time_;
        hasWakePosition_ = true;
    }
    return interactionStrength_;
}

float OceanSurface::FollowWakeValue(float current, float target, float deltaTimeSeconds)
{
    if (deltaTimeSeconds <= 0.0f) {
        return current;
    }
    constexpr float kFollowTimeSeconds = 0.15f;
    return current + (target - current) * (1.0f - std::exp(-deltaTimeSeconds / kFollowTimeSeconds));
}

bool OceanSurface::ShouldEmitSphereImpact(bool& isArmed, float previousOffset, float currentOffset, float radius)
{
    constexpr float kRearmMargin = 0.5f;
    if (radius <= 0.0f) {
        isArmed = false;
        return false;
    }
    if (std::abs(previousOffset) > radius + kRearmMargin || std::abs(currentOffset) > radius + kRearmMargin) {
        isArmed = true;
    }
    const bool hasCrossed = (previousOffset < 0.0f && currentOffset >= 0.0f)
        || (previousOffset > 0.0f && currentOffset <= 0.0f);
    if (isArmed && hasCrossed) {
        isArmed = false;
        return true;
    }
    return false;
}

// Includes a complete crossing between frames, while rejecting fully submerged motion.
float OceanSurface::FindSphereContactFraction(float previousOffset, float currentOffset, float radius)
{
    if (radius <= 0.0f) {
        return -1.0f;
    }
    if (std::abs(currentOffset) <= radius) {
        return 1.0f;
    }
    if (previousOffset * currentOffset < 0.0f) {
        return std::clamp(previousOffset / (previousOffset - currentOffset), 0.0f, 1.0f);
    }
    return -1.0f;
}

Vector3 OceanSurface::HorizontalDirection(const Vector3& direction)
{
    const float length = std::sqrt(direction.x * direction.x + direction.z * direction.z);
    if (length > kHorizontalDirectionEpsilon) {
        return { direction.x / length, 0.0f, direction.z / length };
    }
    return { 0.0f, 0.0f, 1.0f };
}

// Smooth yaw along the shortest arc; preserve heading at rest and bound sudden reversals.
Vector3 OceanSurface::FollowWakeDirection(const Vector3& current, const Vector3& velocity, float deltaTimeSeconds)
{
    const auto heading = HorizontalDirection(current);
    if (deltaTimeSeconds <= 0.0f || velocity.x * velocity.x + velocity.z * velocity.z < kWakeHeadingMinSpeedSquared) {
        return heading;
    }
    const auto target = HorizontalDirection(velocity);
    const float angle = std::atan2(heading.z * target.x - heading.x * target.z,
        heading.x * target.x + heading.z * target.z);
    const float follow = 1.0f - std::exp(-deltaTimeSeconds / kWakeHeadingFollowTimeSeconds);
    const float step = std::clamp(angle * follow, -kWakeHeadingMaxTurnRateRadians * deltaTimeSeconds, kWakeHeadingMaxTurnRateRadians * deltaTimeSeconds);
    const float sine = std::sin(step), cosine = std::cos(step);
    return {heading.x * cosine + heading.z * sine, 0, heading.z * cosine - heading.x * sine};
}

Vector3 OceanSurface::CalculateWakeSourcePosition(const Vector3& position, const Vector3& forward, float speed)
{
    const Vector3 heading = HorizontalDirection(forward);
    const float lead = std::clamp(speed * kWakeLeadSpeedFactor, kWakeLeadMinDistance, kWakeLeadMaxDistance);
    return { position.x + heading.x * lead, position.y, position.z + heading.z * lead };
}

float OceanSurface::CalculateWakeStrength(float clearance, float speed)
{
    float proximity = std::clamp((kWakeProximityMaxClearance - clearance) / kWakeProximityRange, 0.0f, 1.0f);
    proximity = proximity * proximity * (3.0f - 2.0f * proximity);
    return proximity * std::clamp(speed / kWakeStrengthReferenceSpeed, 0.0f, 1.0f);
}
