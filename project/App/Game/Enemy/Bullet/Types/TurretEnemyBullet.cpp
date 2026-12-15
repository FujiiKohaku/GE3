#include "TurretEnemyBullet.h"

// 砲台敵弾のインスタンスを作る。
TurretEnemyBullet::TurretEnemyBullet()
{
    transform_ = {};
    velocity_ = {};
    SetScale({ kDisplayScale, kDisplayScale, kDisplayScale });
    SetCollisionRadius(kCollisionRadius);
    SetMaxLifeTime(20.0f);
}

// 砲台敵弾を初期化する。
void TurretEnemyBullet::Initialize(Model* model)
{
    EnemyBullet::Initialize(model);
    SetEnableLighting(false);
    SetPixelShaderPath("resources/Shaders/3D/Object3D/TurretBullet/Render.PS.hlsl");
    SetTransparent(true);
    SetTransparentDepthWrite(true);
    SetCastShadow(false);
    SetColor({ 0.65f, 0.12f, 1.0f, 1.0f });
    trailStyle_ = { { 0.65f, 0.20f, 1.0f, 0.65f }, 16.0f, 0.38f };
}

// 発射の方向を設定する。
void TurretEnemyBullet::SetLaunchDirection(const Vector3& direction, float normalSpeedPerFrame)
{
    const float directionLength = Vector3Length(direction);
    if (!std::isfinite(directionLength) || directionLength <= 0.0001f ||
        !std::isfinite(normalSpeedPerFrame) || normalSpeedPerFrame <= 0.0f) {
        SetVelocity({});
        return;
    }
    SetVelocity(direction * (normalSpeedPerFrame * kSpeedMultiplier / directionLength));
}
