#include "App/Game/Stage/FishSchool.h"
#include "App/Game/Config/GimmickSettingsConfig.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace {
constexpr float kQuarterTurnRadians = std::numbers::pi_v<float> * 0.5f;
constexpr float kWaveFrequency = 3.2f;
constexpr float kWavePhaseStep = 1.37f;
constexpr size_t kFormationColumnCount = 6;
constexpr float kFormationCenterColumnOffset = 2.5f;
constexpr float kFormationSideSpacing = 1.7f;
constexpr float kFormationBaseAheadDistance = 34.0f;
constexpr float kFormationColumnAheadSpacing = 7.0f;
constexpr float kFormationRowAheadSpacing = 4.0f;
}

// 魚の群れを初期化する。
void FishSchool::Initialize()
{
    const auto& cfg = GetGimmickSettingsConfig().fishSchool;
    fish_.clear();
    elapsedSeconds_ = 0.0f;
    crossingSeconds_ = 0.0f;
    cooldownSeconds_ = kInitialCooldownSeconds;
    isActive_ = false;
    isCrossingFromLeft_ = true;

    Model* model = ModelManager::GetInstance()->Load("fish/fish.obj");
    const size_t fishCount = static_cast<size_t>(cfg.fishCount);
    fish_.reserve(fishCount);
    for (size_t index = 0; index < fishCount; ++index) {
        auto fish = std::make_unique<Object3d>();
        fish->Initialize(Object3dManager::GetInstance());
        fish->SetModel(model);
        fish->SetScale(cfg.scale);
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

    const auto& cfg = GetGimmickSettingsConfig().fishSchool;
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
    const float progress = std::clamp(crossingSeconds_ / cfg.crossingDurationSeconds, 0.0f, 1.0f);
    const float yaw = -std::atan2(forward.x, forward.z);
    const float crossingWidth = cfg.crossingHalfWidth * 2.0f;
    float travel = cfg.crossingHalfWidth - progress * crossingWidth;
    float crossingYaw = yaw + kQuarterTurnRadians;
    if (isCrossingFromLeft_) {
        travel = -cfg.crossingHalfWidth + progress * crossingWidth;
        crossingYaw = yaw - kQuarterTurnRadians;
    }

    const size_t depthBandCount = static_cast<size_t>(cfg.depthBandCount);
    for (size_t index = 0; index < fish_.size(); ++index) {
        const float phase = crossingSeconds_ * kWaveFrequency + static_cast<float>(index) * kWavePhaseStep;
        const float formationSide =
            (static_cast<float>(index % kFormationColumnCount) - kFormationCenterColumnOffset) * kFormationSideSpacing;
        const float ahead = kFormationBaseAheadDistance +
            static_cast<float>(index % kFormationColumnCount) * kFormationColumnAheadSpacing +
            static_cast<float>(index / kFormationColumnCount) * kFormationRowAheadSpacing;
        const float wave = std::sin(phase);
        Vector3 position = railPosition + forward * ahead + railRight * (travel + formationSide);
        position.y = seaHeight + cfg.heightOffset + (std::max)(0.0f, wave) * cfg.jumpHeight +
            static_cast<float>(index % depthBandCount) * cfg.depthBandSpacing;
        fish_[index]->SetTranslate(position);
        fish_[index]->SetRotate({ -wave * cfg.pitchAmplitude, crossingYaw, 0.0f });
    }

    if (crossingSeconds_ >= cfg.crossingDurationSeconds) {
        isActive_ = false;
        isCrossingFromLeft_ = !isCrossingFromLeft_;
        cooldownSeconds_ = cfg.cooldownBaseSeconds +
            std::fmod(elapsedSeconds_ * cfg.cooldownVariationFrequency, cfg.cooldownVariationSeconds);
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
