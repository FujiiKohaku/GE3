#include "FearWormWaitForBodyState.h"
#include "../FearWormEntryState.h"
#include "../../FearWormEnemy.h"
#include "Engine/audio/SoundManager.h"

// フィアワーム待機用の胴体の状態を更新する。
void FearWormWaitForBodyState::Update(FearWormEntryState& entry, FearWormEnemy& boss)
{
    entry.UpdateSegmentPositions(boss);
    if (!entry.hasPlayedGearJoin_ && entry.GetGearJoinProgress() >= 1.0f) {
        entry.hasPlayedGearJoin_ = true;
        SoundManager::GetInstance()->Play("FearWormGearJoin");
    }
    if (entry.elapsedSeconds_ >= entry.durationSeconds_ + FearWormEntryState::kGearRevealSeconds) {
        boss.ChangeState(FearWormEnemy::BossState::Battle);
    }
}
