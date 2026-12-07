// 生成された敵弾を所有し、更新・描画・不要な弾の削除をまとめて行う。
#include "EnemyBulletManager.h"

#include <algorithm>
#include <utility>
#include <typeinfo>

namespace {
bool IsDeadBullet(const std::unique_ptr<EnemyBullet>& bullet)
{
    return !bullet->IsAlive();
}
}

std::unique_ptr<NormalEnemyBullet> EnemyBulletManager::AcquireNormalBullet(Model* model)
{
    if (availableNormalBullets_.empty()) {
        auto bullet = std::make_unique<NormalEnemyBullet>();
        bullet->Initialize(model);
        return bullet;
    }
    auto bullet = std::move(availableNormalBullets_.back());
    availableNormalBullets_.pop_back();
    bullet->ResetForReuse(model);
    return bullet;
}

void EnemyBulletManager::SetFogExclusionEnabled(bool isEnabled)
{
    fogExclusionEnabled_ = isEnabled;
}

void EnemyBulletManager::Add(std::unique_ptr<EnemyBullet> bullet)
{
    if (bullet) {
        if (fogExclusionEnabled_) {
            bullet->SetFogEnabled(false);
        }
        bullets_.push_back(std::move(bullet));
    }
}

void EnemyBulletManager::Update(const Vector3& playerPosition, const Vector3& playerForward)
{
    constexpr float kBulletCullDistanceBehindPlayer = 120.0f;
    for (std::unique_ptr<EnemyBullet>& bullet : bullets_) {
        bullet->Update();
        const Vector3 playerToBullet = bullet->GetPosition() - playerPosition;
        const float forwardDistance = Dot(playerToBullet, playerForward);
        if (forwardDistance < -kBulletCullDistanceBehindPlayer) {
            bullet->SetDead();
        }
        if (bullet->IsAlive()) {
            bullet->UpdateTrail();
        }
    }
    for (auto& bullet : bullets_) {
        if (!bullet->IsAlive() && typeid(*bullet) == typeid(NormalEnemyBullet)) {
            availableNormalBullets_.emplace_back(static_cast<NormalEnemyBullet*>(bullet.release()));
        }
    }
    std::erase_if(bullets_, [](const auto& bullet) { return !bullet || IsDeadBullet(bullet); });
}

void EnemyBulletManager::Draw()
{
    for (std::unique_ptr<EnemyBullet>& bullet : bullets_) {
        bullet->Draw();
    }
}

const std::vector<std::unique_ptr<EnemyBullet>>& EnemyBulletManager::GetBullets() const
{
    return bullets_;
}

void EnemyBulletManager::Clear()
{
    bullets_.clear();
    availableNormalBullets_.clear();
}
