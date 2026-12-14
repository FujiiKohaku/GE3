#pragma once

#include "../State/FearWormEntryPhase.h"

class FearWormWaitForBodyState final : public FearWormEntryPhase {
public:
    // フィアワーム待機用の胴体の状態を更新する。
    void Update(FearWormEntryState& entry, FearWormEnemy& boss) override;
};
