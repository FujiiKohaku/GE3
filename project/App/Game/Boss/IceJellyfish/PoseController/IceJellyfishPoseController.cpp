#include "IceJellyfishPoseController.h"
#include "../IceJellyfish.h"
#include "App/Game/Config/BossConfigLoader.h"
#include "Engine/Math/MathUtility.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

namespace {
constexpr float kTwoPi = MathUtility::kTwoPi;

// パーツワールドを拡縮する。
Matrix4x4 ScalePartWorld(const Matrix4x4& world, float scale)
{
    Matrix4x4 scaledWorld = world;
    // ローカル原点を保ったまま、姿勢行列の各軸を拡大する。
    for (size_t row = 0; row < 3; ++row) {
        for (size_t column = 0; column < 3; ++column) {
            scaledWorld.m[row][column] *= scale;
        }
    }
    return scaledWorld;
}
}

// 傘アニメーションパラメーターを返す。
Vector4 IceJellyfishPoseController::GetBellAnimationParameters(float time)
{
    return { time, BossConfigLoader::Get().iceJellyfish.pose.bellWaveAmplitude, 0.0f, 0.0f };
}

// アイスジェリーフィッシュ姿勢コントローラーを初期状態に戻す。
void IceJellyfishPoseController::Reset()
{
    const auto& pose = BossConfigLoader::Get().iceJellyfish.pose;
    softPoseTime_ = 0.0f;
    softPoseInitialized_ = false;
    softDirections_ = {};
    std::mt19937 randomEngine(std::random_device {}());
    std::uniform_real_distribution<float> phaseDistribution(0.0f, kTwoPi);
    std::uniform_real_distribution<float> speedDistribution(pose.minimumWaveSpeed, pose.maximumWaveSpeed);
    std::uniform_real_distribution<float> amplitudeDistribution(pose.minimumWaveAmplitude, pose.maximumWaveAmplitude);
    for (size_t tentacle = 0; tentacle < kTentacleCount; ++tentacle) {
        tentacleWavePhase_[tentacle] = phaseDistribution(randomEngine);
        tentacleWaveSpeed_[tentacle] = speedDistribution(randomEngine);
        tentacleWaveAmplitude_[tentacle] = amplitudeDistribution(randomEngine);
    }
}

// 攻撃の姿勢と揺れを反映して、頭や触手の位置・回転・大きさを更新する。
void IceJellyfishPoseController::Update(IceJellyfish& boss, float deltaTimeSeconds,
    CollisionTransforms& collisionTransforms)
{
    if (boss.bell_ == nullptr) return;
    const auto& pose = BossConfigLoader::Get().iceJellyfish.pose;
    const float poseDelta = std::clamp(boss.animationTime_ - softPoseTime_, 0.0f, pose.maximumPoseDeltaSeconds);
    softPoseTime_ = boss.animationTime_;

    const float floatPhase = boss.animationTime_ * pose.floatFrequency;
    const float contractionAmount = 0.5f - 0.5f * std::sin(floatPhase);
    const Vector3 rotation = {};
    const Matrix4x4 bodyMatrix = MatrixMath::MakeAffineMatrix(
        { 1.0f, 1.0f, 1.0f }, rotation, boss.bodyPosition_);
    const float openLift = std::sin(floatPhase) * pose.bellLiftAmplitude;
    const Matrix4x4 bellLocal = MatrixMath::MakeAffineMatrix(
        Vector3 {
            1.0f - contractionAmount * pose.radialContraction,
            1.0f - contractionAmount * pose.bellHeightContraction,
            1.0f - contractionAmount * pose.radialContraction },
        Vector3 {}, Vector3 { 0.0f, openLift, 0.0f });
    boss.bell_->SetCustomWorldMatrix(MatrixMath::Multiply(bellLocal, bodyMatrix));
    boss.bell_->SetColor(pose.bellColor);
    boss.bell_->SetVertexShaderParameters(GetBellAnimationParameters(boss.animationTime_));
    boss.bell_->SetShadowBoundsPadding(pose.bellWaveAmplitude *
        (pose.shadowPaddingBase + boss.bell_->GetModelBoundsRadius() * pose.shadowPaddingRadiusFactor));
    boss.bell_->Update();

    const float coreScale = 1.0f - contractionAmount * pose.radialContraction;
    const Matrix4x4 coreLocal = MatrixMath::MakeAffineMatrix(
        Vector3 { coreScale, coreScale, coreScale },
        Vector3 {}, pose.coreOffset);
    collisionTransforms.core = MatrixMath::Multiply(coreLocal, bodyMatrix);
    const float coreHitScale = boss.hitScales_[IceJellyfish::kCorePart].Update(deltaTimeSeconds);
    if (coreHitScale > 1.0f) {
        boss.core_->SetCustomWorldMatrix(ScalePartWorld(collisionTransforms.core, coreHitScale));
    } else {
        boss.core_->SetCustomWorldMatrix(collisionTransforms.core);
    }
    Vector4 coreColor = pose.coreColor;
    if (boss.hitFlashTime_ > 0.0f) {
        coreColor = pose.coreHitColor;
    } else if (boss.coreExposed_) {
        coreColor = pose.exposedCoreColor;
    }
    boss.core_->SetColor(coreColor);
    boss.core_->Update();


    for (size_t tentacle = 0; tentacle < kTentacleCount; ++tentacle) {
        const float azimuth = kTwoPi * static_cast<float>(tentacle) /
            static_cast<float>(kTentacleCount) + pose.tentacleAzimuthOffset;
        const float tentaclePhase =
            floatPhase * (1.0f + (tentacleWaveSpeed_[tentacle] - 1.0f) * pose.waveSpeedVariationWeight) + tentacleWavePhase_[tentacle] * pose.wavePhaseVariationWeight;
        const float tentacleAmplitude = tentacleWaveAmplitude_[tentacle];
        const float radialX = std::cos(azimuth);
        const float radialZ = std::sin(azimuth);
        const float rootRadius = pose.tentacleRootRadius * (1.0f - contractionAmount * pose.radialContraction);
        Vector3 joint = { radialX * rootRadius, pose.tentacleRootHeight + openLift, radialZ * rootRadius };
        const float contraction = std::sin(tentaclePhase * pose.contractionFrequency);
        float bend = pose.rootBend + contraction * pose.rootBendAmplitude * tentacleAmplitude -
            contractionAmount * pose.rootContractionBend;

        for (size_t segment = 0; segment < kSegmentsPerTentacle; ++segment) {
            const float index = static_cast<float>(segment);
            const float tipWeight = index / static_cast<float>(kSegmentsPerTentacle - 1);
            const float tipInfluence = tipWeight * tipWeight;
            const float waveDelay = index * pose.waveDelayPerSegment + index * index * pose.waveDelayAcceleration;
            const float delayedPhase = tentaclePhase * pose.bendWaveFrequency - waveDelay;
            const float tipCurl = std::sin(tentaclePhase * pose.tipCurlFrequency - index * pose.tipCurlDelay) *
                tipInfluence * pose.tipCurlAmplitude * tentacleAmplitude;
            bend += pose.bendPerSegment + std::sin(delayedPhase + azimuth * pose.bendAzimuthPhaseWeight) *
                (pose.bendWaveAmplitude + index * pose.bendWaveAmplitudePerSegment) * tentacleAmplitude + tipCurl -
                contractionAmount * (pose.contractionBend + index * pose.contractionBendPerSegment);
            const float sway = std::sin(tentaclePhase * pose.swayFrequency - index * pose.swayDelayPerSegment + azimuth) *
                (pose.swayAmplitude + index * pose.swayAmplitudePerSegment + tipInfluence * pose.swayTipAmplitude) * tentacleAmplitude;
            Vector3 down = {
                radialX * std::sin(bend) - radialZ * sway,
                -std::cos(bend),
                radialZ * std::sin(bend) + radialX * sway
            };

            const IceJellyfishAttackMotionContext attackMotionContext {
                tentacle, segment, tipWeight, joint, radialX, radialZ
            };
            down = boss.battleState_.ApplyAttackTentacleDirection(boss, attackMotionContext, down);

            down = Normalize(down);
            if (!softPoseInitialized_) {
                softDirections_[tentacle][segment] = down;
            } else if (poseDelta > 0.0f) {
                const float follow = MathUtility::ExpDecayBlend(
                    pose.rootFollowRate - tipWeight * pose.followRateTipReduction, poseDelta);
                softDirections_[tentacle][segment] = Normalize(
                    Lerp(softDirections_[tentacle][segment], down, follow));
            }
            down = softDirections_[tentacle][segment];
            const Vector3 up = down * -1.0f;
            const Vector3 tangent = { -radialZ, 0.0f, radialX };
            Vector3 right = Normalize(Cross(up, tangent));
            const Vector3 forward = Cross(right, up);
            float length = (pose.segmentBaseLength - index * pose.segmentLengthReduction) * pose.segmentLengthScale;
            const float stretch = 1.0f + std::sin(tentaclePhase - waveDelay) * (pose.stretchAmplitude + tipWeight * pose.stretchTipAmplitude);
            length *= stretch;
            const float width = (pose.segmentBaseWidth - index * pose.segmentWidthReduction) / std::sqrt(stretch);
            float endRatio = (pose.segmentBaseWidth - (index + 1.0f) * pose.segmentWidthReduction) / (pose.segmentBaseWidth - index * pose.segmentWidthReduction);
            if (segment + 1 == kSegmentsPerTentacle) { endRatio = pose.tipEndRatio; }
            Matrix4x4 local = MatrixMath::MakeIdentity4x4();
            local.m[0][0] = right.x * width;
            local.m[0][1] = right.y * width;
            local.m[0][2] = right.z * width;
            local.m[1][0] = up.x * length;
            local.m[1][1] = up.y * length;
            local.m[1][2] = up.z * length;
            local.m[2][0] = forward.x * width;
            local.m[2][1] = forward.y * width;
            local.m[2][2] = forward.z * width;
            local.m[3][0] = joint.x;
            local.m[3][1] = joint.y;
            local.m[3][2] = joint.z;
            Object3d& object = *boss.tentacles_[tentacle][segment];
            Matrix4x4& segmentWorld = collisionTransforms.tentacles[tentacle][segment];
            segmentWorld = MatrixMath::Multiply(local, bodyMatrix);
            const int32_t partIndex = boss.SegmentPartIndex(tentacle, segment);
            const float hitScale = boss.hitScales_[partIndex].Update(deltaTimeSeconds);
            if (hitScale > 1.0f) {
                object.SetCustomWorldMatrix(ScalePartWorld(segmentWorld, hitScale));
            } else {
                object.SetCustomWorldMatrix(segmentWorld);
            }
            const Vector4 baseTentacleColor = pose.tentacleColor;
            const Vector4 tentacleColor = boss.battleState_.ApplyAttackTentacleColor(
                boss, attackMotionContext, baseTentacleColor);
            object.SetColor(tentacleColor);
            object.SetVertexShaderParameters({ boss.animationTime_, pose.tentacleWaveAmplitude,
                tentacleWavePhase_[tentacle] - waveDelay, 1.0f + endRatio });
            object.SetShadowBoundsPadding(pose.tentacleWaveAmplitude *
                (pose.tentacleShadowPaddingBase + object.GetModelBoundsRadius() * pose.tentacleShadowPaddingRadiusFactor));
            object.Update();
            joint = joint + down * (length * pose.jointSpacingRatio);
        }
    }
    softPoseInitialized_ = true;
    UpdateIcePillarModelTransforms(boss);
}

// 氷柱の出現状態を、表示位置と大きさへ反映する。
void IceJellyfishPoseController::UpdateIcePillarModelTransforms(IceJellyfish& boss)
{
    if (!boss.battleState_.HasIcePillarModels()) return;

    const auto& pose = BossConfigLoader::Get().iceJellyfish.pose;
    const float scaleWeight = boss.battleState_.GetIcePillarModelScaleWeight();
    for (size_t index = 0; index < boss.battleState_.GetIcePillarModelPositions().size(); ++index) {
        Vector3 position = boss.battleState_.GetIcePillarModelPositions()[index];
        position.y += pose.pillarModelHeightOffset;
        const float heightVariation = pose.pillarBaseHeightVariation + static_cast<float>(index % 3) * pose.pillarHeightVariationStep;
        const Matrix4x4 matrix = MatrixMath::MakeAffineMatrix(
            Vector3 { pose.pillarModelWidth * scaleWeight, pose.pillarModelHeight * heightVariation * scaleWeight,
                pose.pillarModelWidth * scaleWeight },
            Vector3 { 0.0f, (static_cast<float>(index) - pose.pillarRotationCenterIndex) * pose.pillarRotationStep, 0.0f },
            position);
        boss.icePillarModels_[index]->SetCustomWorldMatrix(matrix);
        boss.icePillarModels_[index]->Update();
    }
}

