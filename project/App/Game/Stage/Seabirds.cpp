#include "App/Game/Stage/Seabirds.h"
#include "App/Game/Config/GimmickSettingsConfig.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include <cmath>
#include <utility>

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
    const size_t speedVariationBandCount = static_cast<size_t>(cfg.speedVariationBandCount);
    const size_t formationLaneCount = static_cast<size_t>(cfg.formationLaneCount);
    elapsedSeconds_ += deltaTimeSeconds;
    const float yaw = -std::atan2(forward.x, forward.z);
    for (size_t index = 0; index < birds_.size(); ++index) {
        const float phase =
            elapsedSeconds_ * (cfg.basePhaseSpeed + static_cast<float>(index % speedVariationBandCount) * cfg.speedVariationStep) +
            static_cast<float>(index) * cfg.phaseOffsetStep;
        const float side =
            (static_cast<float>(index % formationLaneCount) - cfg.formationCenterLaneOffset) * cfg.formationLaneSpacing +
            std::sin(phase) * cfg.sideSwayAmplitude;
        const float ahead = cfg.baseAheadDistance + static_cast<float>(index % formationLaneCount) * cfg.laneAheadSpacing;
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
