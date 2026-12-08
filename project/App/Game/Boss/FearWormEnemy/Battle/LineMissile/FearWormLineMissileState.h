#pragma once

#include "../State/FearWormBattleAction.h"
#include "../Movement/FearWormMovement.h"
#include "Engine/Math/MathStruct.h"
#include <cstdint>
#include <cstddef>
#include <vector>

class FearWormLineMissileState final : public FearWormBattleAction {
public:
    // 対象を計算する。
    static Vector3 CalculateTarget(const FearWormMovementContext& context);
    // 隊形ブレンドを計算する。
    static float CalculateFormationBlend(float transitionSeconds);
    // 隊形の位置を計算する。
    static Vector3 CalculateFormationPosition(const Vector3& headPosition, int32_t segmentOrder,
        float segmentSpacing, float movementElapsedSeconds, const Vector3& followPosition, float formationBlend);
    // 隊形を更新する。
    void UpdateFormation(float deltaTimeSeconds) override;
    // 隊形ブレンドを返す。
    float GetFormationBlend() const override;
    // 隊形の位置を計算する。
    Vector3 CalculateFormationPosition(const FearWormFormationContext& context,
        const Vector3& followPosition, float formationBlend) const override;
    // フィアワーム線ミサイルの状態を初期状態に戻す。
    void Reset(size_t segmentCount);
    // フィアワーム線ミサイルの状態に入るときの処理を行う。
    void Enter(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワーム線ミサイルの状態を更新する。
    void Update(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワーム線ミサイルの状態を抜けるときの処理を行う。
    void Exit(FearWormBattleState& battle, FearWormEnemy& boss) override;

private:
    static constexpr float kTargetOffsetX = 20.0f;
    static constexpr float kMissileAttackHeight = 15.0f;
    static constexpr float kTargetForwardOffset = 75.0f;
    static constexpr float kFormationDurationSeconds = 1.0f;
    static constexpr float kFormationWaveScaleY = 3.2f;
    static constexpr float kFormationWaveScaleZ = 2.0f;
    static constexpr float kFormationWaveFrequency = 4.2f;
    static constexpr float kFormationDepthFrequencyRate = 0.8f;
    static constexpr float kFormationVerticalPhaseStepRadians = 0.8f;
    static constexpr float kFormationDepthPhaseStepRadians = 0.6f;
    static constexpr float kMissileAimWaitDurationSeconds = 2.0f;   // 整列完了（前準備）を待つ時間（秒）
    static constexpr float kMissileFireIntervalSeconds = 0.45f;    // ミサイルの発射間隔（秒）
    static constexpr float kMissilePostFireCooldownSeconds = 1.8f; // 撃ち終わった後の隙（秒）

    // フィアワーム移動テストを実行する。
    friend bool RunFearWormMovementTests();
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();
    // フィアワーム戦闘行動テストを実行する。
    friend bool RunFearWormBattleActionTests();
    // 単発ミサイルを発射する。
    void FireSingleMissile(FearWormBattleState& battle, FearWormEnemy& boss, size_t segmentIndex);
    enum class Phase { Formation, Fire, Recovery };
    Phase phase_ = Phase::Formation;
    float phaseTimerSeconds_ = 0.0f;
    float formationElapsedSeconds_ = 0.0f;
    int32_t shotCount_ = 0;
    std::vector<size_t> targetIndices_;
};
