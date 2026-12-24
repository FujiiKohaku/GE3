#include "FearWormLineMissileState.h"
#include "App/Game/Config/BossConfigLoader.h"
#include "../FearWormBattleState.h"
#include "../../FearWormEnemy.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/3D/Object3d.h"
#include "App/Game/Enemy/Bullet/Types/TrackingEnemyBullet.h"
#include <memory>
#include <utility>
#include <cmath>
#include <algorithm>

// フィアワーム線ミサイルの状態を初期状態に戻す。
void FearWormLineMissileState::Reset(size_t segmentCount)
{
    isFinished_ = false;
    formationElapsedSeconds_ = 0.0f;
    phase_ = Phase::Formation;
    phaseTimerSeconds_ = 0.0f;
    shotCount_ = 0;
    targetIndices_.clear();
    targetIndices_.reserve(segmentCount);
}

// フィアワーム線ミサイルの状態に入るときの処理を行う。
void FearWormLineMissileState::Enter(FearWormBattleState& battle, FearWormEnemy& boss)
{
    Reset(boss.GetAttackSegmentCount());
    battle.movementPattern_ = FearWormBattleState::MovementPattern::Line;
}

// フィアワーム線ミサイルの状態を更新する。
void FearWormLineMissileState::Update(FearWormBattleState& battle, FearWormEnemy& boss)
{
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    const FearWormMovementContext context = battle.CreateMovementContext(boss);
    battle.UpdateBattleMovement(boss, CalculateTarget(context));
    phaseTimerSeconds_ += deltaTimeSeconds;
    const auto& lm = BossConfigLoader::Get().fearWorm.attacks.lineMissile;
    switch (phase_) {
    case Phase::Formation:
        if (phaseTimerSeconds_ >= lm.aimWaitDurationSeconds) {
            for (size_t index = 0; index < boss.GetAttackSegmentCount(); index++) {
                if (boss.IsAttackSegmentAlive(index)) {
                    targetIndices_.push_back(index);
                }
            }
            phase_ = Phase::Fire;
            phaseTimerSeconds_ = lm.fireIntervalSeconds;
        }
        break;
    case Phase::Fire:
        if (shotCount_ >= static_cast<int32_t>(targetIndices_.size())) {
            phase_ = Phase::Recovery;
            phaseTimerSeconds_ = 0.0f;
            break;
        }
        if (deltaTimeSeconds > 0.0f && phaseTimerSeconds_ >= lm.fireIntervalSeconds) {
            phaseTimerSeconds_ = std::fmod(phaseTimerSeconds_, lm.fireIntervalSeconds);
            const size_t segmentIndex = targetIndices_[shotCount_];
            if (battle.CanFire(boss) && segmentIndex < boss.GetAttackSegmentCount()
                && boss.IsAttackSegmentAlive(segmentIndex)) {
                FireSingleMissile(battle, boss, segmentIndex);
            }
            shotCount_++;
        }
        break;
    case Phase::Recovery:
        isFinished_ = phaseTimerSeconds_ >= lm.postFireCooldownSeconds;
        break;
    }
}

// フィアワーム線ミサイルの状態を抜けるときの処理を行う。
void FearWormLineMissileState::Exit(FearWormBattleState&, FearWormEnemy&)
{
    targetIndices_.clear();
    shotCount_ = 0;
    phaseTimerSeconds_ = 0.0f;
    formationElapsedSeconds_ = 0.0f;
}

// 単発ミサイルを発射する。
void FearWormLineMissileState::FireSingleMissile(FearWormBattleState& battle, FearWormEnemy& boss, size_t segmentIndex)
{
    if (!boss.HasAttackTarget() || battle.GetBulletModel() == nullptr) {
        return;
    }

    std::unique_ptr<TrackingEnemyBullet> bullet = std::make_unique<TrackingEnemyBullet>();
    bullet->Initialize(battle.GetBulletModel());
    boss.SetMissileTarget(*bullet);

    // 発射座標を設定
    bullet->SetTranslate(boss.GetAttackSegmentPosition(segmentIndex));

    // 発射エフェクトの再生
    EffectManager::GetInstance()->PlayEffect("WormShotFlash", boss.GetAttackSegmentPosition(segmentIndex));

    // ボスの弾リストに追加
    boss.SpawnAttackBullet(std::move(bullet));
}

// 対象を計算する。
Vector3 FearWormLineMissileState::CalculateTarget(const FearWormMovementContext& context)
{
    const auto& lm = BossConfigLoader::Get().fearWorm.attacks.lineMissile;
    Vector3 result = context.playerPosition;
    result.x += lm.targetOffsetX;
    result.y += lm.attackHeight;
    result.z += context.forwardOffset + lm.targetForwardOffset;
    return result;
}

// 隊形ブレンドを計算する。
float FearWormLineMissileState::CalculateFormationBlend(float transitionSeconds)
{
    return (std::min)(transitionSeconds / BossConfigLoader::Get().fearWorm.attacks.lineMissile.formationDurationSeconds, 1.0f);
}

// 隊形の位置を計算する。
Vector3 FearWormLineMissileState::CalculateFormationPosition(const Vector3& headPosition,
    int32_t segmentOrder, float segmentSpacing, float movementElapsedSeconds,
    const Vector3& followPosition, float formationBlend)
{
    const auto& lm = BossConfigLoader::Get().fearWorm.attacks.lineMissile;
    // ミサイル攻撃時の横並びと揺れを、共通の追従位置へ合成する。
    Vector3 posLine = {
        headPosition.x - (segmentSpacing * static_cast<float>(segmentOrder)),
        headPosition.y + std::sin(movementElapsedSeconds * lm.formationWaveFrequency + static_cast<float>(segmentOrder) * lm.formationVerticalPhaseStepRadians) * lm.formationWaveScaleY,
        headPosition.z + std::cos(movementElapsedSeconds * (lm.formationWaveFrequency * lm.formationDepthFrequencyRate) + static_cast<float>(segmentOrder) * lm.formationDepthPhaseStepRadians) * lm.formationWaveScaleZ
    };

    // 補間率0では、通常の追従位置を維持する。
    return Lerp(followPosition, posLine, formationBlend);
}

// 隊形を更新する。
void FearWormLineMissileState::UpdateFormation(float deltaTimeSeconds)
{
    formationElapsedSeconds_ += deltaTimeSeconds;
}

// 隊形ブレンドを返す。
float FearWormLineMissileState::GetFormationBlend() const
{
    return CalculateFormationBlend(formationElapsedSeconds_);
}

// 隊形の位置を計算する。
Vector3 FearWormLineMissileState::CalculateFormationPosition(const FearWormFormationContext& context,
    const Vector3& followPosition, float formationBlend) const
{
    return CalculateFormationPosition(context.headPosition, context.segmentOrder,
        context.segmentSpacing, context.movementElapsedSeconds, followPosition, formationBlend);
}
