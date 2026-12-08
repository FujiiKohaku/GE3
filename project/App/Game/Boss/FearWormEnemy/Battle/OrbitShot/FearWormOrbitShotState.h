#pragma once

#include "../State/FearWormBattleAction.h"
#include "Engine/Math/MathStruct.h"
#include <cstdint>

class FearWormOrbitShotState final : public FearWormBattleAction {
public:
    // フィアワーム周回射撃の状態を初期状態に戻す。
    void Reset();
    // フィアワーム周回射撃の状態に入るときの処理を行う。
    void Enter(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワーム周回射撃の状態を更新する。
    void Update(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワーム周回射撃の状態を抜けるときの処理を行う。
    void Exit(FearWormBattleState& battle, FearWormEnemy& boss) override;

private:
    float elapsedSeconds_ = 0.0f;
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();
    // フィアワーム戦闘行動テストを実行する。
    friend bool RunFearWormBattleActionTests();
    float fireElapsedSeconds_ = 0.0f;
};
