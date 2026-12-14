#pragma once

#include "Engine/math/MathStruct.h"

class Player;

// PlayerEntryState
// Player固有の登場演出はまだないため、待ち時間を加えず戦闘へ進む。
class PlayerEntryState {
public:
    // プレイヤー登場状態を更新する。
    void Update(Player& player);
};

// PlayerBattleState
// 通常操作中の照準・移動・射撃の更新順序を管理する。
class PlayerBattleState {
public:
    // プレイヤー戦闘の状態を更新する。
    void Update(Player& player);
};

// PlayerDeadState
// 死亡開始時の操作解除と、機体の降下・爆発を管理する。
class PlayerDeadState {
public:
    // プレイヤー撃破状態に入るときの処理を行う。
    void Enter(Player& player);
    // プレイヤー撃破状態を更新する。
    void Update(Player& player);
    // 前進の勢いを落としながら降下し、機首を滑らかに下げる。
    void UpdateAnimation(EulerTransform& transform, float deltaTimeSeconds);
    // 爆発を再生を試みる。
    bool TryPlayExplosion(const Vector3& position);
    // 爆発の準備ができているかを返す。
    bool IsExplosionReady() const { return isExplosionReady_; }
    // 落下中は機体を表示し、爆発へ進める状態になったら非表示にする。
    bool ShouldDraw() const { return !isExplosionReady_; }
    float GetFallProgress() const { return deathTimerSeconds_ / kDeathFallDurationSeconds; }

private:
    float deathTimerSeconds_ = 0.0f;
    float initialPitchRadians_ = 0.0f;
    Vector3 forwardVelocityPerSecond_ {};
    bool isExplosionReady_ = false;
    bool hasPlayedExplosion_ = false;
    static constexpr float kDeathFallDurationSeconds = 1.2f;
};
