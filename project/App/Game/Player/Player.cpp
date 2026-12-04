#include "App/Game/Player/Player.h"
#include "Engine/Effect/EffectManager.h"
#include <cmath>
#include "App/Game/Common/CombatTarget.h"
#include "Engine/Time/TimeManager.h"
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

namespace {
constexpr float kNormalMapStrength = 0.25f;
constexpr float kBodyRoughness = 0.30f;
constexpr float kBodyMetallic = 0.72f;
constexpr float kBodySpecularStrength = 0.90f;
constexpr float kFlightModelAlphaCutoff = 0.35f;
constexpr Vector3 kInitialPosition { 0.0f, -2.0f, 0.0f };
constexpr Vector3 kExhaustLocalPosition { 0.0f, 0.0f, -1.0f };
constexpr float kJetSpeed = 4.0f;
constexpr float kJetSparkSpeed = 10.0f;
constexpr float kJetBrakeReduction = 0.65f;
constexpr float kJetSparkBrakeReduction = 0.55f;
constexpr float kAimRailResponse = 1.5f;
constexpr float kInvincibilityToleranceSeconds = 0.000001f;
constexpr float kInvincibilityBlinkStepsPerSecond = 15.0f;
constexpr float kBlinkStepTolerance = 0.00001f;

constexpr float kMaxVisualBankRadians = 0.38f;

void ApplyJointHingeRotation(Skeleton& skeleton, int32_t jointIndex, const Quaternion& baseRotation,
    const Vector3& hingeAxis, float halfAngleRadians)
{
    const Vector3 axis = hingeAxis * std::sin(halfAngleRadians);
    const Quaternion hingeTurn{ axis.x, axis.y, axis.z, std::cos(halfAngleRadians) };
    skeleton.SetJointRotation(jointIndex, MathUtility::MultiplyQuaternion(baseRotation, hingeTurn));
}
}

float Player::CalculateFlightVisualPitch(float pitchRadians)
{
    constexpr float kForwardLean = 8.0f * std::numbers::pi_v<float> / 180.0f;
    constexpr float kVerticalVisualPitchRatio = 0.18f;
    constexpr float kMaxVerticalVisualPitch = 5.0f * std::numbers::pi_v<float> / 180.0f;
    return std::clamp(pitchRadians * kVerticalVisualPitchRatio,-kMaxVerticalVisualPitch, kMaxVerticalVisualPitch) + kForwardLean;
}
// Player
// Playerの姿勢と公開APIを保持し、登場・戦闘・死亡の更新を各Stateへ委譲する。

// 機体のモデルと武器を準備し、照準と移動の初期状態を揃える。
void Player::Initialize(Model* model, const std::string& flightModelPath,
    std::optional<Animation> preparedFlightAnimation)
{
    assert(model != nullptr);

    object_ = std::make_unique<Object3d>();
    object_->Initialize(Object3dManager::GetInstance());
    object_->SetMaterial("resources/Shaders/Object3D/ShadowStandard");
    object_->SetNormalMap("resources/Textures/Normals/metal_detail.png", kNormalMapStrength);
    object_->SetCastShadow(true);
    object_->SetReceiveShadow(true);
    object_->SetEnableLighting(true);
    object_->SetModel(model);
    object_->SetSurfaceProperties(kBodyRoughness, kBodyMetallic, kBodySpecularStrength);

    if (camera_ != nullptr) {
        object_->SetCamera(camera_);
    }

    flightVisual_.reset();
    wingFinJoints_.clear();
    cruiseLimbJoints_.clear();
    flightVisualVertical_ = 0.0f;
    flightVisualBank_ = 0.0f;
    if (!flightModelPath.empty()) {
        flightVisual_ = std::make_unique<AnimationActor>();
        flightVisual_->Initialize(flightModelPath, std::move(preparedFlightAnimation));
        flightVisual_->SetSkeletonDebugVisible(false);
        flightVisual_->GetObject()->SetCamera(camera_);
        flightVisual_->GetObject()->SetFrustumCullingEnabled(false);
        flightVisual_->GetObject()->SetAlphaCutoff(kFlightModelAlphaCutoff);

        const Skeleton& skeleton = *flightVisual_->GetSkeleton();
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

        constexpr std::array<float, 4> finAnglesDegrees{ 14.0f, 5.0f, -7.0f, -18.0f };
        for (const char side : { 'L', 'R' }) {
            for (size_t fin = 0; fin < finAnglesDegrees.size(); ++fin) {
                const auto name = std::string("Wing_Fin_") + side + "_0" + std::to_string(fin + 1);
                const auto joint = skeleton.GetJointMap().find(name);
                if (joint == skeleton.GetJointMap().end()) { continue; }
                const int32_t index = joint->second;
                wingFinJoints_.push_back({ index, skeleton.GetJoints()[index].GetTransform().rotate,
                    finAnglesDegrees[fin] * std::numbers::pi_v<float> / 180.0f, side == 'R' });
            }
        }
    }

    weaponController_.Initialize();
    shield_.Initialize(camera_);

    transform_.scale = { 1.0f, 1.0f, 1.0f };
    transform_.rotate = { 0.0f, 0.0f, 0.0f };
    transform_.translate = kInitialPosition;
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
    if (flightVisual_ && state_ != State::Dead) {
        flightVisual_->Update(TimeManager::GetInstance()->GetDeltaTime(), [this](Skeleton& skeleton) {
            const float steering = flightVisualBank_ / kMaxVisualBankRadians;
            UpdateCruiseLimbPose(skeleton, steering);
            UpdateWingFinPose(skeleton, steering);
        });
    }
}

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

void Player::UpdateWingFinPose(Skeleton& skeleton, float steering)
{
    constexpr float kClosingSweepRatio = 0.55f;
    constexpr Vector3 kFinHingeAxis { 0.0f, 1.0f, 0.0f };
    for (const auto& fin : wingFinJoints_) {
        const bool opening = (steering > 0.0f) == fin.opensOnRightSteering;
        const float sweep = opening ? 1.0f : kClosingSweepRatio;
        const float halfAngle = 0.5f * steering * fin.maxAngleRadians * sweep;
        ApplyJointHingeRotation(skeleton, fin.index, fin.restRotation, kFinHingeAxis, halfAngle);
    }
}

// レールを進める前に減速とシールドの入力を反映する。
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

void Player::SetDebugCameraController(DebugCameraController* debugCameraController)
{
    debugCameraController_ = debugCameraController;
}

void Player::SetEnableLighting(bool isEnabled)
{
    if (object_ != nullptr) {
        object_->SetEnableLighting(isEnabled);
    }
    if (flightVisual_) {
        flightVisual_->GetObject()->SetEnableLighting(isEnabled);
    }
}

void Player::SetTranslate(const Vector3& translate)
{
    SetExternalPosition(translate, true);
}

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

void Player::SetRotate(const Vector3& rotate)
{
    transform_.rotate.x = rotate.x;
    transform_.rotate.y = rotate.y;
    transform_.rotate.z = rotate.z;
    SynchronizeOrientation();
}

void Player::SetCinematicPose(const Vector3& translate, const Vector3& rotate)
{
    SetRotate(rotate);
    SetExternalPosition(translate, false);
}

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

void Player::OnShieldBulletHit(const Vector3& bulletCenter, const Vector3& bulletMovement)
{
    shield_.OnBulletHit(transform_.translate, bulletCenter, bulletMovement);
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
        constexpr float kFlightVisualScale = 2.5f;
        constexpr float kCruiseHipHeight = 1.02f;
        const Vector3 visualScale = transform_.scale * kFlightVisualScale;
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
            {0.0f, -kCruiseHipHeight, 0.0f}, visualTransform));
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
    ImGui::Text("Aim distance: %.2f", shotPointCalculator_.GetAimDistance());
    ImGui::End();
#endif
}
Player::~Player()
{
    StopEngineEffects();
}

void Player::StartEngineEffects()
{
    StopEngineEffects();
    auto* effects = EffectManager::GetInstance();
    const auto exhaustPosition = [this] { return GetEngineExhaustPosition(); };
    jetHandle_ = effects->AttachEffect("Jet", exhaustPosition);
    jetSparkHandle_ = effects->AttachEffect("JetSpark", exhaustPosition);
    UpdateEngineEffectDirection();
}

void Player::UpdateEngineEffectDirection()
{
    auto* effects = EffectManager::GetInstance();
    const Vector3 direction = GetEngineExhaustDirection();
    effects->SetEffectDirection(jetHandle_, direction);
    effects->SetEffectDirection(jetSparkHandle_, direction);
}

void Player::UpdateEngineEffects(float brakeReactionStrength)
{
    UpdateEngineEffectDirection();
    auto* effects = EffectManager::GetInstance();
    const float jetSpeed = kJetSpeed * (1.0f - kJetBrakeReduction * brakeReactionStrength);
    const float sparkSpeed = kJetSparkSpeed * (1.0f - kJetSparkBrakeReduction * brakeReactionStrength);
    effects->SetEffectVelocity(jetHandle_, { 0.0f, 0.0f, -jetSpeed });
    effects->SetEffectVelocity(jetSparkHandle_, { 0.0f, 0.0f, -sparkSpeed });
}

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

Vector3 Player::GetEngineExhaustPosition() const
{
    const Matrix4x4 worldMatrix = MatrixMath::MakeAffineMatrix(
        transform_.scale, transform_.rotate, transform_.translate);
    return MatrixMath::Transform(kExhaustLocalPosition, worldMatrix);
}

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
    return { movement_.GetSteeringInput(), kAimRailResponse };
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

void Player::SynchronizeGamepadControlStyle(const Input& input)
{
    const bool shouldUseDirectControl = GetControlInputType(input) == ControlInputType::Gamepad;
    if (isUsingDirectGamepadControl_ == shouldUseDirectControl) { return; }
    isUsingDirectGamepadControl_ = shouldUseDirectControl;
    reticleController_.ResetDirectGamepadAim();
    ResetSteering();
    InitializeAim();
    BlockFireUntilRelease();
}

Player::ControlInput Player::GetDirectGamepadControl(const Input& input, float deltaTimeSeconds)
{
    const Vector2 steering = reticleController_.UpdateDirectGamepadControl(input, deltaTimeSeconds);
    movement_.SetSteeringInput(steering);
    constexpr float kDirectMovementResponse = 1.5f;
    return { steering, kDirectMovementResponse };
}

// 銃口から遠方の照準へ向かう射線上に、近距離表示用の点を置く。
Vector3 Player::GetNearAimPoint(const Camera& activeCamera) const
{
    return reticleController_.GetNearAimPoint(weaponController_.CalculateMuzzlePosition(), GetAimPoint());
}

// 描画用カメラが確定した後、機首から照準を投影して発射する。
void Player::UpdateAfterCamera(const Camera& activeCamera, float deltaTimeSeconds)
{
    if (!shouldUpdateWeaponsAfterCamera_ || state_ != State::Battle || deltaTimeSeconds <= 0.0f) { return; }
    shouldUpdateWeaponsAfterCamera_ = false;
    Input* input = Input::GetInstance();
    if (input == nullptr) { return; }
    reticleController_.UpdateDirectGamepadAim(activeCamera, transform_.translate,
        movement_.IsAllRangeMode(), movement_.GetFlightForward(), movement_.GetRailRight(),
        movement_.GetRailUp(), PlayerShotPointCalculator::GetAimConvergenceDistance());
    shotPointCalculator_.Update(activeCamera, GetAimScreenPosition(), deltaTimeSeconds);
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
    return invincibleRemainingSeconds_ <= kInvincibilityToleranceSeconds ||
        static_cast<int>(invincibleRemainingSeconds_ * kInvincibilityBlinkStepsPerSecond + kBlinkStepTolerance) % 2 == 0;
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
    SoundManager::GetInstance()->Play("PlayerDamage");
    if (currentHp_ < 0) {
        currentHp_ = 0;
    }
    invincibleRemainingSeconds_ = kInvincibleDurationSeconds;
    return true;
}
// 生存中のHPを上限まで回復する。回復量が0以下、死亡中、またはHPが上限に達している場合は回復しない。
bool Player::Heal(int amount)
{
    if (amount <= 0 || currentHp_ <= 0 || currentHp_ >= kMaxHp) {
        return false;
    }

    currentHp_ += amount;
    SoundManager::GetInstance()->Play("HealPickup");
    if (currentHp_ > kMaxHp) {
        currentHp_ = kMaxHp;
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


    constexpr float kVisualBankResponse = 11.0f;
    const float targetBank = kMaxVisualBankRadians * std::clamp(control.steering.x, -1.0f, 1.0f);
    const float bankBlend = 1.0f - std::exp(-kVisualBankResponse * deltaTimeSeconds);
    flightVisualBank_ += (targetBank - flightVisualBank_) * bankBlend;
    const float verticalInput = std::clamp(control.steering.y, -1.0f, 1.0f);
    constexpr float kLimbResponse = 7.0f;
    const float limbBlend = 1.0f - std::exp(-kLimbResponse * deltaTimeSeconds);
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
}

Vector3 Player::GetAutomaticMovementVelocity() const
{
    return movement_.GetAutomaticMovementVelocity();
}

void Player::SetRailFrame(const Vector3& railBasePosition,
    const Vector3& railRight, const Vector3& railUp, const Vector3& railForward)
{
    movement_.SetRailFrame(railBasePosition, railRight, railUp, railForward);
}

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
                constexpr float kMaxAimYaw = 0.42f;
                constexpr float kMaxAimPitch = 0.34f;
                if (IsUsingDirectGamepadControl()) {
                    const Vector2& directAim = GetDirectGamepadAimInput();
                    playerRotate.y -= directAim.x * kDirectAimYawRadians;
                    playerRotate.x += directAim.y * kDirectAimPitchRadians;
                } else {
                    const Vector2& steering = GetStarFoxSteeringInput();
                    playerRotate.y -= steering.x * kMaxAimYaw;
                    playerRotate.x += steering.y * kMaxAimPitch;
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

void Player::ApplyRailAreaForce(const Vector3& force)
{
    movement_.ApplyRailAreaForce(force, TimeManager::GetInstance()->GetDeltaTime());
}

void Player::SetControlMode(ControlMode mode)
{
    if (controlMode_ != mode) {
        // 操作方式を変えた直後に、前のマウス操舵が残らないようにする。
        ResetSteering();
    }
    controlMode_ = mode;
}
Player::FlightActionInput Player::ReadFlightActions(const Input& input, bool isEnabled)
{
    FlightActionInput flightInput;
    if (!isEnabled) {
        return flightInput;
    }
    flightInput.isBraking = input.IsKeyPressed(DIK_LCONTROL) || input.IsKeyPressed(DIK_RCONTROL) ||
        input.IsGamepadButtonPressed(XINPUT_GAMEPAD_Y);
    flightInput.shouldActivateShield = input.IsKeyPressed(DIK_LSHIFT) || input.IsMousePressed(MouseButton::Right) ||
        input.IsGamepadButtonPressed(XINPUT_GAMEPAD_X);
    return flightInput;
}

void Player::UpdateFlightActions(Input* input, bool isDebugMode)
{
    const FlightActionInput flightInput = ReadFlightActions(*input, !isDebugMode);
    movement_.UpdateBrake(flightInput.isBraking);
    shield_.Update(flightInput.shouldActivateShield, TimeManager::GetInstance()->GetDeltaTime());
}

void Player::EnableAllRangeMode(float areaRadius, float minHeight, float maxHeight)
{
    movement_.EnableAllRangeMode(transform_, areaRadius, minHeight, maxHeight);
}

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
