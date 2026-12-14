#include "App/Game/Player/PlayerShield.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Audio/SoundManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Math/MatrixMath.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

namespace {
constexpr float kMinShardSpeed = 9.0f;
constexpr float kMaxShardSpeed = 26.0f;
constexpr float kMaxShardSpin = 16.0f;
constexpr float kMinShardLifetimeSeconds = 0.32f;
constexpr Vector3 kShardColor { 0.46f, 1.35f, 1.95f };
constexpr float kActivationBrightnessBoost = 0.6f;
constexpr int kLowDurabilityHits = 1;
constexpr float kLowDurabilityBrightness = 0.75f;
constexpr float kLowDurabilityPulseAmplitude = 0.25f;
constexpr float kLowDurabilityPulseRadiansPerSecond = 12.566371f;
constexpr float kBreakFlashShaderStart = -1.0f;
constexpr size_t kBreakFlashShaderRow = 0;
constexpr size_t kImpactTimeShaderColumn = 3;

constexpr Vector3 kFrontDirection { 0.0f, 0.0f, 1.0f };
constexpr Vector3 kShieldPatternColor { 0.06f, 0.66f, 0.96f };
constexpr float kActivationFlashSeconds = 0.18f;
constexpr float kFadeDurationSeconds = 0.14f;
constexpr float kBreakDurationSeconds = 0.54f;
constexpr float kBreakFlashSeconds = 0.07f;
constexpr float kShardFadeStartSeconds = 0.10f;
constexpr float kImpactDurationSeconds = 0.42f;
constexpr float kMinDirectionLengthSquared = 0.000001f;
constexpr float kContactHitIntervalSeconds = 1.0f;
constexpr double kNormalRecoveryDelaySeconds = 1.0;
constexpr double kBrokenRecoveryDelaySeconds = 4.0;
constexpr double kRecoverySecondsPerHit = 2.0;

}

// プレイヤーシールドのインスタンスを作る。
PlayerShield::PlayerShield() = default;
// プレイヤーシールドのインスタンスを破棄する。
PlayerShield::~PlayerShield() = default;

// プレイヤーシールドを初期化する。
void PlayerShield::Initialize(Camera* camera)
{
    Reset();
    shell_ = std::make_unique<Object3d>();
    shell_->Initialize(Object3dManager::GetInstance());
    shell_->SetModel(ModelManager::GetInstance()->Load("Debug/Sphere/sphere.obj"));
    shell_->SetMaterial("resources/Shaders/Object3D/PlayerShield");
    shell_->SetVertexShaderPath("resources/Shaders/Object3D/PlayerShield/Render.VS.hlsl");
    shell_->SetTransparent(true);
    shell_->SetCastShadow(false);
    shell_->SetReceiveShadow(false);
    shell_->SetRaytracingEnabled(false);
    Model* shardModel = ModelManager::GetInstance()->Load("Player/ShieldShard.obj");
    for (BreakShard& shard : breakShards_) {
        shard.object = std::make_unique<Object3d>();
        shard.object->Initialize(Object3dManager::GetInstance());
        shard.object->SetModel(shardModel);
        shard.object->SetEnableLighting(false);
        shard.object->SetPixelShaderPath("resources/Shaders/Object3D/Unlit/Render.PS.hlsl");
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
    remainingHits_ = kMaxHits;
    recoveryDelaySeconds_ = 0.0;
    recoveryProgressSeconds_ = 0.0;
    contactCooldownSeconds_ = 0.0f;
    activeSeconds_ = 0.0f;
    fadeSeconds_ = 0.0f;
    breakRemainingSeconds_ = 0.0f;
    isActive_ = false;
    needsRelease_ = false;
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
void PlayerShield::Update(bool shouldActivate, float deltaTimeSeconds)
{
    if (deltaTimeSeconds <= 0.0f) { return; }

    breakRemainingSeconds_ = (std::max)(0.0f, breakRemainingSeconds_ - deltaTimeSeconds);
    for (Impact& impact : impacts_) {
        impact.remainingSeconds_ = (std::max)(0.0f, impact.remainingSeconds_ - deltaTimeSeconds);
    }

    contactCooldownSeconds_ = (std::max)(0.0f, contactCooldownSeconds_ - deltaTimeSeconds);
    if (!shouldActivate) { needsRelease_ = false; }
    const bool wasActive = isActive_;
    isActive_ = shouldActivate && !needsRelease_ && remainingHits_ > 0;
    if (isActive_) {
        if (!wasActive) { activeSeconds_ = 0.0f; }
        activeSeconds_ += deltaTimeSeconds;
        fadeSeconds_ = kFadeDurationSeconds;
        return;
    }

    fadeSeconds_ = (std::max)(0.0f, fadeSeconds_ - deltaTimeSeconds);
    if (wasActive) { recoveryDelaySeconds_ = kNormalRecoveryDelaySeconds; }
    if (remainingHits_ >= kMaxHits) { return; }

    const double delayElapsed = (std::min)(recoveryDelaySeconds_, static_cast<double>(deltaTimeSeconds));
    recoveryDelaySeconds_ -= delayElapsed;
    recoveryProgressSeconds_ += deltaTimeSeconds - delayElapsed;
    while (remainingHits_ < kMaxHits && recoveryProgressSeconds_ >= kRecoverySecondsPerHit) {
        ++remainingHits_;
        recoveryProgressSeconds_ -= kRecoverySecondsPerHit;
    }
    if (remainingHits_ == kMaxHits) { recoveryProgressSeconds_ = 0.0; }
}

// 当たり判定球を返す。
Sphere PlayerShield::GetCollisionSphere(const Vector3& playerPosition) const
{
    return { playerPosition, kRadius };
}

// 表示の比率を返す。
float PlayerShield::GetDisplayRatio() const
{
    const double recoveringHit = recoveryProgressSeconds_ / kRecoverySecondsPerHit;
    return static_cast<float>((remainingHits_ + recoveringHit) / kMaxHits);
}

// 弾が当たったときの処理を行う。
void PlayerShield::OnBulletHit(const Vector3& playerPosition, const Vector3& bulletCenter,
    const Vector3& bulletMovement, bool isHeavyDeflect)
{
    if (!isActive_) { return; }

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
    const float impactDuration = isHeavyDeflect ? (kImpactDurationSeconds * 1.45f) : kImpactDurationSeconds;
    impacts_[nextImpact_] = { { -outward.x, outward.y, outward.z }, impactDuration };
    nextImpact_ = (nextImpact_ + 1) % impacts_.size();
    if (isHeavyDeflect) {
        // 強弾き時は隣接方向にも衝撃波を重ねてシールド球面の波紋を激しく見せる。
        Vector3 secondary = Normalize(outward + Vector3{ 0.14f, 0.12f, 0.0f });
        impacts_[nextImpact_] = { { -secondary.x, secondary.y, secondary.z }, impactDuration };
        nextImpact_ = (nextImpact_ + 1) % impacts_.size();
    }

    // QTE時の強弾きのみ、接触表面から激しい火花・閃光・衝撃波バーストを発生させる。
    if (isHeavyDeflect) {
        if (EffectManager* effects = EffectManager::GetInstance(); effects && effects->IsInitialized()) {
            const Vector3 surfacePos = shieldCenter + outward * kRadius;
            Vector3 upAxis = (std::abs(outward.y) > 0.9f) ? Vector3{ 1.0f, 0.0f, 0.0f } : Vector3{ 0.0f, 1.0f, 0.0f };
            const Vector3 tangent = Normalize(Cross(upAxis, outward));
            const Vector3 bitangent = Normalize(Cross(outward, tangent));

            effects->PlayEffect("WormHeadGuard", surfacePos);
            effects->PlayEffect("ExplosionFlash", surfacePos);
            effects->PlayEffect("DashStartShockwave", surfacePos);
            effects->PlayEffect("BlueFireworkSparks", surfacePos);
            effects->PlayEffect("DashStartSpark", surfacePos);
            effects->PlayEffect("DashStartSpark", surfacePos + tangent * 1.2f);
            effects->PlayEffect("DashStartSpark", surfacePos - tangent * 1.2f);
            effects->PlayEffect("ExplosionSparks", surfacePos);
            effects->PlayEffect("ExplosionSparks", surfacePos + tangent * 0.7f + bitangent * 0.4f);
            effects->PlayEffect("ExplosionSparks", surfacePos - tangent * 0.7f - bitangent * 0.4f);
            effects->PlayEffect("ExplosionSparks", surfacePos + bitangent * 1.1f);
            effects->PlayEffect("ExplosionSparks", surfacePos - bitangent * 1.1f);
            effects->PlayEffect("ExplosionSparks", surfacePos + tangent * 1.4f - bitangent * 0.6f);
            effects->PlayEffect("ExplosionSparks", surfacePos - tangent * 1.4f + bitangent * 0.6f);
        }
    }

    ConsumeHit(playerPosition);
    if (shell_) { SoundManager::GetInstance()->Play("ShieldDeflect"); }
}

// 接触ヒットが起きたときに状態や表示を反映する。
void PlayerShield::OnContactHit(const Vector3& playerPosition)
{
    if (contactCooldownSeconds_ > 0.0f) { return; }
    OnBulletHit(playerPosition, playerPosition, {});
    contactCooldownSeconds_ = kContactHitIntervalSeconds;
}

// ヒットを消費する。
void PlayerShield::ConsumeHit(const Vector3& playerPosition)
{
    --remainingHits_;
    if (remainingHits_ == 0) {
        isActive_ = false;
        needsRelease_ = true;
        recoveryDelaySeconds_ = kBrokenRecoveryDelaySeconds;
        recoveryProgressSeconds_ = 0.0;
        breakRemainingSeconds_ = kBreakDurationSeconds;
        breakPosition_ = playerPosition;
        static thread_local std::mt19937 random(std::random_device{}());
        std::uniform_real_distribution<float> angle(0.0f, 2.0f * std::numbers::pi_v<float>);
        std::uniform_real_distribution<float> height(-1.0f, 1.0f);
        std::uniform_real_distribution<float> speed(kMinShardSpeed, kMaxShardSpeed);
        std::uniform_real_distribution<float> spin(-kMaxShardSpin, kMaxShardSpin);
        std::uniform_real_distribution<float> lifetime(kMinShardLifetimeSeconds, kBreakDurationSeconds);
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

    Matrix4x4 impactParameters {};
    if (breakRemainingSeconds_ > 0.0f) {
        const float age = kBreakDurationSeconds - breakRemainingSeconds_;
        if (age < kBreakFlashSeconds) {
            impactParameters.m[kBreakFlashShaderRow][kImpactTimeShaderColumn] =
                kBreakFlashShaderStart - age / kBreakFlashSeconds;
            shell_->SetUvTransform(impactParameters);
            shell_->SetCustomWorldMatrix(MatrixMath::MakeAffineMatrix(
                Vector3 { -kRadius, kRadius, kRadius }, Vector3 {}, breakPosition_));
            shell_->Update();
            shell_->Draw();
        }
        for (BreakShard& shard : breakShards_) {
            if (!shard.object || age >= shard.lifetime) { continue; }
            const float fade = 1.0f - std::clamp(
                (age - kShardFadeStartSeconds) / (shard.lifetime - kShardFadeStartSeconds), 0.0f, 1.0f);
            const Vector3 position = breakPosition_ + shard.direction * (kRadius + shard.speed * age);
            shard.object->SetColor({ kShardColor.x, kShardColor.y, kShardColor.z, fade });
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
            std::clamp(impact.remainingSeconds_ / kImpactDurationSeconds, 0.0f, 1.0f);
        hasVisibleImpact = hasVisibleImpact || impact.remainingSeconds_ > 0.0f;
    }
    if (fadeSeconds_ <= 0.0f && !hasVisibleImpact) { return; }
    // The UV transform rows hold the direction and remaining lifetime of each impact.
    shell_->SetUvTransform(impactParameters);

    const float activation = (std::max)(0.0f, 1.0f - activeSeconds_ / kActivationFlashSeconds);
    float brightness = 1.0f + kActivationBrightnessBoost * activation;
    if (isActive_ && remainingHits_ == kLowDurabilityHits) {
        brightness *= kLowDurabilityBrightness + kLowDurabilityPulseAmplitude *
            std::cos(activeSeconds_ * kLowDurabilityPulseRadiansPerSecond);
    }
    shell_->SetColor({ kShieldPatternColor.x * brightness, kShieldPatternColor.y * brightness,
        kShieldPatternColor.z * brightness, fadeSeconds_ / kFadeDurationSeconds });
    const Sphere shieldSphere = GetCollisionSphere(playerPosition);
    const float radius = shieldSphere.radius;
    shell_->SetCustomWorldMatrix(MatrixMath::MakeAffineMatrix(
        Vector3 { -radius, radius, radius }, Vector3 {}, shieldSphere.center));
    shell_->Update();
    shell_->Draw();
}
