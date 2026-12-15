#include "FearWormOrbitShotState.h"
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

// フィアワーム周回射撃の状態を初期状態に戻す。
void FearWormOrbitShotState::Reset()
{
    isFinished_ = false;
    elapsedSeconds_ = 0.0f;
    fireElapsedSeconds_ = 0.0f;
}

// フィアワーム周回射撃の状態に入るときの処理を行う。
void FearWormOrbitShotState::Enter(FearWormBattleState& battle, FearWormEnemy&)
{
    Reset();
    battle.movementPattern_ = FearWormBattleState::MovementPattern::Orbit;
}

// フィアワーム周回射撃の状態を更新する。
void FearWormOrbitShotState::Update(FearWormBattleState& battle, FearWormEnemy& boss)
{
    const float actionDeltaSeconds = TimeManager::GetInstance()->GetDeltaTime() * boss.GetAttackMovementSpeedRate();
    elapsedSeconds_ += actionDeltaSeconds;
    const FearWormMovementContext context = battle.CreateMovementContext(boss);
    battle.UpdateBattleMovement(boss, FearWormMovement::CalculateOrbitTarget(context));
    if (battle.CanFire(boss)) {
        const int32_t shotCount = FearWormTiming::AdvanceInterval(fireElapsedSeconds_,
            GetBossSettingsConfig().fearWorm.core.normalFireIntervalSeconds, TimeManager::GetInstance()->GetDeltaTime(), 3);
        for (int32_t shotIndex = 0; shotIndex < shotCount; shotIndex++) {
            const int32_t segmentIndex = battle.SelectFiringSegment(boss);
            if (segmentIndex >= 0) {
                battle.FireBullet(boss, boss.GetAttackSegmentPosition(segmentIndex));
            }
        }
    }
    isFinished_ = elapsedSeconds_ >= battle.movementPatternDuration_;
}

// フィアワーム周回射撃の状態を抜けるときの処理を行う。
void FearWormOrbitShotState::Exit(FearWormBattleState&, FearWormEnemy&)
{
    elapsedSeconds_ = 0.0f;
    fireElapsedSeconds_ = 0.0f;
}
