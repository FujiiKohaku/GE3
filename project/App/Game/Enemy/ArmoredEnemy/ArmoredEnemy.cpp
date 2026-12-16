// 通常敵をもとにHPと攻撃設定を変えた、耐久力の高い敵を定義する。
#include "App/Game/Enemy/ArmoredEnemy/ArmoredEnemy.h"
#include "App/Game/Config/EnemySettingsConfig.h"
#include "Engine/3D/Object3d.h"

// 通常敵の初期化を行った後、装甲敵用の耐久力と攻撃設定へ変更する。
void ArmoredEnemy::Initialize(
    Model* model,
    Model* bulletModel,
    const Player* player)
{
    NormalEnemy::Initialize(
        model,
        bulletModel,
        player);

    const auto& cfg = GetEnemySettingsConfig().armored;
    SetRadialShotEnabled(cfg.radialShotEnabled);
    SetBulletSpeed(cfg.bulletSpeed);
    SetFireInterval(cfg.fireIntervalFrames);

    SetHealth(cfg.hp);
    transform_.scale = cfg.scale;

    if (object_ != nullptr) {
        object_->SetScale(transform_.scale);
        object_->SetColor(cfg.color);
        object_->SetEnableLighting(true);
        object_->Update();
    }
}
