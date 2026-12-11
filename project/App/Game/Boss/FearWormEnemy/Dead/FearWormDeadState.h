#pragma once

#include "../State/FearWormState.h"
#include "Engine/Math/MathStruct.h"

// 静止、崩壊予兆、破片の飛散と余韻を順に進める。
class FearWormDeadState final : public FearWormState {
public:
    // フィアワーム撃破状態に入るときの処理を行う。
    void Enter(FearWormEnemy& boss) override;
    // フィアワーム撃破状態を更新する。
    void Update(FearWormEnemy& boss) override;
    // 撃破演出が終わったかを返す。
    bool IsDeathSequenceFinished() const { return isDeathSequenceFinished_; }
    // カメラ揺れの強度を返す。
    float GetCameraShakeStrength() const;

private:
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();

    static constexpr float kFreezeDurationSeconds = 0.18f;
    static constexpr float kBurstStartSeconds = 0.95f;
    static constexpr float kDeathDurationSeconds = 3.65f;
    static constexpr float kImpactShakeDurationSeconds = 0.12f;
    static constexpr float kShakeDecayDurationSeconds = 1.1f;
    static constexpr float kImpactShakeStrength = 0.035f;
    static constexpr float kAftershockShakeStrength = 0.024f;

    // フィアワーム撃破状態を連射する。
    void Burst(FearWormEnemy& boss);

    bool isDeathSequenceFinished_ = false;
    float elapsedSeconds_ = 0.0f;
    bool hasPlayedPrelude_ = false;
    bool hasBurst_ = false;
    Vector3 origin_ {};
    Vector3 rotationRadians_ {};
    float previousMovementOriginZ_ = 0.0f;
    bool hasPreviousMovementOrigin_ = false;
};
