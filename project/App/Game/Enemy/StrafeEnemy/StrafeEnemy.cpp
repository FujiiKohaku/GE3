#include "StrafeEnemy.h"
#include "App/Game/Config/EnemyConfigLoader.h"
#include "App/Game/Enemy/EnemyShootingRange.h"
#include "App/Game/Enemy/Bullet/Types/NormalEnemyBullet.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Logger/Logger.h"

// 横移動敵を初期化する。
void StrafeEnemy::Initialize(Model* model, Model* bulletModel, const Player* player, const NormalEnemySettings& settings)
{
    transform_ = {};
    BaseEnemy::Initialize(model);
    NormalEnemySettings appliedSettings = settings;
    if (!IsValidNormalEnemySettings(appliedSettings)) { appliedSettings = {}; }
    InitializeHealth(appliedSettings.hp);
    bulletSpeedPerFrame_ = appliedSettings.bulletSpeedPerFrame;
    SetPlayer(player);
    bulletModel_ = bulletModel;
    settings_ = {};
    const auto& strafeCfg = EnemyConfigLoader::Get().strafe;
    transform_.scale = strafeCfg.scale;
    object_->SetScale(transform_.scale);
    object_->SetColor(strafeCfg.color);
    object_->SetNormalMapStrength(0.0f);
    elapsedSeconds_ = 0.0f;
    scheduledShotsConsumed_ = 0;
    hasStartedFlight_ = false;
}

// 飛行に設定を反映する。
void StrafeEnemy::ConfigureFlight(const LevelData::StrafeEnemySpawnData& settings)
{
    settings_ = settings;
    if (!StrafeEnemyPath::IsValidSettings(settings_)) {
        Logger::Warning("Invalid StrafeEnemy settings; using defaults");
        settings_ = {};
    }
}

// 位置を設定する。
void StrafeEnemy::SetPosition(const Vector3& position)
{
    BaseEnemy::SetPosition(position);
    anchorPosition_ = position;
    elapsedSeconds_ = 0.0f;
    scheduledShotsConsumed_ = 0;
    hasStartedFlight_ = false;
}

// レールの座標系を更新する。
void StrafeEnemy::UpdateRailFrame()
{
    const Player* player = GetPlayer();
    railForward_ = Normalize(player->GetFlightForward());
    if (IsNearlyZero(railForward_)) { railForward_ = { 0.0f, 0.0f, 1.0f }; }
    railRight_ = Normalize(Cross(Vector3 { 0.0f, 1.0f, 0.0f }, railForward_));
    if (IsNearlyZero(railRight_)) { railRight_ = { 1.0f, 0.0f, 0.0f }; }
    railUp_ = Normalize(Cross(railForward_, railRight_));
    const Vector3& railOffset = player->GetRailOffset();
    railOrigin_ = player->GetTranslate() - railRight_ * railOffset.x - railUp_ * railOffset.y - railForward_ * railOffset.z;
}

// 横移動敵を更新する。
void StrafeEnemy::Update()
{
    const Player* player = GetPlayer();
    if (IsDead() || player == nullptr || player->IsDead()) { return; }
    const float deltaSeconds = TimeManager::GetInstance()->GetDeltaTime();
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0f) { return; }
    const Vector3 previousRailOrigin = railOrigin_;
    UpdateRailFrame();
    const auto& strafeCfg = EnemyConfigLoader::Get().strafe;
    if (!hasStartedFlight_) {
        const float forwardDistance = Dot(anchorPosition_ - railOrigin_, railForward_);
        if (forwardDistance < -strafeCfg.passedDistance) { SetDead(true); return; }
        if (forwardDistance > settings_.activationDistance) { return; }
        hasStartedFlight_ = true;
        std::string entrySide = "right";
        if (settings_.isEnteringFromLeft) { entrySide = "left"; }
        Logger::Log("[StrafeEnemy] Flight started: entrySide=" + entrySide);
    } else if (Vector3Length(railOrigin_ - previousRailOrigin) > strafeCfg.teleportDistance) {
        SetDead(true);
        return;
    }
    elapsedSeconds_ += deltaSeconds;
    if (StrafeEnemyPath::Sample(elapsedSeconds_, settings_).hasFinished) {
        Logger::Log("[StrafeEnemy] Flight completed");
        SetDead(true);
        return;
    }
    BaseEnemy::Update();
}

// 移動処理を進めて位置を更新する。
void StrafeEnemy::Move()
{
    const auto sample = StrafeEnemyPath::Sample(elapsedSeconds_, settings_);
    transform_.translate = railOrigin_ + railRight_ * sample.position.x +
        railUp_ * sample.position.y + railForward_ * sample.position.z;
    transform_.rotate = StrafeEnemyPath::GetRotation(settings_, railRight_, railUp_, railForward_);
}

// 横移動中の射撃スケジュールに従って弾を撃つ。
void StrafeEnemy::Attack()
{
    const Player* player = GetPlayer();
    const int expectedShotCount = StrafeEnemyPath::GetScheduledShotCount(elapsedSeconds_, settings_);
    if (expectedShotCount <= scheduledShotsConsumed_) { return; }
    // 長いフレームや射程外で過ぎた射撃を、後からまとめて発射しない。
    scheduledShotsConsumed_ = expectedShotCount;
    if (bulletModel_ == nullptr || player == nullptr || player->IsDead()) { return; }
    constexpr float kTargetDistanceEpsilon = 0.001f;
    const Vector3 toPlayer = player->GetTranslate() - transform_.translate;
    const float distance = Vector3Length(toPlayer);
    if (distance <= kTargetDistanceEpsilon || distance > GetEnemyShootingRange() ||
        !IsEnemyAhead(transform_.translate - player->GetTranslate(), player->GetFlightForward())) { return; }
    auto bullet = AcquireNormalBullet(bulletModel_);
    bullet->SetTranslate(transform_.translate);
    bullet->SetVelocity(toPlayer * (bulletSpeedPerFrame_ / distance));
    AddEnemyBullet(std::move(bullet));
}

// 横移動敵を描画する。
void StrafeEnemy::Draw()
{
    if (hasStartedFlight_) { BaseEnemy::Draw(); }
}

// 影を生成するためにモデルを描画する。
void StrafeEnemy::DrawShadow(ShadowMapRenderer& renderer)
{
    if (hasStartedFlight_) { BaseEnemy::DrawShadow(renderer); }
}

// レイトレーシングの描画対象に登録する。
void StrafeEnemy::SubmitRaytracing(DxrRenderer& renderer)
{
    if (hasStartedFlight_) { BaseEnemy::SubmitRaytracing(renderer); }
}

// 当たり判定に使うパーツを出力先に追加する。
void StrafeEnemy::GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const
{
    if (!hasStartedFlight_ || IsDead()) { return; }
    EnemyCollisionPart part;
    part.position = transform_.translate;
    part.isBox = true;
    const Vector3 size { std::abs(transform_.scale.x), std::abs(transform_.scale.y), std::abs(transform_.scale.z) };
    part.box = CollisionManager::MakeOBB(transform_.translate, size, transform_.rotate);
    part.radius = Vector3Length(size) * 0.5f;
    parts.push_back(part);
}
