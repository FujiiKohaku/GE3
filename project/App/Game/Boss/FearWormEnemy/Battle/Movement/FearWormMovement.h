#pragma once

#include "Engine/Math/MathStruct.h"

// 登場と戦闘で共有する、プレイヤーを基準にした軌道の入力。
struct FearWormMovementContext {
    Vector3 playerPosition;
    float orbitAngle;
    float forwardOffset;
};

// 複数の行動で共有する軌道。攻撃固有の時間や段階は保持しない。
class FearWormMovement {
public:
    // 周回の対象を計算する。
    static Vector3 CalculateOrbitTarget(const FearWormMovementContext& context);
    // ドリフトの対象を計算する。
    static Vector3 CalculateDriftTarget(const FearWormMovementContext& context);
};
