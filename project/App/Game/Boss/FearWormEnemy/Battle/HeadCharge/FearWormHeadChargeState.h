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
    static constexpr float kHeadChargeDurationSeconds = 0.95f;
    static constexpr float kHeadChargeShotIntervalSeconds = 0.22f;
    static constexpr float kHeadChargeEffectIntervalSeconds = 0.14f;
    static constexpr float kChargedBulletSpeed = 1.40f;
    static constexpr float kChargedBulletScale = 0.88f;
    static constexpr float kChargedBulletCollisionRadius = 2.75f;
    static constexpr int32_t kHeadChargeShotMax = 3;
    static constexpr int32_t kChargedBulletDamage = 3;
    static constexpr float kHeadAimFollowRate = 0.18f;
    static constexpr Vector4 kChargedBulletColor = { 1.0f, 0.0f, 0.0f, 1.0f };
    static constexpr float kChargedBulletLifeTimeSeconds = 20.0f;
    static constexpr Vector4 kChargingHeadColor = { 1.0f, 0.48f, 0.08f, 1.0f };
    static constexpr Vector4 kFiringHeadColor = { 1.0f, 0.08f, 0.02f, 1.0f };
    static constexpr float kChargePulseAdd = 0.12f;
    static constexpr float kChargePulseFrequency = 24.0f;
    static constexpr float kChargePulseAmplitude = 0.08f;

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
