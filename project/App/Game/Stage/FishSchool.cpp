#include "App/Game/Stage/FishSchool.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace {
constexpr size_t kFishCount = 18;
constexpr Vector3 kFishScale = { 0.22f, 0.22f, 0.22f };
constexpr float kCrossingDurationSeconds = 5.5f;
constexpr float kHeightOffset = 0.45f;
constexpr float kJumpHeight = 2.4f;
constexpr int kDepthBandCount = 3;
constexpr float kDepthBandSpacing = 0.18f;
constexpr float kPitchAmplitude = 0.32f;
constexpr float kCooldownBaseSeconds = 12.0f;
constexpr float kCooldownVariationFrequency = 1.73f;
constexpr float kCooldownVariationSeconds = 10.0f;
constexpr float kCrossingHalfWidth = 52.0f;
constexpr float kCrossingWidth = 104.0f;
constexpr float kQuarterTurnRadians = std::numbers::pi_v<float> * 0.5f;
}

// 魚の群れを初期化する。
void FishSchool::Initialize()
{
    fish_.clear();
    elapsedSeconds_ = 0.0f;
    crossingSeconds_ = 0.0f;
    cooldownSeconds_ = kInitialCooldownSeconds;
    isActive_ = false;
    isCrossingFromLeft_ = true;

    Model* model = ModelManager::GetInstance()->Load("fish/fish.obj");
    fish_.reserve(kFishCount);
    for (size_t index = 0; index < kFishCount; ++index) {
        auto fish = std::make_unique<Object3d>();
        fish->Initialize(Object3dManager::GetInstance());
        fish->SetModel(model);
        fish->SetScale(kFishScale);
        fish->SetEnableLighting(true);
        fish_.push_back(std::move(fish));
    }
}

// 動きを更新する。
void FishSchool::UpdateMotion(const Vector3& railPosition, const Vector3& forward,
    const Vector3& railRight, float seaHeight, float deltaTimeSeconds)
{
    if (fish_.empty()) {
        return;
    }

    elapsedSeconds_ += deltaTimeSeconds;
    if (!isActive_) {
        cooldownSeconds_ -= deltaTimeSeconds;
        if (cooldownSeconds_ <= 0.0f) {
            isActive_ = true;
            crossingSeconds_ = 0.0f;
        }
        return;
    }

    crossingSeconds_ += deltaTimeSeconds;
    const float progress = std::clamp(crossingSeconds_ / kCrossingDurationSeconds, 0.0f, 1.0f);
    const float yaw = -std::atan2(forward.x, forward.z);
    float travel = kCrossingHalfWidth - progress * kCrossingWidth;
    float crossingYaw = yaw + kQuarterTurnRadians;
    if (isCrossingFromLeft_) {
        travel = -kCrossingHalfWidth + progress * kCrossingWidth;
        crossingYaw = yaw - kQuarterTurnRadians;
    }

    for (size_t index = 0; index < fish_.size(); ++index) {
        const float phase = crossingSeconds_ * 3.2f + static_cast<float>(index) * 1.37f;
        const float formationSide = (static_cast<float>(index % 6) - 2.5f) * 1.7f;
        const float ahead = 34.0f + static_cast<float>(index % 6) * 7.0f +
            static_cast<float>(index / 6) * 4.0f;
        const float wave = std::sin(phase);
        Vector3 position = railPosition + forward * ahead + railRight * (travel + formationSide);
        position.y = seaHeight + kHeightOffset + (std::max)(0.0f, wave) * kJumpHeight +
            static_cast<float>(index % kDepthBandCount) * kDepthBandSpacing;
        fish_[index]->SetTranslate(position);
        fish_[index]->SetRotate({ -wave * kPitchAmplitude, crossingYaw, 0.0f });
    }

    if (crossingSeconds_ >= kCrossingDurationSeconds) {
        isActive_ = false;
        isCrossingFromLeft_ = !isCrossingFromLeft_;
        cooldownSeconds_ = kCooldownBaseSeconds +
            std::fmod(elapsedSeconds_ * kCooldownVariationFrequency, kCooldownVariationSeconds);
    }
}

// モデルを更新する。
void FishSchool::UpdateModels()
{
    if (!isActive_) { return; }
    for (const auto& fish : fish_) {
        fish->Update();
    }
}

// 魚の群れを描画する。
void FishSchool::Draw() const
{
    if (!isActive_) { return; }
    for (const auto& fish : fish_) {
        fish->Draw();
    }
}

// レイトレーシングの描画対象に登録する。
void FishSchool::SubmitRaytracing(DxrRenderer& renderer) const
{
    if (!isActive_) { return; }
    for (const auto& fish : fish_) {
        fish->SubmitRaytracing(renderer);
    }
}
