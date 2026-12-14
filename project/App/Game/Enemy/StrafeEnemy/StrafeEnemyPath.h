#pragma once
#include "Engine/Math/ValueValidation.h"

#include "Engine/LevelEditor/LevelData.h"
#include <algorithm>
#include <cmath>

struct StrafeEnemyPathSample {
    Vector3 position {};
    bool hasFinished = false;
};

class StrafeEnemyPath {
public:
    // 有効の設定の状態かを返す。
    static bool IsValidSettings(const LevelData::StrafeEnemySpawnData& settings)
    {
        return ValueValidation::IsInRange(settings.activationDistance, 10.0f, 500.0f) &&
            ValueValidation::IsInRange(settings.durationSeconds, 1.0f, 20.0f) &&
            ValueValidation::IsInRange(settings.forwardOffset, 10.0f, 150.0f) &&
            ValueValidation::IsInRange(settings.offsetX, -80.0f, 80.0f) && ValueValidation::IsInRange(settings.offsetY, -80.0f, 80.0f) &&
            ValueValidation::IsInRange(settings.sideDistance, 40.0f, 200.0f) && settings.shotCount >= 1 && settings.shotCount <= 8 &&
            ValueValidation::IsInRange(settings.fireStartProgress, 0.0f, 0.9f) &&
            ValueValidation::IsInRange(settings.fireEndProgress, 0.0f, 0.9f) && settings.fireEndProgress >= settings.fireStartProgress &&
            (settings.shotCount == 1 || settings.fireEndProgress > settings.fireStartProgress) &&
            (!settings.endpoints || (ValueValidation::IsFinite(settings.endpoints->entry) &&
                ValueValidation::IsFinite(settings.endpoints->exit)));
    }

    // 横移動敵の経路を指定条件でサンプリングする。
    static StrafeEnemyPathSample Sample(float elapsedSeconds, const LevelData::StrafeEnemySpawnData& settings)
    {
        StrafeEnemyPathSample sample;
        const float progress = std::clamp(elapsedSeconds / settings.durationSeconds, 0.0f, 1.0f);
        const auto endpoints = GetEndpoints(settings);
        sample.position = {std::lerp(endpoints.entry.x, endpoints.exit.x, progress),
            std::lerp(endpoints.entry.y, endpoints.exit.y, progress),
            std::lerp(endpoints.entry.z, endpoints.exit.z, progress)};
        sample.hasFinished = elapsedSeconds >= settings.durationSeconds;
        return sample;
    }

    // 端点を返す。
    static LevelData::StrafeEnemySpawnData::Endpoints GetEndpoints(const LevelData::StrafeEnemySpawnData& settings)
    {
        if (settings.endpoints) return *settings.endpoints;
        const float side = settings.isEnteringFromLeft ? -settings.sideDistance : settings.sideDistance;
        return {{settings.offsetX + side, settings.offsetY, settings.forwardOffset},
            {settings.offsetX - side, settings.offsetY, settings.forwardOffset}};
    }

    // 回転を返す。
    static Vector3 GetRotation(const LevelData::StrafeEnemySpawnData& settings,
        const Vector3& right, const Vector3& up, const Vector3& forward)
    {
        const auto points = GetEndpoints(settings);
        const Vector3 local = points.exit - points.entry;
        const Vector3 world = right * local.x + up * local.y + forward * local.z;
        if (IsNearlyZero(world)) return {};
        return {-std::atan2(world.y, std::hypot(world.x, world.z)), -std::atan2(world.x, world.z), 0.0f};
    }

    // 予約済み射撃の数を返す。
    static int GetScheduledShotCount(float elapsedSeconds, const LevelData::StrafeEnemySpawnData& settings)
    {
        int count = 0;
        for (int shotIndex = 0; shotIndex < settings.shotCount; ++shotIndex) {
            float progress = settings.fireStartProgress;
            if (settings.shotCount > 1) {
                progress += (settings.fireEndProgress - settings.fireStartProgress) *
                    static_cast<float>(shotIndex) / static_cast<float>(settings.shotCount - 1);
            }
            if (elapsedSeconds + 0.00001f >= progress * settings.durationSeconds) { ++count; }
        }
        return count;
    }

};
