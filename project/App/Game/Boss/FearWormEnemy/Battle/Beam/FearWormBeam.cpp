#include "FearWormBeam.h"
#include "App/Game/Config/BossSettingsConfig.h"
#include "App/Game/Player/Player.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Math/Easing.h"
#include "Engine/Math/MathUtility.h"
#include <algorithm>
#include <cmath>
#include "../State/FearWormTiming.h"
#include "Engine/Time/TimeManager.h"

namespace {
constexpr Vector4 kCoreBaseColor = { 3.5f, 2.8f, 1.8f, 0.95f };
constexpr Vector4 kGlowBaseColor = { 1.6f, 0.36f, 0.08f, 0.35f };
constexpr Vector4 kChargeStreamBaseColor = { 2.8f, 1.35f, 0.35f, 0.85f };
constexpr float kChargeLockProgress = 0.76f;
constexpr float kCameraOcclusionInnerPadding = 1.0f;
constexpr float kCameraOcclusionOuterPadding = 7.0f;
constexpr float kCameraOcclusionMinVisibility = 0.22f;
constexpr float kUpAxisParallelThreshold = 0.999f;
constexpr float kCoreLayerRadiusRate = 0.72f;
constexpr float kLockedBlinkFrequency = 52.0f;
constexpr float kNormalBlinkFrequency = 22.0f;
constexpr float kLockedBlinkBase = 0.15f;
constexpr float kLockedBlinkContrastScale = 1.85f;
constexpr float kNormalBlinkBase = 0.35f;
constexpr float kNormalBlinkContrastScale = 1.05f;
constexpr float kStreamCycleBaseSpeed = 1.5f;
constexpr float kStreamCycleProgressSpeed = 1.4f;
constexpr float kStreamMaxRadiusBase = 24.0f;
constexpr float kStreamMaxRadiusShrink = 6.0f;
constexpr float kStreamAzimuthTimeSpeed = 2.2f;
constexpr float kStreamAzimuthCycleTwist = 1.4f;
constexpr float kStreamForwardBiasBase = 0.25f;
constexpr float kStreamForwardBiasWaveAmp = 0.35f;
constexpr float kStreamBaseLength = 5.0f;
constexpr float kStreamRemainingLengthScale = 7.0f;
constexpr float kStreamLengthMinProgressScale = 0.65f;
constexpr float kStreamLengthProgressGain = 0.35f;
constexpr float kStreamBaseRadius = 0.14f;
constexpr float kStreamProgressRadiusGain = 0.16f;
constexpr float kStreamBaseIntensity = 0.55f;
constexpr float kStreamProgressIntensityGain = 0.95f;
constexpr float kStreamMinRadius = 0.01f;

Vector4 ScaleBeamColor(const Vector4& baseColor, float visibility)
{
    return {
        baseColor.x * visibility,
        baseColor.y * visibility,
        baseColor.z * visibility,
        baseColor.w * visibility
    };
}

Matrix4x4 MakeAxisRotation(const Vector3& axisDirection)
{
    Vector3 referenceUp = { 0.0f, 1.0f, 0.0f };
    if (std::abs(axisDirection.y) > kUpAxisParallelThreshold) {
        referenceUp = { 0.0f, 0.0f, 1.0f };
    }
    const Vector3 right = NormalizeSafe(Cross(referenceUp, axisDirection));
    const Vector3 up = Cross(axisDirection, right);

    Matrix4x4 rotation = MatrixMath::MakeIdentity4x4();
    rotation.m[0][0] = right.x;
    rotation.m[0][1] = right.y;
    rotation.m[0][2] = right.z;
    // 円柱の長軸はローカルY（0～1）。根元を発射位置に固定する。
    rotation.m[1][0] = axisDirection.x;
    rotation.m[1][1] = axisDirection.y;
    rotation.m[1][2] = axisDirection.z;
    rotation.m[2][0] = -up.x;
    rotation.m[2][1] = -up.y;
    rotation.m[2][2] = -up.z;
    return rotation;
}

float CalculateCameraVisibility(const Vector3& beamOrigin, const Vector3& beamDirection,
    float beamLength, float beamWidth)
{
    if (beamLength <= 0.0f || beamWidth <= 0.0f) {
        return 1.0f;
    }
    const Camera* camera = Object3dManager::GetInstance()->GetDefaultCamera();
    if (camera == nullptr) {
        return 1.0f;
    }
    const Vector3 cameraPosition = MathUtility::GetMatrixTranslation(camera->GetWorldMatrix());
    const Vector3 closestPosition = MathUtility::ClosestPointOnSegment(
        cameraPosition, beamOrigin, beamOrigin + beamDirection * beamLength);
    const float cameraDistance = Vector3Length(cameraPosition - closestPosition);
    const float beamRadius = beamWidth * 0.5f;
    const float innerDistance = beamRadius + kCameraOcclusionInnerPadding;
    const float outerDistance = beamRadius + kCameraOcclusionOuterPadding;
    const float t = Easing::InverseLerp(innerDistance, outerDistance, cameraDistance);
    const float smooth = Easing::SmoothStep(t);
    return kCameraOcclusionMinVisibility + (1.0f - kCameraOcclusionMinVisibility) * smooth;
}
}

// フィアワームビームのインスタンスを作る。
FearWormBeam::FearWormBeam() = default;
// フィアワームビームのインスタンスを破棄する。
FearWormBeam::~FearWormBeam() = default;

// フィアワームビームを初期化する。
void FearWormBeam::Initialize()
{
    Model* model = ModelManager::GetInstance()->CreateBeamCylinder();
    const auto createLayer = [model](const Vector4& color) {
        auto object = std::make_unique<Object3d>();
        object->Initialize(Object3dManager::GetInstance());
        object->SetModel(model);
        object->SetMaterial("resources/Shaders/3D/Object3D/FearWormBeam");
        object->SetEnableLighting(false);
        object->SetCastShadow(false);
        object->SetReceiveShadow(false);
        object->SetTransparent(true);
        object->SetColor(color);
        return object;
    };
    object_ = createLayer(kCoreBaseColor);
    glowObject_ = createLayer(kGlowBaseColor);
    for (auto& stream : chargeStreams_) {
        stream = createLayer(kChargeStreamBaseColor);
    }
    Reset();
}

// フィアワームビームを初期状態に戻す。
void FearWormBeam::Reset()
{
    Stop();
    position_ = {};
    direction_ = { 0.0f, 0.0f, -1.0f };
    uvScrollOffset_ = 0.0f;
}

// フィアワームビームを停止する。
void FearWormBeam::Stop()
{
    length_ = 0.0f;
    width_ = 0.0f;
    isCharging_ = false;
    chargeProgress_ = 0.0f;
    chargeElapsedSeconds_ = 0.0f;
    ClearHitState();
}

// ヒットの状態を消去する。
void FearWormBeam::ClearHitState()
{
    isHittingPlayer_ = false;
    hitEffectElapsedSeconds_ = 0.0f;
}

// 寸法を設定する。
void FearWormBeam::SetDimensions(float length, float width)
{
    length_ = length;
    width_ = width;
}

// チャージ演出の状態を設定する。
void FearWormBeam::SetChargeVisual(bool isCharging, float progress, float elapsedSeconds)
{
    isCharging_ = isCharging;
    chargeProgress_ = Easing::Clamp01(progress);
    chargeElapsedSeconds_ = elapsedSeconds;
}

// 姿勢を設定する。
void FearWormBeam::SetPose(const Vector3& position, const Vector3& direction)
{
    position_ = position;
    direction_ = direction;
}

// 表示を更新する。
void FearWormBeam::UpdateVisual(float deltaTimeSeconds)
{
    uvScrollOffset_ += kUvScrollSpeed * deltaTimeSeconds;
    uvScrollOffset_ = std::fmod(uvScrollOffset_, 1.0f);
    if (object_ == nullptr) {
        return;
    }

    const Matrix4x4 rotation = MakeAxisRotation(direction_);
    const Matrix4x4 translation = MatrixMath::MakeTranslateMatrix(position_);

    const bool isBeamActive = length_ > 0.0f && width_ > 0.0f;
    if (isBeamActive) {
        const float cameraVisibility = CalculateCameraVisibility(position_, direction_, length_, width_);
        const float drawLength = (std::max)(length_, kMinimumDrawLength);
        const auto updateLayer = [&](Object3d* layer, float radiusRate, const Vector4& baseColor) {
            if (layer == nullptr) { return; }
            const float radius = width_ * 0.5f * radiusRate;
            const Matrix4x4 scale = MatrixMath::Matrix4x4MakeScaleMatrix({ radius, drawLength, radius });
            layer->SetCustomWorldMatrix(MatrixMath::Multiply(MatrixMath::Multiply(scale, rotation), translation));
            layer->SetUvTransform(MatrixMath::MakeTranslateMatrix({ 0.0f, uvScrollOffset_, 0.0f }));
            layer->SetColor(ScaleBeamColor(baseColor, cameraVisibility));
            layer->Update();
        };
        updateLayer(object_.get(), kCoreLayerRadiusRate, kCoreBaseColor);
        updateLayer(glowObject_.get(), 1.0f, kGlowBaseColor);
        return;
    }

    if (!isCharging_) {
        return;
    }

    // チャージ中の強めの点滅係数（発射直前に高速点滅へ切り替える）。
    const bool isLocked = chargeProgress_ >= kChargeLockProgress;
    const float blinkFrequency = isLocked ? kLockedBlinkFrequency : kNormalBlinkFrequency;
    const float blinkWave = 0.5f + 0.5f * std::sin(chargeElapsedSeconds_ * blinkFrequency);
    const float blinkContrast = blinkWave * blinkWave;
    const float blinkStrength = isLocked
        ? (kLockedBlinkBase + kLockedBlinkContrastScale * blinkContrast)
        : (kNormalBlinkBase + kNormalBlinkContrastScale * blinkContrast);

    // 周囲から口元へ向かってエネルギーが吸い込まれるストリーム演出。
    constexpr float kTwoPi = MathUtility::kTwoPi;
    Vector3 referenceUp = { 0.0f, 1.0f, 0.0f };
    if (std::abs(direction_.y) > kUpAxisParallelThreshold) {
        referenceUp = { 0.0f, 0.0f, 1.0f };
    }
    const Vector3 beamRight = NormalizeSafe(Cross(referenceUp, direction_));
    const Vector3 beamUp = Cross(direction_, beamRight);
    const float cycleSpeed = kStreamCycleBaseSpeed + kStreamCycleProgressSpeed * chargeProgress_;
    const float maxRadius = kStreamMaxRadiusBase - kStreamMaxRadiusShrink * chargeProgress_;

    for (size_t index = 0; index < chargeStreams_.size(); ++index) {
        Object3d* stream = chargeStreams_[index].get();
        if (stream == nullptr) {
            continue;
        }
        const float ratio = static_cast<float>(index) / static_cast<float>(chargeStreams_.size());
        const float cycle = std::fmod(chargeElapsedSeconds_ * cycleSpeed + ratio, 1.0f);
        const float azimuth = ratio * kTwoPi + chargeElapsedSeconds_ * kStreamAzimuthTimeSpeed + cycle * kStreamAzimuthCycleTwist;
        const float radialSign = (index % 2 == 0) ? 1.0f : -1.0f;
        const float forwardBias = kStreamForwardBiasBase + kStreamForwardBiasWaveAmp * std::sin(ratio * kTwoPi * 2.0f) * radialSign;
        const Vector3 dirFromMuzzle = NormalizeSafe(
            beamRight * std::cos(azimuth) + beamUp * std::sin(azimuth) + direction_ * forwardBias);
        const Vector3 inwardDirection = { -dirFromMuzzle.x, -dirFromMuzzle.y, -dirFromMuzzle.z };
        const float remaining = 1.0f - cycle;
        const float headRadius = maxRadius * remaining * remaining;
        const float streamLength = (kStreamBaseLength + kStreamRemainingLengthScale * remaining) *
            (kStreamLengthMinProgressScale + kStreamLengthProgressGain * chargeProgress_);
        const Vector3 startPosition = position_ + dirFromMuzzle * (headRadius + streamLength);
        const float envelope = std::sin(cycle * std::numbers::pi_v<float>);
        const float streamRadius = (kStreamBaseRadius + kStreamProgressRadiusGain * chargeProgress_) * envelope;
        const float streamIntensity = (kStreamBaseIntensity + kStreamProgressIntensityGain * chargeProgress_) * envelope * blinkStrength;

        const Matrix4x4 streamScale = MatrixMath::Matrix4x4MakeScaleMatrix({
            (std::max)(streamRadius, kStreamMinRadius),
            (std::max)(streamLength, kMinimumDrawLength),
            (std::max)(streamRadius, kStreamMinRadius)
        });
        const Matrix4x4 streamRotation = MakeAxisRotation(inwardDirection);
        const Matrix4x4 streamTranslation = MatrixMath::MakeTranslateMatrix(startPosition);
        stream->SetCustomWorldMatrix(
            MatrixMath::Multiply(MatrixMath::Multiply(streamScale, streamRotation), streamTranslation));
        stream->SetUvTransform(MatrixMath::MakeTranslateMatrix({ 0.0f, uvScrollOffset_ * 2.0f, 0.0f }));
        stream->SetColor(ScaleBeamColor(kChargeStreamBaseColor, streamIntensity));
        stream->Update();
    }
}

// 球と交差するかを返す。
bool FearWormBeam::IntersectsSphere(const Vector3& spherePosition, float sphereRadius) const
{
    if (length_ <= 0.0f || width_ <= 0.0f) {
        return false;
    }
    const Vector3 closestPosition = MathUtility::ClosestPointOnSegment(
        spherePosition, position_, position_ + direction_ * length_);
    const float distanceSquared = Vector3LengthSquared(spherePosition - closestPosition);
    const float hitRadius = width_ * 0.5f + sphereRadius;
    return distanceSquared <= hitRadius * hitRadius;
}

// 当たり判定を確認する。
void FearWormBeam::CheckCollision(Player* player)
{
    isHittingPlayer_ = false;
    if (player == nullptr || length_ <= 0.0f || width_ <= 0.0f
        || TimeManager::GetInstance()->GetDeltaTime() <= 0.0f) {
        return;
    }
    const auto& beam = GetBossSettingsConfig().fearWorm.attacks.beam;
    const Vector3 playerPosition = player->GetTranslate();
    if (!IntersectsSphere(playerPosition, beam.playerCollisionRadius)) {
        hitEffectElapsedSeconds_ = 0.0f;
        return;
    }
    const bool wasShieldActive = player->IsShieldActive();
    player->ApplyDamage(beam.damage);
    if (wasShieldActive) {
        hitEffectElapsedSeconds_ = 0.0f;
        return;
    }
    isHittingPlayer_ = true;
    const int32_t effectCount = FearWormTiming::AdvanceInterval(hitEffectElapsedSeconds_,
        kHitEffectIntervalSeconds, TimeManager::GetInstance()->GetDeltaTime(), 1);
    if (effectCount > 0) {
        EffectManager::GetInstance()->PlayEffect("DamageHit", playerPosition);
    }
}

// フィアワームビームを描画する。
void FearWormBeam::Draw()
{
    const bool isBeamActive = length_ > 0.0f && width_ > 0.0f;
    if (object_ == nullptr || (!isBeamActive && !isCharging_)) {
        return;
    }
    Object3dManager::GetInstance()->SetBlendMode(kBlendModeAdd);
    if (isBeamActive) {
        object_->Draw();
        if (glowObject_) { glowObject_->Draw(); }
    } else if (isCharging_) {
        for (const auto& stream : chargeStreams_) {
            if (stream) {
                stream->Draw();
            }
        }
    }
    Object3dManager::GetInstance()->SetBlendMode(kBlendModeNormal);
}

// レイトレーシングの描画対象に登録する。
void FearWormBeam::SubmitRaytracing(DxrRenderer& renderer)
{
    if (object_ != nullptr) {
        object_->SubmitRaytracing(renderer);
    }
}
