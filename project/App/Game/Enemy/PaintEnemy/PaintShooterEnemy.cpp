// プレイヤーに向けてペイント弾を発射する敵を扱う。
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Enemy/EnemyShootingRange.h"
#include "Engine/Time/TimeManager.h"
#include "PaintShooterEnemy.h"
#include "App/Game/Config/EnemyConfigLoader.h"
#include "App/Game/Enemy/Bullet/Types/PaintBullet.h"
#include "App/Game/Player/Player.h"
#include "Engine/math/MathStruct.h"

// 共通の敵を初期化し、ペイント弾の発射に使うモデルと狙う相手を設定する。
void PaintShooterEnemy::Initialize(Model* model, Model* bulletModel, const Player* player)
{
    const auto& cfg = EnemyConfigLoader::Get().paintShooter;
    BaseEnemy::Initialize(model);
    bulletModel_ = bulletModel;
    SetPlayer(player);
    fireElapsedSeconds_ = 0.0f;
    bulletSpeed_ = cfg.bulletSpeed;
    SetHealth(cfg.hp);
}

// 共通の更新経路から移動とペイント射撃を進める。
void PaintShooterEnemy::Update()
{
    BaseEnemy::Update();
}

// 攻撃の発動条件を確認し、この敵の攻撃処理を進める。
void PaintShooterEnemy::Attack()
{
    const Player* player = GetPlayer();
    if (player == nullptr) {
        return;
    }

    Vector3 playerPosition = player->GetTranslate();
    Vector3 toEnemy = transform_.translate - playerPosition;

    if (!IsEnemyAhead(toEnemy, player->GetFlightForward())) {
        return;
    }

    float distance = Vector3Length(toEnemy);

    if (distance <= GetEnemyShootingRange()) {
        const int32_t shotCount = GameTiming::AdvanceInterval(fireElapsedSeconds_,
            EnemyConfigLoader::Get().paintShooter.fireIntervalSeconds, TimeManager::GetInstance()->GetDeltaTime(), 3);
        for (int32_t shotIndex = 0; shotIndex < shotCount; shotIndex++) {
            FirePaintBullet();
        }
    }
}

// プレイヤーを狙う方向を求め、ペイント弾を敵弾管理へ渡す。
void PaintShooterEnemy::FirePaintBullet()
{
    const Player* player = GetPlayer();
    if (!player || !bulletModel_) {
        return;
    }

    std::unique_ptr<PaintBullet> bullet = std::make_unique<PaintBullet>();
    bullet->Initialize(bulletModel_);

    Vector3 targetPos = player->GetTranslate();
    Vector3 direction = Normalize(targetPos - transform_.translate);

    Vector3 velocity;
    velocity.x = direction.x * bulletSpeed_;
    velocity.y = direction.y * bulletSpeed_;
    velocity.z = direction.z * bulletSpeed_;

    bullet->SetTranslate(transform_.translate);
    bullet->SetVelocity(velocity);

    AddEnemyBullet(std::move(bullet));
}
