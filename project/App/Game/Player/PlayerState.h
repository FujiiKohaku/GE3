#pragma once

#include "Engine/math/MathStruct.h"

// PlayerDeadState
// 死亡時の姿勢と速度を基に、機体の降下・爆発を管理する。
class PlayerDeadState {
public:
    void Enter(const EulerTransform& transform, const Vector3& flightVelocityPerFrame);
    // 前進の勢いを落としながら降下し、機首を滑らかに下げる。
    void UpdateAnimation(EulerTransform& transform, float deltaTimeSeconds);
    // 爆発を再生を試みる。
    bool TryPlayExplosion(const Vector3& position);
    // 落下中かを返す。
    bool IsFalling() const { return phase_ == Phase::Falling; }
    // 爆発の準備ができているかを返す。
    bool IsExplosionReady() const { return !IsFalling(); }
    // 落下中は機体を表示し、爆発へ進める状態になったら非表示にする。
    bool ShouldDraw() const { return IsFalling(); }
    float GetFallProgress() const;

private:
    float deathTimerSeconds_ = 0.0f;
    float initialPitchRadians_ = 0.0f;
    Vector3 forwardVelocityPerSecond_ {};
    enum class Phase { Falling, ReadyToExplode, Exploded };
    Phase phase_ = Phase::Falling;
};
