#pragma once

#include "../State/FearWormBattleAction.h"
#include "Engine/Math/MathStruct.h"
#include <cstdint>

class FearWormHeadChargeState final : public FearWormBattleAction {
public:
    // フィアワーム頭部チャージの状態を初期状態に戻す。
    void Reset();
    // 照準頭部が必要かを返す。
    bool ShouldAimHead(const FearWormEnemy&) const override { return isActive_; }
    // 頭部の攻撃演出に使う色を返す。
    Vector4 HeadAttackColor(const Vector4& baseColor) const override;
    // 頭部チャージパルスを適用する。
    float ApplyHeadChargePulse(float basePulse) const override;
    // フィアワーム頭部チャージの状態に入るときの処理を行う。
    void Enter(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワーム頭部チャージの状態を更新する。
    void Update(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワーム頭部チャージの状態を抜けるときの処理を行う。
    void Exit(FearWormBattleState& battle, FearWormEnemy& boss) override;

private:
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();
    // フィアワーム戦闘行動テストを実行する。
    friend bool RunFearWormBattleActionTests();
    // 頭部照準の方向を更新する。
    void UpdateHeadAimDirection(FearWormBattleState& battle, FearWormEnemy& boss);
    // チャージ済み弾を発射する。
    void FireChargedBullet(FearWormBattleState& battle, FearWormEnemy& boss);
    int32_t shotCount_ = 0;
    float elapsedSeconds_ = 0.0f;
    float shotTimerSeconds_ = 0.0f;
    float effectTimerSeconds_ = 0.0f;
    bool isActive_ = false;
    bool isFiring_ = false;
};
