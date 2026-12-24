#pragma once
#include "Engine/Math/Easing.h"
#include "Engine/Math/ValueValidation.h"

#include "Engine/LevelEditor/LevelData.h"
#include <cmath>
#include <numbers>

struct PaceEnemyPathSample {
    Vector3 position {};
    bool isPacing = false;
    bool hasFinished = false;
};

// レール基準の座標。横から進入し、指定時間並走して反対側へ離脱する。
class PaceEnemyPath {
public:
    static constexpr float kMinActivationDistance = 10.0f;
    static constexpr float kMaxActivationDistance = 500.0f;
    static constexpr float kMinPhaseDurationSeconds = 0.1f;
    static constexpr float kMaxPhaseDurationSeconds = 30.0f;
    static constexpr float kMaxHoldDurationSeconds = 120.0f;
    static constexpr float kMinForwardOffset = 10.0f;
    static constexpr float kMaxForwardOffset = 150.0f;
    static constexpr float kMaxPositionOffset = 80.0f;
    static constexpr float kMaxSwayAmplitude = 40.0f;
    static constexpr float kMinSwayPeriodSeconds = 0.1f;
    static constexpr float kMaxSwayPeriodSeconds = 60.0f;
    static constexpr float kMinSideTravelDistance = 40.0f;
    static constexpr float kMaxSideTravelDistance = 500.0f;

    // 有効の設定の状態かを返す。
    static bool IsValidSettings(const LevelData::PaceEnemySpawnData& settings)
    {
        return ValueValidation::IsInRange(settings.activationDistance, kMinActivationDistance, kMaxActivationDistance) &&
            ValueValidation::IsInRange(settings.entryDurationSeconds, kMinPhaseDurationSeconds, kMaxPhaseDurationSeconds) &&
            ValueValidation::IsInRange(settings.holdDurationSeconds, 0.0f, kMaxHoldDurationSeconds) &&
            ValueValidation::IsInRange(settings.exitDurationSeconds, kMinPhaseDurationSeconds, kMaxPhaseDurationSeconds) &&
            ValueValidation::IsInRange(settings.forwardOffset, kMinForwardOffset, kMaxForwardOffset) &&
            ValueValidation::IsInRange(settings.offsetX, -kMaxPositionOffset, kMaxPositionOffset) &&
            ValueValidation::IsInRange(settings.offsetY, -kMaxPositionOffset, kMaxPositionOffset) &&
            ValueValidation::IsInRange(settings.swayAmplitude, 0.0f, kMaxSwayAmplitude) &&
            ValueValidation::IsInRange(settings.swayPeriodSeconds, kMinSwayPeriodSeconds, kMaxSwayPeriodSeconds) &&
            ValueValidation::IsInRange(settings.sideTravelDistance, kMinSideTravelDistance, kMaxSideTravelDistance);
    }

    // 往復敵の経路を指定条件でサンプリングする。
    static PaceEnemyPathSample Sample(float elapsedSeconds, const LevelData::PaceEnemySpawnData& settings)
    {
        PaceEnemyPathSample sample;
        sample.position = { settings.offsetX, settings.offsetY, settings.forwardOffset };
        float entryDirection = 1.0f;
        if (settings.isEnteringFromLeft) { entryDirection = -1.0f; }
        if (elapsedSeconds < settings.entryDurationSeconds) {
            float progress = elapsedSeconds / settings.entryDurationSeconds;
            if (progress < 0.0f) { progress = 0.0f; }
            const float smoothProgress = Easing::SmoothStep(progress);
            sample.position.x += entryDirection * settings.sideTravelDistance * (1.0f - smoothProgress);
            return sample;
        }
        const float paceSeconds = elapsedSeconds - settings.entryDurationSeconds;
        if (paceSeconds < settings.holdDurationSeconds) {
            sample.position.x += settings.swayAmplitude *
                std::sin(2.0f * std::numbers::pi_v<float> * paceSeconds / settings.swayPeriodSeconds);
            sample.isPacing = true;
            return sample;
        }
        const float lastSway = settings.swayAmplitude *
            std::sin(2.0f * std::numbers::pi_v<float> * settings.holdDurationSeconds / settings.swayPeriodSeconds);
        float progress = (paceSeconds - settings.holdDurationSeconds) / settings.exitDurationSeconds;
        if (progress >= 1.0f) {
            progress = 1.0f;
            sample.hasFinished = true;
        }
        const float smoothProgress = progress * progress * (3.0f - 2.0f * progress);
        sample.position.x += lastSway * (1.0f - smoothProgress) - entryDirection * settings.sideTravelDistance * smoothProgress;
        return sample;
    }

};
