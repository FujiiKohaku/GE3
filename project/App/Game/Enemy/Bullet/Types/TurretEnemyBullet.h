#pragma once

#include "App/Game/Enemy/Bullet/Common/EnemyBullet.h"

// 通常弾より大きく速い、砲台専用の直進弾。
class TurretEnemyBullet : public EnemyBullet {
public:
    static constexpr float kDisplayScale = 0.45f;
    static constexpr float kCollisionRadius = 2.25f;
    static constexpr float kSpeedMultiplier = 5.0f;

    // 砲台敵弾のインスタンスを作る。
    TurretEnemyBullet();
    // 砲台敵弾を初期化する。
    void Initialize(Model* model) override;
    // 発射の方向を設定する。
    void SetLaunchDirection(const Vector3& direction, float normalSpeedPerFrame);
};
