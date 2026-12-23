// 敵のHP・移動・攻撃・外見と部位の当たり判定をまとめる基底クラス。
#include "App/Game/Enemy/BaseEnemy.h"
#include "App/Game/Config/EnemySettingsConfig.h"
#include "App/Game/Common/EnemyBulletService.h"
#include "App/Game/Enemy/Bullet/Common/EnemyBullet.h"
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
#include "App/Game/Enemy/Debug/BaseEnemyDebugView.h"
#endif
#include "Engine/3D/Object3d.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/audio/SoundManager.h"

#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/Model.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/WinApp/WinApp.h"
#include "Engine/math/MatrixMath.h"
#include "App/Game/Enemy/Bullet/EnemyBulletManager.h"
#include <cmath>
#include <algorithm>

namespace {
constexpr float kDefaultNormalMapStrength = 0.2f;
constexpr float kDefaultRoughness = 0.38f;
constexpr float kDefaultMetallic = 0.60f;
constexpr float kDefaultSpecularStrength = 0.75f;
constexpr float kAppearanceRoughness = 0.25f;
constexpr float kAppearanceMetallic = 0.15f;
constexpr float kAppearanceSpecularStrength = 0.65f;
constexpr float kAppearancePartBoundsMargin = 0.002f;
constexpr float kEyeTravelRadiusRatioX = 0.80f;
constexpr float kEyeTravelMaxX = 0.14f;
constexpr float kEyeTravelRadiusRatioY = 0.55f;
constexpr float kEyeTravelMaxY = 0.10f;
constexpr float kAppearancePhasePerX = 0.37f;
constexpr float kAppearancePhasePerZ = 0.13f;
constexpr float kEyeSmoothingRate = 14.0f;
}

EnemyBulletManager* BaseEnemy::bulletManager_ = nullptr;

BaseEnemy::BaseEnemy() = default;
BaseEnemy::~BaseEnemy() = default;

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
std::unique_ptr<BaseEnemyDebugView> BaseEnemy::CreateDebugView()
{
    return nullptr;
}
#endif

// 球との交差を調べる。
CollisionHit EnemyCollisionPart::IntersectSphere(const Sphere& sphere) const
{
    if (isBox) { return CollisionManager::Intersect(sphere, box); }
    return CollisionManager::Intersect(sphere, Sphere { position, radius });
}

// 球の移動経路に沿って当たり判定を行う。
SweepHit EnemyCollisionPart::SweepSphere(const Sphere& sphere, const Vector3& movement) const
{
    if (isBox) { return CollisionManager::SweepSphere(sphere, movement, box); }
    return CollisionManager::SweepSphere(sphere, movement, Sphere { position, radius });
}

// 水面の距離を返す。
float EnemyCollisionPart::GetSurfaceDistance(const Vector3& point) const
{
    if (!isBox) { return (std::max)(0.0f, Vector3Length(point - position) - radius); }
    const Vector3 offset = point - box.center;
    const float halfSizes[3] = { box.size.x * 0.5f, box.size.y * 0.5f, box.size.z * 0.5f };
    Vector3 nearestPoint = box.center;
    for (int axisIndex = 0; axisIndex < 3; ++axisIndex) {
        const float projection = Dot(offset, box.orientation[axisIndex]);
        nearestPoint += box.orientation[axisIndex] *
            std::clamp(projection, -halfSizes[axisIndex], halfSizes[axisIndex]);
    }
    return Vector3Length(point - nearestPoint);
}

// モデルと材質を設定し、敵として共通の描画オブジェクトを作る。
void BaseEnemy::Initialize(Model* model)
{
    object_ = std::make_unique<Object3d>();

    object_->Initialize(
        Object3dManager::GetInstance());
    object_->SetEnableLighting(true);
    object_->SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
    object_->SetNormalMap("resources/Textures/Normals/metal_detail.png", kDefaultNormalMapStrength);
    object_->SetCastShadow(true);
    object_->SetReceiveShadow(true);
    transform_.scale = GetEnemySettingsConfig().common.defaultScale;
    object_->SetModel(model);
    object_->SetSurfaceProperties(kDefaultRoughness, kDefaultMetallic, kDefaultSpecularStrength);

    object_->SetScale(transform_.scale);
    object_->SetRotate(transform_.rotate);
    object_->SetTranslate(transform_.translate);
}

// 生存中だけ移動・攻撃・アニメーションを進め、外見パーツを追従させる。
void BaseEnemy::Update()
{
    if (isDead_) {
        return;
    }

    Move();

    Attack();

    UpdateAnimation();

    const float deltaSeconds = TimeManager::GetInstance()->GetDeltaTime();
    UpdateRenderTransform(UpdateHitScale(deltaSeconds), deltaSeconds);
}

// 被弾時の拡縮を更新する。
float BaseEnemy::UpdateHitScale(float deltaSeconds)
{
    return hitScale_.Update(deltaSeconds);
}

// 描画用の変換を更新する。
void BaseEnemy::UpdateRenderTransform(float hitScale, float deltaSeconds)
{
    const Vector3 renderScale = transform_.scale * hitScale;
    object_->SetScale(renderScale);
    object_->SetRotate(transform_.rotate);
    object_->SetTranslate(transform_.translate);

    UpdateAppearanceParts(renderScale, deltaSeconds);
    object_->Update();
}

// 本体モデルを差し替え、以前の追加パーツや外見アニメーションをリセットする。
void BaseEnemy::SetAppearance(Model* model)
{
    if (object_ == nullptr || model == nullptr) {
        return;
    }
    object_->SetModel(model);
    appearanceParts_.clear();
    appearanceTimeSeconds_ = 0.0f;
    appearanceRecoilSeconds_ = 0.0f;
    appearanceEyeOffset_ = {};
    appearanceEyeTravel_ = {};
    appearanceEyeAnchor_ = {};
    object_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    object_->SetEnableLighting(true);
    object_->SetNormalMapStrength(0.0f);
    object_->SetSurfaceProperties(kAppearanceRoughness, kAppearanceMetallic, kAppearanceSpecularStrength);
}
// 本体と追加パーツに適用する材質を変更する。
void BaseEnemy::SetAppearanceMaterial(const std::string& materialPath)
{
    if (object_ != nullptr) {
        object_->SetMaterial(materialPath);
    }
    appearanceMaterialPath_ = materialPath;
    for (AppearancePart& part : appearanceParts_) { part.object_->SetMaterial(materialPath); }
}

// 目や脚などの別モデルを追加し、担当する動きと基準位置を記録する。
void BaseEnemy::AddAppearancePart(Model* model, EnemyAppearancePart motion)
{
    if (model == nullptr || object_ == nullptr) { return; }
    AppearancePart part;
    part.motion_ = motion;
    float vertexRadius = 0.0f;
    for (const MeshPrimitive& primitive : model->GetModelData().primitives) {
        for (const VertexData& vertex : primitive.vertices) {
            const Vector4& position = vertex.position;
            vertexRadius = (std::max)(vertexRadius, Vector3Length({ position.x, position.y, position.z }));
        }
    }
    std::vector<EnemyCollisionPart> collisionParts;
    GetCollisionParts(collisionParts);
    if (!collisionParts.empty()) {
        const float scale = (std::max)({ transform_.scale.x, transform_.scale.y, transform_.scale.z, 0.0001f });
        part.maxTranslate_ = (std::max)(0.0f, collisionParts.front().radius / scale - vertexRadius - kEnemyAppearanceBodyHover - kAppearancePartBoundsMargin);
    }
    if (motion == EnemyAppearancePart::Eye) {
        const float pupilRadius = model->GetBoundsRadius();
        appearanceEyeAnchor_ = model->GetBoundsCenter();
        appearanceEyeTravel_ = { (std::min)(pupilRadius * kEyeTravelRadiusRatioX, kEyeTravelMaxX),
            (std::min)(pupilRadius * kEyeTravelRadiusRatioY, kEyeTravelMaxY), 0 };
    }
    part.object_ = std::make_unique<Object3d>();
    part.object_->Initialize(Object3dManager::GetInstance());
    part.object_->SetModel(model);
    part.object_->SetEnableLighting(true);
    part.object_->SetNormalMapStrength(0.0f);
    part.object_->SetMaterial(appearanceMaterialPath_);
    part.object_->SetCastShadow(object_->GetCastShadow());
    part.object_->SetReceiveShadow(object_->GetReceiveShadow());
    part.object_->SetScale(transform_.scale);
    part.object_->SetRotate(transform_.rotate);
    part.object_->SetTranslate(transform_.translate);
    part.object_->Update();
    appearanceParts_.push_back(std::move(part));
    appearancePhaseRadians_ = transform_.translate.x * kAppearancePhasePerX + transform_.translate.z * kAppearancePhasePerZ;
}

// 視線・揺れ・反動による移動を計算し、本体に追従するパーツの姿勢へ反映する。
void BaseEnemy::UpdateAppearanceParts(const Vector3& renderScale, float deltaSeconds)
{
    if (appearanceParts_.empty()) { return; }
    appearanceTimeSeconds_ += deltaSeconds;
    appearanceRecoilSeconds_ = (std::max)(0.0f, appearanceRecoilSeconds_ - deltaSeconds);
    const Matrix4x4 rotation = MatrixMath::MakeAffineMatrix({ 1, 1, 1 }, transform_.rotate, { 0, 0, 0 });
    const Matrix4x4 localToWorld = MatrixMath::MakeAffineMatrix(renderScale, transform_.rotate, { 0, 0, 0 });
    const Vector3 bodyOffset { 0, kEnemyAppearanceBodyHover * std::sin(appearanceTimeSeconds_ * 2.0f + appearancePhaseRadians_), 0 };
    const Vector3 localEyeAnchor { (appearanceEyeAnchor_.x + bodyOffset.x) * transform_.scale.x,
        (appearanceEyeAnchor_.y + bodyOffset.y) * transform_.scale.y,
        (appearanceEyeAnchor_.z + bodyOffset.z) * transform_.scale.z };
    const Vector3 localTarget = MatrixMath::Transform(appearanceTarget_ - transform_.translate, MatrixMath::Transpose(rotation)) - localEyeAnchor;
    const Vector3 desiredEyeOffset = CalculateEnemyEyeTranslate(localTarget, appearanceEyeTravel_);
    appearanceEyeOffset_ = MathUtility::ApproachExp(
        appearanceEyeOffset_, desiredEyeOffset, kEyeSmoothingRate, deltaSeconds);
    object_->SetTranslate(transform_.translate + MatrixMath::Transform(bodyOffset, localToWorld));
    for (AppearancePart& part : appearanceParts_) {
        const Vector3 desiredOffset = CalculateEnemyPartTranslate(part.motion_, appearanceTimeSeconds_,
            appearancePhaseRadians_, appearanceEyeOffset_, appearanceRecoilSeconds_);
        const Vector3 partOffset = LimitEnemyPartTranslate(desiredOffset, part.maxTranslate_);
        part.object_->SetScale(renderScale);
        part.object_->SetRotate(transform_.rotate);
        part.object_->SetTranslate(transform_.translate + MatrixMath::Transform(bodyOffset + partOffset, localToWorld));
        part.object_->SetColor(object_->GetMaterial()->color);
        part.object_->Update();
    }
}

// 現在表示するモデルや追加パーツを描画する。
void BaseEnemy::Draw()
{
    if (!isDead_ || isFallingOut_) {
        DrawFallOut();
    }
}

// 落下演出中の本体と外見パーツを描画する。
void BaseEnemy::DrawFallOut()
{
    if (object_ != nullptr) {
        object_->Draw();
    }
    for (AppearancePart& part : appearanceParts_) {
        if (part.object_ != nullptr) {
            part.object_->Draw();
        }
    }
}

// 撃破後の落下演出を進め、カメラ視界外へ出たら終了する。
void BaseEnemy::UpdateFallOut(const Camera* camera)
{
    if (!isFallingOut_) {
        return;
    }

    const auto& fallOut = GetEnemySettingsConfig().common.fallOut;
    const float fallGravity = fallOut.gravity;
    const float maxFallDurationSeconds = fallOut.maxDurationSeconds;
    const float fallSmokeIntervalSeconds = fallOut.smokeIntervalSeconds;
    const float offscreenMarginPixels = fallOut.offscreenMarginPixels;

    const float deltaSeconds = (std::max)(0.0f, TimeManager::GetInstance()->GetDeltaTime());
    fallElapsedSeconds_ += deltaSeconds;
    fallVelocity_.y -= fallGravity * deltaSeconds;
    transform_.translate.x += fallVelocity_.x * deltaSeconds;
    transform_.translate.y += fallVelocity_.y * deltaSeconds;
    transform_.translate.z += fallVelocity_.z * deltaSeconds;
    transform_.rotate.x += fallAngularVelocity_.x * deltaSeconds;
    transform_.rotate.y += fallAngularVelocity_.y * deltaSeconds;
    transform_.rotate.z += fallAngularVelocity_.z * deltaSeconds;

    fallSmokeTimerSeconds_ += deltaSeconds;
    if (fallSmokeTimerSeconds_ >= fallSmokeIntervalSeconds) {
        fallSmokeTimerSeconds_ = std::fmod(fallSmokeTimerSeconds_, fallSmokeIntervalSeconds);
        EffectManager::GetInstance()->PlayEffect("ExplosionSmoke", transform_.translate);
    }

    if (object_ != nullptr) {
        UpdateRenderTransform(1.0f, deltaSeconds);
    }

    if (fallElapsedSeconds_ >= maxFallDurationSeconds) {
        isFallingOut_ = false;
        return;
    }

    if (camera == nullptr) {
        return;
    }

    const Vector3 viewPosition = MatrixMath::Transform(transform_.translate, camera->GetViewMatrix());
    if (!std::isfinite(viewPosition.z) || viewPosition.z <= camera->GetNearClip()) {
        isFallingOut_ = false;
        return;
    }

    const Vector2 screenPosition = camera->WorldToScreen(transform_.translate);
    const float screenWidth = static_cast<float>(WinApp::GetInstance()->GetClientWidth());
    const float screenHeight = static_cast<float>(WinApp::GetInstance()->GetClientHeight());
    const bool isOutOfScreen = !std::isfinite(screenPosition.x) || !std::isfinite(screenPosition.y)
        || screenPosition.x < -offscreenMarginPixels
        || screenPosition.x > screenWidth + offscreenMarginPixels
        || screenPosition.y < -offscreenMarginPixels
        || screenPosition.y > screenHeight + offscreenMarginPixels;
    if (isOutOfScreen) {
        isFallingOut_ = false;
    }
}

// 影を落とす対象のモデルを、影用の描画処理へ渡す。
void BaseEnemy::DrawShadow(ShadowMapRenderer& renderer)
{
    if (!isDead_ && object_ != nullptr) { object_->DrawShadow(renderer); }
    if (!isDead_) {
        for (AppearancePart& part : appearanceParts_) { part.object_->DrawShadow(renderer); }
    }
}

// 描画対象をレイトレーシング用のシーンへ登録する。
void BaseEnemy::SubmitRaytracing(DxrRenderer& renderer) {
    if (!isDead_ && object_) { object_->SubmitRaytracing(renderer); }
    if (!isDead_) {
        for (AppearancePart& part : appearanceParts_) { part.object_->SubmitRaytracing(renderer); }
    }
}

// 生成した敵弾の引き渡し先を設定する。管理クラスの所有権は受け取らない。
void BaseEnemy::SetBulletManager(EnemyBulletManager* bulletManager)
{
    bulletManager_ = bulletManager;
    EnemyBulletService::SetManager(bulletManager);
}

// 通常弾を取得する。
std::unique_ptr<NormalEnemyBullet> BaseEnemy::AcquireNormalBullet(Model* model)
{
    return EnemyBulletService::AcquireNormalBullet(model);
}

// 生成した弾の所有権を敵弾管理へ渡し、必要なら発射音も鳴らす。
void BaseEnemy::AddEnemyBullet(std::unique_ptr<EnemyBullet> bullet, bool shouldPlayShotSound)
{
    if (bulletManager_ != nullptr) {
        if (shouldPlayShotSound) {
            appearanceRecoilSeconds_ = 0.16f;
            SoundManager::GetInstance()->Play("EnemyShot");
        }
        bulletManager_->Add(std::move(bullet));
    }
}

// 移動処理を進めて位置を更新する。
void BaseEnemy::Move()
{
    if (!waypoints_.empty()) {
        float deltaTime = TimeManager::GetInstance()->GetDeltaTime();
        Vector3 target = waypoints_[currentWaypointIndex_];
        Vector3 currentPos = GetPosition();

        Vector3 dir = target - currentPos;
        float distance = Vector3Length(dir);

        if (distance < 0.5f) {
            currentWaypointIndex_ = (currentWaypointIndex_ + 1) % waypoints_.size();
        } else {
            currentPos.x += (dir.x / distance) * moveSpeed_ * deltaTime;
            currentPos.y += (dir.y / distance) * moveSpeed_ * deltaTime;
            currentPos.z += (dir.z / distance) * moveSpeed_ * deltaTime;
            SetPosition(currentPos);
        }
    }
}

// 攻撃の発動条件を確認し、この敵の攻撃処理を進める。
void BaseEnemy::Attack()
{
}

// 死亡状態かを返す。
bool BaseEnemy::IsDead() const
{
    return isDead_;
}

// 現在位置を返す。
Vector3 BaseEnemy::GetPosition() const
{
    return transform_.translate;
}

// 位置を設定する。
void BaseEnemy::SetPosition(const Vector3& position)
{
    transform_.translate = position;
}

// 回転を設定する。
void BaseEnemy::SetRotate(const Vector3& rotate)
{
    transform_.rotate = rotate;
}

// ライティングの有効・無効を設定する。
void BaseEnemy::SetEnableLighting(bool enable)
{
    if (object_ != nullptr) {
        object_->SetEnableLighting(enable);
    }
}

// 死亡状態の変更を反映し、撃破されたタイミングで死亡処理を呼ぶ。
void BaseEnemy::SetDead(bool isDead)
{
    if (isDead_ == isDead) {
        return;
    }

    isDead_ = isDead;

    if (isDead_) {
        OnDeath();
    }
}

// ダメージを反映する。
void BaseEnemy::ApplyDamage(float damage)
{
    if (isDead_ || !std::isfinite(damage) || damage <= 0.0f) { return; }
    hp_ = (std::max)(0.0f, hp_ - damage);
    hitScale_.Start();

    OnDamage(damage);

    if (hp_ <= 0.0f) {
        SetDead(true);
    }
}

// 部位別HPを持たない敵では、命中部位を分けずに本体へダメージを渡す。
void BaseEnemy::ApplyDamageToPart(int32_t, float damage)
{
    ApplyDamage(damage);
}

// 当たり判定に使うパーツを出力先に追加する。
void BaseEnemy::GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const
{
    EnemyCollisionPart part {};
    part.position = GetPosition();
    part.radius = GetEnemySettingsConfig().common.defaultCollisionRadius;
    part.partIndex = 0;

    parts.push_back(part);
}

// 標準の敵がダメージを受けられる状態かを返す。
bool BaseEnemy::IsCollisionPartDamageable(int32_t) const
{
    return true;
}

// この実装では命中時の処理当たり判定パーツガード中を行わない。
void BaseEnemy::OnCollisionPartGuarded(int32_t, const Vector3&)
{
}

// この実装では更新アニメーションを行わない。
void BaseEnemy::UpdateAnimation()
{
}

// この実装では命中時の処理ダメージを行わない。
void BaseEnemy::OnDamage(float)
{
}

// HPが尽きて撃破された場合に爆発を再生し、退場による削除では再生しない。
void BaseEnemy::OnDeath()
{
    if (hp_ > 0.0f) {
        return;
    }
    EffectManager* effectManager = EffectManager::GetInstance();
    // 半透明の煙を先に描き、炎・火花・閃光を手前に重ねる。
    effectManager->PlayEffect("ExplosionSmoke", transform_.translate);
    effectManager->PlayEffect("EnemyBlastFlame", transform_.translate);
    effectManager->PlayEffect("EnemyBlast", transform_.translate);
    effectManager->PlayEffect("ExplosionFlash", transform_.translate);

    // 撃破後はきりもみ回転しながら落下し、視界外で消滅する。
    isFallingOut_ = true;
    fallElapsedSeconds_ = 0.0f;
    fallSmokeTimerSeconds_ = 0.0f;
    const auto& fallOut = GetEnemySettingsConfig().common.fallOut;
    const float sideSign = (std::sin(transform_.translate.x * 1.7f + transform_.translate.z * 0.9f) >= 0.0f) ? 1.0f : -1.0f;
    fallVelocity_ = { sideSign * fallOut.initialVelocity.x, fallOut.initialVelocity.y, fallOut.initialVelocity.z };
    fallAngularVelocity_ = { fallOut.initialAngularVelocity.x, sideSign * fallOut.initialAngularVelocity.y, sideSign * fallOut.initialAngularVelocity.z };
}

// 敵の最大HPと現在HPを設定する。
void BaseEnemy::SetHealth(float hp)
{
    if (std::isfinite(hp) && hp >= 0.0f) {
        hp_ = hp;
    }
}

// HPの初期値と死亡状態を初期化する。
void BaseEnemy::InitializeHealth(float hp)
{
    if (!std::isfinite(hp) || hp <= 0.0f) { return; }
    hp_ = hp;
    isDead_ = false;
    isFallingOut_ = false;
    fallElapsedSeconds_ = 0.0f;
    fallSmokeTimerSeconds_ = 0.0f;
    fallVelocity_ = {};
    fallAngularVelocity_ = {};
    hitScale_ = {};
}

// 弾の移動経路上で最初に当たった位置を調べる。
SweepHit BaseEnemy::SweepBullet(const Sphere& bullet, const Vector3& movement, int32_t& partIndex) const
{
    if (IsDead()) { return {}; }
    std::vector<EnemyCollisionPart> parts;
    GetCollisionParts(parts);
    SweepHit nearest {};
    for (const auto& part : parts) {
        SweepHit hit = part.SweepSphere(bullet, movement);
        if (hit.isHit && (!nearest.isHit || hit.time < nearest.time)) {
            partIndex = part.partIndex;
            // 命中順は接触時刻で決め、演出は従来どおり部位の中心へ出す。
            hit.position = part.position;
            nearest = hit;
        }
    }
    return nearest;
}
// 弾が当たったときの処理を行う。
void BaseEnemy::OnBulletHit(int32_t partIndex, float damage, const Vector3& position)
{
    if (IsCollisionPartDamageable(partIndex)) { ApplyDamageToPart(partIndex, damage); }
    else { OnCollisionPartGuarded(partIndex, position); }
}
// 照準が敵を狙えるように、部位の球または箱をレイ判定へ登録する。
void BaseEnemy::RegisterRaycastTargets(CollisionObjectId& nextObjectId) const
{
    if (IsDead()) { return; }
    std::vector<EnemyCollisionPart> parts;
    GetCollisionParts(parts);
    for (const auto& part : parts) {
        if (part.isBox) {
            CollisionManager::GetInstance()->RegisterRaycastObbTarget(nextObjectId++, part.box);
        } else {
            CollisionManager::GetInstance()->RegisterRaycastSphereTarget(nextObjectId++, Sphere { part.position, part.radius });
        }
    }
}
