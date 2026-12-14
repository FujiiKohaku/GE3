#pragma once

#include "../State/FearWormBattleAction.h"
#include "../Movement/FearWormMovement.h"
#include "Engine/Math/MathStruct.h"
#include <cstdint>

class FearWormWeaveSpreadState final : public FearWormBattleAction {
public:
    // 対象を計算する。
    static Vector3 CalculateTarget(const FearWormMovementContext& context);
    // フィアワームジグザグ拡散の状態を初期状態に戻す。
    void Reset();
    // フィアワームジグザグ拡散の状態に入るときの処理を行う。
    void Enter(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームジグザグ拡散の状態を更新する。
    void Update(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームジグザグ拡散の状態を抜けるときの処理を行う。
    void Exit(FearWormBattleState& battle, FearWormEnemy& boss) override;

private:
    float elapsedSeconds_ = 0.0f;
    static constexpr float kWeaveAngleRate = 1.35f;
    static constexpr float kWeaveWidth = 13.0f;
    static constexpr float kWeaveHeight = 7.0f;
    static constexpr float kWeaveVerticalFrequency = 2.0f;
    static constexpr float kWeaveVerticalAmplitude = 9.0f;
    static constexpr float kWeaveDepthAmplitude = 2.5f;
    static constexpr float kNormalSpreadAngleRadians = 0.14f;

    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();
    // フィアワーム戦闘行動テストを実行する。
    friend bool RunFearWormBattleActionTests();
    // 拡散弾を発射する。
    void FireSpreadBullets(FearWormBattleState& battle, FearWormEnemy& boss,
        const Vector3& position, const Vector3& direction);
    float fireElapsedSeconds_ = 0.0f;
};
