#pragma once

class FearWormEnemy;
class FearWormEntryState;

// 登場内の各段階に共通する開始・更新・終了処理。
class FearWormEntryPhase {
public:
    // フィアワーム登場の段階のインスタンスを破棄する。
    virtual ~FearWormEntryPhase() = default;
    // この実装では開始を行わない。
    virtual void Enter(FearWormEntryState&, FearWormEnemy&) {}
    // フィアワーム登場の段階を更新する。
    virtual void Update(FearWormEntryState& entry, FearWormEnemy& boss) = 0;
    // この実装では終了を行わない。
    virtual void Exit(FearWormEntryState&, FearWormEnemy&) {}
};
