#pragma once

class FearWormEnemy;

// ボスの状態に共通する開始・更新・終了処理。
// 各状態はボスごとに所有し、必要な状態データも保持する。
class FearWormState {
public:
    // フィアワームの状態のインスタンスを破棄する。
    virtual ~FearWormState() = default;
    // この実装では開始を行わない。
    virtual void Enter(FearWormEnemy&) {}
    // フィアワームの状態を更新する。
    virtual void Update(FearWormEnemy& boss) = 0;
    // この実装では終了を行わない。
    virtual void Exit(FearWormEnemy&) {}
};
