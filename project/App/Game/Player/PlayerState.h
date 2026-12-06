#pragma once

#include "Engine/math/MathStruct.h"

class Player;

// PlayerEntryState
// Player固有の登場演出はまだないため、待ち時間を加えず戦闘へ進む。
class PlayerEntryState {
public:
    void Update(Player& player);
};

// PlayerBattleState
// 通常操作中の照準・移動・射撃の更新順序を管理する。
class PlayerBattleState {
public:
    void Update(Player& player);
};

// PlayerDeadState
// 死亡開始時の操作解除と、機体の降下・爆発を管理する。
class PlayerDeadState {
public:
    void Enter(Player& player);
    void Update(Player& player);
    void UpdateAnimation(EulerTransform& transform, float deltaTimeSeconds);
    bool TryPlayExplosion(const Vector3& position);
    bool IsExplosionReady() const { return isExplosionReady_; }
    // 落下中は機体を表示し、爆発へ進める状態になったら非表示にする。
    bool ShouldDraw() const { return !isExplosionReady_; }

private:
    float deathTimerSeconds_ = 0.0f;
    float initialPitchRadians_ = 0.0f;
    Vector3 forwardVelocityPerSecond_ {};
    bool isExplosionReady_ = false;
    bool hasPlayedExplosion_ = false;
    static constexpr float kDeathFallDurationSeconds = 1.2f;
};
