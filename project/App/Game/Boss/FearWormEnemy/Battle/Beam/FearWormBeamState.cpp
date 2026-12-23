#include "FearWormBeamState.h"
#include "App/Game/Config/BossSettingsConfig.h"
#include "../FearWormBattleState.h"
#include "../../FearWormEnemy.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Math/Easing.h"
#include <algorithm>
#include <cmath>
#include "../State/FearWormTiming.h"

namespace {
constexpr float kBeamWaitDurationSeconds = 4.0f;
constexpr float kChargeAimFollowBlend = 0.08f;
constexpr float kChargeFlashIntervalStartSeconds = 0.22f;
constexpr float kChargeFlashIntervalShrinkSeconds = 0.13f;
constexpr float kBeamMaxLength = 400.0f;
constexpr float kBeamExtendSpeedPerSecond = 1000.0f;
constexpr float kBeamFireWidth = 3.5f;
constexpr float kFireAimFollowBlend = 0.015f;
constexpr float kFireShotEffectIntervalSeconds = 0.2f;
constexpr float kBeamFireDurationSeconds = 3.0f;
constexpr float kBeamFadeOutShrinkSpeedPerSecond = 8.0f;
constexpr float kFadeOutAimFollowBlend = 0.01f;
constexpr float kBeamFadeOutDurationSeconds = 0.5f;
}

// フィアワームビームの状態を初期化する。
void FearWormBeamState::Initialize()
{
    beam_.Initialize();
    Reset();
}

// フィアワームビームの状態を初期状態に戻す。
void FearWormBeamState::Reset()
{
    isFinished_ = false;
    phase_ = Phase::Wait;
    elapsedSeconds_ = 0.0f;
    effectTimerSeconds_ = 0.0f;
    pendingShotEffectCount_ = 0;
    hasCompletedIntimidation_ = false;
    didStartIntimidationThisFrame_ = false;
    beam_.Reset();
}

// フィアワームビームの状態に入るときの処理を行う。
void FearWormBeamState::Enter(FearWormBattleState& battle, FearWormEnemy& boss)
{
    Stop();
    isFinished_ = false;
    battle.movementPattern_ = FearWormBattleState::MovementPattern::Drift;
    if (!boss.HasAttackBodyParts() && !hasCompletedIntimidation_) {
        centeringOffset_ = boss.GetPosition() - CalculateIntimidationCenter(battle, boss);
        ChangePhase(battle, boss, Phase::Centering);
    }
}

// フィアワームビームの状態を更新する。
void FearWormBeamState::Update(FearWormBattleState& battle, FearWormEnemy& boss)
{
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    elapsedSeconds_ += deltaTimeSeconds;
    didStartIntimidationThisFrame_ = false;
    UpdateMovement(battle, boss);
    pendingShotEffectCount_ = 0;
    UpdatePhase(battle, boss, deltaTimeSeconds);
    // 照準と段階の更新後に姿勢を確定し、描画・判定・射撃演出で共有する。
    beam_.SetPose(battle.HeadMuzzlePosition(boss), battle.headAimDirection_);
    if (phase_ == Phase::Charge) {
        const float durationSeconds = GetBossSettingsConfig().fearWorm.attacks.beam.chargeDurationSeconds;
        const float strength = std::clamp(elapsedSeconds_ / durationSeconds, 0.0f, 1.0f);
        EffectManager::GetInstance()->RequestCombatLight(CombatLight::Beam, beam_.GetPosition(), strength);
    }
    if (phase_ == Phase::Fire) {
        boss.CheckAttackBeamCollision(beam_);
        EffectManager::GetInstance()->RequestCombatLight(CombatLight::Beam, beam_.GetPosition());
    } else {
        beam_.ClearHitState();
    }
    for (int32_t effectIndex = 0; effectIndex < pendingShotEffectCount_; effectIndex++) {
        EffectManager::GetInstance()->PlayEffect("WormShotFlash", beam_.GetPosition());
    }
    beam_.UpdateVisual(deltaTimeSeconds);
}

// 威嚇中心を計算する。
Vector3 FearWormBeamState::CalculateIntimidationCenter(const FearWormBattleState& battle, const FearWormEnemy& boss) const
{
    const FearWormMovementContext context = battle.CreateMovementContext(boss);
    return context.playerPosition + Vector3 { 0.0f, GetBossSettingsConfig().fearWorm.attacks.beam.centerHeightOffset, context.forwardOffset };
}

// 移動を更新する。
void FearWormBeamState::UpdateMovement(FearWormBattleState& battle, FearWormEnemy& boss)
{
    if (phase_ == Phase::Centering || phase_ == Phase::Intimidating) {
        Vector3 target = CalculateIntimidationCenter(battle, boss);
        if (phase_ == Phase::Centering) {
            const float progress = std::clamp(elapsedSeconds_ / GetBossSettingsConfig().fearWorm.attacks.beam.centeringDurationSeconds, 0.0f, 1.0f);
            const float blend = Easing::SmoothStep(progress);
            target = target + centeringOffset_ * (1.0f - blend);
        }
        battle.SetHeadPosition(boss, target);
        return;
    }

    const FearWormMovementContext context = battle.CreateMovementContext(boss);
    const Vector3 target = FearWormMovement::CalculateDriftTarget(context);
    if (!IsAiming()) {
        battle.UpdateBattleMovement(boss, target);
        return;
    }

    // チャージから消失まではX・Yを固定し、Z方向の追従だけを維持する。
    boss.FollowAttackDepth(target.z, boss.GetAttackMovementSpeedRate());
}

// フィアワームビームの状態を抜けるときの処理を行う。
void FearWormBeamState::Exit(FearWormBattleState&, FearWormEnemy&)
{
    Stop();
}

// 照準頭部が必要かを返す。
bool FearWormBeamState::ShouldAimHead(const FearWormEnemy& boss) const
{
    return !boss.HasAttackBodyParts() && IsAiming();
}

// フィアワームビームの状態を停止する。
void FearWormBeamState::Stop()
{
    phase_ = Phase::Wait;
    elapsedSeconds_ = 0.0f;
    effectTimerSeconds_ = 0.0f;
    pendingShotEffectCount_ = 0;
    didStartIntimidationThisFrame_ = false;
    beam_.Stop();
}

// フィアワームビームの状態を描画する。
void FearWormBeamState::Draw()
{
    if (IsAiming()) {
        beam_.Draw();
    }
}

// レイトレーシングの描画対象に登録する。
void FearWormBeamState::SubmitRaytracing(DxrRenderer& renderer)
{
    if (IsAiming()) {
        beam_.SubmitRaytracing(renderer);
    }
}

// 段階を更新する。
void FearWormBeamState::UpdatePhase(FearWormBattleState& battle, FearWormEnemy& boss, float deltaTime)
{
    const auto& beam = GetBossSettingsConfig().fearWorm.attacks.beam;
    switch (phase_) {
    case Phase::Centering:
        if (elapsedSeconds_ >= beam.centeringDurationSeconds) {
            ChangePhase(battle, boss, Phase::Intimidating);
        }
        break;
    case Phase::Intimidating:
        if (elapsedSeconds_ >= beam.intimidationDurationSeconds) {
            hasCompletedIntimidation_ = true;
            ChangePhase(battle, boss, Phase::Charge);
        }
        break;
    case Phase::Wait: UpdateWait(battle, boss, deltaTime); break;
    case Phase::Charge: UpdateCharge(battle, boss, deltaTime); break;
    case Phase::Fire: UpdateFire(battle, boss, deltaTime); break;
    case Phase::FadeOut: UpdateFadeOut(battle, boss, deltaTime); break;
    }
}

// 待機を更新する。
void FearWormBeamState::UpdateWait(FearWormBattleState& battle, FearWormEnemy& boss, float)
{
    beam_.SetDimensions(0.0f, 0.0f);
    beam_.SetChargeVisual(false, 0.0f, 0.0f);
    if (elapsedSeconds_ >= kBeamWaitDurationSeconds) ChangePhase(battle, boss, Phase::Charge);
}

// チャージを更新する。
void FearWormBeamState::UpdateCharge(FearWormBattleState& battle, FearWormEnemy& boss, float dt)
{
    const auto& beam = GetBossSettingsConfig().fearWorm.attacks.beam;
    const float chargeDurationSeconds = beam.chargeDurationSeconds;
    const float chargeLockLeadSeconds = beam.chargeLockLeadSeconds;
    const float chargeProgress = std::clamp(elapsedSeconds_ / chargeDurationSeconds, 0.0f, 1.0f);
    beam_.SetDimensions(0.0f, 0.0f);
    beam_.SetChargeVisual(true, chargeProgress, elapsedSeconds_);
    if (elapsedSeconds_ < chargeDurationSeconds - chargeLockLeadSeconds) {
        const Vector3 direction = NormalizeSafe(boss.GetAttackTargetPosition() - boss.GetAttackSegmentPosition(0));
        battle.headAimDirection_ = NormalizeSafe(Lerp(battle.headAimDirection_, direction,
            FearWormTiming::CalculateFollowBlend(kChargeAimFollowBlend, dt)));
    }
    const float flashInterval = kChargeFlashIntervalStartSeconds - kChargeFlashIntervalShrinkSeconds * chargeProgress;
    effectTimerSeconds_ += dt;
    if (effectTimerSeconds_ >= flashInterval) {
        effectTimerSeconds_ = std::fmod(effectTimerSeconds_, flashInterval);
        pendingShotEffectCount_++;
    }
    if (elapsedSeconds_ >= chargeDurationSeconds) ChangePhase(battle, boss, Phase::Fire);
}

// 射撃を更新する。
void FearWormBeamState::UpdateFire(FearWormBattleState& battle, FearWormEnemy& boss, float dt)
{
    beam_.SetChargeVisual(false, 0.0f, 0.0f);
    beam_.SetDimensions((std::min)(kBeamMaxLength, beam_.GetLength() + kBeamExtendSpeedPerSecond * dt), kBeamFireWidth);
    const Vector3 direction = NormalizeSafe(boss.GetAttackTargetPosition() - boss.GetAttackSegmentPosition(0));
    battle.headAimDirection_ = NormalizeSafe(Lerp(battle.headAimDirection_, direction,
        FearWormTiming::CalculateFollowBlend(kFireAimFollowBlend, dt)));
    effectTimerSeconds_ += dt;
    if (effectTimerSeconds_ >= kFireShotEffectIntervalSeconds) {
        effectTimerSeconds_ = std::fmod(effectTimerSeconds_, kFireShotEffectIntervalSeconds);
        pendingShotEffectCount_++;
    }
    if (elapsedSeconds_ >= kBeamFireDurationSeconds) ChangePhase(battle, boss, Phase::FadeOut);
}

// フェード外を更新する。
void FearWormBeamState::UpdateFadeOut(FearWormBattleState& battle, FearWormEnemy& boss, float dt)
{
    beam_.SetDimensions(beam_.GetLength(), (std::max)(0.0f, beam_.GetWidth() - kBeamFadeOutShrinkSpeedPerSecond * dt));
    const Vector3 direction = NormalizeSafe(boss.GetAttackTargetPosition() - boss.GetAttackSegmentPosition(0));
    battle.headAimDirection_ = NormalizeSafe(Lerp(battle.headAimDirection_, direction,
        FearWormTiming::CalculateFollowBlend(kFadeOutAimFollowBlend, dt)));
    if (elapsedSeconds_ >= kBeamFadeOutDurationSeconds) ChangePhase(battle, boss, Phase::Wait);
}

// 段階を切り替える。
void FearWormBeamState::ChangePhase(FearWormBattleState& battle, FearWormEnemy& boss, Phase state)
{
    if (phase_ == state) return;
    phase_ = state;
    elapsedSeconds_ = 0.0f;
    if (state != Phase::Fire) {
        beam_.ClearHitState();
    }
    if (state != Phase::Charge) {
        beam_.SetChargeVisual(false, 0.0f, 0.0f);
    }
    switch (state) {
    case Phase::Intimidating:
        didStartIntimidationThisFrame_ = true;
        break;
    case Phase::Charge: {
        effectTimerSeconds_ = 0.0f;
        if (boss.HasAttackTarget() && !(boss.GetAttackSegmentCount() == 0)) {
            battle.headAimDirection_ = NormalizeSafe(boss.GetAttackTargetPosition() - boss.GetAttackSegmentPosition(0));
            pendingShotEffectCount_++;
        }
        break;
    }
    case Phase::Fire: {
        effectTimerSeconds_ = 0.0f;
        if (boss.HasAttackTarget() && !(boss.GetAttackSegmentCount() == 0)) {
            pendingShotEffectCount_++;
        }
        break;
    }
    default: break;
    }
}

