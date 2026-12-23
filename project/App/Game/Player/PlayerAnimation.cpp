#include "App/Game/Player/PlayerAnimation.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/3D/Object3d.h"
#include "Engine/Animation/AnimationActor.h"
#include "Engine/math/Easing.h"
#include "Engine/Camera/Camera.h"
#include <numbers>
#include "Engine/math/MatrixMath.h"
#include "Engine/math/MathUtility.h"
#include <cmath>
#include <functional>
#include <algorithm>

namespace {
constexpr const char* kSettingsOpenAnimationPath = "Characters/AI_Android/AI_Android_Settings_Open.gltf";
constexpr const char* kSettingsCameraNode = "SettingsTransitionCamera";
constexpr float kVictoryFps = 30.0f;

// 前後のキーを対称に評価し、ポーズに対するカメラの遅れを作らずに速度の段差をならす。
Matrix4x4 SampleVictoryCamera(PlayAnimation& sampler, const NodeAnimation& channel, float timeSeconds, float durationSeconds)
{
    constexpr int kRadiusFrames = 5;
    constexpr float kSigmaFrames = 1.35f;
    const float frame = timeSeconds * kVictoryFps;
    const int center = static_cast<int>(std::floor(frame));
    const auto reference = sampler.CalculateValue(channel.rotation, timeSeconds);
    Vector3 position {};
    Quaternion rotation { 0.0f, 0.0f, 0.0f, 0.0f };
    float totalWeight = 0.0f;
    for (int key = center - kRadiusFrames; key <= center + kRadiusFrames; ++key) {
        const float distance = (static_cast<float>(key) - frame) / kSigmaFrames;
        const float weight = std::exp(-0.5f * distance * distance);
        const float sampleSeconds = std::clamp(static_cast<float>(key) / kVictoryFps, 0.0f, durationSeconds);
        auto sample = sampler.CalculateValue(channel.rotation, sampleSeconds);
        if (Dot(reference, sample) < 0.0f) { sample = -sample; }
        rotation = rotation + sample * weight;
        position += sampler.CalculateValue(channel.translate, sampleSeconds) * weight;
        totalWeight += weight;
    }
    return MatrixMath::MakeAffineMatrix({ 1.0f, 1.0f, 1.0f }, Normalize(rotation), position * (1.0f / totalWeight));
}
// 受け渡し用画像と待機画像に共通する右外翼の頂点。演出最終姿勢のモデル座標。
constexpr std::array<Vector3, 2> kSettingsWingLandmarks{{
    { 0.884335f, 1.336787f, -0.261909f },
    { 0.853060f, 1.323522f, -0.262118f },
}};
constexpr const char* kWhiteWingActionsPath = "Characters/AI_Android/AI_Android_White_Wing_Actions.gltf";

// 角度変換・共通閾値
constexpr float kDegreesToRadians = std::numbers::pi_v<float> / 180.0f;
constexpr float kDegreesToHalfRadians = std::numbers::pi_v<float> / 360.0f;
constexpr float kMinVisualBankDivisor = 0.001f;
constexpr float kMinClipWeightThreshold = 0.001f;
constexpr float kInactiveHitClipTime = -1.0f;

// モデル(.gltf)書き出し仕様に紐づくクリップ定数
constexpr float kClipSourceFps = 24.0f;
constexpr std::array<float, 4> kCruiseClipPeakTimes{
    14.0f / kClipSourceFps,
    14.0f / kClipSourceFps,
    14.0f / kClipSourceFps,
    12.0f / kClipSourceFps,
};
constexpr float kCruiseClipInputThreshold = 0.025f;
constexpr float kSettingsPoseBlendEndProgress = 0.16f;
constexpr float kSettingsTransformBlendEndProgress = 0.62f;

// 関節ヒンジ回転を適用する。
void ApplyJointHingeRotation(Skeleton& skeleton, int32_t jointIndex, const Quaternion& baseRotation,
    const Vector3& hingeAxis, float halfAngleRadians)
{
    const Vector3 axis = hingeAxis * std::sin(halfAngleRadians);
    const Quaternion hingeTurn{ axis.x, axis.y, axis.z, std::cos(halfAngleRadians) };
    skeleton.SetJointRotation(jointIndex, MathUtility::MultiplyQuaternion(baseRotation, hingeTurn));
}

// ジョイント名から骨格内のインデックスを検索する。見つからなければ nullopt。
std::optional<int32_t> FindJointIndex(const Skeleton& skeleton, const std::string& name)
{
    const auto joint = skeleton.GetJointMap().find(name);
    if (joint == skeleton.GetJointMap().end()) { return std::nullopt; }
    return joint->second;
}
}

PlayerAnimation::PlayerAnimation() = default;
PlayerAnimation::~PlayerAnimation() = default;

// 飛行モデル・アニメーションクリップ・操舵連動ジョイントを初期化する。
void PlayerAnimation::Initialize(const std::string& flightModelPath, std::optional<Animation> preparedFlightAnimation,
    Camera* camera)
{
    const auto& visual = GetPlayerSettingsConfig().visual;
    flightVisual_.reset();
    wingFinJoints_.clear();
    cruiseLimbJoints_.clear();
    flightVisualVertical_ = 0.0f;
    flightVisualBank_ = 0.0f;
    settingsPresentationProgress_ = 1.0f;
    settingsVisualTransform_.reset();
    settingsOpenAnimation_ = {};
    victoryAnimation_ = {};
    flightClips_ = {};
    flightClipTimes_.fill(0.0f);
    hitClipTime_ = kInactiveHitClipTime;
    wingFinSteering_ = 0.0f;
    if (!flightModelPath.empty()) {
        flightVisual_ = std::make_unique<AnimationActor>();
        flightVisual_->Initialize(flightModelPath, std::move(preparedFlightAnimation));
        flightVisual_->SetSkeletonDebugVisible(false);
        flightVisual_->GetObject()->SetCamera(camera);
        flightVisual_->GetObject()->SetFrustumCullingEnabled(false);
        flightVisual_->GetObject()->SetAlphaCutoff(visual.flightModelAlphaCutoff);

        const Skeleton& skeleton = *flightVisual_->GetSkeleton();
        if (skeleton.GetJointMap().contains("Wing_Flap_L")) {
            constexpr uint32_t kVictoryClipIndex = 1;
            victoryAnimation_ = AnimationLoder::LoadAnimationFile("resources/Models", flightModelPath, kVictoryClipIndex);
            settingsOpenAnimation_ = AnimationLoder::LoadAnimationFile("resources/Models", kSettingsOpenAnimationPath);
            for (uint32_t i = 0; i < flightClips_.size(); ++i) {
                if (i == UnusedFlightClip) { continue; }
                flightClips_[i] = AnimationLoder::LoadAnimationFile("resources/Models", kWhiteWingActionsPath, i);
            }
        }
        struct LimbResponse {
            const char* name;
            Vector3 axis;
            float lateralDegrees;
            float verticalDegrees;
        };
        constexpr LimbResponse kLimbResponses[] = {
            { "J_Bip_L_LowerArm", { 0, 0, 1 }, 5.0f, -3.0f },
            { "J_Bip_R_LowerArm", { 0, 0, 1 }, 5.0f, 3.0f },
            { "J_Bip_L_Hand",     { 0, 0, 1 }, 3.0f, -2.0f },
            { "J_Bip_R_Hand",     { 0, 0, 1 }, 3.0f, 2.0f },
            { "J_Bip_L_LowerLeg", { 1, 0, 0 }, 9.0f, 10.0f },
            { "J_Bip_R_LowerLeg", { 1, 0, 0 }, -9.0f, 10.0f },
            { "J_Bip_L_Foot",     { 1, 0, 0 }, 5.0f, 5.0f },
            { "J_Bip_R_Foot",     { 1, 0, 0 }, -5.0f, 5.0f },
        };
        for (const auto& response : kLimbResponses) {
            const auto jointIndex = FindJointIndex(skeleton, response.name);
            if (!jointIndex) { continue; }
            cruiseLimbJoints_.push_back({ *jointIndex, response.axis,
                response.lateralDegrees, response.verticalDegrees });
        }

        const std::array<std::pair<const char*, float>, 2> wingResponses{{
            { "Wing_Flap_", visual.wingFlapMaxDegrees },
            { "Wing_Tip_", visual.wingTipMaxDegrees },
        }};
        for (const char side : { 'L', 'R' }) {
            for (const auto& [prefix, degrees] : wingResponses) {
                const auto jointIndex = FindJointIndex(skeleton, std::string(prefix) + side);
                if (!jointIndex) { continue; }
                const auto& rest = skeleton.GetJoints()[*jointIndex].GetTransform();
                wingFinJoints_.push_back({ *jointIndex, rest.rotate, rest.translate,
                    degrees * kDegreesToRadians, side == 'R' });
            }
        }
    }
}

// 左右アサルト銃口ジョイントのワールド座標を返す。
std::optional<Vector3> PlayerAnimation::GetAssaultMuzzlePosition(bool isLeft) const
{
    if (!flightVisual_) { return std::nullopt; }

    const Skeleton& skeleton = *flightVisual_->GetSkeleton();
    const char* jointName = isLeft ? "Assault_Muzzle_L" : "Assault_Muzzle_R";
    const auto jointIndex = FindJointIndex(skeleton, jointName);
    if (!jointIndex) { return std::nullopt; }

    const Vector3 modelPosition = MatrixMath::Transform(
        Vector3{}, skeleton.GetJoints()[*jointIndex].GetSkeletonSpaceMatrix());
    // 描画と発射で同じ位置を使用。左右共通の正のXは機体の外側を指す。
    const auto& settings = GetPlayerSettingsConfig();
    Vector3 offset = settings.wingPods.muzzleOffset;
    if (isLeft) { offset.x = -offset.x; }
    return MatrixMath::Transform(modelPosition + offset * (1.0f / settings.core.flightVisualScale),
        flightVisual_->GetObject()->GetWorldMatrix());
}

// 機体のピッチ角に見た目用の倍率・上限・前傾角を適用する。
float PlayerAnimation::CalculateFlightVisualPitch(float pitchRadians)
{
    const auto& core = GetPlayerSettingsConfig().core;
    return std::clamp(pitchRadians * core.verticalVisualPitchRatio,
        -core.maxVerticalVisualPitchRadians, core.maxVerticalVisualPitchRadians) + core.forwardLeanRadians;
}

// 現在のバンク角を最大バンク角で割った正規化値（-1〜1目安）を返す。
float PlayerAnimation::CalculateNormalizedBank() const
{
    const float maxVisualBank = (std::max)(kMinVisualBankDivisor, GetPlayerSettingsConfig().core.maxVisualBankRadians);
    return flightVisualBank_ / maxVisualBank;
}

// 左右バンク・上昇・下降の4方向クリップ用の重み配列を返す。
std::array<float, 4> PlayerAnimation::CalculateCruiseClipWeights(float normalizedBank) const
{
    return { -normalizedBank, normalizedBank, flightVisualVertical_, -flightVisualVertical_ };
}

// 操舵入力から機体バンク角・翼ひれ・上下傾きを滑らかに追従させる。
void PlayerAnimation::UpdateSteering(const Vector2& steering, float deltaTimeSeconds)
{
    const auto& config = GetPlayerSettingsConfig();
    const auto& visual = config.visual;
    const float horizontalInput = std::clamp(steering.x, -1.0f, 1.0f);
    const float verticalInput = std::clamp(steering.y, -1.0f, 1.0f);

    flightVisualBank_ = MathUtility::ApproachExp(flightVisualBank_, config.core.maxVisualBankRadians * horizontalInput, visual.visualBankResponse, deltaTimeSeconds);
    wingFinSteering_ = MathUtility::ApproachExp(wingFinSteering_, horizontalInput, visual.wingFinResponse, deltaTimeSeconds);
    flightVisualVertical_ = MathUtility::ApproachExp(flightVisualVertical_, verticalInput, visual.limbResponse, deltaTimeSeconds);
}

// 操舵によるバンク角・翼ひれ・上下傾きを初期状態に戻す。
void PlayerAnimation::ResetSteering()
{
    flightVisualVertical_ = 0.0f;
    flightVisualBank_ = 0.0f;
    wingFinSteering_ = 0.0f;
}

// クリア演出などで翼の傾きと翼ひれを水平へ戻す。
void PlayerAnimation::LevelWings(float blend)
{
    flightVisualBank_ = std::lerp(flightVisualBank_, 0.0f, blend);
    wingFinSteering_ = std::lerp(wingFinSteering_, 0.0f, blend);
}

// 通常飛行時のクリップ進行と巡航ポーズ更新を行う。
void PlayerAnimation::UpdateFlight(float deltaTimeSeconds)
{
    if (!flightVisual_) { return; }
    AdvanceFlightClips(deltaTimeSeconds);
    UpdateCruise(deltaTimeSeconds);
}

// スキニングモデルへ現在の巡航ポーズを適用して更新する。
void PlayerAnimation::UpdateCruise(float deltaTimeSeconds)
{
    if (flightVisual_) {
        flightVisual_->Update(deltaTimeSeconds, std::bind_front(&PlayerAnimation::ApplyCruisePose, this));
    }
}

// 指定クリップを進行度（0〜1）で評価して骨格へ適用する。
void PlayerAnimation::ApplyPose(size_t clipIndex, float progress, Skeleton& skeleton)
{
    const auto& clip = flightClips_[clipIndex];
    float weight = 1.0f;
    if (clipIndex == DeathFall) {
        const auto& visual = GetPlayerSettingsConfig().visual;
        weight = Easing::SmoothStep(progress / visual.deathFallFadeInProgress);
    }
    ApplyFlightClip(skeleton, clip, progress * clip.duration, weight);
}

// 墜落進行度（0〜1）に合わせて死亡落下ポーズを更新する。
void PlayerAnimation::UpdateDeath(float fallProgress)
{
    if (!flightVisual_) { return; }
    flightVisual_->Update(0.0f, std::bind_front(&PlayerAnimation::ApplyPose, this, DeathFall, fallProgress));
}

// ロール進行度（0〜1）と向きに合わせてロール演出ポーズを更新する。
void PlayerAnimation::UpdateRoll(float rollProgress, bool isRollingRight)
{
    if (!flightVisual_) { return; }
    auto clipIndex = RollLeft;
    if (isRollingRight) { clipIndex = RollRight; }
    flightVisual_->Update(0.0f, std::bind_front(&PlayerAnimation::ApplyPose, this, clipIndex, rollProgress));
}

// 死亡移行時の初期回転に現在の飛行見た目ピッチ・バンクを引き継ぐ。
void PlayerAnimation::ApplyDeathRotation(Vector3& rotation) const
{
    if (!flightVisual_) { return; }
    rotation.x = CalculateFlightVisualPitch(rotation.x);
    rotation.z += flightVisualBank_;
}

// 機体の基準姿勢に飛行補助の傾き・腰高さを反映してモデルへ適用する。
void PlayerAnimation::ApplyTransform(const EulerTransform& transform, bool useFlightVisualAssist, bool isAlive)
{
    if (flightVisual_) {
        const auto& core = GetPlayerSettingsConfig().core;
        const Vector3 visualScale = transform.scale * core.flightVisualScale;
        Vector3 visualRotation = transform.rotate;
        if (useFlightVisualAssist) {
            if (isAlive) { visualRotation.x = CalculateFlightVisualPitch(visualRotation.x); }
            visualRotation.z += flightVisualBank_;
        }
        const Matrix4x4 visualTransform = MatrixMath::MakeAffineMatrix(
            visualScale, visualRotation, transform.translate);
        flightVisual_->SetScale(visualScale);
        flightVisual_->SetRotate(visualRotation);
        flightVisual_->SetTranslate(MatrixMath::Transform(
            {0.0f, -core.cruiseHipHeight, 0.0f}, visualTransform));
        flightVisual_->GetObject()->Update();
    }
}

// 羽ばたき・4方向姿勢・被弾クリップの再生時刻を進める。
void PlayerAnimation::AdvanceFlightClips(float deltaTime)
{
    if (flightClips_[Wingbeat].duration <= 0.0f) { return; }
    flightClipTimes_[Wingbeat] = std::fmod(
        flightClipTimes_[Wingbeat] + deltaTime, flightClips_[Wingbeat].duration);
    const auto& visual = GetPlayerSettingsConfig().visual;
    const auto weights = CalculateCruiseClipWeights(CalculateNormalizedBank());
    for (size_t i = 0; i < weights.size(); ++i) {
        auto& time = flightClipTimes_[kCruisePoseClips[i]];
        const bool hasInput = weights[i] > kCruiseClipInputThreshold;
        const float target = hasInput ? kCruiseClipPeakTimes[i] : 0.0f;
        const float response = hasInput ? visual.cruiseClipEngageResponse : visual.cruiseClipReturnResponse;
        time = MathUtility::ApproachExp(time, target, response, deltaTime);
    }
    if (hitClipTime_ >= 0.0f) {
        hitClipTime_ += deltaTime;
        if (hitClipTime_ >= flightClips_[HitReact].duration) { hitClipTime_ = kInactiveHitClipTime; }
    }
}

// 巡航姿勢を適用する。
void PlayerAnimation::ApplyCruisePose(Skeleton& skeleton)
{
    const auto& visual = GetPlayerSettingsConfig().visual;
    const float steering = CalculateNormalizedBank();
    if (flightClips_[Wingbeat].duration > 0.0f) {
        UpdateWingFinPose(skeleton, wingFinSteering_ * visual.wingFinSteeringScaleWithWingbeat);
        ApplyFlightClip(skeleton, flightClips_[Wingbeat], flightClipTimes_[Wingbeat], visual.wingbeatClipWeight, true);
        const auto weights = CalculateCruiseClipWeights(steering);
        for (size_t i = 0; i < weights.size(); ++i) {
            ApplyFlightClip(skeleton, flightClips_[kCruisePoseClips[i]], flightClipTimes_[kCruisePoseClips[i]],
                visual.cruisePoseClipMaxWeight * Easing::SmoothStep(weights[i]), true);
        }
    } else {
        UpdateCruiseLimbPose(skeleton, steering);
        UpdateWingFinPose(skeleton, wingFinSteering_);
    }
    if (hitClipTime_ >= 0.0f) {
        const auto& clip = flightClips_[HitReact];
        const float envelope = (std::min)(
            hitClipTime_ / visual.hitReactFadeInSeconds,
            (clip.duration - hitClipTime_) / visual.hitReactFadeOutSeconds);
        ApplyFlightClip(skeleton, clip, hitClipTime_, Easing::SmoothStep(envelope), true);
    }
    if (!settingsVisualTransform_ || settingsOpenAnimation_.duration <= 0.0f) {
        return;
    }

    const float progress = settingsPresentationProgress_;
    const float time = progress * settingsOpenAnimation_.duration;
    const float blend = Easing::SmoothStep(progress / kSettingsPoseBlendEndProgress);
    ApplyFlightClip(skeleton, settingsOpenAnimation_, time, blend);
}

// 指定クリップの姿勢を現在の骨格へ上書きまたは加算合成する。
void PlayerAnimation::ApplyFlightClip(Skeleton& skeleton, const Animation& clip, float time, float weight, bool additive)
{
    if (weight <= kMinClipWeightThreshold || clip.duration <= 0.0f) { return; }
    auto& sampler = *flightVisual_->GetPlayAnimation();
    for (const auto& [name, channel] : clip.nodeAnimations) {
        const auto jointIndex = FindJointIndex(skeleton, name);
        if (!jointIndex || channel.rotation.empty()) { continue; }
        const auto index = *jointIndex;
        auto transform = skeleton.GetJoints()[index].GetTransform();
        const Quaternion sampled = sampler.CalculateValue(channel.rotation, time);
        if (additive) {
            Quaternion base = channel.rotation.front().value;
            if (&clip == &flightClips_[Wingbeat]) {
                // Preserve the intentional inward bend on the first frame of the loop.
                const auto wing = std::ranges::find(wingFinJoints_, index, &WingFinJoint::index);
                if (wing != wingFinJoints_.end()) { base = wing->restRotation; }
            }
            const Quaternion inverseBase { -base.x, -base.y, -base.z, base.w };
            const Quaternion offset = MathUtility::MultiplyQuaternion(inverseBase, sampled);
            const Quaternion weighted = Slerp({ 0.0f, 0.0f, 0.0f, 1.0f }, offset, weight);
            transform.rotate = Normalize(MathUtility::MultiplyQuaternion(transform.rotate, weighted));
        } else {
            transform.rotate = Slerp(transform.rotate, sampled, weight);
            if (&clip == &settingsOpenAnimation_ && !channel.translate.empty()) {
                const Vector3 target = sampler.CalculateValue(channel.translate, time);
                transform.translate = transform.translate + (target - transform.translate) * weight;
            }
        }
        skeleton.SetJointTransform(index, transform);
    }
}

// 巡航脚姿勢を更新する。
void PlayerAnimation::UpdateCruiseLimbPose(Skeleton& skeleton, float steering)
{
    for (const auto& limb : cruiseLimbJoints_) {
        const float degrees = steering * limb.horizontalDegrees +
            flightVisualVertical_ * limb.verticalDegrees;
        const float halfAngle = degrees * kDegreesToHalfRadians;
        const auto& cruiseRotation = skeleton.GetJoints()[limb.index].GetTransform().rotate;
        ApplyJointHingeRotation(skeleton, limb.index, cruiseRotation, limb.hingeAxis, halfAngle);
    }
}

// 翼ひれ姿勢を更新する。
void PlayerAnimation::UpdateWingFinPose(Skeleton& skeleton, float steering)
{
    const float closingSweepRatio = GetPlayerSettingsConfig().core.closingSweepRatio;
    constexpr Vector3 kFinHingeAxis { 0.0f, 1.0f, 0.0f };
    for (const auto& fin : wingFinJoints_) {
        // 巡航クリップに翼の位置キーがないので、ポーズ演出の移動をここで戻す。
        auto transform = skeleton.GetJoints()[fin.index].GetTransform();
        transform.translate = fin.restTranslation;
        skeleton.SetJointTransform(fin.index, transform);
        const bool isOpening = (steering > 0.0f) == fin.opensOnRightSteering;
        float sweep = closingSweepRatio;
        if (isOpening) { sweep = 1.0f; }
        const float halfAngle = 0.5f * steering * fin.maxAngleRadians * sweep;
        ApplyJointHingeRotation(skeleton, fin.index, fin.restRotation, kFinHingeAxis, halfAngle);
    }
}

void PlayerAnimation::ApplyVictoryPose(float timeSeconds, Skeleton& skeleton)
{
    flightVisual_->GetPlayAnimation()->ApplyAnimation(skeleton, victoryAnimation_, timeSeconds);
}

std::optional<PlayerAnimation::VictoryCamera> PlayerAnimation::UpdateVictory(float progress)
{
    const auto track = victoryAnimation_.nodeAnimations.find("VictoryCamera");
    if (!flightVisual_ || victoryAnimation_.duration <= 0.0f || track == victoryAnimation_.nodeAnimations.end() ||
        track->second.translate.empty() || track->second.rotation.empty()) { return std::nullopt; }

    const float timeSeconds = progress * victoryAnimation_.duration;
    flightVisual_->Update(0.0f, std::bind_front(&PlayerAnimation::ApplyVictoryPose, this, timeSeconds));
    auto& sampler = *flightVisual_->GetPlayAnimation();
    const auto cameraLocal = SampleVictoryCamera(sampler, track->second, timeSeconds, victoryAnimation_.duration);
    // glTFカメラの視線は-Z。自機の拡大率は位置にだけ残し、ロールも再現する。
    const auto cameraWorld = MatrixMath::Multiply(
        MatrixMath::Multiply(MatrixMath::MakeRotateYMatrix(std::numbers::pi_v<float>), cameraLocal),
        flightVisual_->GetObject()->GetWorldMatrix());
    const Vector3 right = Normalize(MathUtility::TransformDirection({ 1.0f, 0.0f, 0.0f }, cameraWorld));
    const Vector3 up = Normalize(MathUtility::TransformDirection({ 0.0f, 1.0f, 0.0f }, cameraWorld));
    const Vector3 forward = Normalize(MathUtility::TransformDirection({ 0.0f, 0.0f, 1.0f }, cameraWorld));
    const Vector3 rotation { std::atan2(up.z, forward.z), std::asin(std::clamp(right.z, -1.0f, 1.0f)),
        std::atan2(-right.y, right.x) };

    // Assimpが取り込まないVictoryFingerGun.extras.verticalFovRadians。37コマ目以降は固定。
    constexpr std::array kVerticalFovRadians {
        0.449998f, 0.450009f, 0.450081f, 0.450277f, 0.450660f, 0.451292f, 0.453785f, 0.459282f,
        0.467184f, 0.476881f, 0.487691f, 0.498950f, 0.510462f, 0.522147f, 0.533910f, 0.545260f,
        0.554072f, 0.557616f, 0.557386f, 0.555779f, 0.551463f, 0.541393f, 0.525492f, 0.506810f,
        0.487651f, 0.468842f, 0.450788f, 0.433830f, 0.418403f, 0.404857f, 0.393437f, 0.384311f,
        0.377635f, 0.373466f, 0.371433f, 0.370788f, 0.370696f
    };
    const float frame = (std::min)(timeSeconds * kVictoryFps, static_cast<float>(kVerticalFovRadians.size() - 1));
    const size_t index = (std::min)(static_cast<size_t>(frame), kVerticalFovRadians.size() - 2);
    const float fov = std::lerp(kVerticalFovRadians[index], kVerticalFovRadians[index + 1], frame - static_cast<float>(index));
    return VictoryCamera { MathUtility::GetMatrixTranslation(cameraWorld), rotation, fov };
}

// 設定画面演出時の機体配置・カメラ相対姿勢・専用アニメを更新する。
void PlayerAnimation::SetSettingsPresentation(Camera* camera, float progress, bool isActive)
{
    if (!camera || !flightVisual_) { return; }
    auto* visual = flightVisual_->GetObject();
    if (!isActive) {
        if (!settingsVisualTransform_) { return; }
        const auto saved = *settingsVisualTransform_;
        settingsVisualTransform_.reset();
        settingsPresentationProgress_ = 1.0f;
        visual->SetTranslate(saved.translate);
        visual->SetRotate(saved.rotate);
        flightVisual_->Update(0.0f, std::bind_front(&PlayerAnimation::ApplyCruisePose, this));
        return;
    }

    const auto track = settingsOpenAnimation_.nodeAnimations.find(kSettingsCameraNode);
    if (track == settingsOpenAnimation_.nodeAnimations.end() || track->second.translate.empty() ||
        track->second.rotation.empty()) { return; }
    if (!settingsVisualTransform_) {
        settingsVisualTransform_ = EulerTransform{ visual->GetScale(), visual->GetRotate(), visual->GetTranslate() };
    }
    settingsPresentationProgress_ = progress;

    const float time = progress * settingsOpenAnimation_.duration;
    auto& sampler = *flightVisual_->GetPlayAnimation();
    const auto& channel = track->second;
    const Vector3 localPosition = sampler.CalculateValue(channel.translate, time);
    const Quaternion localRotation = sampler.CalculateValue(channel.rotation, time);
    const auto authoredCamera = MatrixMath::Multiply(
        MatrixMath::MakeRotateYMatrix(std::numbers::pi_v<float>),
        MatrixMath::MakeAffineMatrix({ 1.0f, 1.0f, 1.0f }, localRotation, localPosition));
    const auto& saved = *settingsVisualTransform_;
    // Blenderでのカメラとの位置関係を、固定されたゲームカメラの前で再現する。
    const auto modelWorld = MatrixMath::Multiply(
        MatrixMath::Multiply(MatrixMath::Inverse(authoredCamera), MatrixMath::Matrix4x4MakeScaleMatrix(saved.scale)),
        camera->GetWorldMatrix());
    const Vector3 position = MathUtility::GetMatrixTranslation(modelWorld);
    const Vector3 right = Normalize(MathUtility::TransformDirection({ 1.0f, 0.0f, 0.0f }, modelWorld));
    const Vector3 up = Normalize(MathUtility::TransformDirection({ 0.0f, 1.0f, 0.0f }, modelWorld));
    const Vector3 forward = Normalize(MathUtility::TransformDirection({ 0.0f, 0.0f, 1.0f }, modelWorld));
    const Vector3 angle{ std::atan2(up.z, forward.z), std::asin(std::clamp(right.z, -1.0f, 1.0f)),
        std::atan2(-right.y, right.x) };
    const float blend = Easing::SmoothStep(progress / kSettingsTransformBlendEndProgress);
    visual->SetTranslate(saved.translate + (position - saved.translate) * blend);
    visual->SetRotate({
        MathUtility::LerpAngleRadians(saved.rotate.x, angle.x, blend),
        MathUtility::LerpAngleRadians(saved.rotate.y, angle.y, blend),
        MathUtility::LerpAngleRadians(saved.rotate.z, angle.z, blend),
    });
    flightVisual_->Update(0.0f, std::bind_front(&PlayerAnimation::ApplyCruisePose, this));
}

// 設定画面のUI合わせ用に、右外翼の基準点2か所のスクリーンUV座標を返す。
std::optional<std::array<Vector2, 2>> PlayerAnimation::GetSettingsWingScreenMatch(Camera* camera) const
{
    if (!camera || !flightVisual_ || !settingsVisualTransform_ ||settingsPresentationProgress_ < 1.0f) { return std::nullopt; }

    const auto& modelWorld = flightVisual_->GetObject()->GetWorldMatrix();
    const auto viewProjection = camera->GetUnjitteredViewProjectionMatrix();
    std::array<Vector2, 2> points{};
    for (size_t i = 0; i < points.size(); ++i) {
        const Vector3 world = MatrixMath::Transform(kSettingsWingLandmarks[i], modelWorld);
        const Vector3 clip = MatrixMath::Transform(world, viewProjection);
        if (!ValueValidation::IsFinite(clip) || clip.z < 0.0f || clip.z > 1.0f) {
            return std::nullopt;
        }
        points[i] = { (clip.x + 1.0f) * 0.5f, (1.0f - clip.y) * 0.5f };
    }
    return points;
}
