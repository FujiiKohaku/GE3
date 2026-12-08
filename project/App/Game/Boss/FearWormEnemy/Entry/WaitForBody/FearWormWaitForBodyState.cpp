#include "FearWormWaitForBodyState.h"
#include "../FearWormEntryState.h"
#include "../../FearWormEnemy.h"

// フィアワーム待機用の胴体の状態を更新する。
void FearWormWaitForBodyState::Update(FearWormEntryState& entry, FearWormEnemy& boss)
{
    entry.UpdateSegmentPositions(boss);
    if (entry.elapsedSeconds_ >= entry.durationSeconds_) {
        boss.ChangeState(FearWormEnemy::BossState::Battle);
    }
}
