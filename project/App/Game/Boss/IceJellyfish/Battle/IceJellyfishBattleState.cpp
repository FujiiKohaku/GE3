#include "IceJellyfishBattleState.h"
#include "../IceJellyfish.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include <algorithm>
#include <cmath>

namespace {
// 調整用の設定値。意味が異なる値は、数値が同じでも個別に保持する。
constexpr float kHoverHorizontalFrequency = 0.32f;
constexpr float kHoverHorizontalAmplitude = 8.0f;
constexpr float kHoverVerticalFrequency = 0.72f;
constexpr float kHoverVerticalAmplitude = 5.0f;
constexpr float kAttackArmThreshold = -0.72f;
constexpr float kAttackStartThreshold = -0.05f;
constexpr float kAttackIntervalSeconds = 2.0f; // 攻撃と攻撃の間のインターバル（秒）
}


// アイスジェリーフィッシュ戦闘の状態を初期状態に戻す。
void IceJellyfishBattleState::Reset()
{
    nextAttackIndex_ = 0;
    isPulseAttackArmed_ = false;
    attackIntervalRemainingSeconds_ = 0.0f;
    pulseBarrageAttack_.Reset();
    iceSpearAttack_.Reset();
    icePillarAttack_.Reset();
}

// アイスジェリーフィッシュ戦闘の状態を抜けるときの処理を行う。
void IceJellyfishBattleState::Exit(IceJellyfish&)
{
    Reset();
}

// アイスジェリーフィッシュ戦闘の状態を更新する。
void IceJellyfishBattleState::Update(IceJellyfish& boss)
{
    if (boss.player_ != nullptr) {
        const Vector3 playerPosition = boss.player_->GetTranslate();
        boss.bodyPosition_ = {
            boss.hoverCenterX_ + std::sin(boss.animationTime_ * kHoverHorizontalFrequency) * kHoverHorizontalAmplitude,
            boss.hoverCenterY_ + std::sin(boss.animationTime_ * kHoverVerticalFrequency) * kHoverVerticalAmplitude,
            playerPosition.z + boss.kHoverDistance
        };
    } else {
        boss.bodyPosition_ = boss.basePosition_;
    }

    boss.coreExposed_ = boss.AreAllTentaclesDestroyed();
    UpdateAttackSequence(boss, boss.animationTime_ * kHoverVerticalFrequency, TimeManager::GetInstance()->GetDeltaTime());
    boss.coreExposed_ = boss.AreAllTentaclesDestroyed();
}

// 攻撃シーケンスを更新する。
void IceJellyfishBattleState::UpdateAttackSequence(IceJellyfish& boss, float floatPhase, float deltaTimeSeconds)
{
    // 前の攻撃が継続中でも更新し、新たな攻撃の開始と両立させる。
    pulseBarrageAttack_.Update(boss, deltaTimeSeconds);
    iceSpearAttack_.Update(boss, deltaTimeSeconds);
    icePillarAttack_.Update(boss, deltaTimeSeconds);
    if (attackIntervalRemainingSeconds_ > 0.0f) {
        attackIntervalRemainingSeconds_ = (std::max)(0.0f, attackIntervalRemainingSeconds_ - deltaTimeSeconds);
        return;
    }
    const float pulse = std::sin(floatPhase);
    if (pulse <= kAttackArmThreshold) {
        isPulseAttackArmed_ = true;
    }
    if (!isPulseAttackArmed_ || pulse < kAttackStartThreshold) {
        return;
    }

    switch (nextAttackIndex_) {
    case 0: pulseBarrageAttack_.Start(); break;
    case 1: iceSpearAttack_.Start(boss); break;
    case 2: icePillarAttack_.Start(boss); break;
    }
    nextAttackIndex_ = (nextAttackIndex_ + 1) % 3;
    isPulseAttackArmed_ = false;
    attackIntervalRemainingSeconds_ = kAttackIntervalSeconds;
}

// 氷の槍エミッターの状態かを返す。
bool IceJellyfishBattleState::IsIceSpearEmitter(const IceJellyfish& boss, size_t tentacle, size_t segment) const
{
    return iceSpearAttack_.IsEmitter(boss, tentacle, segment);
}

// 氷の槍触手選択中の状態かを返す。
bool IceJellyfishBattleState::IsIceSpearTentacleSelected(size_t tentacle) const
{
    return iceSpearAttack_.IsTentacleSelected(tentacle);
}

// 氷の槍照準の対象を返す。
Vector3 IceJellyfishBattleState::GetIceSpearAimTarget(size_t tentacle) const
{
    return iceSpearAttack_.GetAimTarget(tentacle);
}

// 氷柱触手の状態かを返す。
bool IceJellyfishBattleState::IsIcePillarTentacle(size_t tentacle) const
{
    return icePillarAttack_.IsTentacleSelected(tentacle);
}

// 氷柱チャージを返す。
float IceJellyfishBattleState::GetIcePillarCharge() const
{
    return icePillarAttack_.GetCharge();
}

// 氷柱モデルの倍率の重みを返す。
float IceJellyfishBattleState::GetIcePillarModelScaleWeight() const
{
    return icePillarAttack_.GetModelScaleWeight();
}

// 攻撃触手の方向を適用する。
Vector3 IceJellyfishBattleState::ApplyAttackTentacleDirection(const IceJellyfish& boss,
    const IceJellyfishAttackMotionContext& context, const Vector3& direction) const
{
    const Vector3 spearDirection = iceSpearAttack_.ApplyTentacleDirection(boss, context, direction);
    return icePillarAttack_.ApplyTentacleDirection(boss, context, spearDirection);
}

// 攻撃触手の色を適用する。
Vector4 IceJellyfishBattleState::ApplyAttackTentacleColor(const IceJellyfish& boss,
    const IceJellyfishAttackMotionContext& context, const Vector4& baseColor) const
{
    Vector4 color = baseColor;
    if (iceSpearAttack_.TryApplyTentacleColor(boss, context, baseColor, color)) {
        return color;
    }
    return icePillarAttack_.ApplyTentacleColor(context, baseColor);
}
