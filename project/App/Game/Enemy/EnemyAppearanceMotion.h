// 敵の目・脚・尾などのパーツを、視線や時間に応じて平行移動させる計算をまとめる。
#pragma once
#include "App/Game/Config/EnemyConfigLoader.h"
#include "Engine/math/MathStruct.h"
#include <cmath>
#include <algorithm>

enum class EnemyAppearancePart { Eye, Left, Right, Tail, Cannon, Tank };

inline constexpr float kEnemyAppearanceBodyHover = 0.035f;
inline constexpr float kEnemyAppearanceRecoilDurationSeconds = 0.16f;

// 敵から見たプレイヤーの位置を、目が動ける範囲内の移動量に変換する。
inline Vector3 CalculateEnemyEyeTranslate(const Vector3& localTarget, const Vector3& travelRange)
{
    const float forwardDistance = (std::max)(std::abs(localTarget.z), 1.0f);
    const float gazeGain = EnemyConfigLoader::Get().common.gazeGain;
    return { std::clamp(localTarget.x * gazeGain / forwardDistance, -1.0f, 1.0f) * travelRange.x,
        std::clamp(localTarget.y * gazeGain / forwardDistance, -1.0f, 1.0f) * travelRange.y, 0 };
}

// 追加パーツが本体から離れすぎないよう、移動量の長さを制限する。
inline Vector3 LimitEnemyPartTranslate(const Vector3& offset, float maxDistance)
{
    constexpr float kDistanceEpsilon = 0.000001f;
    const float distance = Vector3Length(offset);
    if (distance <= maxDistance || distance <= kDistanceEpsilon) { return offset; }
    const float factor = (std::max)(maxDistance, 0.0f) / distance;
    return { offset.x * factor, offset.y * factor, offset.z * factor };
}

// 目・脚・尾・砲口などの種類ごとに、視線・揺れ・反動の移動量を求める。
inline Vector3 CalculateEnemyPartTranslate(EnemyAppearancePart part, float timeSeconds,
    float phaseRadians, const Vector3& eyeOffset, float recoilSeconds)
{
    const auto& cfg = EnemyConfigLoader::Get().common;

    Vector3 offset {};
    const float wave = std::sin(timeSeconds * cfg.sidePartWaveFrequency + phaseRadians);
    if (part == EnemyAppearancePart::Eye) { return eyeOffset; }
    if (part == EnemyAppearancePart::Left) {
        offset.x = cfg.sidePartOffsetX * wave;
        offset.y = cfg.sidePartOffsetY * wave;
    }
    if (part == EnemyAppearancePart::Right) {
        offset.x = -cfg.sidePartOffsetX * wave;
        offset.y = -cfg.sidePartOffsetY * wave;
    }
    if (part == EnemyAppearancePart::Tail) {
        offset.y = cfg.tailOffsetY * std::sin(timeSeconds * cfg.tailWaveFrequency + phaseRadians);
    }
    if (part == EnemyAppearancePart::Cannon) {
        offset.z = cfg.cannonRecoilOffsetZ * std::clamp(recoilSeconds / cfg.recoilDurationSeconds, 0.0f, 1.0f);
    }
    if (part == EnemyAppearancePart::Tank) {
        offset.y = cfg.tankOffsetY * std::sin(timeSeconds * cfg.tankWaveFrequency + phaseRadians);
    }
    return offset;
}
