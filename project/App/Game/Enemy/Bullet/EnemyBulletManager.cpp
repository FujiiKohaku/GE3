// 生成された敵弾を所有し、更新・描画・不要な弾の削除をまとめて行う。
#include "EnemyBulletManager.h"
#include "App/Game/Config/EnemyConfigLoader.h"

#include <algorithm>
#include <utility>
#include <typeinfo>

namespace {
// 死亡弾の状態かを返す。
bool IsDeadBullet(const std::unique_ptr<EnemyBullet>& bullet)
{
    return !bullet->IsAlive();
}
}

// 空きがあれば再利用し、なければその場で生成する。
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

// 霧除外の有効・無効を設定する。
void EnemyBulletManager::SetFogExclusionEnabled(bool isEnabled)
{
    fogExclusionEnabled_ = isEnabled;
}

// 新しい敵弾の所有権を受け取り、管理対象へ追加する。
void EnemyBulletManager::Add(std::unique_ptr<EnemyBullet> bullet)
{
    if (bullet) {
        if (fogExclusionEnabled_) {
            bullet->SetFogEnabled(false);
        }
        bullets_.push_back(std::move(bullet));
    }
}

// 敵弾を移動させ、寿命やプレイヤーとの位置関係から不要になった弾を削除する。
void EnemyBulletManager::Update(const Vector3& playerPosition, const Vector3& playerForward)
{
    const float cullDistanceBehindPlayer = EnemyConfigLoader::Get().common.bullet.cullDistanceBehindPlayer;
    for (std::unique_ptr<EnemyBullet>& bullet : bullets_) {
        bullet->Update();
        const Vector3 playerToBullet = bullet->GetPosition() - playerPosition;
        const float forwardDistance = Dot(playerToBullet, playerForward);
        if (forwardDistance < -cullDistanceBehindPlayer) { 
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

void EnemyBulletManager::UpdateApproachWarnings(
    const Vector3& playerPosition, const Vector3& playerForward,
    const Vector3& playerMovement, float deltaTimeSeconds)
{
    if (deltaTimeSeconds <= 0.0f) { return; }
    for (const auto& bullet : bullets_) {
        if (bullet->IsAlive()) {
            bullet->UpdateApproachWarning(playerPosition, playerForward, playerMovement, deltaTimeSeconds);
        }
    }
}

// 管理中の敵弾を順に描画する。
void EnemyBulletManager::Draw()
{
    for (std::unique_ptr<EnemyBullet>& bullet : bullets_) {
        bullet->Draw();
    }
}

// 当たり判定用に敵弾一覧を参照させる。弾の所有権は管理側に残す。
const std::vector<std::unique_ptr<EnemyBullet>>& EnemyBulletManager::GetBullets() const
{
    return bullets_;
}

std::unique_ptr<EnemyBullet> EnemyBulletManager::TakeBullet(const EnemyBullet& bullet)
{
    const auto found = std::ranges::find_if(bullets_, [&bullet](const auto& entry) {
        return entry.get() == &bullet;
    });
    if (found == bullets_.end()) { return {}; }
    auto taken = std::move(*found);
    bullets_.erase(found);
    return taken;
}

// 管理している敵弾をすべて破棄する。
void EnemyBulletManager::Clear()
{
    bullets_.clear();
    availableNormalBullets_.clear();
}
