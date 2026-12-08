#pragma once

#include "../State/FearWormBattleAction.h"
#include "../Movement/FearWormMovement.h"
#include "Engine/Math/MathStruct.h"
#include <cstdint>

class FearWormSpiralBarrageState final : public FearWormBattleAction {
public:
    // 対象を計算する。
    static Vector3 CalculateTarget(const FearWormMovementContext& context,
        float elapsedSeconds, float spiralAngleRadians);
    // フィアワームらせん弾幕の状態を初期状態に戻す。
    void Reset();
    // フィアワームらせん弾幕の状態に入るときの処理を行う。
    void Enter(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームらせん弾幕の状態を更新する。
    void Update(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームらせん弾幕の状態を抜けるときの処理を行う。
    void Exit(FearWormBattleState& battle, FearWormEnemy& boss) override;

private:
    static constexpr float kThreatDurationSeconds = 2.0f;
    static constexpr float kSpiralDurationSeconds = 5.0f;
    static constexpr float kForwardOffsetAdd = 50.0f;
    static constexpr float kHeight = 7.0f;
    static constexpr float kMaximumRadius = 25.0f;
    static constexpr float kMinimumHeight = 1.5f;
    static constexpr float kFireIntervalSeconds = 0.10f;
    static constexpr int32_t kMaxShotsPerUpdate = 3;
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();
    // フィアワーム戦闘行動テストを実行する。
    friend bool RunFearWormBattleActionTests();
    // 弾幕を発射する。
    void FireBarrage(FearWormBattleState& battle, FearWormEnemy& boss);
    float elapsedSeconds_ = 0.0f;
    float spiralAngle_ = 0.0f;
    float barrageAngle_ = 0.0f;
    float fireElapsedSeconds_ = 0.0f;
};
