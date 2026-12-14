#include "App/Game/Stage/Seabirds.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include <cmath>
#include <utility>

namespace {
constexpr size_t kBirdCount = 10;
constexpr Vector3 kBirdScale = { 1.8f, 0.12f, 0.45f };
constexpr Vector4 kBirdColor = { 0.92f, 0.96f, 1.0f, 1.0f };
constexpr float kHeightAboveSea = 30.0f;
constexpr int kHeightBandCount = 4;
constexpr float kHeightBandSpacing = 6.0f;
constexpr float kBobbingFrequency = 1.7f;
constexpr float kBobbingAmplitude = 2.0f;
constexpr float kBankingFrequency = 3.2f;
constexpr float kBankingAmplitude = 0.18f;
}

// Seabirdsを初期化する。
void Seabirds::Initialize()
{
    birds_.clear();
    elapsedSeconds_ = 0.0f;

    Model* model = ModelManager::GetInstance()->CreateBeamCross("resources/Textures/white.png");
    birds_.reserve(kBirdCount);
    for (size_t index = 0; index < kBirdCount; ++index) {
        auto bird = std::make_unique<Object3d>();
        bird->Initialize(Object3dManager::GetInstance());
        bird->SetModel(model);
        bird->SetScale(kBirdScale);
        bird->SetColor(kBirdColor);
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

    elapsedSeconds_ += deltaTimeSeconds;
    const float yaw = -std::atan2(forward.x, forward.z);
    for (size_t index = 0; index < birds_.size(); ++index) {
        const float phase = elapsedSeconds_ * (0.32f + static_cast<float>(index % 3) * 0.035f) +
            static_cast<float>(index) * 2.17f;
        const float side = (static_cast<float>(index % 5) - 2.0f) * 24.0f + std::sin(phase) * 12.0f;
        const float ahead = 95.0f + static_cast<float>(index % 5) * 34.0f;
        Vector3 position = railPosition + forward * ahead + railRight * side;
        position.y = seaHeight + kHeightAboveSea +
            static_cast<float>(index % kHeightBandCount) * kHeightBandSpacing +
            std::sin(phase * kBobbingFrequency) * kBobbingAmplitude;
        birds_[index]->SetTranslate(position);
        birds_[index]->SetRotate({ 0.0f, yaw, std::sin(phase * kBankingFrequency) * kBankingAmplitude });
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
