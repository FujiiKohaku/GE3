#include "App/Game/Item/RecoveryItems.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Player/Player.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include <cmath>
#include <utility>

namespace {
constexpr Vector3 kItemScale = { 0.75f, 0.75f, 0.75f };
constexpr Vector4 kItemColor = { 0.475f, 0.902f, 0.702f, 1.0f };
constexpr float kCollisionRadius = 3.0f;
constexpr float kRotationSpeed = 0.035f;
constexpr float kRotationXMultiplier = 0.65f;
constexpr float kBobSpeed = 0.045f;
constexpr float kBobHeight = 0.65f;
constexpr int kHealAmount = 5;
constexpr const char* kPickupEffectName = "HealPickup";
}

// RecoveryItemsを初期化する。
void RecoveryItems::Initialize(const std::vector<Vector3>& positions)
{
    for (const Item& item : items_) {
        if (item.effectHandle_ != kInvalidEffectHandle) {
            EffectManager::GetInstance()->StopEffect(item.effectHandle_);
        }
    }
    items_.clear();

    if (positions.empty()) {
        return;
    }

    Model* model = ModelManager::GetInstance()->Load(kModelPath);
    items_.reserve(positions.size());

    for (const Vector3& position : positions) {
        Item item;
        item.object_ = std::make_unique<Object3d>();
        item.object_->Initialize(Object3dManager::GetInstance());
        item.object_->SetModel(model);
        item.object_->SetTranslate(position);
        item.object_->SetScale(kItemScale);
        item.object_->SetColor(kItemColor);
        item.object_->SetEnableLighting(false);
        item.basePosition_ = position;
        item.object_->Update();
        item.effectHandle_ = EffectManager::GetInstance()->PlayLoopEffect(kPickupEffectName, position);
        items_.push_back(std::move(item));
    }
}

// RecoveryItemsを更新する。
void RecoveryItems::Update(Player& player, float deltaTimeSeconds)
{
    const Vector3 playerPosition = player.GetTranslate();
    constexpr float kCollisionRadiusSquared = kCollisionRadius * kCollisionRadius;
    const float referenceStep = GameTiming::CalculateReferenceStep(deltaTimeSeconds);

    for (Item& item : items_) {
        if (item.isCollected_) {
            continue;
        }

        item.animationTime_ += kBobSpeed * referenceStep;
        Vector3 itemPosition = item.basePosition_;
        itemPosition.y += std::sin(item.animationTime_) * kBobHeight;

        Vector3 itemRotation = item.object_->GetRotate();
        itemRotation.x += kRotationSpeed * kRotationXMultiplier * referenceStep;
        itemRotation.y += kRotationSpeed * referenceStep;
        item.object_->SetTranslate(itemPosition);
        item.object_->SetRotate(itemRotation);
        item.object_->Update();
        if (item.effectHandle_ != kInvalidEffectHandle) {
            EffectManager::GetInstance()->SetEffectPosition(item.effectHandle_, itemPosition);
        }

        const Vector3 difference = playerPosition - itemPosition;
        const float distanceSquared =
            difference.x * difference.x + difference.y * difference.y + difference.z * difference.z;
        if (distanceSquared > kCollisionRadiusSquared || !player.Heal(kHealAmount)) {
            continue;
        }

        item.isCollected_ = true;
        EffectManager::GetInstance()->StopEffect(item.effectHandle_);
        item.effectHandle_ = kInvalidEffectHandle;
        EffectManager::GetInstance()->PlayEffect(kPickupEffectName, itemPosition);
    }
}

// RecoveryItemsを描画する。
void RecoveryItems::Draw() const
{
    for (const Item& item : items_) {
        if (!item.isCollected_) {
            item.object_->Draw();
        }
    }
}

// レイトレーシングの描画対象に登録する。
void RecoveryItems::SubmitRaytracing(DxrRenderer& renderer) const
{
    for (const Item& item : items_) {
        if (!item.isCollected_) {
            item.object_->SubmitRaytracing(renderer);
        }
    }
}
