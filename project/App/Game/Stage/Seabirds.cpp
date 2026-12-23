#include "App/Game/Stage/Seabirds.h"
#include "App/Game/Config/GimmickSettingsConfig.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include <cmath>
#include <utility>

namespace {
constexpr float kBasePhaseSpeed = 0.32f;
constexpr size_t kSpeedVariationBandCount = 3;
constexpr float kSpeedVariationStep = 0.035f;
constexpr float kPhaseOffsetStep = 2.17f;
constexpr size_t kFormationLaneCount = 5;
constexpr float kFormationCenterLaneOffset = 2.0f;
constexpr float kFormationLaneSpacing = 24.0f;
constexpr float kSideSwayAmplitude = 12.0f;
constexpr float kBaseAheadDistance = 95.0f;
constexpr float kLaneAheadSpacing = 34.0f;
}

// Seabirdsを初期化する。
void Seabirds::Initialize()
{
    const auto& cfg = GetGimmickSettingsConfig().seabirds;
    birds_.clear();
    elapsedSeconds_ = 0.0f;

    Model* model = ModelManager::GetInstance()->CreateBeamCross("resources/Textures/white.png");
    const size_t birdCount = static_cast<size_t>(cfg.birdCount);
    birds_.reserve(birdCount);
    for (size_t index = 0; index < birdCount; ++index) {
        auto bird = std::make_unique<Object3d>();
        bird->Initialize(Object3dManager::GetInstance());
        bird->SetModel(model);
        bird->SetScale(cfg.scale);
        bird->SetColor(cfg.color);
        bird->SetEnableLighting(false);
        birds_.push_back(std::move(bird));
    }
}

// 動きを更新する。
void Seabirds::UpdateMotion(const Vector3& railPosition, const Vector3& forward,
    const Vector3& railRight, float seaHeight, float deltaTimeSeconds)
{
    if (birds_.empty()) {
        return;
    }

    const auto& cfg = GetGimmickSettingsConfig().seabirds;
    const size_t heightBandCount = static_cast<size_t>(cfg.heightBandCount);
    elapsedSeconds_ += deltaTimeSeconds;
    const float yaw = -std::atan2(forward.x, forward.z);
    for (size_t index = 0; index < birds_.size(); ++index) {
        const float phase =
            elapsedSeconds_ * (kBasePhaseSpeed + static_cast<float>(index % kSpeedVariationBandCount) * kSpeedVariationStep) +
            static_cast<float>(index) * kPhaseOffsetStep;
        const float side =
            (static_cast<float>(index % kFormationLaneCount) - kFormationCenterLaneOffset) * kFormationLaneSpacing +
            std::sin(phase) * kSideSwayAmplitude;
        const float ahead = kBaseAheadDistance + static_cast<float>(index % kFormationLaneCount) * kLaneAheadSpacing;
        Vector3 position = railPosition + forward * ahead + railRight * side;
        position.y = seaHeight + cfg.heightAboveSea +
            static_cast<float>(index % heightBandCount) * cfg.heightBandSpacing +
            std::sin(phase * cfg.bobbingFrequency) * cfg.bobbingAmplitude;
        birds_[index]->SetTranslate(position);
        birds_[index]->SetRotate({ 0.0f, yaw, std::sin(phase * cfg.bankingFrequency) * cfg.bankingAmplitude });
    }
}

// モデルを更新する。
void Seabirds::UpdateModels()
{
    for (const auto& bird : birds_) {
        bird->Update();
    }
}

// Seabirdsを描画する。
void Seabirds::Draw() const
{
    for (const auto& bird : birds_) {
        bird->Draw();
    }
}

// レイトレーシングの描画対象に登録する。
void Seabirds::SubmitRaytracing(DxrRenderer& renderer) const
{
    for (const auto& bird : birds_) {
        bird->SubmitRaytracing(renderer);
    }
}
