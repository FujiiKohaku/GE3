#pragma once
#include "Engine/Effect/EffectManager.h"
#include "Engine/math/MathStruct.h"

// エフェクトは機体の最新の姿勢を参照し、熱量の表示状態だけを保持する。
class PlayerEffect {
public:
    explicit PlayerEffect(const EulerTransform& transform) : transform_(transform) {}
    ~PlayerEffect();
    PlayerEffect(const PlayerEffect&) = delete;
    PlayerEffect& operator=(const PlayerEffect&) = delete;

    void StartEngineEffects();
    // エンジンエフェクトの方向を更新する。
    void UpdateEngineEffectDirection();
    // エンジンエフェクトを更新する。
    void UpdateEngineEffects();
    // エンジンエフェクトを停止する。
    void StopEngineEffects();
    // エンジン・熱量エフェクトを停止し、表示状態を初期化する。
    void Reset();
    // 武器熱量エフェクトを更新する。
    Vector3 UpdateWeaponHeatEffects(float deltaTimeSeconds, bool isPlayerActive, bool isWeaponOverheated, float weaponHeatRatio);
    // 武器熱量エフェクトを初期状態に戻す。
    void ResetWeaponHeatEffects();

private:
    const EulerTransform& transform_;
    // エンジン排気の位置を返す。
    Vector3 GetEngineExhaustPosition() const;
    // エンジン排気の方向を返す。
    Vector3 GetEngineExhaustDirection() const;
    EffectHandle jetHandle_ = kInvalidEffectHandle;
    EffectHandle jetSparkHandle_ = kInvalidEffectHandle;
    // 武器熱量蒸気を停止する。
    void StopWeaponHeatSteam();
    EffectHandle weaponHeatSteamHandle_ = kInvalidEffectHandle;
    bool wasWeaponOverheated_ = false;
    float weaponHeatEdgeIntensity_ = 0.0f;
    float weaponOverheatFlashRemainingSeconds_ = 0.0f;
    float weaponRecoveryFlashRemainingSeconds_ = 0.0f;
};
