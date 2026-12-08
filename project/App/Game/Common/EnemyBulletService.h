#pragma once
#include "App/Game/Enemy/Bullet/EnemyBulletManager.h"

// 通常敵とボスが同じ敵弾管理へ弾を渡す。
class EnemyBulletService {
public:
    // マネージャーを設定する。
    static void SetManager(EnemyBulletManager* bulletManager) { bulletManager_ = bulletManager; }
    // マネージャーを返す。
    static EnemyBulletManager* GetManager() { return bulletManager_; }
    // 通常弾を取得する。
    static std::unique_ptr<NormalEnemyBullet> AcquireNormalBullet(Model* model)
    {
        if (bulletManager_ != nullptr) { return bulletManager_->AcquireNormalBullet(model); }
        auto bullet = std::make_unique<NormalEnemyBullet>();
        bullet->Initialize(model);
        return bullet;
    }
private:
    inline static EnemyBulletManager* bulletManager_ = nullptr;
};
