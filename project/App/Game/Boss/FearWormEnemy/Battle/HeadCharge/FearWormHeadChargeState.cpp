#include "FearWormHeadChargeState.h"
#include "App/Game/Config/BossConfigLoader.h"
#include "../FearWormBattleState.h"
#include "../../FearWormEnemy.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/3D/Object3d.h"
#include "App/Game/Enemy/Bullet/Types/NormalEnemyBullet.h"
#include <memory>
#include <utility>
#include <cmath>
#include "../State/FearWormTiming.h"
#include <algorithm>

// フィアワーム頭部チャージの状態を初期状態に戻す。
void FearWormHeadChargeState::Reset()
{
    isFinished_ = false;
    isActive_ = false;
    isFiring_ = false;
    elapsedSeconds_ = 0.0f;
    shotTimerSeconds_ = 0.0f;
    effectTimerSeconds_ = 0.0f;
    shotCount_ = 0;
}

// フィアワーム頭部チャージの状態に入るときの処理を行う。
void FearWormHeadChargeState::Enter(FearWormBattleState& battle, FearWormEnemy& boss)
{
    Reset();
    isActive_ = true;
    battle.movementPattern_ = FearWormBattleState::MovementPattern::Drift;
    UpdateHeadAimDirection(battle, boss);
    if (battle.CanFire(boss)) {
        EffectManager::GetInstance()->PlayEffect("WormShotFlash", battle.HeadMuzzlePosition(boss));
    }
}

// フィアワーム頭部チャージの状態を更新する。
void FearWormHeadChargeState::Update(FearWormBattleState& battle, FearWormEnemy& boss)
{
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime() * boss.GetAttackMovementSpeedRate();
    const FearWormMovementContext context = battle.CreateMovementContext(boss);
    battle.UpdateBattleMovement(boss, FearWormMovement::CalculateDriftTarget(context));
    if (!battle.CanFire(boss)) {
        isFinished_ = true;
        return;
    }
    UpdateHeadAimDirection(battle, boss);
    elapsedSeconds_ += deltaTimeSeconds;
    const auto& hc = BossConfigLoader::Get().fearWorm.attacks.headCharge;
    if (!isFiring_) {
        effectTimerSeconds_ += deltaTimeSeconds;
        if (effectTimerSeconds_ >= hc.effectIntervalSeconds) {
            effectTimerSeconds_ = std::fmod(effectTimerSeconds_, hc.effectIntervalSeconds);
            EffectManager::GetInstance()->PlayEffect("WormShotFlash", battle.HeadMuzzlePosition(boss));
        }
        if (elapsedSeconds_ >= hc.chargeDurationSeconds) {
            isFiring_ = true;
            shotTimerSeconds_ = hc.shotIntervalSeconds;
        }
        return;
    }
    shotTimerSeconds_ += deltaTimeSeconds;
    if (deltaTimeSeconds > 0.0f && shotTimerSeconds_ >= hc.shotIntervalSeconds) {
        shotTimerSeconds_ = std::fmod(shotTimerSeconds_, hc.shotIntervalSeconds);
        FireChargedBullet(battle, boss);
        shotCount_++;
    }
    isFinished_ = shotCount_ >= hc.shotMax;
}

// フィアワーム頭部チャージの状態を抜けるときの処理を行う。
void FearWormHeadChargeState::Exit(FearWormBattleState&, FearWormEnemy&)
{
    isActive_ = false;
    isFiring_ = false;
    elapsedSeconds_ = 0.0f;
    shotTimerSeconds_ = 0.0f;
    effectTimerSeconds_ = 0.0f;
    shotCount_ = 0;
}

// 頭部照準の方向を更新する。
void FearWormHeadChargeState::UpdateHeadAimDirection(FearWormBattleState& battle, FearWormEnemy& boss)
{
    if (!boss.HasAttackTarget()) {
        return;
    }

    if ((boss.GetAttackSegmentCount() == 0)) {
        return;
    }

    Vector3 targetDirection = NormalizeSafe(boss.GetAttackTargetPosition() - boss.GetAttackSegmentPosition(0));

    battle.headAimDirection_ = NormalizeSafe(
        Lerp(
            battle.headAimDirection_,
            targetDirection,
            FearWormTiming::CalculateFollowBlend(
                BossConfigLoader::Get().fearWorm.attacks.headCharge.headAimFollowRate,
                TimeManager::GetInstance()->GetDeltaTime())));
}

// チャージ済み弾を発射する。
void FearWormHeadChargeState::FireChargedBullet(FearWormBattleState& battle, FearWormEnemy& boss)
{
    if (!boss.HasAttackTarget()) {
        return;
    }

    if (battle.GetBulletModel() == nullptr) {
        return;
    }

    // 頭部の発射位置からプレイヤーへ向かう弾を生成する。
    auto bullet = boss.AcquireNormalBullet(battle.GetBulletModel());
    bullet->SetFogEnabled(false);

    Vector3 position = battle.HeadMuzzlePosition(boss);

    Vector3 direction = NormalizeSafe(boss.GetAttackTargetPosition() - position);

    const auto& hc = BossConfigLoader::Get().fearWorm.attacks.headCharge;
    Vector3 velocity { };
    velocity.x = direction.x * hc.bulletSpeed;
    velocity.y = direction.y * hc.bulletSpeed;
    velocity.z = direction.z * hc.bulletSpeed;

    // 通常弾より強い見た目、威力、当たり判定、寿命を設定する。
    bullet->SetScale({ hc.bulletScale,
        hc.bulletScale,
        hc.bulletScale });
    bullet->SetColor(hc.chargedBulletColor);
    bullet->SetDamage(hc.bulletDamage);
    bullet->SetCollisionRadius(hc.bulletCollisionRadius);
    bullet->SetMaxLifeTime(hc.bulletLifetimeSeconds);
    bullet->SetTranslate(position);
    bullet->SetVelocity(velocity);

    // 管理リストへ追加して発射エフェクトを再生する。
    boss.SpawnAttackBullet(std::move(bullet));

    EffectManager::GetInstance()->PlayEffect(
        "WormShotFlash",
        position);
}

// 頭部の攻撃演出に使う色を返す。
Vector4 FearWormHeadChargeState::HeadAttackColor(const Vector4& baseColor) const
{
    const auto& hc = BossConfigLoader::Get().fearWorm.attacks.headCharge;
    Vector4 color = baseColor;
    if (isActive_) {
        color = hc.chargingHeadColor;
    }

    if (isFiring_) {
        color = hc.firingHeadColor;
    }
    return color;
}

// 頭部チャージパルスを適用する。
float FearWormHeadChargeState::ApplyHeadChargePulse(float basePulse) const
{
    float pulse = basePulse;
    if (isActive_) {
        const auto& hc = BossConfigLoader::Get().fearWorm.attacks.headCharge;
        pulse += hc.chargePulseAdd;
        pulse += std::sin(elapsedSeconds_ * hc.chargePulseFrequency) * hc.chargePulseAmplitude;
    }
    return pulse;
}
