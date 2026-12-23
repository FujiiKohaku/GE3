#include "FearWormMovement.h"
#include "App/Game/Config/BossSettingsConfig.h"
#include <cmath>

// 周回の対象を計算する。
Vector3 FearWormMovement::CalculateOrbitTarget(const FearWormMovementContext& context)
{
    const auto& mv = GetBossSettingsConfig().fearWorm.movement;
    Vector3 result = context.playerPosition;

    // 基本の楕円軌道を計算する。
    float orbitX = std::cos(context.orbitAngle) * mv.orbitRadiusX;

    float orbitY = std::sin(context.orbitAngle) * mv.orbitRadiusY;

    // 単調な周回にならないよう、横揺れと奥行きの揺れを加える。
    float lateralSway = std::sin(context.orbitAngle * mv.orbitLateralSwayFrequency) * mv.orbitLateralSwayAmplitude;

    float depthSway = std::sin(context.orbitAngle * mv.orbitDepthSwayFrequency) * mv.orbitDepthSwayAmplitude;

    result.x += orbitX + lateralSway;
    result.y += mv.orbitHeight + orbitY;
    result.z += context.forwardOffset + depthSway;

    return result;
}

// ドリフトの対象を計算する。
Vector3 FearWormMovement::CalculateDriftTarget(const FearWormMovementContext& context)
{
    const auto& mv = GetBossSettingsConfig().fearWorm.movement;
    Vector3 result = context.playerPosition;

    // 各軸を異なる周期で揺らし、緩やかに漂う軌道を作る。
    result.x += std::sin(context.orbitAngle * mv.driftHorizontalFrequency) * mv.driftHorizontalAmplitude;
    result.y += mv.driftHeight + std::sin(context.orbitAngle * mv.driftVerticalFrequency) * mv.driftVerticalAmplitude;
    result.z += context.forwardOffset + std::cos(context.orbitAngle * mv.driftDepthFrequency) * mv.driftDepthAmplitude;

    return result;
}

