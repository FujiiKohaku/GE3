#include "TurretEnemy.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Config/EnemySettingsConfig.h"
#include "App/Game/Enemy/EnemyShootingRange.h"
#include "App/Game/Enemy/Bullet/Types/TurretEnemyBullet.h"
#include "App/Game/Player/Player.h"
#include "Engine/3D/Model.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/audio/SoundManager.h"
#include <limits>

namespace {
constexpr float kPartRoughness = 0.4f;
constexpr float kPartMetallic = 0.35f;
constexpr float kPartSpecularStrength = 0.65f;
constexpr float kMinAimDistance = 0.001f;
constexpr float kMuzzleFlashMinScale = 0.55f;
constexpr float kMuzzleFlashScaleGain = 0.65f;
constexpr Vector3 kMuzzleFlashColorRgb { 1.8f, 1.35f, 2.0f };

// タレット描画のパーツを更新する。
void UpdateTurretRenderPart(Object3d* object, const Matrix4x4& world, const Vector3& origin, float hitScale)
{
    if (object == nullptr) { return; }
    if (hitScale == 1.0f) {
        object->SetCustomWorldMatrix(world);
    } else {
        Matrix4x4 renderWorld = world;
        for (int rowIndex = 0; rowIndex < 3; ++rowIndex) {
            for (int columnIndex = 0; columnIndex < 3; ++columnIndex) {
                renderWorld.m[rowIndex][columnIndex] *= hitScale;
            }
        }
        renderWorld.m[3][0] = origin.x + (world.m[3][0] - origin.x) * hitScale;
        renderWorld.m[3][1] = origin.y + (world.m[3][1] - origin.y) * hitScale;
        renderWorld.m[3][2] = origin.z + (world.m[3][2] - origin.z) * hitScale;
        object->SetCustomWorldMatrix(renderWorld);
    }
    object->Update();
}
}

// パーツに設定を反映する。
void TurretEnemy::ConfigurePart(Object3d& object, Model* model)
{
    object.SetModel(model);
    object.SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
    object.SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    object.SetNormalMapStrength(0.0f);
    object.SetSurfaceProperties(kPartRoughness, kPartMetallic, kPartSpecularStrength);
    object.SetCastShadow(true);
    object.SetReceiveShadow(true);
}

// ローカル境界を計算する。
TurretEnemy::LocalBounds TurretEnemy::CalculateLocalBounds(const Model& model)
{
    const float maximumValue = (std::numeric_limits<float>::max)();
    Vector3 minimum { maximumValue, maximumValue, maximumValue };
    Vector3 maximum { -maximumValue, -maximumValue, -maximumValue };
    for (const MeshPrimitive& primitive : model.GetModelData().primitives) {
        for (const VertexData& vertex : primitive.vertices) {
            minimum.x = (std::min)(minimum.x, vertex.position.x);
            minimum.y = (std::min)(minimum.y, vertex.position.y);
            minimum.z = (std::min)(minimum.z, vertex.position.z);
            maximum.x = (std::max)(maximum.x, vertex.position.x);
            maximum.y = (std::max)(maximum.y, vertex.position.y);
            maximum.z = (std::max)(maximum.z, vertex.position.z);
        }
    }
    return { (minimum + maximum) * 0.5f, maximum - minimum };
}

// 砲台敵を初期化する。
void TurretEnemy::Initialize(Model* baseModel, Model* yawModel, Model* barrelModel, Model* bulletModel,
    const Player* player, const NormalEnemySettings& settings)
{
    transform_ = {};
    BaseEnemy::Initialize(baseModel);
    NormalEnemySettings appliedSettings = settings;
    if (!IsValidNormalEnemySettings(appliedSettings)) { appliedSettings = {}; }
    InitializeHealth(appliedSettings.hp);
    fireIntervalSeconds_ = static_cast<float>(appliedSettings.fireIntervalFrames) / GameTiming::kReferenceFramesPerSecond;
    bulletSpeedPerFrame_ = appliedSettings.bulletSpeedPerFrame;
    SetPlayer(player);
    bulletModel_ = bulletModel;
    const float scale = TurretEnemyAim::kDisplayScale;
    transform_.scale = { scale, scale, scale };
    yawRadians_ = std::numbers::pi_v<float>;
    pitchRadians_ = 0.0f;
    shotCycle_.Reset();
    shotElapsedSeconds_ = TurretShotFeedback::kRecoilDurationSeconds;
    ConfigurePart(*object_, baseModel);
    yawObject_ = std::make_unique<Object3d>();
    yawObject_->Initialize(Object3dManager::GetInstance());
    ConfigurePart(*yawObject_, yawModel);
    barrelObject_ = std::make_unique<Object3d>();
    barrelObject_->Initialize(Object3dManager::GetInstance());
    ConfigurePart(*barrelObject_, barrelModel);
    muzzleFlashObject_ = std::make_unique<Object3d>();
    muzzleFlashObject_->Initialize(Object3dManager::GetInstance());
    muzzleFlashObject_->SetModel(bulletModel);
    muzzleFlashObject_->SetPixelShaderPath("resources/Shaders/3D/Object3D/TurretMuzzle/Render.PS.hlsl");
    muzzleFlashObject_->SetEnableLighting(false);
    muzzleFlashObject_->SetTransparent(true);
    muzzleFlashObject_->SetTransparentDepthWrite(false);
    muzzleFlashObject_->SetFogEnabled(false);
    muzzleFlashObject_->SetCastShadow(false);
    muzzleFlashObject_->SetReceiveShadow(false);
    localBounds_[0] = CalculateLocalBounds(*baseModel);
    localBounds_[1] = CalculateLocalBounds(*yawModel);
    localBounds_[2] = CalculateLocalBounds(*barrelModel);
    UpdatePose();
    UpdateRenderTransform(1.0f, 0.0f);
}

// 位置を設定する。
void TurretEnemy::SetPosition(const Vector3& position)
{
    BaseEnemy::SetPosition(position);
    UpdatePose();
    UpdateRenderTransform(1.0f, 0.0f);
}

// 回転を設定する。
void TurretEnemy::SetRotate(const Vector3& rotation)
{
    BaseEnemy::SetRotate(rotation);
    UpdatePose();
    UpdateRenderTransform(1.0f, 0.0f);
}

// 姿勢を更新する。
void TurretEnemy::UpdatePose()
{
    pose_ = TurretEnemyAim::CalculatePose(transform_, yawRadians_, pitchRadians_,
        TurretShotFeedback::CalculateRecoil(shotElapsedSeconds_));
}

// 描画用の変換を更新する。
void TurretEnemy::UpdateRenderTransform(float hitScale, float /*deltaSeconds*/)
{
    UpdateTurretRenderPart(object_.get(), pose_.baseWorld, transform_.translate, hitScale);
    UpdateTurretRenderPart(yawObject_.get(), pose_.yawWorld, transform_.translate, hitScale);
    UpdateTurretRenderPart(barrelObject_.get(), pose_.barrelWorld, transform_.translate, hitScale);
}

// 砲台敵を更新する。
void TurretEnemy::Update()
{
    const Player* player = GetPlayer();
    if (IsDead()) { return; }
    if (player != nullptr) {
        const float forwardDistance = Dot(transform_.translate - player->GetTranslate(), player->GetFlightForward());
        if (forwardDistance < -GetEnemySettingsConfig().turret.passedDistance) { SetDead(true); return; }
    }
    BaseEnemy::Update();
}

// プレイヤーを追うように砲台の旋回角と仰角を更新する。
void TurretEnemy::Move()
{
    const Player* player = GetPlayer();
    if (player == nullptr || player->IsDead()) { return; }
    float targetYawRadians = yawRadians_;
    float targetPitchRadians = pitchRadians_;
    if (TurretEnemyAim::CalculateTargetAngles(pose_.baseWorld, player->GetTranslate(), targetYawRadians, targetPitchRadians)) {
        const float deltaSeconds = TimeManager::GetInstance()->GetDeltaTime();
        yawRadians_ = TurretEnemyAim::ApproachAngle(yawRadians_, targetYawRadians, deltaSeconds);
        pitchRadians_ = TurretEnemyAim::ApproachAngle(pitchRadians_, targetPitchRadians, deltaSeconds);
    }
    UpdatePose();
}

// 攻撃の発動条件を確認し、この敵の攻撃処理を進める。
void TurretEnemy::Attack()
{
    const Player* player = GetPlayer();
    if (player == nullptr || player->IsDead() || bulletModel_ == nullptr) { return; }
    const Vector3 toPlayer = player->GetTranslate() - pose_.muzzlePosition;
    const float distance = Vector3Length(toPlayer);
    const Vector3 toEnemy = transform_.translate - player->GetTranslate();
    const bool isInRange = IsEnemyAhead(toEnemy, player->GetFlightForward()) &&
        distance >= kMinAimDistance && distance <= kEnemyShootingRange;
    bool isAligned = false;
    if (isInRange) { isAligned = Dot(toPlayer * (1.0f / distance), pose_.forward) >= GetEnemySettingsConfig().turret.aimToleranceCosine; }
    const float deltaSeconds = TimeManager::GetInstance()->GetDeltaTime();
    if (!shotCycle_.Advance(isInRange, isAligned, deltaSeconds, fireIntervalSeconds_)) { return; }
    std::unique_ptr<TurretEnemyBullet> bullet = std::make_unique<TurretEnemyBullet>();
    bullet->Initialize(bulletModel_);
    bullet->SetTranslate(pose_.muzzlePosition);
    bullet->SetLaunchDirection(pose_.forward, bulletSpeedPerFrame_);
    AddEnemyBullet(std::move(bullet), false);
    SoundManager::GetInstance()->Play("TurretShot");
    shotMuzzlePosition_ = pose_.muzzlePosition;
    shotElapsedSeconds_ = 0.0f;
}

// アニメーションを更新する。
void TurretEnemy::UpdateAnimation()
{
    const float deltaSeconds = TimeManager::GetInstance()->GetDeltaTime();
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0f) { return; }
    const bool wasRecoiling = shotElapsedSeconds_ < TurretShotFeedback::kRecoilDurationSeconds;
    shotElapsedSeconds_ = (std::min)(TurretShotFeedback::kRecoilDurationSeconds, shotElapsedSeconds_ + deltaSeconds);
    if (wasRecoiling) { UpdatePose(); }
    if (shotElapsedSeconds_ < TurretShotFeedback::kFlashDurationSeconds) {
        const float flashRatio = 1.0f - shotElapsedSeconds_ / TurretShotFeedback::kFlashDurationSeconds;
        const float flashScale = kMuzzleFlashMinScale + flashRatio * kMuzzleFlashScaleGain;
        muzzleFlashObject_->SetTranslate(shotMuzzlePosition_);
        muzzleFlashObject_->SetScale({ flashScale, flashScale, flashScale });
        muzzleFlashObject_->SetColor({ kMuzzleFlashColorRgb.x, kMuzzleFlashColorRgb.y, kMuzzleFlashColorRgb.z, flashRatio });
        muzzleFlashObject_->Update();
    }
}

// 砲台敵を描画する。
void TurretEnemy::Draw()
{
    if (IsDead()) { return; }
    BaseEnemy::Draw();
    yawObject_->Draw();
    barrelObject_->Draw();
    if (shotElapsedSeconds_ < TurretShotFeedback::kFlashDurationSeconds) { muzzleFlashObject_->Draw(); }
}

// 影を生成するためにモデルを描画する。
void TurretEnemy::DrawShadow(ShadowMapRenderer& renderer)
{
    if (IsDead()) { return; }
    BaseEnemy::DrawShadow(renderer);
    yawObject_->DrawShadow(renderer);
    barrelObject_->DrawShadow(renderer);
}

// レイトレーシングの描画対象に登録する。
void TurretEnemy::SubmitRaytracing(DxrRenderer& renderer)
{
    if (IsDead()) { return; }
    BaseEnemy::SubmitRaytracing(renderer);
    yawObject_->SubmitRaytracing(renderer);
    barrelObject_->SubmitRaytracing(renderer);
}

// 当たり判定に使うパーツを出力先に追加する。
void TurretEnemy::GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const
{
    if (IsDead() || object_ == nullptr) { return; }
    const std::array<Matrix4x4, 3> worldMatrices { pose_.baseWorld, pose_.yawWorld, pose_.barrelWorld };
    for (std::size_t index = 0; index < localBounds_.size(); ++index) {
        const Matrix4x4& matrix = worldMatrices[index];
        EnemyCollisionPart part;
        part.partIndex = static_cast<int32_t>(index);
        part.isBox = true;
        part.position = MatrixMath::Transform(localBounds_[index].center, matrix);
        part.box.center = part.position;
        part.box.size = localBounds_[index].size * TurretEnemyAim::kDisplayScale;
        for (int axisIndex = 0; axisIndex < 3; ++axisIndex) {
            part.box.orientation[axisIndex] = Normalize(Vector3 {
                matrix.m[axisIndex][0], matrix.m[axisIndex][1], matrix.m[axisIndex][2] });
        }
        part.radius = Vector3Length(part.box.size) * 0.5f;
        parts.push_back(part);
    }
}
