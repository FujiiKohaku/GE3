#include "FearWormDeadState.h"
#include "App/Game/Config/BossSettingsConfig.h"
#include "../FearWormEnemy.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/3D/Object3d.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kMinBurstOffsetAfterFreezeSeconds = 0.01f;
constexpr float kChargeShakeBaseStrength = 0.0015f;
constexpr float kChargeShakeGrowthStrength = 0.0045f;
constexpr float kImpactShakeDecayRatio = 0.25f;
constexpr float kTrembleFreqX = 91.0f;
constexpr float kTrembleAmpX = 0.22f;
constexpr float kChargeLiftY = 0.45f;
constexpr float kTrembleFreqY = 113.0f;
constexpr float kTrembleAmpY = 0.12f;
constexpr float kTrembleFreqZ = 79.0f;
constexpr float kTrembleAmpZ = 0.12f;
constexpr float kTremblePitchFreq = 63.0f;
constexpr float kTremblePitchAmp = 0.035f;
constexpr float kTrembleRollFreq = 71.0f;
constexpr float kTrembleRollAmp = 0.045f;
constexpr float kTrembleScaleBoost = 0.08f;
constexpr float kGlowPulseBase = 0.65f;
constexpr float kGlowPulseAmp = 0.35f;
constexpr float kGlowPulseFreq = 36.0f;
constexpr float kGlowGreenBase = 0.18f;
constexpr float kGlowGreenGain = 0.82f;
constexpr float kGlowBlueBase = 0.04f;
constexpr float kGlowBlueGain = 0.96f;
}

// フィアワーム撃破状態に入るときの処理を行う。
void FearWormDeadState::Enter(FearWormEnemy& boss)
{
    boss.battleState_.StopAttacksForDeath(boss);
    isDeathSequenceFinished_ = false;
    elapsedSeconds_ = 0.0f;
    hasPlayedPrelude_ = false;
    hasBurst_ = false;
    for (size_t index = 1; index < boss.segments_.size(); ++index) {
        boss.segments_[index].isAlive = false;
    }
    if (boss.segments_.empty()) {
        isDeathSequenceFinished_ = true;
        return;
    }
    origin_ = boss.segments_[0].position;
    if (boss.segments_[0].object) {
        rotationRadians_ = boss.segments_[0].object->GetRotate();
    }
    if (boss.HasAttackTarget()) {
        previousMovementOriginZ_ = boss.GetBattleMovementOrigin().z;
        hasPreviousMovementOrigin_ = true;
    } else {
        previousMovementOriginZ_ = 0.0f;
        hasPreviousMovementOrigin_ = false;
    }
}

// フィアワーム撃破状態を連射する。
void FearWormDeadState::Burst(FearWormEnemy& boss)
{
    hasBurst_ = true;
    boss.segments_[0].position = origin_;
    boss.segments_[0].isAlive = false;
    auto* effectManager = EffectManager::GetInstance();
    effectManager->PlayEffect("WormDeathExplosion", origin_);
    effectManager->PlayEffect("MissileExplosionRing", origin_);
    effectManager->PlayEffect("FearWormHeadDebris", origin_);
}

// カメラ揺れの強度を返す。
float FearWormDeadState::GetCameraShakeStrength() const
{
    const auto& fwCore = GetBossSettingsConfig().fearWorm.core;
    const float freezeSeconds = fwCore.deathFreezeDurationSeconds;
    const float burstSeconds = (std::max)(freezeSeconds + kMinBurstOffsetAfterFreezeSeconds, fwCore.deathBurstStartSeconds);
    if (isDeathSequenceFinished_ || elapsedSeconds_ < freezeSeconds) {
        return 0.0f;
    }
    if (elapsedSeconds_ < burstSeconds) {
        const float charge = (elapsedSeconds_ - freezeSeconds)
            / (burstSeconds - freezeSeconds);
        return kChargeShakeBaseStrength + charge * charge * kChargeShakeGrowthStrength;
    }
    const float burstElapsedSeconds = elapsedSeconds_ - burstSeconds;
    if (burstElapsedSeconds < kImpactShakeDurationSeconds) {
        const float impactProgress = burstElapsedSeconds / kImpactShakeDurationSeconds;
        return kImpactShakeStrength * (1.0f - impactProgress * kImpactShakeDecayRatio);
    }
    const float remaining = 1.0f - std::clamp(
        (burstElapsedSeconds - kImpactShakeDurationSeconds) / kShakeDecayDurationSeconds, 0.0f, 1.0f);
    return kAftershockShakeStrength * remaining * remaining;
}

// フィアワーム撃破状態を更新する。
void FearWormDeadState::Update(FearWormEnemy& boss)
{
    if (isDeathSequenceFinished_) {
        return;
    }
    const float deltaTimeSeconds = (std::max)(0.0f, TimeManager::GetInstance()->GetDeltaTime());
    elapsedSeconds_ += deltaTimeSeconds;

    // 撃破演出中にプレイヤーが前進しても爆発中のボスを通り抜けないよう、レール基準のZ移動量に追従する。
    if (boss.HasAttackTarget()) {
        const float currentMovementOriginZ = boss.GetBattleMovementOrigin().z;
        if (hasPreviousMovementOrigin_) {
            const float originDeltaZ = currentMovementOriginZ - previousMovementOriginZ_;
            if (deltaTimeSeconds > 0.0f && std::isfinite(originDeltaZ)) {
                origin_.z += originDeltaZ;
            }
        }
        previousMovementOriginZ_ = currentMovementOriginZ;
        hasPreviousMovementOrigin_ = true;
    }

    const auto& fwCore = GetBossSettingsConfig().fearWorm.core;
    const float freezeSeconds = fwCore.deathFreezeDurationSeconds;
    const float burstSeconds = (std::max)(freezeSeconds + kMinBurstOffsetAfterFreezeSeconds, fwCore.deathBurstStartSeconds);
    if (!hasPlayedPrelude_ && elapsedSeconds_ >= freezeSeconds) {
        hasPlayedPrelude_ = true;
        EffectManager::GetInstance()->PlayEffect("FearWormDeathPrelude", origin_);
    }
    if (!hasBurst_ && elapsedSeconds_ >= burstSeconds) {
        Burst(boss);
    }
    if (hasBurst_) {
        isDeathSequenceFinished_ = elapsedSeconds_ >= fwCore.deathDurationSeconds;
        return;
    }

    auto& head = boss.segments_[0];
    if (!head.object) {
        return;
    }
    const float charge = std::clamp((elapsedSeconds_ - freezeSeconds)
        / (burstSeconds - freezeSeconds), 0.0f, 1.0f);
    const float tremble = charge * charge;
    head.position = origin_ + Vector3{
        std::sin(elapsedSeconds_ * kTrembleFreqX) * tremble * kTrembleAmpX,
        charge * kChargeLiftY + std::sin(elapsedSeconds_ * kTrembleFreqY) * tremble * kTrembleAmpY,
        std::cos(elapsedSeconds_ * kTrembleFreqZ) * tremble * kTrembleAmpZ };
    head.object->SetTranslate(head.position);
    head.object->SetRotate(rotationRadians_ + Vector3{
        std::sin(elapsedSeconds_ * kTremblePitchFreq) * tremble * kTremblePitchAmp,
        0.0f, std::cos(elapsedSeconds_ * kTrembleRollFreq) * tremble * kTrembleRollAmp });
    const float scaleRate = 1.0f + tremble * kTrembleScaleBoost;
    head.object->SetScale(head.scale * scaleRate);
    const float glow = charge * (kGlowPulseBase + kGlowPulseAmp * std::sin(elapsedSeconds_ * kGlowPulseFreq));
    head.object->SetColor({ 1.0f, kGlowGreenBase + glow * kGlowGreenGain, kGlowBlueBase + glow * kGlowBlueGain, 1.0f });
    head.object->Update();
    if (boss.headEye_) {
        boss.headEye_->SetColor({ 1.0f - charge, 1.0f - charge, 1.0f - charge, 1.0f });
    }
}
