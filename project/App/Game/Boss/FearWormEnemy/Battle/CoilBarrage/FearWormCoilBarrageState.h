#pragma once

#include "../State/FearWormBattleAction.h"
#include "../Movement/FearWormMovement.h"
#include "Engine/Math/MathStruct.h"
#include <cstdint>

class FearWormCoilBarrageState final : public FearWormBattleAction {
public:
    // 対象を計算する。
    static Vector3 CalculateTarget(const FearWormMovementContext& context, float elapsedSeconds);
    // 隊形ブレンドを計算する。
    static float CalculateFormationBlend(float elapsedSeconds);
    // 発射の状態かを返す。
    static bool IsFiring(float elapsedSeconds);
    // 区間の位置を計算する。
    static Vector3 CalculateSegmentPosition(const Vector3& headPosition, float orbitAngle,
        int32_t segmentOrder, float segmentSpacing);
    // 隊形の位置を計算する。
    static Vector3 CalculateFormationPosition(const Vector3& headPosition, float orbitAngle,
        int32_t segmentOrder, float segmentSpacing, const Vector3& followPosition, float elapsedSeconds);
    // 隊形の位置を計算する。
    Vector3 CalculateFormationPosition(const Vector3& headPosition, float orbitAngle,
        int32_t segmentOrder, float segmentSpacing, const Vector3& followPosition) const;
    // 隊形の位置を計算する。
    Vector3 CalculateFormationPosition(const FearWormFormationContext& context,
        const Vector3& followPosition, float formationBlend) const override;
    // フィアワームとぐろ弾幕の状態を初期状態に戻す。
    void Reset();
    // フィアワームとぐろ弾幕の状態に入るときの処理を行う。
    void Enter(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームとぐろ弾幕の状態を更新する。
    void Update(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームとぐろ弾幕の状態を抜けるときの処理を行う。
    void Exit(FearWormBattleState& battle, FearWormEnemy& boss) override;

private:
    float elapsedSeconds_ = 0.0f;
    static constexpr float kCoilAngleRate = 2.35f;
    static constexpr float kCoilBaseRadius = 7.0f;
    static constexpr float kCoilHeight = 15.0f;
    static constexpr float kCoilSegmentAngleRadians = 0.65f;
    static constexpr float kCoilSegmentHeightRate = 0.46f;
    static constexpr float kCoilFormationDurationSeconds = 1.1f;
    static constexpr float kCoilAttackDurationSeconds = 2.4f;
    static constexpr float kCoilReleaseDurationSeconds = 0.8f;
    static constexpr float kCoilBarrageFireIntervalSeconds = 0.6f;
    static constexpr int32_t kCoilBarrageBulletCount = 3;
    static constexpr float kCoilBarrageSegmentAngleRadians = 0.17f;
    static constexpr float kCoilBarrageAngularSpeedRadiansPerSecond = 0.35f;
    static constexpr float kCoilBarrageSpreadRatio = 0.35f;

    // フィアワーム移動テストを実行する。
    friend bool RunFearWormMovementTests();
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();
    // フィアワーム戦闘行動テストを実行する。
    friend bool RunFearWormBattleActionTests();
    // 弾幕を発射する。
    void FireBarrage(FearWormBattleState& battle, FearWormEnemy& boss);
    float nextFireSeconds_ = 0.0f;
};
