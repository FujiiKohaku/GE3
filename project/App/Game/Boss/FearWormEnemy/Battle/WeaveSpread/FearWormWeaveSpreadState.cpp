#include "FearWormWeaveSpreadState.h"
#include "App/Game/Boss/Common/BossSettingsConfig.h"
#include "../FearWormBattleState.h"
#include "../../FearWormEnemy.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/3D/Object3d.h"
#include <cmath>
#include "../State/FearWormTiming.h"
#include <algorithm>

// フィアワームジグザグ拡散の状態を初期状態に戻す。
void FearWormWeaveSpreadState::Reset()
{
    isFinished_ = false;
    elapsedSeconds_ = 0.0f;
    fireElapsedSeconds_ = 0.0f;
}

// フィアワームジグザグ拡散の状態に入るときの処理を行う。
void FearWormWeaveSpreadState::Enter(FearWormBattleState& battle, FearWormEnemy&)
{
    Reset();
    battle.movementPattern_ = FearWormBattleState::MovementPattern::Weave;
}

// フィアワームジグザグ拡散の状態を更新する。
void FearWormWeaveSpreadState::Update(FearWormBattleState& battle, FearWormEnemy& boss)
{
    const float actionDeltaSeconds = TimeManager::GetInstance()->GetDeltaTime() * boss.GetAttackMovementSpeedRate();
    elapsedSeconds_ += actionDeltaSeconds;
    const FearWormMovementContext context = battle.CreateMovementContext(boss);
    battle.UpdateBattleMovement(boss, CalculateTarget(context));
    if (battle.CanFire(boss)) {
        const int32_t shotCount = FearWormTiming::AdvanceInterval(fireElapsedSeconds_,
            GetBossSettingsConfig().fearWorm.core.normalFireIntervalSeconds, TimeManager::GetInstance()->GetDeltaTime(), 3);
        for (int32_t shotIndex = 0; shotIndex < shotCount; shotIndex++) {
            const int32_t segmentIndex = battle.SelectFiringSegment(boss);
            if (segmentIndex >= 0) {
                const Vector3 position = boss.GetAttackSegmentPosition(segmentIndex);
                FireSpreadBullets(battle, boss, position, NormalizeSafe(boss.GetAttackTargetPosition() - position));
            }
        }
    }
    isFinished_ = elapsedSeconds_ >= battle.movementPatternDuration_;
}

// フィアワームジグザグ拡散の状態を抜けるときの処理を行う。
void FearWormWeaveSpreadState::Exit(FearWormBattleState&, FearWormEnemy&)
{
    elapsedSeconds_ = 0.0f;
    fireElapsedSeconds_ = 0.0f;
}

// 拡散弾を発射する。
void FearWormWeaveSpreadState::FireSpreadBullets(FearWormBattleState& battle, FearWormEnemy& boss, const Vector3& position,
    const Vector3& direction)
{
    Vector3 referenceUp = { 0.0f, 1.0f, 0.0f };
    if (std::abs(direction.y) > 0.99f) {
        referenceUp = { 0.0f, 0.0f, 1.0f };
    }
    const Vector3 right = NormalizeSafe(Cross(referenceUp, direction));
    const float spreadAngle = GetBossSettingsConfig().fearWorm.attacks.weaveSpread.spreadAngleRadians;
    for (int32_t shotIndex = -1; shotIndex <= 1; shotIndex++) {
        const float angle = static_cast<float>(shotIndex) * spreadAngle;
        const Vector3 shotDirection = NormalizeSafe(direction * std::cos(angle) + right * std::sin(angle));
        battle.FireDirectionalBullet(boss, position, shotDirection, false);
    }
    EffectManager::GetInstance()->PlayEffect("WormShotFlash", position);
}

// 対象を計算する。
Vector3 FearWormWeaveSpreadState::CalculateTarget(const FearWormMovementContext& context)
{
    const auto& ws = GetBossSettingsConfig().fearWorm.attacks.weaveSpread;
    Vector3 result = context.playerPosition;

    // 横方向と縦方向で異なる周期を使い、波打つ軌道を作る。
    float waveAngle = context.orbitAngle * ws.angleRate;

    result.x += std::sin(waveAngle) * ws.width;
    result.y += ws.height + std::sin(waveAngle * kWeaveVerticalFrequency) * ws.verticalAmplitude;
    result.z += context.forwardOffset + std::cos(waveAngle) * kWeaveDepthAmplitude;

    return result;
}
