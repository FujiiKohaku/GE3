#include "TurretEnemyBullet.h"
#include "App/Game/Config/EnemyConfigLoader.h"

namespace {
constexpr float kDirectionLengthEpsilon = 0.0001f;
}

// 砲台敵弾のインスタンスを作る。
TurretEnemyBullet::TurretEnemyBullet()
{
    const auto& cfg = EnemyConfigLoader::Get().turretBullet;
    transform_ = {};
    velocity_ = {};
    SetScale({ cfg.displayScale, cfg.displayScale, cfg.displayScale });
    SetCollisionRadius(cfg.collisionRadius);
    SetMaxLifeTime(cfg.maxLifeTimeSeconds);
}

// 砲台敵弾を初期化する。
void TurretEnemyBullet::Initialize(Model* model)
{
    const auto& cfg = EnemyConfigLoader::Get().turretBullet;
    EnemyBullet::Initialize(model);
    SetEnableLighting(false);
    SetPixelShaderPath("resources/Shaders/3D/Object3D/TurretBullet/Render.PS.hlsl");
    SetTransparent(true);
    SetTransparentDepthWrite(true);
    SetCastShadow(false);
    SetColor(cfg.color);
    trailStyle_ = { cfg.trailColor, cfg.trailMaxLength, cfg.trailWidth };
}

// 発射の方向を設定する。
void TurretEnemyBullet::SetLaunchDirection(const Vector3& direction, float normalSpeedPerFrame)
{
    const float directionLength = Vector3Length(direction);
    if (!std::isfinite(directionLength) || directionLength <= kDirectionLengthEpsilon ||
        !std::isfinite(normalSpeedPerFrame) || normalSpeedPerFrame <= 0.0f) {
        SetVelocity({});
        return;
    }
    const float speedMultiplier = EnemyConfigLoader::Get().turretBullet.speedMultiplier;
    SetVelocity(direction * (normalSpeedPerFrame * speedMultiplier / directionLength));
}
