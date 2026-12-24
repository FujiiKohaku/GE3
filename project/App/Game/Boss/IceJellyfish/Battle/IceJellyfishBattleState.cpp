#include "IceJellyfishBattleState.h"
#include "../IceJellyfish.h"
#include "App/Game/Config/BossConfigLoader.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kAttackArmThreshold = -0.72f;
constexpr float kAttackStartThreshold = -0.05f;
constexpr int32_t kAttackPatternCount = 3;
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
    const auto& ijCore = BossConfigLoader::Get().iceJellyfish.core;
    if (boss.player_ != nullptr) {
        const Vector3 playerPosition = boss.player_->GetTranslate();
        boss.bodyPosition_ = {
            boss.hoverCenterX_ + std::sin(boss.animationTime_ * ijCore.hoverHorizontalFrequency) * ijCore.hoverHorizontalAmplitude,
            boss.hoverCenterY_ + std::sin(boss.animationTime_ * ijCore.hoverVerticalFrequency) * ijCore.hoverVerticalAmplitude,
            playerPosition.z + ijCore.hoverDistance
        };
    } else {
        boss.bodyPosition_ = boss.basePosition_;
    }

    boss.coreExposed_ = boss.AreAllTentaclesDestroyed();
    UpdateAttackSequence(boss, boss.animationTime_ * ijCore.hoverVerticalFrequency, TimeManager::GetInstance()->GetDeltaTime());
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
    nextAttackIndex_ = (nextAttackIndex_ + 1) % kAttackPatternCount;
    isPulseAttackArmed_ = false;
    attackIntervalRemainingSeconds_ = BossConfigLoader::Get().iceJellyfish.core.attackIntervalSeconds;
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
