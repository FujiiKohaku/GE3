#include "App/Game/Enemy/TutorialTarget/TutorialTarget.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include <cmath>
#include <utility>

namespace {
constexpr Vector4 kGlowColor = { 5.0f, 1.3f, 0.12f, 1.0f };
constexpr float kTargetRadius = 2.5f;
constexpr float kForwardOffset = 85.0f;
constexpr float kSlotCenterFraction = 0.5f;
constexpr float kTargetSpacing = 10.0f;
constexpr float kSwayFrequency = 0.65f;
constexpr float kSwayAmplitude = 4.0f;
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
    BaseEnemy::Initialize(model);
    transform_.scale = { kTargetRadius, kTargetRadius, kTargetRadius };
    object_->SetEnableLighting(false);
    object_->SetEnableEnvironmentMap(false);
    object_->SetCastShadow(false);
    object_->SetReceiveShadow(false);
    object_->SetRaytracingEnabled(false);
    object_->SetColor(kGlowColor);
    InitializeHealth(1.0f);
    Move();
    BaseEnemy::Update();
}

// 移動処理を進めて位置を更新する。
void TutorialTarget::Move()
{
    const Player* player = GetPlayer();
    elapsedSeconds_ += TimeManager::GetInstance()->GetDeltaTime();
    Vector3 position = player->GetRailBasePosition();
    position.z = player->GetTranslate().z + kForwardOffset;
    position.x += (slotIndex_ - (targetCount_ - 1) * kSlotCenterFraction) * kTargetSpacing;
    if (isMoving_) {
        position.x += std::sin(elapsedSeconds_ * kSwayFrequency + slotIndex_) * kSwayAmplitude;
    }
    SetPosition(position);
}

// 撃破が起きたときに状態や表示を反映する。
void TutorialTarget::OnDeath()
{
    ++*defeatedCount_;
    BaseEnemy::OnDeath();
}
