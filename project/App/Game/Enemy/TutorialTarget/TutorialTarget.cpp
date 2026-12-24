#include "App/Game/Enemy/TutorialTarget/TutorialTarget.h"
#include "App/Game/Config/EnemyConfigLoader.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include <cmath>
#include <utility>

namespace {
constexpr float kSlotCenterFraction = 0.5f;
}

// チュートリアルの対象のインスタンスを作る。
TutorialTarget::TutorialTarget(const Player* player, std::shared_ptr<int> defeatedCount,
    int slotIndex, int targetCount, bool isMoving)
    : defeatedCount_(std::move(defeatedCount)),
      slotIndex_(slotIndex),
      targetCount_(targetCount),
      isMoving_(isMoving)
{
    SetPlayer(player);
}

// チュートリアルの対象を初期化する。
void TutorialTarget::Initialize(Model* model)
{
    const auto& cfg = EnemyConfigLoader::Get().tutorialTarget;
    BaseEnemy::Initialize(model);
    transform_.scale = { cfg.targetRadius, cfg.targetRadius, cfg.targetRadius };
    object_->SetEnableLighting(false);
    object_->SetEnableEnvironmentMap(false);
    object_->SetCastShadow(false);
    object_->SetReceiveShadow(false);
    object_->SetRaytracingEnabled(false);
    object_->SetColor(cfg.glowColor);
    InitializeHealth(1.0f);
    Move();
    BaseEnemy::Update();
}

// 移動処理を進めて位置を更新する。
void TutorialTarget::Move()
{
    const auto& cfg = EnemyConfigLoader::Get().tutorialTarget;
    const Player* player = GetPlayer();
    elapsedSeconds_ += TimeManager::GetInstance()->GetDeltaTime();
    Vector3 position = player->GetRailBasePosition();
    position.z = player->GetTranslate().z + cfg.forwardOffset;
    position.x += (slotIndex_ - (targetCount_ - 1) * kSlotCenterFraction) * cfg.targetSpacing;
    if (isMoving_) {
        position.x += std::sin(elapsedSeconds_ * cfg.swayFrequency + slotIndex_) * cfg.swayAmplitude;
    }
    SetPosition(position);
}

// 撃破が起きたときに状態や表示を反映する。
void TutorialTarget::OnDeath()
{
    ++*defeatedCount_;
    BaseEnemy::OnDeath();
}
