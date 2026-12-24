#include "LoopEnemy.h"
#include "Engine/Math/MathUtility.h"
#include "App/Game/Config/EnemyConfigLoader.h"

#include "App/Game/Player/Player.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Time/TimeManager.h"
#include <cmath>

namespace {
constexpr float kMaxSpawnDelaySeconds = 150.0f;
constexpr float kMinActivationDistance = 40.0f;
constexpr float kMaxActivationDistance = 150.0f;
}

// 周回敵を初期化する。
void LoopEnemy::Initialize(Model* model, Model* bulletModel, const Player* player)
{
    transform_ = {};
    NormalEnemy::Initialize(model, bulletModel, player);
    SetRadialShotEnabled(false);
    const auto& loopCfg = EnemyConfigLoader::Get().loop;
    elapsedSeconds_ = 0.0f;
    spawnDelaySeconds_ = 0.0f;
    activationDistance_ = loopCfg.defaultActivationDistance;
    isEnteringFromLeft_ = false;
    hasTriggeredFlight_ = false;
    hasStartedFlight_ = false;
    hasEscaped_ = false;
    transform_.scale = loopCfg.scale;
    object_->SetScale(transform_.scale);
    object_->SetColor(loopCfg.color);
    object_->SetNormalMapStrength(0.0f);
}

// 位置を設定する。
void LoopEnemy::SetPosition(const Vector3& position)
{
    BaseEnemy::SetPosition(position);
    anchorPosition_ = position;
    elapsedSeconds_ = -spawnDelaySeconds_;
    hasTriggeredFlight_ = false;
    hasStartedFlight_ = false;
    hasEscaped_ = false;
}

// 飛行に設定を反映する。
void LoopEnemy::ConfigureFlight(bool isEnteringFromLeft, float spawnDelaySeconds, float activationDistance,
    const LevelData::LoopEnemySpawnData& path)
{
    isEnteringFromLeft_ = isEnteringFromLeft;
    spawnDelaySeconds_ = std::clamp(spawnDelaySeconds, 0.0f, kMaxSpawnDelaySeconds);
    activationDistance_ = std::clamp(activationDistance, kMinActivationDistance, kMaxActivationDistance);
    path_ = path;
    elapsedSeconds_ = -spawnDelaySeconds_;
}

// レールの座標系を更新する。
void LoopEnemy::UpdateRailFrame()
{
    const Player* player = GetPlayer();
    railForward_ = Normalize(player->GetFlightForward());
    if (IsNearlyZero(railForward_)) { railForward_ = { 0.0f, 0.0f, 1.0f }; }
    railRight_ = Normalize(Cross({ 0.0f, 1.0f, 0.0f }, railForward_));
    if (IsNearlyZero(railRight_)) { railRight_ = { 1.0f, 0.0f, 0.0f }; }
    railUp_ = Normalize(Cross(railForward_, railRight_));
    const Vector3& railOffset = player->GetRailOffset();
    railOrigin_ = player->GetTranslate() - railRight_ * railOffset.x - railUp_ * railOffset.y - railForward_ * railOffset.z;
}

// 周回敵を更新する。
void LoopEnemy::Update()
{
    const Player* player = GetPlayer();
    if (IsDead() || player == nullptr || player->IsDead()) { return; }
    const Vector3 previousRailOrigin = railOrigin_;
    UpdateRailFrame();
    const auto& loopCfg = EnemyConfigLoader::Get().loop;
    if (!hasTriggeredFlight_) {
        const Vector3 offset = anchorPosition_ - railOrigin_;
        const float forwardDistance = Dot(offset, railForward_);
        if (forwardDistance < -loopCfg.passedDistance) {
            hasEscaped_ = true;
            SetDead(true);
            return;
        }
        if (forwardDistance > activationDistance_) { return; }
        centerOffset_ = { Dot(offset, railRight_), Dot(offset, railUp_), forwardDistance };
        hasTriggeredFlight_ = true;
    } else if (Vector3Length(railOrigin_ - previousRailOrigin) > loopCfg.teleportDistance) {
        // ワープやレベル再読み込み時に、離れた敵を自機の前へ連れ戻さない。
        hasEscaped_ = true;
        SetDead(true);
        return;
    }
    const float deltaSeconds = TimeManager::GetInstance()->GetDeltaTime();
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0f) { return; }
    elapsedSeconds_ += deltaSeconds;
    if (elapsedSeconds_ < 0.0f) { return; }
    if (!hasStartedFlight_) {
        hasStartedFlight_ = true;
        std::string entrySide = "right";
        if (isEnteringFromLeft_) { entrySide = "left"; }
        Logger::Log("[LoopEnemy] Flight started: entrySide=" + entrySide +
            ", delaySeconds=" + std::to_string(spawnDelaySeconds_));
    }
    if (elapsedSeconds_ >= LoopEnemyPath::GetDuration(path_)) {
        Logger::Log("[LoopEnemy] Flight completed: one loop and exit");
        hasEscaped_ = true;
        SetDead(true);
        return;
    }
    NormalEnemy::Update();
}

// 移動処理を進めて位置を更新する。
void LoopEnemy::Move()
{
    const LoopEnemyPathSample sample = LoopEnemyPath::Sample(elapsedSeconds_, isEnteringFromLeft_, path_);
    transform_.translate = railOrigin_ + railRight_ * (centerOffset_.x + sample.position.x) +
        railUp_ * (centerOffset_.y + sample.position.y) + railForward_ * centerOffset_.z;
    const Vector3 direction = Normalize(railRight_ * sample.velocity.x + railUp_ * sample.velocity.y);
    transform_.rotate = MathUtility::DirectionToPitchYaw(direction);
}

// 周回敵を描画する。
void LoopEnemy::Draw()
{
    if (hasStartedFlight_ && !hasEscaped_) { BaseEnemy::Draw(); }
}

// 影を生成するためにモデルを描画する。
void LoopEnemy::DrawShadow(ShadowMapRenderer& renderer)
{
    if (hasStartedFlight_ && !hasEscaped_) { BaseEnemy::DrawShadow(renderer); }
}

// レイトレーシングの描画対象に登録する。
void LoopEnemy::SubmitRaytracing(DxrRenderer& renderer)
{
    if (hasStartedFlight_ && !hasEscaped_) { BaseEnemy::SubmitRaytracing(renderer); }
}

// 当たり判定に使うパーツを出力先に追加する。
void LoopEnemy::GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const
{
    if (hasStartedFlight_ && !IsDead() && !hasEscaped_) { BaseEnemy::GetCollisionParts(parts); }
}
