#include "App/Game/Player/PlayerShield.h"
#include "App/Game/Config/PlayerConfigLoader.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Audio/SoundManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/Math/MatrixMath.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

namespace {
constexpr float kBreakFlashShaderStart = -1.0f;
constexpr size_t kBreakFlashShaderRow = 0;
constexpr size_t kImpactTimeShaderColumn = 3;
constexpr Vector3 kFrontDirection { 0.0f, 0.0f, 1.0f };
constexpr float kMinDirectionLengthSquared = 0.000001f;
constexpr float kMinShardFadeDurationSeconds = 0.001f;
constexpr float kHeavyDeflectDashSparkTangentOffset = 1.2f;
constexpr Vector2 kHeavyDeflectExplosionSparkOffsets[] = {
    { 0.0f, 0.0f },
    { 0.7f, 0.4f },
    { -0.7f, -0.4f },
    { 0.0f, 1.1f },
    { 0.0f, -1.1f },
    { 1.4f, -0.6f },
    { -1.4f, 0.6f },
};
}

// プレイヤーシールドのインスタンスを作る。
PlayerShield::PlayerShield() = default;
// プレイヤーシールドのインスタンスを破棄する。
PlayerShield::~PlayerShield() = default;

// プレイヤーシールドを初期化する。
void PlayerShield::Initialize(Camera* camera)
{
    Reset();
    const auto& shield = PlayerConfigLoader::Get().shield;
    shell_ = std::make_unique<Object3d>();
    shell_->Initialize(Object3dManager::GetInstance());
    shell_->SetModel(ModelManager::GetInstance()->Load(shield.shellModelPath));
    shell_->SetMaterial(shield.shellMaterialPath);
    shell_->SetVertexShaderPath(shield.shellVertexShaderPath);
    shell_->SetTransparent(true);
    shell_->SetCastShadow(false);
    shell_->SetReceiveShadow(false);
    shell_->SetRaytracingEnabled(false);
    Model* shardModel = ModelManager::GetInstance()->Load(shield.shardModelPath);
    for (BreakShard& shard : breakShards_) {
        shard.object = std::make_unique<Object3d>();
        shard.object->Initialize(Object3dManager::GetInstance());
        shard.object->SetModel(shardModel);
        shard.object->SetEnableLighting(false);
        shard.object->SetPixelShaderPath(shield.shardPixelShaderPath);
        shard.object->SetTransparent(true);
        shard.object->SetTransparentDepthWrite(false);
        shard.object->SetCastShadow(false);
        shard.object->SetRaytracingEnabled(false);
    }
    SetCamera(camera);
}

// プレイヤーシールドを初期状態に戻す。
void PlayerShield::Reset()
{
    impacts_ = {};
    nextImpact_ = 0;
    remainingHits_ = PlayerConfigLoader::Get().shield.maxHits;
    recoveryDelaySeconds_ = 0.0;
    recoveryProgressSeconds_ = 0.0;
    contactCooldownSeconds_ = 0.0f;
    activeSeconds_ = 0.0f;
    fadeSeconds_ = 0.0f;
    breakRemainingSeconds_ = 0.0f;
    state_ = State::Inactive;
    deflectCount_ = 0;
    breakCount_ = 0;
}

// カメラを設定する。
void PlayerShield::SetCamera(Camera* camera)
{
    camera_ = camera;
    if (shell_) { shell_->SetCamera(camera); }
    for (BreakShard& shard : breakShards_) {
        if (shard.object) { shard.object->SetCamera(camera); }
    }
}

// プレイヤーシールドを更新する。
void PlayerShield::Update(bool shouldActivate, float deltaTimeSeconds, const Vector3* playerPosition)
{
    if (deltaTimeSeconds <= 0.0f) { return; }
    const auto& shield = PlayerConfigLoader::Get().shield;

    breakRemainingSeconds_ = (std::max)(0.0f, breakRemainingSeconds_ - deltaTimeSeconds);
    for (Impact& impact : impacts_) {
        impact.remainingSeconds_ = (std::max)(0.0f, impact.remainingSeconds_ - deltaTimeSeconds);
    }

    contactCooldownSeconds_ = (std::max)(0.0f, contactCooldownSeconds_ - deltaTimeSeconds);
    const bool wasActive = IsActive();
    if (!shouldActivate) {
        state_ = State::Inactive;
    } else if (state_ != State::AwaitingRelease && !IsBroken()) {
        state_ = State::Active;
    }
    if (IsActive()) {
        if (!wasActive) { activeSeconds_ = 0.0f; }
        activeSeconds_ += deltaTimeSeconds;
        fadeSeconds_ = shield.fadeDurationSeconds;
        if (playerPosition != nullptr) {
            EffectManager::GetInstance()->RequestCombatLight(
                CombatLight::Shield, GetCollisionSphere(*playerPosition).center);
        }
        return;
    }

    fadeSeconds_ = (std::max)(0.0f, fadeSeconds_ - deltaTimeSeconds);
    if (wasActive) { recoveryDelaySeconds_ = shield.normalRecoveryDelaySeconds; }
    if (remainingHits_ >= shield.maxHits) { return; }

    const double delayElapsed = (std::min)(recoveryDelaySeconds_, static_cast<double>(deltaTimeSeconds));
    recoveryDelaySeconds_ -= delayElapsed;
    recoveryProgressSeconds_ += deltaTimeSeconds - delayElapsed;
    if (shield.recoverySecondsPerHit <= 0.0) {
        remainingHits_ = shield.maxHits;
        recoveryProgressSeconds_ = 0.0;
    } else {
        while (remainingHits_ < shield.maxHits && recoveryProgressSeconds_ >= shield.recoverySecondsPerHit) {
            ++remainingHits_;
            recoveryProgressSeconds_ -= shield.recoverySecondsPerHit;
        }
    }
    if (remainingHits_ == shield.maxHits) { recoveryProgressSeconds_ = 0.0; }
}

// 当たり判定球を返す。
Sphere PlayerShield::GetCollisionSphere(const Vector3& playerPosition) const
{
    return { playerPosition, PlayerConfigLoader::Get().shield.radius };
}

// 表示の比率を返す。
float PlayerShield::GetDisplayRatio() const
{
    const auto& shield = PlayerConfigLoader::Get().shield;
    if (shield.maxHits <= 0) { return 0.0f; }
    const double recoveringHit = shield.recoverySecondsPerHit > 0.0
        ? (recoveryProgressSeconds_ / shield.recoverySecondsPerHit)
        : 0.0;
    return std::clamp(static_cast<float>((remainingHits_ + recoveringHit) / shield.maxHits), 0.0f, 1.0f);
}

// 弾が当たったときの処理を行う。
void PlayerShield::OnBulletHit(const Vector3& playerPosition, const Vector3& bulletCenter,
    const Vector3& bulletMovement, bool isHeavyDeflect)
{
    if (!IsActive()) { return; }
    const auto& shield = PlayerConfigLoader::Get().shield;

    const Vector3 shieldCenter = GetCollisionSphere(playerPosition).center;
    Vector3 outward = bulletCenter - shieldCenter;
    if (Vector3LengthSquared(outward) <= kMinDirectionLengthSquared) {
        outward = bulletMovement * -1.0f;
    }
    if (Vector3LengthSquared(outward) <= kMinDirectionLengthSquared) {
        outward = kFrontDirection;
    }
    outward = Normalize(outward);
    // Mirror the impact direction to match the inward-wound sphere mesh.
    const float impactDuration = isHeavyDeflect
        ? (shield.impactDurationSeconds * shield.heavyDeflectImpactDurationMultiplier)
        : shield.impactDurationSeconds;
    impacts_[nextImpact_] = { { -outward.x, outward.y, outward.z }, impactDuration };
    nextImpact_ = (nextImpact_ + 1) % impacts_.size();
    if (isHeavyDeflect) {
        // 強弾き時は隣接方向にも衝撃波を重ねてシールド球面の波紋を激しく見せる。
        Vector3 secondary = Normalize(outward + shield.heavyDeflectSecondaryImpactOffset);
        impacts_[nextImpact_] = { { -secondary.x, secondary.y, secondary.z }, impactDuration };
        nextImpact_ = (nextImpact_ + 1) % impacts_.size();
    }

    // QTE時の強弾きは激しい火花・閃光・衝撃波バースト、通常弾きは控えめな火花を接触表面に発生させる。
    if (EffectManager* effects = EffectManager::GetInstance(); effects && effects->IsInitialized()) {
        const Vector3 surfacePos = shieldCenter + outward * shield.radius;
        if (isHeavyDeflect) {
            Vector3 tangent {};
            Vector3 bitangent {};
            MathUtility::BuildOrthonormalBasis(outward, tangent, bitangent);

            effects->PlayEffect("WormHeadGuard", surfacePos);
            effects->PlayEffect("ExplosionFlash", surfacePos);
            effects->PlayEffect("DashStartShockwave", surfacePos);
            effects->PlayEffect("BlueFireworkSparks", surfacePos);
            effects->PlayEffect("DashStartSpark", surfacePos);
            effects->PlayEffect("DashStartSpark", surfacePos + tangent * kHeavyDeflectDashSparkTangentOffset);
            effects->PlayEffect("DashStartSpark", surfacePos - tangent * kHeavyDeflectDashSparkTangentOffset);
            for (const Vector2& offset : kHeavyDeflectExplosionSparkOffsets) {
                effects->PlayEffect("ExplosionSparks", surfacePos + tangent * offset.x + bitangent * offset.y);
            }
        } else {
            effects->PlayEffect("DashStartSpark", surfacePos);
        }
    }

    ++deflectCount_;
    ConsumeHit(playerPosition);
    if (shell_) { SoundManager::GetInstance()->Play(shield.deflectSoundName); }
}

// 接触ヒットが起きたときに状態や表示を反映する。
void PlayerShield::OnContactHit(const Vector3& playerPosition)
{
    if (contactCooldownSeconds_ > 0.0f) { return; }
    OnBulletHit(playerPosition, playerPosition, {});
    contactCooldownSeconds_ = PlayerConfigLoader::Get().shield.contactHitIntervalSeconds;
}

// ヒットを消費する。
void PlayerShield::ConsumeHit(const Vector3& playerPosition)
{
    const auto& shield = PlayerConfigLoader::Get().shield;
    --remainingHits_;
    if (remainingHits_ == 0) {
        ++breakCount_;
        state_ = State::AwaitingRelease;
        recoveryDelaySeconds_ = shield.brokenRecoveryDelaySeconds;
        recoveryProgressSeconds_ = 0.0;
        breakRemainingSeconds_ = shield.breakDurationSeconds;
        breakPosition_ = playerPosition;
        static thread_local std::mt19937 random(std::random_device{}());
        std::uniform_real_distribution<float> angle(0.0f, 2.0f * std::numbers::pi_v<float>);
        std::uniform_real_distribution<float> height(-1.0f, 1.0f);
        std::uniform_real_distribution<float> speed(shield.minShardSpeed, shield.maxShardSpeed);
        std::uniform_real_distribution<float> spin(-shield.maxShardSpin, shield.maxShardSpin);
        const float maxLifetime = (std::max)(shield.minShardLifetimeSeconds, shield.breakDurationSeconds);
        std::uniform_real_distribution<float> lifetime(shield.minShardLifetimeSeconds, maxLifetime);
        for (BreakShard& shard : breakShards_) {
            const float azimuth = angle(random);
            const float y = height(random);
            const float horizontal = std::sqrt(1.0f - y * y);
            shard.direction = { horizontal * std::cos(azimuth), y, horizontal * std::sin(azimuth) };
            shard.rotation = { angle(random), angle(random), angle(random) };
            shard.spin = { spin(random), spin(random), spin(random) };
            shard.speed = speed(random);
            shard.lifetime = lifetime(random);
        }
    }
}

// プレイヤーシールドを描画する。
void PlayerShield::Draw(const Vector3& playerPosition)
{
    if (!shell_ || !camera_) { return; }
    const auto& shield = PlayerConfigLoader::Get().shield;

    Matrix4x4 impactParameters {};
    if (breakRemainingSeconds_ > 0.0f) {
        const float age = shield.breakDurationSeconds - breakRemainingSeconds_;
        if (age < shield.breakFlashSeconds) {
            impactParameters.m[kBreakFlashShaderRow][kImpactTimeShaderColumn] =
                kBreakFlashShaderStart - age / shield.breakFlashSeconds;
            shell_->SetUvTransform(impactParameters);
            shell_->SetCustomWorldMatrix(MatrixMath::MakeAffineMatrix(
                Vector3 { -shield.radius, shield.radius, shield.radius }, Vector3 {}, breakPosition_));
            shell_->Update();
            shell_->Draw();
        }
        for (BreakShard& shard : breakShards_) {
            if (!shard.object || age >= shard.lifetime) { continue; }
            const float fadeDenom = (std::max)(kMinShardFadeDurationSeconds, shard.lifetime - shield.shardFadeStartSeconds);
            const float fade = 1.0f - std::clamp(
                (age - shield.shardFadeStartSeconds) / fadeDenom, 0.0f, 1.0f);
            const Vector3 position = breakPosition_ + shard.direction * (shield.radius + shard.speed * age);
            shard.object->SetColor({ shield.shardColor.x, shield.shardColor.y, shield.shardColor.z, fade });
            shard.object->SetCustomWorldMatrix(MatrixMath::MakeAffineMatrix(
                Vector3 { 1.0f, 1.0f, 1.0f }, shard.rotation + shard.spin * age, position));
            shard.object->Update();
            shard.object->Draw();
        }
        return;
    }
    if (remainingHits_ == 0) { return; }
    bool hasVisibleImpact = false;
    for (size_t index = 0; index < impacts_.size(); ++index) {
        const Impact& impact = impacts_[index];
        impactParameters.m[index][0] = impact.direction_.x;
        impactParameters.m[index][1] = impact.direction_.y;
        impactParameters.m[index][2] = impact.direction_.z;
        impactParameters.m[index][kImpactTimeShaderColumn] =
            std::clamp(impact.remainingSeconds_ / shield.impactDurationSeconds, 0.0f, 1.0f);
        hasVisibleImpact = hasVisibleImpact || impact.remainingSeconds_ > 0.0f;
    }
    if (fadeSeconds_ <= 0.0f && !hasVisibleImpact) { return; }
    // The UV transform rows hold the direction and remaining lifetime of each impact.
    shell_->SetUvTransform(impactParameters);

    const float activation = (std::max)(0.0f, 1.0f - activeSeconds_ / shield.activationFlashSeconds);
    float brightness = 1.0f + shield.activationBrightnessBoost * activation;
    if (IsActive() && remainingHits_ == shield.lowDurabilityHits) {
        brightness *= shield.lowDurabilityBrightness + shield.lowDurabilityPulseAmplitude *
            std::cos(activeSeconds_ * shield.lowDurabilityPulseRadiansPerSecond);
    }
    shell_->SetColor({ shield.patternColor.x * brightness, shield.patternColor.y * brightness,
        shield.patternColor.z * brightness, fadeSeconds_ / shield.fadeDurationSeconds });
    const Sphere shieldSphere = GetCollisionSphere(playerPosition);
    const float radius = shieldSphere.radius;
    shell_->SetCustomWorldMatrix(MatrixMath::MakeAffineMatrix(
        Vector3 { -radius, radius, radius }, Vector3 {}, shieldSphere.center));
    shell_->Update();
    shell_->Draw();
}
