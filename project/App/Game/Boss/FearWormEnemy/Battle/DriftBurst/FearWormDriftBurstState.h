#pragma once

#include "../State/FearWormBattleAction.h"
#include "Engine/Math/MathStruct.h"
#include <cstdint>

class FearWormDriftBurstState final : public FearWormBattleAction {
public:
    // フィアワームドリフト連射の状態を初期状態に戻す。
    void Reset();
    // フィアワームドリフト連射の状態に入るときの処理を行う。
    void Enter(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームドリフト連射の状態を更新する。
    void Update(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームドリフト連射の状態を抜けるときの処理を行う。
    void Exit(FearWormBattleState& battle, FearWormEnemy& boss) override;

private:
    float elapsedSeconds_ = 0.0f;
    static constexpr int32_t kNormalBurstShotCount = 3;
    static constexpr float kNormalBurstShotIntervalSeconds = 0.12f;

    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();
    // フィアワーム戦闘行動テストを実行する。
    friend bool RunFearWormBattleActionTests();
    float fireElapsedSeconds_ = 0.0f;
    int32_t segmentIndex_ = 0;
    int32_t shotsRemaining_ = 0;
    float shotTimerSeconds_ = 0.0f;
    Vector3 direction_ = { 0.0f, 0.0f, -1.0f };
};
