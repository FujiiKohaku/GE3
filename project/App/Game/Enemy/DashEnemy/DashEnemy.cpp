#include "DashEnemy.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Config/EnemySettingsConfig.h"
#include "App/Game/Player/Player.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/math/MathUtility.h"
#include "Engine/math/MatrixMath.h"
#include "Engine/Logger/Logger.h"

namespace {
constexpr float kBodyModelScale = DashEnemy::kBodySize * 0.5f;
constexpr float kUpAxisParallelThreshold = 0.99f;
constexpr float kMinForwardLength = 0.001f;
constexpr float kWarningSideLateralOffset = 3.3f;
constexpr float kWarningCenterLineWidth = 0.28f;
constexpr float kWarningSideLineWidth = 0.10f;
constexpr float kWarningLockedAlpha = 0.95f;
constexpr float kWarningIdleAlpha = 0.5f;
constexpr float kWarningSideAlpha = 0.32f;
constexpr float kDashTrailMaxLength = 12.0f;
constexpr float kDashTrailWidth = 1.5f;
constexpr float kDashTrailAlpha = 0.22f;
constexpr float kCubeBoundingSphereRadiusRatio = 0.8660254f; // sqrt(3) / 2

// 線の始点・向き・長さ・幅から、描画に使うワールド行列を作る。
Matrix4x4 LineWorld(const Vector3& start, const Vector3& direction, float length, float width)
{
    const Vector3 axis = std::abs(direction.y) > kUpAxisParallelThreshold ? Vector3 { 1, 0, 0 } : Vector3 { 0, 1, 0 };
    const Vector3 right = Normalize(Cross(axis, direction));
    const Vector3 up = Normalize(Cross(direction, right));
    const Vector3 axes[] { right * width, up * width, direction * length };
    Matrix4x4 world = MatrixMath::MakeIdentity4x4();
    for (int index = 0; index < 3; ++index) {
        world.m[index][0] = axes[index].x;
        world.m[index][1] = axes[index].y;
        world.m[index][2] = axes[index].z;
    }
    const Vector3 center = start + direction * (length * 0.5f);
    world.m[3][0] = center.x; world.m[3][1] = center.y; world.m[3][2] = center.z;
    return world;
}
}

// 耐久値と突進の設定を読み込み、本体・警告線・軌跡の描画を準備する。
void DashEnemy::Initialize(Model* bodyModel, Model* warningModel, const Player* player, const LevelData::DashEnemySpawnData& settings)
{
    BaseEnemy::Initialize(bodyModel);
    InitializeHealth(settings.hp);
    SetPlayer(player);
    motion_.Reset({}, settings);
    transform_.scale = { kBodyModelScale, kBodyModelScale, kBodyModelScale };
    object_->SetScale(transform_.scale);
    object_->SetEnableLighting(false);
    object_->SetNormalMapStrength(0);
    for (size_t index = 0; index < warningObjects_.size() + 1; ++index) {
        auto line = std::make_unique<Object3d>();
        line->Initialize(Object3dManager::GetInstance());
        line->SetModel(warningModel);
        line->SetPixelShaderPath("resources/Shaders/3D/Object3D/DashWarning/Render.PS.hlsl");
        line->SetEnableLighting(false);
        line->SetTransparent(true);
        line->SetTransparentDepthWrite(false);
        line->SetCastShadow(false);
        line->SetReceiveShadow(false);
        line->SetFogEnabled(false);
        if (index == warningObjects_.size()) { trail_ = std::move(line); }
        else { warningObjects_[index] = std::move(line); }
    }
}

// 配置位置を設定し、突進の進行状態とプレイヤーへの接触記録を初期化する。
void DashEnemy::SetPosition(const Vector3& position)
{
    BaseEnemy::SetPosition(position);
    motion_.Reset(position, motion_.settings);
    hasContactedPlayer_ = false;
    hasPreviousOrigin_ = false;
    warningLength_ = motion_.settings.dashDistance;
}

// プレイヤーの位置と速度から突進の各段階を進め、本体と警告表示を更新する。
void DashEnemy::Update()
{
    const Player* player = GetPlayer();
    if (IsDead() || !player) { return; }
    if (player->IsDead()) { motion_.segmentCount = 0; return; }
    const float seconds = TimeManager::GetInstance()->GetDeltaTime();
    DashTarget target;
    target.position = player->GetTranslate();
    target.velocity = player->GetAutomaticWorldVelocity() * GameTiming::kReferenceFramesPerSecond;
    target.forward = player->GetFlightForward();
    if (Vector3Length(target.forward) < kMinForwardLength) { target.forward = { 0, 0, 1 }; }
    target.forward = Normalize(target.forward);
    const Vector3 axis = std::abs(target.forward.y) > kUpAxisParallelThreshold ? Vector3 { 1, 0, 0 } : Vector3 { 0, 1, 0 };
    target.right = Normalize(Cross(axis, target.forward));
    target.up = Normalize(Cross(target.forward, target.right));
    const Vector3 offset = player->GetRailOffset();
    target.origin = target.position - target.right * offset.x - target.up * offset.y - target.forward * offset.z;
    if (player->IsAllRangeMode()) { target.origin = target.position; }
    if (hasPreviousOrigin_ && Vector3Length(target.origin - previousOrigin_) > GetEnemySettingsConfig().dash.teleportDespawnDistance) { SetDead(true); return; }
    previousOrigin_ = target.origin;
    hasPreviousOrigin_ = true;
    const DashPhase previous = motion_.phase;
    motion_.Advance(seconds, target);
    if (motion_.phase != previous) {
        Logger::Log("[DASHENEMY] Phase=" + std::to_string(static_cast<int>(motion_.phase)));
    }
    if (motion_.phase == DashPhase::Finished) { SetDead(true); return; }
    const float hitScale = UpdateHitScale(seconds);
    if (object_) { object_->SetScale(transform_.scale * hitScale); }
    UpdateVisuals();
}

// 突進の段階に合わせて本体の位置・色・向きを更新し、警告線と軌跡を表示する。
void DashEnemy::UpdateVisuals()
{
    transform_.translate = motion_.position;
    if (!object_) { return; }
    const auto& dashCfg = GetEnemySettingsConfig().dash;
    Vector4 color = dashCfg.idleColor;
    if (motion_.phase == DashPhase::Locked) { color = dashCfg.lockedColor; }
    if (motion_.phase == DashPhase::Dash) { color = dashCfg.dashColor; }
    object_->SetColor(color);
    object_->SetTranslate(motion_.position);
    object_->SetRotate(MathUtility::DirectionToPitchYaw(motion_.direction));
    object_->Update();
    if (motion_.IsWarning()) {
        Vector3 right {};
        Vector3 up {};
        MathUtility::BuildOrthonormalBasis(motion_.direction, right, up);
        for (size_t index = 0; index < warningObjects_.size(); ++index) {
            const float lateral = index == 0 ? 0.0f : index == 1 ? -kWarningSideLateralOffset : kWarningSideLateralOffset;
            warningObjects_[index]->SetCustomWorldMatrix(LineWorld(motion_.position + right * lateral,
                motion_.direction, warningLength_, index == 0 ? kWarningCenterLineWidth : kWarningSideLineWidth));
            const float alpha = index == 0
                ? (motion_.phase == DashPhase::Locked ? kWarningLockedAlpha : kWarningIdleAlpha)
                : kWarningSideAlpha;
            warningObjects_[index]->SetColor({ 1, 0, 0, alpha });
            warningObjects_[index]->Update();
        }
    }
    if (motion_.phase == DashPhase::Dash) {
        const float length = (std::min)(kDashTrailMaxLength, motion_.elapsed * motion_.settings.dashSpeed);
        trail_->SetCustomWorldMatrix(LineWorld(motion_.position - motion_.direction * length,
            motion_.direction, length, kDashTrailWidth));
        trail_->SetColor({ 1, 0, 0, kDashTrailAlpha });
        trail_->Update();
    }
}

// 障害物に当たった位置で突進を止める。
void DashEnemy::StopAtObstacle(size_t segment, float fraction)
{
    motion_.StopAtObstacle(segment, fraction);
    Logger::Log("[DASHENEMY] Stopped at obstacle");
    UpdateVisuals();
}

// 警告線の長さを突進距離の範囲内に収め、表示を更新する。
void DashEnemy::SetWarningLength(float length)
{
    warningLength_ = std::clamp(length, 0.0f, motion_.settings.dashDistance);
    UpdateVisuals();
}

// 見えている場合に本体と、突進の段階に応じた警告線や軌跡を描画する。
void DashEnemy::Draw()
{
    const Player* player = GetPlayer();
    if (IsDead() || !motion_.IsVisible() || (player && player->IsDead())) { return; }
    BaseEnemy::Draw();
    if (motion_.IsWarning() && warningLength_ > 0.001f) {
        for (const auto& line : warningObjects_) { line->Draw(); }
    }
    if (motion_.phase == DashPhase::Dash && motion_.elapsed > 0.001f) { trail_->Draw(); }
}

// 本体が表示されている間だけ影用の描画を行う。
void DashEnemy::DrawShadow(ShadowMapRenderer& renderer)
{
    if (motion_.IsVisible()) { BaseEnemy::DrawShadow(renderer); }
}

// 本体が表示されている間だけレイトレーシングの描画対象に登録する。
void DashEnemy::SubmitRaytracing(DxrRenderer& renderer)
{
    if (motion_.IsVisible()) { BaseEnemy::SubmitRaytracing(renderer); }
}

// 有効な場合に本体の箱型当たり判定を出力先に追加する。
void DashEnemy::GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const
{
    if (IsDead() || !motion_.IsVisible()) { return; }
    EnemyCollisionPart part {};
    part.isBox = true;
    part.position = motion_.position;
    part.box = CollisionManager::MakeOBB(part.position, { kBodySize, kBodySize, kBodySize }, {});
    part.radius = kBodySize * kCubeBoundingSphereRadiusRatio;
    parts.push_back(part);
}

// 突進中の敵と弾の相対移動を使い、最初の命中位置を調べる。
SweepHit DashEnemy::SweepBullet(const Sphere& bullet, const Vector3& movement, int32_t& partIndex) const
{
    if (IsDead() || !motion_.IsVisible()) { return {}; }
    partIndex = 0;
    SweepHit nearest {};
    if (motion_.segmentCount == 0) {
        return CollisionManager::SweepSphere(bullet, movement,
            CollisionManager::MakeOBB(motion_.position, { kBodySize, kBodySize, kBodySize }, {}));
    }
    for (size_t index = 0; index < motion_.segmentCount; ++index) {
        const auto& segment = motion_.segments[index];
        const float duration = segment.finish - segment.begin;
        if (duration <= 0) { continue; }
        const Vector3 enemyMovement = segment.end - segment.start;
        const Sphere start { bullet.center + movement * segment.begin, bullet.radius };
        SweepHit hit = CollisionManager::SweepSphere(start, movement * duration - enemyMovement,
            CollisionManager::MakeOBB(segment.start, { kBodySize, kBodySize, kBodySize }, {}));
        if (!hit.isHit) { continue; }
        hit.position += enemyMovement * hit.time;
        hit.time = segment.begin + duration * hit.time;
        if (!nearest.isHit || hit.time < nearest.time) { nearest = hit; }
    }
    return nearest;
}

// 突進中の敵とプレイヤーの相対移動から、最初の接触位置とフレーム内時刻を求める。
SweepHit DashEnemy::FindPlayerContact(const Vector3& previous, const Vector3& current) const
{
    if (IsDead() || hasContactedPlayer_) { return {}; }
    const Vector3 playerMovement = current - previous;
    for (size_t index = 0; index < motion_.segmentCount; ++index) {
        const auto& segment = motion_.segments[index];
        if (!segment.attacking || segment.finish <= segment.begin) { continue; }
        const float duration = segment.finish - segment.begin;
        const Vector3 enemyMovement = segment.end - segment.start;
        const Sphere target { previous + playerMovement * segment.begin, 1.0f };
        SweepHit hit = CollisionManager::SweepSphere(Sphere { segment.start, kAttackRadius },
            enemyMovement - playerMovement * duration, target);
        if (hit.isHit) {
            hit.position = segment.start + enemyMovement * hit.time;
            hit.time = segment.begin + duration * hit.time;
            return hit;
        }
    }
    return {};
}
