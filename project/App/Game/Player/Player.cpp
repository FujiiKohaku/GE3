#include "App/Game/Player/Player.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/3D/Model.h"
#include "Engine/3D/Object3d.h"
#include "Engine/Animation/AnimationActor.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/debugcamera/DebugCameraController.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Stage/StageRail.h"
#include <cmath>
#include "App/Game/Common/CombatTarget.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/math/Easing.h"
#include "App/Game/Enemy/BaseEnemy.h"
#include <algorithm>
#include "Engine/audio/SoundManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/Input/Input.h"
#include "Engine/CollisionManager/CollisionManager.h"
#include "Engine/Debug/DebugRenderer.h"
#include "Engine/Winapp/WinApp.h"
#include <numbers>
#include "Engine/math/MatrixMath.h"
#include "Engine/math/MathUtility.h"
#include "Engine/3D/Object3dManager.h"
#include <cassert>
#include <functional>

namespace {
constexpr const char* kSettingsOpenAnimationPath = "Characters/AI_Android/AI_Android_Settings_Open.gltf";
constexpr const char* kSettingsCameraNode = "SettingsTransitionCamera";
// 受け渡し用画像と待機画像に共通する右外翼の頂点。演出最終姿勢のモデル座標。
constexpr std::array<Vector3, 2> kSettingsWingLandmarks{{
    { 0.884335f, 1.336787f, -0.261909f },
    { 0.853060f, 1.323522f, -0.262118f },
}};
constexpr const char* kWhiteWingActionsPath = "Characters/AI_Android/AI_Android_White_Wing_Actions.gltf";
constexpr float kInvincibilityToleranceSeconds = 0.000001f;
constexpr float kBlinkStepTolerance = 0.00001f;

// 関節ヒンジ回転を適用する。
void ApplyJointHingeRotation(Skeleton& skeleton, int32_t jointIndex, const Quaternion& baseRotation,
    const Vector3& hingeAxis, float halfAngleRadians)
{
    const Vector3 axis = hingeAxis * std::sin(halfAngleRadians);
    const Quaternion hingeTurn{ axis.x, axis.y, axis.z, std::cos(halfAngleRadians) };
    skeleton.SetJointRotation(jointIndex, MathUtility::MultiplyQuaternion(baseRotation, hingeTurn));
}
}

Player::Player() = default;

std::optional<Vector3> Player::GetAssaultMuzzlePosition(bool isLeft) const
{
    if (!flightVisual_) { return std::nullopt; }

    const Skeleton& skeleton = *flightVisual_->GetSkeleton();
    const char* jointName = isLeft ? "Assault_Muzzle_L" : "Assault_Muzzle_R";
    const auto joint = skeleton.GetJointMap().find(jointName);
    if (joint == skeleton.GetJointMap().end()) { return std::nullopt; }

    const Vector3 modelPosition = MatrixMath::Transform(
        Vector3{}, skeleton.GetJoints()[joint->second].GetSkeletonSpaceMatrix());
    return MatrixMath::Transform(modelPosition, flightVisual_->GetObject()->GetWorldMatrix());
}

// 使用クラス：本クラス。保持している位置・回転・拡大率を描画オブジェクトへ渡す。
float Player::CalculateFlightVisualPitch(float pitchRadians)
{
    const auto& core = GetPlayerSettingsConfig().core;
    return std::clamp(pitchRadians * core.verticalVisualPitchRatio,
        -core.maxVerticalVisualPitchRadians, core.maxVerticalVisualPitchRadians) + core.forwardLeanRadians;
}

int Player::GetMaxHp() const
{
    return GetPlayerSettingsConfig().core.maxHp;
}

// Player
// Playerの姿勢と公開APIを保持し、登場・戦闘・死亡の更新を各Stateへ委譲する。

// 機体のモデルと武器を準備し、照準と移動の初期状態を揃える。
void Player::Initialize(Model* model, const std::string& flightModelPath,
    std::optional<Animation> preparedFlightAnimation)
{
    assert(model != nullptr);
    ReloadPlayerSettingsConfig();
    currentHp_ = GetPlayerSettingsConfig().core.maxHp;

    const auto& visual = GetPlayerSettingsConfig().visual;
    object_ = std::make_unique<Object3d>();
    object_->Initialize(Object3dManager::GetInstance());
    object_->SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
    object_->SetNormalMap("resources/Textures/Normals/metal_detail.png", visual.normalMapStrength);
    object_->SetCastShadow(true);
    object_->SetReceiveShadow(true);
    object_->SetEnableLighting(true);
    object_->SetModel(model);
    object_->SetSurfaceProperties(visual.bodyRoughness, visual.bodyMetallic, visual.bodySpecularStrength);

    if (camera_ != nullptr) {
        object_->SetCamera(camera_);
    }

    flightVisual_.reset();
    wingFinJoints_.clear();
    cruiseLimbJoints_.clear();
    flightVisualVertical_ = 0.0f;
    flightVisualBank_ = 0.0f;
    settingsPresentationProgress_ = 1.0f;
    settingsVisualTransform_.reset();
    settingsOpenAnimation_ = {};
    flightClips_ = {};
    flightClipTimes_.fill(0.0f);
    hitClipTime_ = -1.0f;
    wingFinSteering_ = 0.0f;
    if (!flightModelPath.empty()) {
        flightVisual_ = std::make_unique<AnimationActor>();
        flightVisual_->Initialize(flightModelPath, std::move(preparedFlightAnimation));
        flightVisual_->SetSkeletonDebugVisible(false);
        flightVisual_->GetObject()->SetCamera(camera_);
        flightVisual_->GetObject()->SetFrustumCullingEnabled(false);
        flightVisual_->GetObject()->SetAlphaCutoff(visual.flightModelAlphaCutoff);

        const Skeleton& skeleton = *flightVisual_->GetSkeleton();
        if (skeleton.GetJointMap().contains("Wing_Flap_L")) {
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
        constexpr LimbResponse limbResponses[] = {
            { "J_Bip_L_LowerArm", { 0, 0, 1 }, 5.0f, -3.0f },
            { "J_Bip_R_LowerArm", { 0, 0, 1 }, 5.0f, 3.0f },
            { "J_Bip_L_Hand",     { 0, 0, 1 }, 3.0f, -2.0f },
            { "J_Bip_R_Hand",     { 0, 0, 1 }, 3.0f, 2.0f },
            { "J_Bip_L_LowerLeg", { 1, 0, 0 }, 9.0f, 10.0f },
            { "J_Bip_R_LowerLeg", { 1, 0, 0 }, -9.0f, 10.0f },
            { "J_Bip_L_Foot",     { 1, 0, 0 }, 5.0f, 5.0f },
            { "J_Bip_R_Foot",     { 1, 0, 0 }, -5.0f, 5.0f },
        };
        for (const auto& response : limbResponses) {
            const auto joint = skeleton.GetJointMap().find(response.name);
            if (joint == skeleton.GetJointMap().end()) { continue; }
            cruiseLimbJoints_.push_back({ joint->second, response.axis,
                response.lateralDegrees, response.verticalDegrees });
        }

        constexpr std::array<std::pair<const char*, float>, 2> wingResponses{{
            { "Wing_Flap_", 6.0f },
            { "Wing_Tip_", 11.0f },
        }};
        for (const char side : { 'L', 'R' }) {
            for (const auto& [prefix, degrees] : wingResponses) {
                const auto name = std::string(prefix) + side;
                const auto joint = skeleton.GetJointMap().find(name);
                if (joint == skeleton.GetJointMap().end()) { continue; }
                const int32_t index = joint->second;
                const auto& rest = skeleton.GetJoints()[index].GetTransform();
                wingFinJoints_.push_back({ index, rest.rotate, rest.translate,
                    degrees * std::numbers::pi_v<float> / 180.0f, side == 'R' });
            }
        }
    }

    weaponController_.Initialize();
    shield_.Initialize(camera_);

    transform_.scale = { 1.0f, 1.0f, 1.0f };
    transform_.rotate = { 0.0f, 0.0f, 0.0f };
    transform_.translate = GetPlayerSettingsConfig().core.initialPosition;
    InitializeMovement();

    // 初回描画前に飛行ポーズを適用
    if (flightVisual_) { flightVisual_->Update(0.0f); }
    ApplyTransform();

    // プレイヤー初期化時に、照準を画面中央へ置き、狙う距離を基準値に戻す。
    InitializeAim();
}

// 入力・被弾状態・移動・武器を更新し、最後に機体の姿勢を描画へ反映する。
void Player::Update(bool hasUpdatedFlightActions)
{
    shouldUpdateWeaponsAfterCamera_ = false;
    if (object_ == nullptr || TimeManager::GetInstance()->GetDeltaTime() <= 0.0f) {
        // 未初期化・時間停止中は、入力や弾を含めて更新を進めない。
        return;
    }
    if (state_ == State::Entry) {
        entryState_.Update(*this);
    }
    switch (state_) {
    case State::Battle:
        if (!hasUpdatedFlightActions) {
            UpdateFlightActionState();
        }
        battleState_.Update(*this);
        break;
    case State::Dead:
        deadState_.Update(*this);
        break;
    case State::Entry:
        break;
    }
    if (shield_.IsActive() && !IsDead()) {
        EffectManager::GetInstance()->RequestCombatLight(CombatLight::Shield, GetShieldCollisionSphere().center);
    }
    if (flightVisual_) {
        const float delta = TimeManager::GetInstance()->GetDeltaTime();
        if (state_ == State::Dead) {
            const auto& clip = flightClips_[DeathFall];
            flightVisual_->Update(0.0f, [this, &clip](Skeleton& skeleton) {
                const float progress = deadState_.GetFallProgress();
                ApplyFlightClip(skeleton, clip, progress * clip.duration, Easing::SmoothStep(progress * 10.0f));
            });
        } else {
            AdvanceFlightClips(delta);
            flightVisual_->Update(delta, std::bind_front(&Player::ApplyCruisePose, this));
        }
    }
}

void Player::AdvanceFlightClips(float deltaTime)
{
    if (flightClips_[Wingbeat].duration <= 0.0f) { return; }
    flightClipTimes_[Wingbeat] = std::fmod(
        flightClipTimes_[Wingbeat] + deltaTime, flightClips_[Wingbeat].duration);
    const float maxVisualBank = (std::max)(0.001f, GetPlayerSettingsConfig().core.maxVisualBankRadians);
    const float bank = flightVisualBank_ / maxVisualBank;
    const std::array weights{ -bank, bank, flightVisualVertical_, -flightVisualVertical_ };
    constexpr std::array peakTimes{ 14.0f / 24.0f, 14.0f / 24.0f, 14.0f / 24.0f, 12.0f / 24.0f };
    for (size_t i = 0; i < weights.size(); ++i) {
        auto& time = flightClipTimes_[kCruisePoseClips[i]];
        const bool hasInput = weights[i] > 0.025f;
        const float target = hasInput ? peakTimes[i] : 0.0f;
        const float response = hasInput ? 11.0f : 8.0f;
        time = std::lerp(time, target, 1.0f - std::exp(-response * deltaTime));
    }
    if (hitClipTime_ >= 0.0f) {
        hitClipTime_ += deltaTime;
        if (hitClipTime_ >= flightClips_[HitReact].duration) { hitClipTime_ = -1.0f; }
    }
}

// 巡航姿勢を適用する。
void Player::ApplyCruisePose(Skeleton& skeleton)
{
    const float maxVisualBank = (std::max)(0.001f, GetPlayerSettingsConfig().core.maxVisualBankRadians);
    const float steering = flightVisualBank_ / maxVisualBank;
    if (flightClips_[Wingbeat].duration > 0.0f) {
        UpdateWingFinPose(skeleton, wingFinSteering_ * 0.30f);
        ApplyFlightClip(skeleton, flightClips_[Wingbeat], flightClipTimes_[Wingbeat], 0.80f, true);
        const std::array weights{ -steering, steering, flightVisualVertical_, -flightVisualVertical_ };
        for (size_t i = 0; i < weights.size(); ++i) {
            ApplyFlightClip(skeleton, flightClips_[kCruisePoseClips[i]], flightClipTimes_[kCruisePoseClips[i]],
                0.75f * Easing::SmoothStep(weights[i]), true);
        }
    } else {
        UpdateCruiseLimbPose(skeleton, steering);
        UpdateWingFinPose(skeleton, wingFinSteering_);
    }
    if (hitClipTime_ >= 0.0f) {
        const auto& clip = flightClips_[HitReact];
        const float envelope = (std::min)(hitClipTime_ / 0.06f, (clip.duration - hitClipTime_) / 0.18f);
        ApplyFlightClip(skeleton, clip, hitClipTime_, Easing::SmoothStep(envelope), true);
    }
    if (!settingsVisualTransform_ || settingsOpenAnimation_.duration <= 0.0f) {
        return;
    }

    const float progress = settingsPresentationProgress_;
    const float time = progress * settingsOpenAnimation_.duration;
    const float blend = Easing::SmoothStep(progress / 0.16f);
    ApplyFlightClip(skeleton, settingsOpenAnimation_, time, blend);
}

void Player::ApplyFlightClip(Skeleton& skeleton, const Animation& clip, float time, float weight, bool additive)
{
    if (weight <= 0.001f || clip.duration <= 0.0f) { return; }
    auto& sampler = *flightVisual_->GetPlayAnimation();
    for (const auto& [name, channel] : clip.nodeAnimations) {
        const auto joint = skeleton.GetJointMap().find(name);
        if (joint == skeleton.GetJointMap().end() || channel.rotation.empty()) { continue; }
        const auto index = joint->second;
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

// PlayerEntryState
// プレイヤー登場状態を更新する。
void PlayerEntryState::Update(Player& player)
{
    player.ChangeState(Player::State::Battle);
}

// PlayerBattleState
// プレイヤー戦闘の状態を更新する。
void PlayerBattleState::Update(Player& player)
{
    Input* input = Input::GetInstance();
    if (input == nullptr) {
        return;
    }
    player.UpdateInvincibility(TimeManager::GetInstance()->GetDeltaTime());
    player.SynchronizeGamepadControlStyle(*input);
    if (player.isUsingDirectGamepadControl_ && !player.isDebugMode_) {
        // 新方式ではスティックで機体を動かし、照準と発射はカメラ確定後に行う。
        player.UpdateMovement(input);
        player.ApplyRailPosition();
        player.shouldUpdateWeaponsAfterCamera_ = true;
        return;
    }
    if (!player.isDebugMode_) {
        // 照準を先に確定してから操舵し、発射と表示で参照する位置を揃える。
        // 使用中の入力機器から照準を取得し、操舵とレティクル表示に使う。
        player.UpdateMouseAim();
        player.ClampAimScreenPosition();
        player.UpdateMovement(input);
    }
    player.ApplyRailPosition();
    if (!player.isDebugMode_) {
        if (player.camera_ != nullptr) {
            // マウス照準から、発射に使う奥行きを確定する。
            player.UpdateAim(*player.camera_);
        }
    }
    player.ApplyTransform();
    // 最新の照準と移動後の銃口から発射し、弾はこの後で1回だけ更新する。
    player.weaponController_.UpdateInput(input, player.isDebugMode_);
    player.weaponController_.UpdateBullets();
    player.object_->Update();
#ifdef _DEBUG
    player.weaponController_.DrawAimDebugLines();
#endif
}

// PlayerDeadState
// プレイヤー撃破状態に入るときの処理を行う。
void PlayerDeadState::Enter(Player& player)
{
    deathTimerSeconds_ = 0.0f;
    isExplosionReady_ = false;
    hasPlayedExplosion_ = false;
    EulerTransform& transform = player.transform_;
    if (player.flightVisual_) {
        transform.rotate.x = Player::CalculateFlightVisualPitch(transform.rotate.x);
        transform.rotate.z += player.flightVisualBank_;
    }
    initialPitchRadians_ = transform.rotate.x;

    const auto& core = GetPlayerSettingsConfig().core;
    const Vector3 flightVelocityPerFrame = player.GetAutomaticMovementVelocity();
    const float flightSpeedPerSecond = GameTiming::CalculateReferenceStep(1.0f) *
        std::hypot(flightVelocityPerFrame.x, flightVelocityPerFrame.z);
    const float forwardSpeedPerSecond = (std::max)(
        core.deathMinimumForwardSpeedPerSecond, flightSpeedPerSecond * core.deathForwardSpeedRetention);
    const float yawRadians = transform.rotate.y;
    forwardVelocityPerSecond_ = {
        -std::sin(yawRadians) * forwardSpeedPerSecond,
        0.0f,
        std::cos(yawRadians) * forwardSpeedPerSecond,
    };

    player.StopMovement();
    player.weaponController_.ResetHomingLock();
}

// プレイヤー撃破状態を更新する。
void PlayerDeadState::Update(Player& player)
{
    player.StopEngineEffects();
    if (!isExplosionReady_) {
        UpdateAnimation(player.transform_, TimeManager::GetInstance()->GetDeltaTime());
        player.ApplyTransform();
    }
    // 発射済みの弾は死亡後も更新する。
    player.weaponController_.UpdateBullets();
    player.object_->Update();
}

// 前進の勢いを落としながら降下し、機首を滑らかに下げる。
void PlayerDeadState::UpdateAnimation(EulerTransform& transform, float deltaTimeSeconds)
{
    if (isExplosionReady_ || deltaTimeSeconds <= 0.0f) {
        return;
    }

    const auto& core = GetPlayerSettingsConfig().core;
    const float deathDuration = core.deathFallDurationSeconds;
    const float previousTimeSeconds = deathTimerSeconds_;
    deathTimerSeconds_ = (std::min)(previousTimeSeconds + deltaTimeSeconds, deathDuration);
    const float stepSeconds = deathTimerSeconds_ - previousTimeSeconds;
    const float midpointSeconds = (previousTimeSeconds + deathTimerSeconds_) * 0.5f;
    const float forwardSpeedRatio = std::lerp(1.0f, core.deathFinalForwardSpeedRatio, midpointSeconds / deathDuration);
    transform.translate += forwardVelocityPerSecond_ * (forwardSpeedRatio * stepSeconds);
    const float fallSpeedPerSecond = core.deathInitialFallSpeedPerSecond + core.deathFallAccelerationPerSecondSquared * midpointSeconds;
    transform.translate.y -= fallSpeedPerSecond * stepSeconds;

    const float pitchProgress = (std::min)(deathTimerSeconds_ / core.deathPitchBlendSeconds, 1.0f);
    const float pitchBlend = pitchProgress * pitchProgress * (3.0f - 2.0f * pitchProgress);
    transform.rotate.x = std::lerp(initialPitchRadians_, (std::max)(initialPitchRadians_, core.deathDivePitchRadians), pitchBlend);

    if (deathTimerSeconds_ >= deathDuration) {
        isExplosionReady_ = true;
    }
}

// 爆発を再生を試みる。
bool PlayerDeadState::TryPlayExplosion(const Vector3& position)
{
    if (!isExplosionReady_ || hasPlayedExplosion_) { return false; }

    hasPlayedExplosion_ = true;
    auto* effectManager = EffectManager::GetInstance();
    effectManager->PlayEffect("ExplosionSmoke", position);
    effectManager->PlayEffect("ExplosionFlame", position);
    effectManager->PlayEffect("ExplosionSparks", position);
    return true;
}

// 落下完了後、初回の爆発再生を要求したときだけ true を返す。
bool Player::TryPlayDeathExplosion()
{
    return state_ == State::Dead && deadState_.TryPlayExplosion(transform_.translate);
}

// 巡航脚姿勢を更新する。
void Player::UpdateCruiseLimbPose(Skeleton& skeleton, float steering)
{
    for (const auto& limb : cruiseLimbJoints_) {
        const float degrees = steering * limb.horizontalDegrees +
            flightVisualVertical_ * limb.verticalDegrees;
        const float halfAngle = degrees * std::numbers::pi_v<float> / 360.0f;
        const auto& cruiseRotation = skeleton.GetJoints()[limb.index].GetTransform().rotate;
        ApplyJointHingeRotation(skeleton, limb.index, cruiseRotation, limb.hingeAxis, halfAngle);
    }
}

// 翼ひれ姿勢を更新する。
void Player::UpdateWingFinPose(Skeleton& skeleton, float steering)
{
    const float closingSweepRatio = GetPlayerSettingsConfig().core.closingSweepRatio;
    constexpr Vector3 kFinHingeAxis { 0.0f, 1.0f, 0.0f };
    for (const auto& fin : wingFinJoints_) {
        // 巡航クリップに翼の位置キーがないので、ポーズ演出の移動をここで戻す。
        auto transform = skeleton.GetJoints()[fin.index].GetTransform();
        transform.translate = fin.restTranslation;
        skeleton.SetJointTransform(fin.index, transform);
        const bool opening = (steering > 0.0f) == fin.opensOnRightSteering;
        const float sweep = opening ? 1.0f : closingSweepRatio;
        const float halfAngle = 0.5f * steering * fin.maxAngleRadians * sweep;
        ApplyJointHingeRotation(skeleton, fin.index, fin.restRotation, kFinHingeAxis, halfAngle);
    }
}

// レールを進める前にシールドの入力を反映する。
void Player::UpdateFlightActionState()
{
    if (!IsAlive()) {
        StopMovement();
        return;
    }
    if (object_ == nullptr || TimeManager::GetInstance()->GetDeltaTime() <= 0.0f) {
        return;
    }
    Input* input = Input::GetInstance();
    if (input == nullptr) {
        return;
    }
    if (debugCameraController_ != nullptr) {
        isDebugMode_ = debugCameraController_->GetDebugMode();
    }
    UpdateFlightActions(input, isDebugMode_);
}

// 使用クラス：GamePlayScene。機体・移動・武器で使うカメラを揃える。
void Player::SetCamera(Camera* camera)
{
    camera_ = camera;
    movement_.SetCamera(camera);
    weaponController_.SetCamera(camera);
    shield_.SetCamera(camera);
    if (object_ != nullptr) {
        object_->SetCamera(camera);
    }
    if (flightVisual_) {
        flightVisual_->GetObject()->SetCamera(camera);
    }
}

// 使用クラス：GamePlayScene。デバッグカメラ中に通常操作を止めるための参照を設定する。
void Player::SetDebugCameraController(DebugCameraController* debugCameraController)
{
    debugCameraController_ = debugCameraController;
}

// ライティングの有効・無効を設定する。
void Player::SetEnableLighting(bool isEnabled)
{
    if (object_ != nullptr) {
        object_->SetEnableLighting(isEnabled);
    }
    if (flightVisual_) {
        flightVisual_->GetObject()->SetEnableLighting(isEnabled);
    }
}

// 位置を設定する。
void Player::SetTranslate(const Vector3& translate)
{
    SetExternalPosition(translate, true);
}

// 外部の位置を設定する。
void Player::SetExternalPosition(const Vector3& translate, bool useFlightVisualAssist)
{
    transform_.translate = translate;
    // 次のレール位置計算で、外部から設定した位置が元へ戻らないようにする。
    SynchronizePosition();
    if (object_ != nullptr) {
        ApplyTransform(useFlightVisualAssist);
        object_->Update();
    }
}

// 使用クラス：GamePlayScene。ロール中のZ回転を保ち、全方向飛行の内部姿勢も同期する。
void Player::SetRotate(const Vector3& rotate)
{
    transform_.rotate.x = rotate.x;
    transform_.rotate.y = rotate.y;
    transform_.rotate.z = rotate.z;
    SynchronizeOrientation();
}

// 演出姿勢を設定する。
void Player::SetCinematicPose(const Vector3& translate, const Vector3& rotate, float rollProgress, bool rollRight)
{
    SetRotate(rotate);
    SetExternalPosition(translate, false);
    if (flightVisual_) {
        const auto& clip = flightClips_[rollRight ? RollRight : RollLeft];
        flightVisual_->Update(0.0f, [this, &clip, rollProgress](Skeleton& skeleton) {
            ApplyFlightClip(skeleton, clip, rollProgress * clip.duration, 1.0f);
        });
    }
}

void Player::SetSettingsPresentation(float progress, bool isActive)
{
    if (!camera_ || !flightVisual_) { return; }
    auto* visual = flightVisual_->GetObject();
    if (!isActive) {
        if (!settingsVisualTransform_) { return; }
        const auto saved = *settingsVisualTransform_;
        settingsVisualTransform_.reset();
        settingsPresentationProgress_ = 1.0f;
        visual->SetTranslate(saved.translate);
        visual->SetRotate(saved.rotate);
        flightVisual_->Update(0.0f, std::bind_front(&Player::ApplyCruisePose, this));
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
        camera_->GetWorldMatrix());
    const Vector3 position = MatrixMath::Transform({}, modelWorld);
    const Vector3 right = Normalize(MatrixMath::Transform({ 1.0f, 0.0f, 0.0f }, modelWorld) - position);
    const Vector3 up = Normalize(MatrixMath::Transform({ 0.0f, 1.0f, 0.0f }, modelWorld) - position);
    const Vector3 forward = Normalize(MatrixMath::Transform({ 0.0f, 0.0f, 1.0f }, modelWorld) - position);
    const Vector3 angle{ std::atan2(up.z, forward.z), std::asin(std::clamp(right.z, -1.0f, 1.0f)),
        std::atan2(-right.y, right.x) };
    const float blend = Easing::SmoothStep(progress / 0.62f);
    const auto blendAngle = [blend](float from, float to) {
        return from + std::remainder(to - from, 2.0f * std::numbers::pi_v<float>) * blend;
    };
    visual->SetTranslate(saved.translate + (position - saved.translate) * blend);
    visual->SetRotate({ blendAngle(saved.rotate.x, angle.x), blendAngle(saved.rotate.y, angle.y),
        blendAngle(saved.rotate.z, angle.z) });
    flightVisual_->Update(0.0f, std::bind_front(&Player::ApplyCruisePose, this));
}

std::optional<std::array<Vector2, 2>> Player::GetSettingsWingScreenMatch() const
{
    if (!camera_ || !flightVisual_ || !settingsVisualTransform_ ||
        settingsPresentationProgress_ < 1.0f) { return std::nullopt; }

    const auto& modelWorld = flightVisual_->GetObject()->GetWorldMatrix();
    const auto viewProjection = camera_->GetUnjitteredViewProjectionMatrix();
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

// クリア飛行を開始する。
void Player::BeginClearFlight()
{
    invincibleRemainingSeconds_ = 0.0f;
    shield_.Reset();
    weaponController_.ClearHomingTargets();
    for (const auto& bullet : weaponController_.GetBullets()) { bullet->SetDead(); }
}

// クリア飛行を更新する。
void Player::UpdateClearFlight(const Vector3& position, const Vector3& flightDirection, float deltaTimeSeconds)
{
    constexpr float kFullTurnRadians = 2.0f * std::numbers::pi_v<float>;
    const float blend = GameTiming::CalculateFollowBlend(GetPlayerSettingsConfig().core.levelingBlend, deltaTimeSeconds);
    const float targetYaw = -std::atan2(flightDirection.x, flightDirection.z);
    const Vector3 rotation {
        transform_.rotate.x + std::remainder(-transform_.rotate.x, kFullTurnRadians) * blend,
        transform_.rotate.y + std::remainder(targetYaw - transform_.rotate.y, kFullTurnRadians) * blend,
        transform_.rotate.z + std::remainder(-transform_.rotate.z, kFullTurnRadians) * blend
    };
    flightVisualBank_ = std::lerp(flightVisualBank_, 0.0f, blend);
    wingFinSteering_ = std::lerp(wingFinSteering_, 0.0f, blend);
    SetRotate(rotation);
    SetTranslate(position);
    if (flightVisual_) {
        flightVisual_->Update(deltaTimeSeconds, std::bind_front(&Player::ApplyCruisePose, this));
    }
    UpdateEngineEffects();
}

// 敵の照準などに使う前進速度を返す。死亡時は0、レール飛行では通常速度を使う。
Vector3 Player::GetAutomaticWorldVelocity() const
{
    if (IsDead()) {
        return {};
    }
    return GetAutomaticMovementVelocity();
}

// HP側の被弾判定を行い、死亡した場合は移動とロックオンも停止する。
bool Player::ApplyDamage(int damage)
{
    if (shield_.IsActive()) {
        if (damage > 0) { shield_.OnContactHit(transform_.translate); }
        return false;
    }
    const bool hasAppliedDamage = ApplyHealthDamage(damage);
    if (hasAppliedDamage && IsDead()) {
        // 死亡状態への移行に合わせ、シールドとロックオンを解除する。
        ChangeState(State::Dead);
    }
    return hasAppliedDamage;
}

// シールド弾ヒットが起きたときに状態や表示を反映する。
void Player::OnShieldBulletHit(const Vector3& bulletCenter, const Vector3& bulletMovement, bool isHeavyDeflect)
{
    shield_.OnBulletHit(transform_.translate, bulletCenter, bulletMovement, isHeavyDeflect);
}

// 現在表示するモデルや追加パーツを描画する。
void Player::Draw()
{
    if (object_ == nullptr) {
        return;
    }
    weaponController_.DrawBullets();
    // 被弾後の点滅で機体を隠す場合も、発射済みの弾は表示する。
    if (ShouldDraw()) {
        if (flightVisual_) {
            SkinningObject3dManager::GetInstance()->PreDraw();
            flightVisual_->Draw();
            Object3dManager::GetInstance()->PreDraw();
        } else {
            object_->Draw();
        }
    }
    shield_.Draw(transform_.translate);
}

// 影を落とす対象のモデルを、影用の描画処理へ渡す。
void Player::DrawShadow(ShadowMapRenderer& renderer)
{
    if (object_ != nullptr && !flightVisual_ && ShouldDraw()) {
        object_->DrawShadow(renderer);
    }
}

// 描画対象をレイトレーシング用のシーンへ登録する。
void Player::SubmitRaytracing(DxrRenderer& renderer) {
    if (!object_) { return; }
    weaponController_.SubmitRaytracing(renderer);
    if (ShouldDraw()) {
        if (flightVisual_) {
            flightVisual_->GetObject()->SubmitRaytracing(renderer);
        } else {
            object_->SubmitRaytracing(renderer);
        }
    }
}

// 機体の位置・回転・拡大率を描画オブジェクトへ反映する。
void Player::ApplyTransform(bool useFlightVisualAssist)
{
    object_->SetScale(transform_.scale);
    object_->SetRotate(transform_.rotate);
    object_->SetTranslate(transform_.translate);
    if (flightVisual_) {
        const auto& core = GetPlayerSettingsConfig().core;
        const Vector3 visualScale = transform_.scale * core.flightVisualScale;
        Vector3 visualRotation = transform_.rotate;
        if (useFlightVisualAssist) {
            if (IsAlive()) { visualRotation.x = CalculateFlightVisualPitch(visualRotation.x); }
            visualRotation.z += flightVisualBank_;
        }
        const Matrix4x4 visualTransform = MatrixMath::MakeAffineMatrix(
            visualScale, visualRotation, transform_.translate);
        flightVisual_->SetScale(visualScale);
        flightVisual_->SetRotate(visualRotation);
        flightVisual_->SetTranslate(MatrixMath::Transform(
            {0.0f, -core.cruiseHipHeight, 0.0f}, visualTransform));
        flightVisual_->GetObject()->Update();
    }
}

// 開発用の画面に内部状態や調整項目を表示する。
void Player::DrawImGui()
{
#ifdef _DEBUG
    ImGui::Begin("Player Controls");
    ImGui::Text("HP: %d / %d", GetCurrentHp(), GetMaxHp());
    ImGui::Text("Weapon: %s", weaponController_.GetCurrentWeaponName());
    ImGui::Text("Heat: %.2f", weaponController_.GetHeatRatio());
    ImGui::Text("Aim distance: %.2f", aim_.GetAimDistance());
    ImGui::End();
#endif
}
// プレイヤーのインスタンスを破棄する。
Player::~Player()
{
    StopWeaponHeatSteam();
    StopEngineEffects();
}

// エンジンエフェクトを開始する。
void Player::StartEngineEffects()
{
    StopEngineEffects();
    auto* effects = EffectManager::GetInstance();
    const auto exhaustPosition = [this] { return GetEngineExhaustPosition(); };
    jetHandle_ = effects->AttachEffect("Jet", exhaustPosition);
    jetSparkHandle_ = effects->AttachEffect("JetSpark", exhaustPosition);
    UpdateEngineEffectDirection();
}

// エンジンエフェクトの方向を更新する。
void Player::UpdateEngineEffectDirection()
{
    auto* effects = EffectManager::GetInstance();
    const Vector3 direction = GetEngineExhaustDirection();
    effects->SetEffectDirection(jetHandle_, direction);
    effects->SetEffectDirection(jetSparkHandle_, direction);
}

// エンジンエフェクトを更新する。
void Player::UpdateEngineEffects()
{
    UpdateEngineEffectDirection();
    const auto& core = GetPlayerSettingsConfig().core;
    auto* effects = EffectManager::GetInstance();
    effects->SetEffectVelocity(jetHandle_, { 0.0f, 0.0f, -core.jetSpeed });
    effects->SetEffectVelocity(jetSparkHandle_, { 0.0f, 0.0f, -core.jetSparkSpeed });
}

// エンジンエフェクトを停止する。
void Player::StopEngineEffects()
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

// 武器熱量エフェクトを更新する。
Vector3 Player::UpdateWeaponHeatEffects(float deltaTimeSeconds)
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

    const bool isPlayerActive = !IsDead();
    const bool isOverheated = isPlayerActive && IsOverheated();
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
        const float heatRatio = std::clamp(GetHeatRatio(), 0.0f, 1.0f);
        const float warningRatio = std::clamp(
            (heatRatio - heatWarningStartRatio) / (1.0f - heatWarningStartRatio), 0.0f, 1.0f);
        targetHeatIntensity = warningRatio * warningRatio * (3.0f - 2.0f * warningRatio);
        if (isOverheated) {
            targetHeatIntensity = 0.25f + 0.75f * targetHeatIntensity;
        }
    }
    float heatEaseRate = heatEdgeRiseRate;
    if (targetHeatIntensity < weaponHeatEdgeIntensity_) {
        heatEaseRate = heatEdgeFadeRate;
    }
    weaponHeatEdgeIntensity_ += (targetHeatIntensity - weaponHeatEdgeIntensity_) *
        (1.0f - std::exp(-heatEaseRate * deltaTimeSeconds));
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
void Player::ResetWeaponHeatEffects()
{
    StopWeaponHeatSteam();
    wasWeaponOverheated_ = false;
    weaponHeatEdgeIntensity_ = 0.0f;
    weaponOverheatFlashRemainingSeconds_ = 0.0f;
    weaponRecoveryFlashRemainingSeconds_ = 0.0f;
}

// 武器熱量蒸気を停止する。
void Player::StopWeaponHeatSteam()
{
    if (weaponHeatSteamHandle_ != kInvalidEffectHandle) {
        EffectManager::GetInstance()->StopEffect(weaponHeatSteamHandle_);
        weaponHeatSteamHandle_ = kInvalidEffectHandle;
    }
}

// エンジン排気の位置を返す。
Vector3 Player::GetEngineExhaustPosition() const
{
    const Matrix4x4 worldMatrix = MatrixMath::MakeAffineMatrix(
        transform_.scale, transform_.rotate, transform_.translate);
    return MatrixMath::Transform(GetPlayerSettingsConfig().core.exhaustLocalPosition, worldMatrix);
}

// エンジン排気の方向を返す。
Vector3 Player::GetEngineExhaustDirection() const
{
    const Matrix4x4 rotationMatrix = MatrixMath::MakeAffineMatrix(
        Vector3 { 1.0f, 1.0f, 1.0f }, transform_.rotate, Vector3 {});
    return Normalize(MatrixMath::Transform(Vector3 { 0.0f, 0.0f, -1.0f }, rotationMatrix));
}

// 使用中のパッドを優先し、パッドでなければ設定された操作方式を選ぶ。
Player::ControlInputType Player::GetControlInputType(const Input& input) const
{
    if (input.IsUsingGamepad()) {
        return ControlInputType::Gamepad;
    }
    return controlMode_ == ControlMode::Controller ? ControlInputType::Mouse : ControlInputType::Keyboard;
}

// キーボード操舵を読み取る。
Vector2 Player::ReadKeyboardSteering(const Input& input)
{
    Vector2 steering = {};
    if (input.IsKeyPressed(DIK_A)) { steering.x -= 1.0f; }
    if (input.IsKeyPressed(DIK_D)) { steering.x += 1.0f; }
    if (input.IsKeyPressed(DIK_W)) { steering.y += 1.0f; }
    if (input.IsKeyPressed(DIK_S)) { steering.y -= 1.0f; }
    return steering;
}

// 照準の画面位置を機体の左右・上下の操舵入力へ変換する。
Player::ControlInput Player::UpdateAimSteering(const Vector2& screenSizePixels,
    bool isAllRangeMode, float deltaTimeSeconds)
{
    UpdateSteering(GetAimScreenPosition(), screenSizePixels, isAllRangeMode, deltaTimeSeconds, false);
    return { movement_.GetSteeringInput(), GetPlayerSettingsConfig().core.aimRailResponse };
}

// キーボード・マウス・パッドの違いを、移動処理が共通に扱える入力へまとめる。
Player::ControlInput Player::GetControlInput(const Input& input, const Vector2& screenSizePixels,
    bool isAllRangeMode, float deltaTimeSeconds)
{
    const ControlInputType inputType = GetControlInputType(input);
    if (inputType == ControlInputType::Gamepad) {
        return GetDirectGamepadControl(input, deltaTimeSeconds);
    }
    if (inputType == ControlInputType::Mouse) {
        return UpdateAimSteering(screenSizePixels, isAllRangeMode, deltaTimeSeconds);
    }
    if (isAllRangeMode) { UpdateAimSteering(screenSizePixels, true, deltaTimeSeconds); }
    return { ReadKeyboardSteering(input), 1.0f };
}

// ゲームパッド操作スタイルを同期する。
void Player::SynchronizeGamepadControlStyle(const Input& input)
{
    const bool shouldUseDirectControl = GetControlInputType(input) == ControlInputType::Gamepad;
    if (isUsingDirectGamepadControl_ == shouldUseDirectControl) { return; }
    isUsingDirectGamepadControl_ = shouldUseDirectControl;
    aim_.ResetDirectGamepadAim();
    ResetSteering();
    InitializeAim();
    BlockFireUntilRelease();
}

// 直接ゲームパッド操作を返す。
Player::ControlInput Player::GetDirectGamepadControl(const Input& input, float deltaTimeSeconds)
{
    const Vector2 steering = aim_.UpdateDirectGamepadControl(input, deltaTimeSeconds);
    movement_.SetSteeringInput(steering);
    return { steering, GetPlayerSettingsConfig().visual.directMovementResponse };
}

// 銃口から遠方の照準へ向かう射線上に、近距離表示用の点を置く。
Vector3 Player::GetNearAimPoint() const
{
    return aim_.GetNearAimPoint(weaponController_.CalculateMuzzlePosition());
}

// 描画用カメラが確定した後、機首から照準を投影して発射する。
void Player::UpdateAfterCamera(float deltaTimeSeconds)
{
    if (!shouldUpdateWeaponsAfterCamera_ || state_ != State::Battle || deltaTimeSeconds <= 0.0f) { return; }
    shouldUpdateWeaponsAfterCamera_ = false;
    Input* input = Input::GetInstance();
    const Camera* camera = GetCamera();
    if (input == nullptr || camera == nullptr) { return; }
    aim_.UpdateDirectGamepadAim(*camera, transform_.translate,
        movement_.IsAllRangeMode(), movement_.GetFlightForward(), movement_.GetRailRight(),
        movement_.GetRailUp());
    ApplyTransform();
    object_->Update();
    weaponController_.UpdateInput(input, false);
    weaponController_.UpdateBullets();
#ifdef _DEBUG
    weaponController_.DrawAimDebugLines();
#endif
}

// 被弾後の無敵時間を経過秒数で進める。残り時間が0になると通常状態に戻る。
void Player::UpdateInvincibility(float deltaTimeSeconds)
{
    if (invincibleRemainingSeconds_ > kInvincibilityToleranceSeconds) {
        invincibleRemainingSeconds_ = (std::max)(0.0f, invincibleRemainingSeconds_ - deltaTimeSeconds);
    }
}

// 無敵中の点滅と死亡状態に応じて描画を判定する。
bool Player::ShouldDraw() const
{
    if (state_ == State::Dead) {
        return deadState_.ShouldDraw();
    }
    const float blinkSteps = GetPlayerSettingsConfig().core.invincibilityBlinkStepsPerSecond;
    return invincibleRemainingSeconds_ <= kInvincibilityToleranceSeconds ||
        static_cast<int>(invincibleRemainingSeconds_ * blinkSteps + kBlinkStepTolerance) % 2 == 0;
}

// 無敵時間を確認し、HPを減らす。死亡状態への遷移は呼び出し元で行う。
bool Player::ApplyHealthDamage(int damage)
{
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    if (isInvincibleMode_) {
        return false;
    }
#endif
    if (damage <= 0 || invincibleRemainingSeconds_ > kInvincibilityToleranceSeconds || currentHp_ <= 0) {
        return false;
    }

    currentHp_ -= damage;
    if (currentHp_ > 0) { hitClipTime_ = 0.0f; }
    SoundManager::GetInstance()->Play("PlayerDamage");
    if (currentHp_ < 0) {
        currentHp_ = 0;
    }
    invincibleRemainingSeconds_ = GetPlayerSettingsConfig().core.invincibleDurationSeconds;
    return true;
}
// 生存中のHPを上限まで回復する。回復量が0以下、死亡中、またはHPが上限に達している場合は回復しない。
bool Player::Heal(int amount)
{
    const int maxHp = GetPlayerSettingsConfig().core.maxHp;
    if (amount <= 0 || currentHp_ <= 0 || currentHp_ >= maxHp) {
        return false;
    }

    currentHp_ += amount;
    SoundManager::GetInstance()->Play("HealPickup");
    if (currentHp_ > maxHp) {
        currentHp_ = maxHp;
    }

    return true;
}
// 初期位置と姿勢を移動用の内部状態へ揃える。
void Player::InitializeMovement()
{
    movement_.InitializeMovement(transform_);
}

// 外部から設定された機体位置を、レール基準の移動状態へ反映する。
void Player::SynchronizePosition()
{
    movement_.SynchronizePosition(transform_);
}

// 外部から設定された回転角を、全方向飛行の機首方向へ反映する。
void Player::SynchronizeOrientation()
{
    movement_.SynchronizeOrientation(transform_);
}

// 操作入力を読み、レール飛行か全方向飛行かに応じて移動処理を選ぶ。
void Player::UpdateMovement(Input* input)
{
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    const ControlInput control = GetControlInput(*input,
        { static_cast<float>(WinApp::GetInstance()->GetClientWidth()),
          static_cast<float>(WinApp::GetInstance()->GetClientHeight()) },
        movement_.IsAllRangeMode(), deltaTimeSeconds);
    movement_.UpdateMovement(transform_, control.steering, control.railResponse, deltaTimeSeconds);


    const auto& config = GetPlayerSettingsConfig();
    const auto& visual = config.visual;
    const float horizontalInput = std::clamp(control.steering.x, -1.0f, 1.0f);
    const float targetBank = config.core.maxVisualBankRadians * horizontalInput;
    const float bankBlend = 1.0f - std::exp(-visual.visualBankResponse * deltaTimeSeconds);
    flightVisualBank_ += (targetBank - flightVisualBank_) * bankBlend;

    const float wingFinBlend = 1.0f - std::exp(-visual.wingFinResponse * deltaTimeSeconds);
    wingFinSteering_ += (horizontalInput - wingFinSteering_) * wingFinBlend;

    const float verticalInput = std::clamp(control.steering.y, -1.0f, 1.0f);
    const float limbBlend = 1.0f - std::exp(-visual.limbResponse * deltaTimeSeconds);
    flightVisualVertical_ += (verticalInput - flightVisualVertical_) * limbBlend;
}

// レール基準位置と操縦によるずれを合成し、画面内に収まる機体位置を決める。
void Player::ApplyRailPosition()
{
    movement_.ApplyRailPosition(transform_);
}

// 死亡や操作停止時に、速度とロールなどの移動状態を解除する。
void Player::StopMovement()
{
    shield_.Reset();
    flightVisualVertical_ = 0.0f;
    flightVisualBank_ = 0.0f;
    wingFinSteering_ = 0.0f;
}

// 自動移動の速度を返す。
Vector3 Player::GetAutomaticMovementVelocity() const
{
    return movement_.GetAutomaticMovementVelocity();
}

// ステージのレールを返す。
const StageRail& Player::GetStageRail() const
{
    assert(stageRail_ != nullptr);
    return *stageRail_;
}

// ステージのレールフレームを適用する。
void Player::ApplyStageRailFrame(const StageRailPose& pose, float distance)
{
    if (!IsAllRangeMode()) {
        SetRailHeightRange(GetStageRail().GetHeightRange(distance, pose.position.y));
    }
    SetRailFrame(pose.position, pose.right, pose.up, pose.forward);
}

// レールの高さ範囲を更新する。
void Player::UpdateRailHeightRange(float distance)
{
    const StageRail& stageRail = GetStageRail();
    SetRailHeightRange(stageRail.GetHeightRange(distance, stageRail.GetPositionByDistance(distance).y));
}

// レールの座標系を最新の状態にする。
StageRailPose Player::RefreshRailFrame(float distance)
{
    const StageRailPose pose = GetStageRail().GetPose(distance);
    ApplyStageRailFrame(pose, distance);
    return pose;
}

// レール飛行を更新する。
StageRailPose Player::UpdateRailFlight(float distance)
{
    const StageRailPose pose = RefreshRailFrame(distance);
    Update(true);
    ApplyRailPose(pose.position, pose.right, pose.up, pose.forward);
    return pose;
}

// へのレールを指定位置へ移す。
StageRailPose Player::WarpToRail(float distance)
{
    const StageRailPose pose = GetStageRail().GetPose(distance);
    SetTranslate(pose.position);
    ResetRailMovementForWarp();
    SetRotate({});
    ApplyStageRailFrame(pose, distance);
    return pose;
}

// 初期配置や固定姿勢のレール基準を設定する。
void Player::SetRailFrame(const Vector3& railBasePosition,
    const Vector3& railRight, const Vector3& railUp, const Vector3& railForward)
{
    movement_.SetRailFrame(railBasePosition, railRight, railUp, railForward);
}

// 操作入力を反映したレール飛行時の機首の向きと機体位置を確定する。
void Player::ApplyRailPose(const Vector3& railBasePosition, const Vector3& railRight,
    const Vector3& railUp, const Vector3& forward)
{
    if (forward.x != 0.0f || forward.y != 0.0f || forward.z != 0.0f) {
        const float horizontalLength = std::sqrt(forward.x * forward.x + forward.z * forward.z);
        Vector3 playerRotate {};
        playerRotate.x = -std::atan2(forward.y, horizontalLength);
        playerRotate.y = -std::atan2(forward.x, forward.z);
        playerRotate.z = 0.0f;

        if (GetControlMode() == ControlMode::Controller || Input::GetInstance()->IsUsingGamepad()) {
            const float screenWidth = static_cast<float>(
                WinApp::GetInstance()->GetClientWidth());
            const float screenHeight = static_cast<float>(
                WinApp::GetInstance()->GetClientHeight());
            if (screenWidth > 0.0f && screenHeight > 0.0f) {
                // 照準へ機首を向け、左右移動によるバンクは加えない。
                const auto& config = GetPlayerSettingsConfig();
                if (IsUsingDirectGamepadControl()) {
                    const Vector2& directAim = GetDirectGamepadAimInput();
                    playerRotate.y -= directAim.x * config.aim.directAimYawRadians;
                    playerRotate.x += directAim.y * config.aim.directAimPitchRadians;
                } else {
                    const Vector2& steering = GetSteeringInput();
                    playerRotate.y -= steering.x * config.visual.maxAimYaw;
                    playerRotate.x += steering.y * config.visual.maxAimPitch;
                }
            }
        }
        SetRotate(playerRotate);
    }

    // レール基準位置に、操作による左右・上下の移動量を足す。
    const Vector3& railOffset = GetRailOffset();
    Vector3 playerPosition = railBasePosition;
    playerPosition += railRight * railOffset.x;
    playerPosition += railUp * railOffset.y;
    SetTranslate(playerPosition);
}

// ステージの外力をレール上の移動量へ反映する。
void Player::ApplyRailAreaForce(const Vector3& force)
{
    movement_.ApplyRailAreaForce(force, TimeManager::GetInstance()->GetDeltaTime());
}

// 使用クラス：GamePlayScene。キーボード移動とマウス操舵を切り替える。
void Player::SetControlMode(ControlMode mode)
{
    if (controlMode_ != mode) {
        // 操作方式を変えた直後に、前のマウス操舵が残らないようにする。
        ResetSteering();
    }
    controlMode_ = mode;
}
// 飛行行動を読み取る。
Player::FlightActionInput Player::ReadFlightActions(const Input& input, bool isEnabled)
{
    FlightActionInput flightInput;
    if (!isEnabled) {
        return flightInput;
    }
    flightInput.shouldActivateShield = input.IsKeyPressed(DIK_LSHIFT) || input.IsMousePressed(MouseButton::Right) ||
        input.IsGamepadButtonPressed(XINPUT_GAMEPAD_X);
    return flightInput;
}

// シールドの入力を反映する。
void Player::UpdateFlightActions(Input* input, bool isDebugMode)
{
    const FlightActionInput flightInput = ReadFlightActions(*input, !isDebugMode);
    shield_.Update(flightInput.shouldActivateShield, TimeManager::GetInstance()->GetDeltaTime());
}

// 使用クラス：GamePlayScene。指定した飛行範囲で全方向飛行へ切り替える。
void Player::EnableAllRangeMode(float areaRadius, float minHeight, float maxHeight)
{
    movement_.EnableAllRangeMode(transform_, areaRadius, minHeight, maxHeight);
}

// 使用クラス：GamePlayScene。マウス操舵の感度を移動側へ設定する。
void Player::SetMouseSensitivity(float sensitivity)
{
    movement_.SetMouseSensitivity(sensitivity);
}

// 照準の中心からのずれにデッドゾーンと感度を反映し、操舵入力を滑らかにする。
void Player::UpdateSteering(const Vector2& aimPosition, const Vector2& screenSizePixels,
    bool isAllRangeMode, float deltaTimeSeconds, bool isGamepad)
{
    movement_.UpdateSteering(aimPosition, screenSizePixels, isAllRangeMode, deltaTimeSeconds, isGamepad);
}

// レールの基準位置に左右・上下のずれを加え、ワールド位置へ変換する。
Vector3 Player::CalculateRailWorldPosition(const Vector3& railOffset) const
{
    return movement_.CalculateRailWorldPosition(railOffset);
}

// 機体の大きさとカメラ投影を考慮し、画面からはみ出ないレール上のずれへ補正する。
Vector3 Player::ClampRailOffsetToScreen(const Vector3& railOffset) const
{
    return movement_.ClampRailOffsetToScreen(railOffset);
}

// 状態の切替と開始処理を一か所で行う。
void Player::ChangeState(State state)
{
    if (state_ == state) {
        return;
    }
    state_ = state;
    if (state_ == State::Dead) {
        deadState_.Enter(*this);
    }
}
