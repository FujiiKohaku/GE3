#pragma once
#include "Engine/Math/MathStruct.h"
#include <cstdint>

class FearWormBattleState;
class FearWormEnemy;

struct FearWormFormationContext {
    Vector3 headPosition;
    float orbitAngleRadians;
    int32_t segmentOrder;
    float segmentSpacing;
    float movementElapsedSeconds;
};

// 移動と攻撃を一組として実行する、戦闘中の行動。
class FearWormBattleAction {
public:
    // フィアワーム戦闘行動のインスタンスを破棄する。
    virtual ~FearWormBattleAction() = default;
    // フィアワーム戦闘行動に入るときの処理を行う。
    virtual void Enter(FearWormBattleState& battle, FearWormEnemy& boss) = 0;
    // フィアワーム戦闘行動を更新する。
    virtual void Update(FearWormBattleState& battle, FearWormEnemy& boss) = 0;
    // フィアワーム戦闘行動を抜けるときの処理を行う。
    virtual void Exit(FearWormBattleState& battle, FearWormEnemy& boss) = 0;
    // 行動の切り替え後に1回更新し、胴体側からは結果だけを参照する。
    virtual void UpdateFormation(float) {}
    // 隊形ブレンドを返す。
    virtual float GetFormationBlend() const { return 0.0f; }
    // 隊形の位置を計算する。
    virtual Vector3 CalculateFormationPosition(const FearWormFormationContext&,
        const Vector3& followPosition, float) const { return followPosition; }
    // 行動固有の姿勢と見た目。通常行動では元の状態を維持する。
    virtual bool ShouldAimHead(const FearWormEnemy&) const { return false; }
    // 頭部の攻撃演出に使う色を返す。
    virtual Vector4 HeadAttackColor(const Vector4& baseColor) const { return baseColor; }
    // 頭部チャージパルスを適用する。
    virtual float ApplyHeadChargePulse(float basePulse) const { return basePulse; }
    // 完了したかを返す。
    bool IsFinished() const { return isFinished_; }

protected:
    bool isFinished_ = false;
};
