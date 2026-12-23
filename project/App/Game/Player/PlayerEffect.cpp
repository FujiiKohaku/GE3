#include "App/Game/Player/PlayerEffect.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/Math/Easing.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/math/MatrixMath.h"
#include <functional>
#include <algorithm>
#include <cmath>

PlayerEffect::~PlayerEffect()
{
    Reset();
}

// エンジンエフェクトを開始する。
void PlayerEffect::StartEngineEffects()
{
    StopEngineEffects();
    const auto& core = GetPlayerSettingsConfig().core;
    auto* effects = EffectManager::GetInstance();
    const auto exhaustPosition = std::bind_front(&PlayerEffect::GetEngineExhaustPosition, this);
    jetHandle_ = effects->AttachEffect(core.jetEffectName, exhaustPosition);
    jetSparkHandle_ = effects->AttachEffect(core.jetSparkEffectName, exhaustPosition);
    UpdateEngineEffectDirection();
}

// エンジンエフェクトの方向を更新する。
void PlayerEffect::UpdateEngineEffectDirection()
{
    auto* effects = EffectManager::GetInstance();
    const Vector3 direction = GetEngineExhaustDirection();
    effects->SetEffectDirection(jetHandle_, direction);
    effects->SetEffectDirection(jetSparkHandle_, direction);
}

// エンジンエフェクトを更新する。
void PlayerEffect::UpdateEngineEffects()
{
    UpdateEngineEffectDirection();
    const auto& core = GetPlayerSettingsConfig().core;
    auto* effects = EffectManager::GetInstance();
    effects->SetEffectVelocity(jetHandle_, { 0.0f, 0.0f, -core.jetSpeed });
    effects->SetEffectVelocity(jetSparkHandle_, { 0.0f, 0.0f, -core.jetSparkSpeed });
}

// エンジンエフェクトを停止する。
void PlayerEffect::StopEngineEffects()
{
    if (jetHandle_ != kInvalidEffectHandle) {
        EffectManager::GetInstance()->StopEffect(jetHandle_);
        jetHandle_ = kInvalidEffectHandle;
    }
    if (jetSparkHandle_ != kInvalidEffectHandle) {
        EffectManager::GetInstance()->StopEffect(jetSparkHandle_);
        jetSparkHandle_ = kInvalidEffectHandle;
    }
}

// エンジン・熱量エフェクトを停止し、表示状態を初期化する。
void PlayerEffect::Reset()
{
    ResetWeaponHeatEffects();
    StopEngineEffects();
}

// 武器熱量エフェクトを更新する。
Vector3 PlayerEffect::UpdateWeaponHeatEffects(float deltaTimeSeconds, bool isPlayerActive,
    bool isWeaponOverheated, float weaponHeatRatio)
{
    const auto& config = GetPlayerSettingsConfig();
    const float overheatFlashDurationSeconds = config.core.overheatFlashDurationSeconds;
    const auto& visual = config.visual;
    const float recoveryFlashDurationSeconds = visual.recoveryFlashDurationSeconds;
    const float heatWarningStartRatio = visual.heatWarningStartRatio;
    const float heatEdgeRiseRate = visual.heatEdgeRiseRate;
    const float heatEdgeFadeRate = visual.heatEdgeFadeRate;
    constexpr float kHeatEdgeStopThreshold = 0.001f;

    deltaTimeSeconds = (std::max)(deltaTimeSeconds, 0.0f);
    weaponOverheatFlashRemainingSeconds_ = (std::max)(
        0.0f, weaponOverheatFlashRemainingSeconds_ - deltaTimeSeconds);
    weaponRecoveryFlashRemainingSeconds_ = (std::max)(
        0.0f, weaponRecoveryFlashRemainingSeconds_ - deltaTimeSeconds);

    const bool isOverheated = isPlayerActive && isWeaponOverheated;
    if (!isPlayerActive) {
        weaponOverheatFlashRemainingSeconds_ = 0.0f;
        weaponRecoveryFlashRemainingSeconds_ = 0.0f;
    } else if (isOverheated && !wasWeaponOverheated_) {
        weaponOverheatFlashRemainingSeconds_ = overheatFlashDurationSeconds;
        weaponRecoveryFlashRemainingSeconds_ = 0.0f;
    } else if (!isOverheated && wasWeaponOverheated_) {
        weaponRecoveryFlashRemainingSeconds_ = recoveryFlashDurationSeconds;
    }
    wasWeaponOverheated_ = isOverheated;
    if (!isOverheated) {
        StopWeaponHeatSteam();
    }

    float targetHeatIntensity = 0.0f;
    if (isPlayerActive) {
        const float heatRatio = std::clamp(weaponHeatRatio, 0.0f, 1.0f);
        const float warningRatio = (heatRatio - heatWarningStartRatio) / (1.0f - heatWarningStartRatio);
        targetHeatIntensity = Easing::SmoothStep(warningRatio);
        if (isOverheated) {
            const float minIntensity = visual.overheatEdgeMinIntensity;
            targetHeatIntensity = minIntensity + (1.0f - minIntensity) * targetHeatIntensity;
        }
    }
    float heatEaseRate = heatEdgeRiseRate;
    if (targetHeatIntensity < weaponHeatEdgeIntensity_) {
        heatEaseRate = heatEdgeFadeRate;
    }
    weaponHeatEdgeIntensity_ = MathUtility::ApproachExp(
        weaponHeatEdgeIntensity_, targetHeatIntensity, heatEaseRate, deltaTimeSeconds);
    if (targetHeatIntensity == 0.0f && weaponHeatEdgeIntensity_ < kHeatEdgeStopThreshold) {
        weaponHeatEdgeIntensity_ = 0.0f;
    }

    float recoverySignal = weaponRecoveryFlashRemainingSeconds_ / recoveryFlashDurationSeconds;
    if (isOverheated) {
        recoverySignal = -1.0f;
    }
    // 熱の強度、過熱開始の点滅、冷却中（-1）または冷却完了の点滅（0〜1）。
    return { weaponHeatEdgeIntensity_,
        weaponOverheatFlashRemainingSeconds_ / overheatFlashDurationSeconds, recoverySignal };
}

// 武器熱量エフェクトを初期状態に戻す。
void PlayerEffect::ResetWeaponHeatEffects()
{
    StopWeaponHeatSteam();
    wasWeaponOverheated_ = false;
    weaponHeatEdgeIntensity_ = 0.0f;
    weaponOverheatFlashRemainingSeconds_ = 0.0f;
    weaponRecoveryFlashRemainingSeconds_ = 0.0f;
}

// 武器熱量蒸気を停止する。
void PlayerEffect::StopWeaponHeatSteam()
{
    if (weaponHeatSteamHandle_ != kInvalidEffectHandle) {
        EffectManager::GetInstance()->StopEffect(weaponHeatSteamHandle_);
        weaponHeatSteamHandle_ = kInvalidEffectHandle;
    }
}

// エンジン排気の位置を返す。
Vector3 PlayerEffect::GetEngineExhaustPosition() const
{
    const Matrix4x4 worldMatrix = MatrixMath::MakeAffineMatrix(
        transform_.scale, transform_.rotate, transform_.translate);
    return MatrixMath::Transform(GetPlayerSettingsConfig().core.exhaustLocalPosition, worldMatrix);
}

// エンジン排気の方向を返す。
Vector3 PlayerEffect::GetEngineExhaustDirection() const
{
    const Matrix4x4 rotationMatrix = MatrixMath::MakeAffineMatrix(
        Vector3 { 1.0f, 1.0f, 1.0f }, transform_.rotate, Vector3 {});
    return Normalize(MatrixMath::Transform(Vector3 { 0.0f, 0.0f, -1.0f }, rotationMatrix));
}
