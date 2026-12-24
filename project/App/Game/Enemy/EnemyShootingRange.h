#pragma once

#include "App/Game/Config/EnemyConfigLoader.h"
#include "Engine/math/MathStruct.h"

inline constexpr float kEnemyShootingRange = 280.0f;

// 敵が射撃を開始できる最大距離を返す（JSON設定から取得）。
inline float GetEnemyShootingRange()
{
    return EnemyConfigLoader::Get().common.shootingRange;
}

// 敵前方の状態かを返す。
inline bool IsEnemyAhead(const Vector3& fromPlayerToEnemy, const Vector3& playerFlightForward)
{
    return Dot(fromPlayerToEnemy, playerFlightForward) > 0.0f;
}
