#include "App/Game/Player/Player.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/3D/Model.h"
#include "Engine/3D/Object3d.h"
#include "Engine/Animation/AnimationActor.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/debugcamera/DebugCameraController.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Stage/StageRail.h"
#include "Engine/math/MathUtility.h"
#include <cmath>
#include "Engine/Time/TimeManager.h"
#include <algorithm>
#include "Engine/audio/SoundManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Input/Input.h"
#include "Engine/Winapp/WinApp.h"
#include <utility>
#include "Engine/3D/Object3dManager.h"
#include <cassert>

Player::Player() : transform_{ { 1.0f, 1.0f, 1.0f }, {}, {} }
{
}

// 初期化とフレームごとの処理順
void Player::Initialize(Model* model, const std::string& flightModelPath,
    std::optional<Animation> preparedFlightAnimation)
{
    assert(model != nullptr);
    ReloadPlayerSettingsConfig();
    health_.Initialize();
    ChangeState(State::Entry);

    InitializeModel(model);
    animation_.Initialize(flightModelPath, std::move(preparedFlightAnimation), camera_);
    weaponController_.Initialize();
    shield_.Initialize(camera_);
    InitializeFlightPose();
    InitializeAim();
    isSettingsPoseActive_ = false;
    wingPods_.Initialize(animation_, camera_);
    wingPods_.Update(animation_, transform_.scale, GetAimPoint(), 0.0f, false, false);
}

void Player::Update()
{
    if (!object_ || IsCinematic() || IsClearing()) { return; }

    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    if (deltaTimeSeconds <= 0.0f) { return; }


    //死亡処理
    if (IsDead()) {
        UpdateDeath(deltaTimeSeconds); // 死亡中の姿勢の更新
        animation_.UpdateDeath(deadState_.GetFallProgress()); // 死亡中のアニメーション更新
        return;
    }

    if (state_ == State::Entry) { UpdateEntry(); }
    UpdateBattle(deltaTimeSeconds);
    animation_.UpdateFlight(deltaTimeSeconds);
}

// 描画用カメラが確定した後、照準を投影して武器と弾を更新する。
void Player::UpdateAfterCamera(float deltaTimeSeconds)
{
    if (!object_ || deltaTimeSeconds <= 0.0f) { return; }
    if (IsCinematic()) {
        health_.UpdateInvincibility(deltaTimeSeconds);
        shield_.Update(false, deltaTimeSeconds, &transform_.translate);
        weaponController_.UpdateWithoutInput(deltaTimeSeconds);
        return;
    }
    if (state_ != State::Battle) { return; }
    Input* input = Input::GetInstance();
    if (input == nullptr) { return; }

    if (const Camera* camera = GetCamera(); !isDebugMode_ && camera != nullptr) {
        if (IsUsingDirectGamepadControl()) {
            UpdateGamepadAim(*camera);
        } else {
            aim_.UpdateShotPoint(*camera);
        }
    }
    ApplyTransform();
    const bool wasNextShotLeft = weaponController_.IsNextAssaultShotLeft();
    UpdateWeapons(input, isDebugMode_);
    const bool hasFiredAssault = wasNextShotLeft != weaponController_.IsNextAssaultShotLeft();
    wingPods_.Update(animation_, transform_.scale, GetAimPoint(), deltaTimeSeconds, hasFiredAssault, wasNextShotLeft);
    object_->Update();
#ifdef _DEBUG
    weaponController_.DrawAimDebugLines();
#endif
}

void Player::Draw()
{
    if (!object_) { return; }

    weaponController_.DrawBullets();
    if (ShouldDraw()) { DrawModel(); }
    shield_.Draw(transform_.translate);
}

// モデルと初期姿勢
void Player::InitializeModel(Model* model)
{
    const auto& visual = GetPlayerSettingsConfig().visual;
    object_ = std::make_unique<Object3d>();
    object_->Initialize(Object3dManager::GetInstance());
    object_->SetMaterial(visual.bodyMaterialPath);
    object_->SetNormalMap(visual.bodyNormalMapPath, visual.normalMapStrength);
    object_->SetCastShadow(true);
    object_->SetReceiveShadow(true);
    object_->SetEnableLighting(true);
    object_->SetModel(model);
    object_->SetSurfaceProperties(visual.bodyRoughness, visual.bodyMetallic, visual.bodySpecularStrength);

    if (camera_ != nullptr) {
        object_->SetCamera(camera_);
    }
}

void Player::InitializeFlightPose()
{
    const auto& core = GetPlayerSettingsConfig().core;
    transform_.scale = core.initialScale;
    transform_.rotate = core.initialRotation;
    transform_.translate = core.initialPosition;
    movement_.InitializeMovement(transform_);

    // 初回描画前に飛行ポーズを適用
    if (auto* visualActor = animation_.GetVisual()) { visualActor->Update(0.0f); }
    ApplyTransform();
}

// 戦闘とカメラ更新前後の射撃
// 登場待ちは設けず、同じフレームで戦闘を開始する。
void Player::UpdateEntry()
{
    ChangeState(State::Battle);
}

void Player::UpdateBattle(float deltaTimeSeconds)
{
    Input* input = Input::GetInstance();
    if (!input) { return; }

    if (debugCameraController_ != nullptr) {
        isDebugMode_ = debugCameraController_->GetDebugMode();
    }
    health_.UpdateInvincibility(deltaTimeSeconds);
    UpdateControlStyle(*input);
    UpdateFlightPosition(input);
    ApplyTransform();
    UpdateShieldInput(*input, deltaTimeSeconds);
}

void Player::UpdateControlStyle(const Input& input)
{
    if (controls_.SynchronizeGamepadControlStyle(input)) {
        BlockFireUntilRelease();
    }
}

void Player::UpdateFlightPosition(Input* input)
{
    // マウス操作は移動の前に照準を決め、操舵と射撃で同じ位置を使う。
    if (!isDebugMode_ && !IsUsingDirectGamepadControl()) {
        aim_.UpdateMouseAim();
        aim_.ClampAimScreenPosition();
    }
    if (!isDebugMode_) { UpdateMovement(input); }
    ApplyRailPosition();
}

void Player::UpdateGamepadAim(const Camera& camera)
{
    aim_.UpdateDirectGamepadAim(camera, transform_.translate,
        movement_.IsAllRangeMode(), movement_.GetFlightForward(), movement_.GetRailRight(),
        movement_.GetRailUp());
}

void Player::UpdateWeapons(Input* input, bool isDebugMode)
{
    weaponController_.UpdateInput(input, isDebugMode);
    weaponController_.UpdateBullets();
}

std::optional<Vector3> Player::GetAssaultMuzzlePosition(bool isLeft) const
{
    return animation_.GetAssaultMuzzlePosition(isLeft);
}

// 銃口から遠方の照準へ向かう射線上に、近距離表示用の点を置く。
Vector3 Player::GetNearAimPoint() const
{
    return aim_.GetNearAimPoint(weaponController_.CalculateMuzzlePosition());
}

// シールドと熱量の演出
// シールドの入力を反映する。
void Player::UpdateShieldInput(const Input& input, float deltaTimeSeconds)
{
    const auto flightInput = PlayerInput::ReadFlightActions(input, !isDebugMode_);
    shield_.Update(flightInput.shouldActivateShield, deltaTimeSeconds, &transform_.translate);
}

// シールド弾ヒットが起きたときに状態や表示を反映する。
void Player::OnShieldBulletHit(const Vector3& bulletCenter, const Vector3& bulletMovement, bool isHeavyDeflect)
{
    shield_.OnBulletHit(transform_.translate, bulletCenter, bulletMovement, isHeavyDeflect);
}

Vector3 Player::UpdateWeaponHeatEffects(float deltaTimeSeconds)
{
    return effect_.UpdateWeaponHeatEffects(deltaTimeSeconds, !IsDead(), IsOverheated(), GetHeatRatio());
}

// 被弾・回復・死亡
// HP側の被弾判定を行い、死亡した場合は移動とロックオンも停止する。
bool Player::ApplyDamage(int damage)
{
    if (IsCinematic()) { return false; }
    if (shield_.IsActive()) {
        if (damage > 0) { shield_.OnContactHit(transform_.translate); }
        return false;
    }
    if (!health_.ApplyDamage(damage)) { return false; }
    SoundManager::GetInstance()->Play(GetPlayerSettingsConfig().core.damageSoundName);
    if (health_.IsDead()) {
        // 死亡状態への移行に合わせ、シールドとロックオンを解除する。
        ChangeState(State::Dead);
    } else {
        animation_.PlayHit();
    }
    return true;
}

bool Player::Heal(int amount)
{
    if (!health_.Heal(amount)) { return false; }
    SoundManager::GetInstance()->Play(GetPlayerSettingsConfig().core.healSoundName);
    return true;
}

// 状態の切替と開始処理を一か所で行う。
void Player::ChangeState(State state)
{
    if (state_ == state) {
        return;
    }
    state_ = state;
    if (state_ == State::Dead) {
        animation_.ApplyDeathRotation(transform_.rotate);
        deadState_.Enter(transform_, GetAutomaticMovementVelocity());
        StopMovement();
        weaponController_.ResetHomingLock();
    }
}

void Player::UpdateDeath(float deltaTimeSeconds)
{
    StopPlayerEffects();//playerEffectを停止
    if (deadState_.IsFalling()) { // 落下中は機首を下げながら前進。
        deadState_.UpdateAnimation(transform_, deltaTimeSeconds);
        ApplyTransform();//移動後に位置更新。
    }
    // 発射済みの弾は死亡後も更新する。
    weaponController_.UpdateBullets();
    object_->Update();
}

// 落下完了後、初回の爆発再生を要求したときだけ true を返す。
bool Player::TryPlayDeathExplosion()
{
    return state_ == State::Dead && deadState_.TryPlayExplosion(transform_.translate);
}

// 移動と操舵
// 操作入力を読み、レール飛行か全方向飛行かに応じて移動処理を選ぶ。
void Player::UpdateMovement(Input* input)
{
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    const auto control = controls_.GetControlInput(*input,
        { static_cast<float>(WinApp::GetInstance()->GetClientWidth()),
          static_cast<float>(WinApp::GetInstance()->GetClientHeight()) },
        movement_.IsAllRangeMode(), deltaTimeSeconds);
    movement_.UpdateMovement(transform_, control.steering, control.railResponse, deltaTimeSeconds);
    animation_.UpdateSteering(control.steering, deltaTimeSeconds);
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
    animation_.ResetSteering();
}

// 自動移動の速度を返す。
Vector3 Player::GetAutomaticMovementVelocity() const
{
    return movement_.GetAutomaticMovementVelocity();
}

// 敵の照準などに使う前進速度を返す。死亡時は0、レール飛行では通常速度を使う。
Vector3 Player::GetAutomaticWorldVelocity() const
{
    if (IsDead()) {
        return {};
    }
    return GetAutomaticMovementVelocity();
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

// レール飛行
// レールの座標系を最新の状態にする。
StageRailPose Player::RefreshRailFrame(float distance)
{
    return rail_.RefreshRailFrame(distance);
}

// レール飛行を更新する。
StageRailPose Player::UpdateRailFlight(float distance)
{
    const StageRailPose pose = RefreshRailFrame(distance);
    Update();
    ApplyRailPose(pose.position, pose.right, pose.up, pose.forward);
    return pose;
}

// 指定したレール位置へ機体を移す。
StageRailPose Player::WarpToRail(float distance)
{
    const StageRailPose pose = rail_.GetPose(distance);
    SetTranslate(pose.position);
    ResetRailMovementForWarp();
    SetRotate({});
    rail_.ApplyStageRailFrame(pose, distance);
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
    const auto rotation = rail_.CalculateRotation(forward, controls_, GetDirectGamepadAimInput());
    if (rotation) { SetRotate(*rotation); }
    SetTranslate(rail_.CalculatePosition(railBasePosition, railRight, railUp));
}

// ステージの外力をレール上の移動量へ反映する。
void Player::ApplyRailAreaForce(const Vector3& force)
{
    movement_.ApplyRailAreaForce(force, TimeManager::GetInstance()->GetDeltaTime());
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

// カメラと機体の座標
// 使用クラス：GamePlayScene。機体・移動・武器で使うカメラを揃える。
void Player::SetCamera(Camera* camera)
{
    camera_ = camera;
    movement_.SetCamera(camera);
    weaponController_.SetCamera(camera);
    shield_.SetCamera(camera);
    wingPods_.SetCamera(camera);
    if (object_ != nullptr) {
        object_->SetCamera(camera);
    }
    if (auto* visualActor = animation_.GetVisual()) {
        visualActor->GetObject()->SetCamera(camera);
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
    if (auto* visualActor = animation_.GetVisual()) {
        visualActor->GetObject()->SetEnableLighting(isEnabled);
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

// 機体の位置・回転・拡大率を描画オブジェクトへ反映する。
void Player::ApplyTransform(bool useFlightVisualAssist)
{
    object_->SetScale(transform_.scale);
    object_->SetRotate(transform_.rotate);
    object_->SetTranslate(transform_.translate);
    animation_.ApplyTransform(transform_, useFlightVisualAssist, IsAlive());
}

// 演出中の姿勢とクリア飛行
// 演出姿勢を設定する。
void Player::SetCinematicPose(const Vector3& translate, const Vector3& rotate, float rollProgress, bool rollRight)
{
    if (IsDead() || IsClearing()) { return; }
    ChangeState(State::Cinematic);
    SetRotate(rotate);
    SetExternalPosition(translate, false);
    animation_.UpdateRoll(rollProgress, rollRight);
}

void Player::EndCinematic()
{
    if (IsCinematic()) { ChangeState(State::Battle); }
}

void Player::SetSettingsPresentation(float progress, bool isActive)
{
    isSettingsPoseActive_ = isActive;
    animation_.SetSettingsPresentation(camera_, progress, isActive);
}

std::optional<std::array<Vector2, 2>> Player::GetSettingsWingScreenMatch() const
{
    return animation_.GetSettingsWingScreenMatch(camera_);
}

// クリア飛行を開始する。
void Player::BeginClearFlight()
{
    if (IsDead() || IsClearing()) { return; }
    ChangeState(State::Clear);
    SetEnableLighting(true);
    health_.ClearInvincibility();
    shield_.Reset();
    weaponController_.ClearHomingTargets();
    for (const auto& bullet : weaponController_.GetBullets()) { bullet->SetDead(); }
}

// クリア飛行を更新する。
std::optional<PlayerAnimation::VictoryCamera> Player::UpdateClearFlight(const Vector3& position,
    const Vector3& flightDirection, float deltaTimeSeconds, float progress)
{
    const float blend = GameTiming::CalculateFollowBlend(GetPlayerSettingsConfig().core.levelingBlend, deltaTimeSeconds);
    const float targetYaw = -std::atan2(flightDirection.x, flightDirection.z);
    const Vector3 rotation {
        MathUtility::LerpAngleRadians(transform_.rotate.x, 0.0f, blend),
        MathUtility::LerpAngleRadians(transform_.rotate.y, targetYaw, blend),
        MathUtility::LerpAngleRadians(transform_.rotate.z, 0.0f, blend)
    };
    animation_.LevelWings(blend);
    SetRotate(rotation);
    SetTranslate(position);
    auto victoryCamera = animation_.UpdateVictory(progress);
    if (!victoryCamera) { animation_.UpdateCruise(deltaTimeSeconds); }
    UpdateEngineEffects();
    return victoryCamera;
}

// 機体の描画・影・レイトレーシング
// 無敵中の点滅と死亡状態に応じて描画を判定する。
bool Player::ShouldDraw() const
{
    if (state_ == State::Dead) {
        return deadState_.ShouldDraw();
    }
    return health_.IsVisible();
}

void Player::DrawModel()
{
    if (auto* visualActor = animation_.GetVisual()) {
        SkinningObject3dManager::GetInstance()->PreDraw();
        visualActor->Draw();
        Object3dManager::GetInstance()->PreDraw();
        if (state_ == State::Battle && !isSettingsPoseActive_) { wingPods_.Draw(); }
    } else {
        object_->Draw();
    }
}

// 影を落とす対象のモデルを、影用の描画処理へ渡す。
void Player::DrawShadow(ShadowMapRenderer& renderer)
{
    if (object_ != nullptr && !animation_.GetVisual() && ShouldDraw()) {
        object_->DrawShadow(renderer);
    }
}

// 描画対象をレイトレーシング用のシーンへ登録する。
void Player::SubmitRaytracing(DxrRenderer& renderer) {
    if (!object_) { return; }
    weaponController_.SubmitRaytracing(renderer);
    if (ShouldDraw()) {
        if (auto* visualActor = animation_.GetVisual()) {
            visualActor->GetObject()->SubmitRaytracing(renderer);
        } else {
            object_->SubmitRaytracing(renderer);
        }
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
