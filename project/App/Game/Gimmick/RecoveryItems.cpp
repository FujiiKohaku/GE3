#include "App/Game/Gimmick/RecoveryItems.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Config/GimmickConfigLoader.h"
#include "App/Game/Player/Player.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include <cmath>
#include <utility>

// 再生中のループエフェクトを停止して破棄する。
RecoveryItems::~RecoveryItems()
{
    StopAllEffects();
}

// 再生中の全ループエフェクトを停止する。
void RecoveryItems::StopAllEffects()
{
    for (Item& item : items_) {
        if (item.effectHandle_ != kInvalidEffectHandle) {
            EffectManager::GetInstance()->StopEffect(item.effectHandle_);
            item.effectHandle_ = kInvalidEffectHandle;
        }
    }
}

// RecoveryItemsを初期化する。
void RecoveryItems::Initialize(const std::vector<Vector3>& positions)
{
    const auto& cfg = GimmickConfigLoader::Get().recoveryItems;
    StopAllEffects();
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
        item.object_->SetScale(cfg.scale);
        item.object_->SetColor(cfg.color);
        item.object_->SetEnableLighting(false);
        item.basePosition_ = position;
        item.object_->Update();
        item.effectHandle_ = EffectManager::GetInstance()->PlayLoopEffect(cfg.pickupEffectName, position);
        items_.push_back(std::move(item));
    }
}

// RecoveryItemsを更新する。
void RecoveryItems::Update(Player& player, float deltaTimeSeconds)
{
    const auto& cfg = GimmickConfigLoader::Get().recoveryItems;
    const Vector3 playerPosition = player.GetTranslate();
    const float collisionRadiusSquared = cfg.collisionRadius * cfg.collisionRadius;
    const float referenceStep = GameTiming::CalculateReferenceStep(deltaTimeSeconds);

    for (Item& item : items_) {
        if (item.isCollected_) {
            continue;
        }

        item.animationTime_ += cfg.bobSpeed * referenceStep;
        Vector3 itemPosition = item.basePosition_;
        itemPosition.y += std::sin(item.animationTime_) * cfg.bobHeight;

        Vector3 itemRotation = item.object_->GetRotate();
        itemRotation.x += cfg.rotationSpeed * cfg.rotationXMultiplier * referenceStep;
        itemRotation.y += cfg.rotationSpeed * referenceStep;
        item.object_->SetTranslate(itemPosition);
        item.object_->SetRotate(itemRotation);
        item.object_->Update();
        if (item.effectHandle_ != kInvalidEffectHandle) {
            EffectManager::GetInstance()->SetEffectPosition(item.effectHandle_, itemPosition);
        }

        const Vector3 difference = playerPosition - itemPosition;
        const float distanceSquared = Vector3LengthSquared(difference);
        if (distanceSquared > collisionRadiusSquared || !player.Heal(cfg.healAmount)) {
            continue;
        }

        item.isCollected_ = true;
        EffectManager::GetInstance()->StopEffect(item.effectHandle_);
        item.effectHandle_ = kInvalidEffectHandle;
        EffectManager::GetInstance()->PlayEffect(cfg.pickupEffectName, itemPosition);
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
