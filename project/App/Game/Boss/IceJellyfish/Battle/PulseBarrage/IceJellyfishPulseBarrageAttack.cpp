#include "IceJellyfishPulseBarrageAttack.h"
#include "../IceJellyfishBattleState.h"
#include "../../IceJellyfish.h"
#include "App/Game/Config/BossSettingsConfig.h"
#include "App/Game/Player/Player.h"
#include "App/Game/Enemy/Bullet/Types/NormalEnemyBullet.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Math/MathUtility.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

namespace {
// 調整用の設定値。意味が異なる値は、数値が同じでも個別に保持する。
constexpr Vector3 kMuzzleOffset = { 0.0f, -2.0f, -15.0f };
constexpr Vector4 kBulletColor = { 1.0f, 0.0f, 0.0f, 1.0f };
constexpr Vector3 kCenterBulletScale = { 0.46f, 0.46f, 0.95f };
constexpr Vector3 kRingBulletScale = { 0.42f, 0.42f, 0.90f };

constexpr float kTwoPi = MathUtility::kTwoPi;
}

// アイスジェリーフィッシュパルス弾幕攻撃を初期状態に戻す。
void IceJellyfishPulseBarrageAttack::Reset()
{
    pulseBarrageWave_ = -1;
    pulseBarrageTimer_ = 0.0f;
}

// リングを発射する。
void IceJellyfishPulseBarrageAttack::FireRing(IceJellyfish& boss,
    int count, float spread, float speed, float angleOffset, bool includeCenter)
{
    if (!boss.HasAttackTarget() || boss.GetAttackBulletModel() == nullptr || count <= 0) return;
    const Vector3 muzzle = boss.GetAttackBodyPosition() + kMuzzleOffset;
    const Vector3 targetDirection = Normalize(boss.GetAttackTargetPosition() - muzzle);
    int ringCount = count;

    const int bulletDamage = GetBossSettingsConfig().iceJellyfish.attacks.pulseBarrage.bulletDamage;
    if (includeCenter) {
        auto centerBullet = boss.AcquireNormalBullet(boss.GetAttackBulletModel());
        centerBullet->SetTranslate(muzzle);
        centerBullet->SetVelocity(targetDirection * speed);
        centerBullet->SetColor(kBulletColor);
        centerBullet->SetScale(kCenterBulletScale);
        centerBullet->SetDamage(bulletDamage);
        boss.SpawnAttackBullet(std::move(centerBullet));
        --ringCount;
    }

    for (int32_t index = 0; index < ringCount; ++index) {
        const float angle = angleOffset + kTwoPi * static_cast<float>(index) /
            static_cast<float>(ringCount);
        const Vector3 direction = Normalize(targetDirection + Vector3 {
            std::cos(angle) * spread,
            std::sin(angle) * spread,
            0.0f });
        auto bullet = boss.AcquireNormalBullet(boss.GetAttackBulletModel());
        bullet->SetTranslate(muzzle);
        bullet->SetVelocity(direction * speed);
        bullet->SetColor(kBulletColor);
        bullet->SetScale(kRingBulletScale);
        bullet->SetDamage(bulletDamage);
        boss.SpawnAttackBullet(std::move(bullet));
    }
}

// アイスジェリーフィッシュパルス弾幕攻撃を開始する。
void IceJellyfishPulseBarrageAttack::Start()
{
    pulseBarrageWave_ = 0;
    pulseBarrageTimer_ = 0.0f;
}

// アイスジェリーフィッシュパルス弾幕攻撃を更新する。
void IceJellyfishPulseBarrageAttack::Update(IceJellyfish& boss, float deltaTimeSeconds)
{
    if (pulseBarrageWave_ >= 0) {
        const auto& pb = GetBossSettingsConfig().iceJellyfish.attacks.pulseBarrage;
        pulseBarrageTimer_ += deltaTimeSeconds;
        while (pulseBarrageWave_ < 3 &&
        pulseBarrageTimer_ >= static_cast<float>(pulseBarrageWave_) * pb.waveIntervalSeconds) {
            int32_t aliveTentacles = 0;
            for (size_t tentacle = 0; tentacle < IceJellyfish::kTentacleCount; ++tentacle) {
                if (boss.IsSegmentAlive(tentacle, 0)) ++aliveTentacles;
            }

            if (pulseBarrageWave_ == 0) {
                FireRing(boss, aliveTentacles * 2, pb.firstWaveSpread, pb.firstWaveSpeed, 0.0f, false);
            } else if (pulseBarrageWave_ == 1) {
                const int count = aliveTentacles * 2;
                float halfStep = 0.0f;
                if (count > 0) {
                    halfStep = std::numbers::pi_v<float> / static_cast<float>(count);
                }
                FireRing(boss, count, pb.secondWaveSpread, pb.secondWaveSpeed, halfStep, false);
            } else {
                FireRing(boss, aliveTentacles, pb.finalWaveSpread, pb.finalWaveSpeed,
                std::numbers::pi_v<float> * 0.5f, true);
            }
            ++pulseBarrageWave_;
        }
        if (pulseBarrageWave_ >= 3) pulseBarrageWave_ = -1;
    }

}
