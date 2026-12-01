#include "Engine/Math/Easing.h"
// レール上の進行に合わせて出現する水柱の、予告・表示・接触判定を扱う。
#include "WaterPillarHazard.h"

#include "Engine/3D/WaterPillarRenderer.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kWarningDuration = 3.0f;
constexpr float kWarningLeadDistance = 120.0f;
constexpr float kRisingDuration = 0.35f;
constexpr float kActiveDuration = 5.5f;
constexpr float kFadingDuration = 0.75f;
constexpr float kPreviewHeightRatio = 0.16f;
constexpr float kCollisionHeightRatio = 0.62f;
constexpr Vector4 kPillarColor { 0.48f, 0.86f, 1.0f, 1.0f };


}

// 水柱の位置・出現距離・遅延時間と、描画に使う参照を記録する。
void WaterPillarHazard::Initialize(
    WaterPillarRenderer* renderer,
    const Vector3& position,
    float triggerDistance,
    float delay)
{
    position_ = position;
    triggerDistance_ = (std::max)(0.0f, triggerDistance - kWarningLeadDistance);
    activationDelay_ = delay;
    renderer_ = renderer;

    ApplyVisuals();
}

// 出現距離に到達してから、予告・上昇・維持・消失の順に状態を進める。
void WaterPillarHazard::Update(float railDistance, float deltaTime)
{
    if (state_ == State::Waiting) {
        if (railDistance >= triggerDistance_) {
            timer_ += deltaTime;
            if (timer_ >= activationDelay_) {
                state_ = State::Warning;
                timer_ = 0.0f;
                warningEffectHandle_ = EffectManager::GetInstance()->PlayLoopEffect(
                    "WaterPillarWarning", { position_.x, position_.y + 0.1f, position_.z });
            }
        }
    } else if (state_ != State::Finished) {
        timer_ += deltaTime;
        if (state_ == State::Warning && timer_ >= kWarningDuration) {
            if (warningEffectHandle_ != kInvalidEffectHandle) {
                EffectManager::GetInstance()->StopEffect(warningEffectHandle_);
                warningEffectHandle_ = kInvalidEffectHandle;
            }
            state_ = State::Rising; timer_ = 0.0f;
        } else if (state_ == State::Rising && timer_ >= kRisingDuration) {
            state_ = State::Active; timer_ = 0.0f;
        } else if (state_ == State::Active && timer_ >= kActiveDuration) {
            state_ = State::Fading; timer_ = 0.0f;
        } else if (state_ == State::Fading && timer_ >= kFadingDuration) {
            state_ = State::Finished; timer_ = 0.0f;
        }
    }

    ApplyVisuals();
}

// 水柱の出現と消失を高さの変化で表す。
void WaterPillarHazard::ApplyVisuals()
{
    float pillarRatio = 0.0f;

    if (state_ == State::Warning) {
        const float previewProgress = Easing::SmoothStep((timer_ / kWarningDuration - 0.42f) / 0.58f);
        pillarRatio = previewProgress * kPreviewHeightRatio;
    } else if (state_ == State::Rising) {
        // 6乗のイーズインで、噴き上がる終盤に加速を集中させる。
        const float easedProgress = Easing::EaseInCubic(timer_ / kRisingDuration);
        const float riseProgress = easedProgress * easedProgress;
        pillarRatio = kPreviewHeightRatio + (1.0f - kPreviewHeightRatio) * riseProgress;
    } else if (state_ == State::Active) {
        pillarRatio = 1.0f;
    } else if (state_ == State::Fading) {
        const float fadeProgress = Easing::EaseInCubic(timer_ / kFadingDuration);
        pillarRatio = 1.0f - fadeProgress;
    }

    pillarScale_ = { radius_, height_ * pillarRatio, radius_ };
}

void WaterPillarHazard::DrawPillar()
{
    if (state_ == State::Finished || state_ == State::Waiting || renderer_ == nullptr) return;
    renderer_->Draw(position_, pillarScale_, kPillarColor);
}

// 予告中は当たらないようにし、十分に上昇した水柱の半径と高さの範囲を調べる。
bool WaterPillarHazard::CheckCollision(const Vector3& playerPosition) const
{
    if (state_ != State::Active &&
        !(state_ == State::Rising && pillarScale_.y >= height_ * kCollisionHeightRatio)) return false;
    const float dx = playerPosition.x - position_.x;
    const float dz = playerPosition.z - position_.z;
    const bool insideRadius = dx * dx + dz * dz <= radius_ * radius_;
    return insideRadius && playerPosition.y >= position_.y && playerPosition.y <= position_.y + pillarScale_.y;
}

bool WaterPillarHazard::IsFinished() const
{
    return state_ == State::Finished;
}
