#include "App/Game/Hazard/WaterPillars.h"
#include "App/Game/Player/Player.h"
#include "Engine/Math/Easing.h"
#include <algorithm>

namespace {
constexpr int kContactDamage = 2;
constexpr float kWarningDurationSeconds = 3.0f;
constexpr float kWarningLeadDistance = 120.0f;
constexpr float kRisingDurationSeconds = 0.35f;
constexpr float kActiveDurationSeconds = 5.5f;
constexpr float kFadingDurationSeconds = 0.75f;
constexpr float kPreviewHeightRatio = 0.16f;
constexpr float kCollisionHeightRatio = 0.62f;
constexpr float kPillarHeight = 52.0f;
constexpr float kPillarRadius = 2.8f;
constexpr Vector4 kPillarColor { 0.48f, 0.86f, 1.0f, 1.0f };
}

// 水柱のインスタンスを作る。
WaterPillars::WaterPillars(Camera& camera)
{
    renderer_.Initialize(&camera);
}

// 水柱を追加する。
void WaterPillars::Add(const Vector3& position, float triggerDistance, float delaySeconds)
{
    pillars_.emplace_back(position, triggerDistance, delaySeconds);
}

// 水柱を更新し、プレイヤーのHPにダメージが入ったかを返す。
bool WaterPillars::Update(float railDistance, float deltaTimeSeconds, Player& player)
{
    renderer_.Update(deltaTimeSeconds);
    bool hasDamagedPlayer = false;
    for (Pillar& pillar : pillars_) {
        pillar.Update(railDistance, deltaTimeSeconds);
        if (pillar.CheckCollision(player.GetTranslate()) && player.ApplyDamage(kContactDamage)) {
            hasDamagedPlayer = true;
        }
    }
    return hasDamagedPlayer;
}

// 水柱を描画する。
void WaterPillars::Draw()
{
    renderer_.PreDraw();
    for (const Pillar& pillar : pillars_) {
        pillar.Draw(renderer_);
    }
}

// 柱のインスタンスを作る。
WaterPillars::Pillar::Pillar(const Vector3& position, float triggerDistance, float delaySeconds)
    : position_(position),
      warningDistance_((std::max)(0.0f, triggerDistance - kWarningLeadDistance)),
      delaySeconds_(delaySeconds),
      scale_ { kPillarRadius, 0.0f, kPillarRadius }
{
}

// 出現距離に到達してから、予告・上昇・維持・消失の順に状態を進める。
void WaterPillars::Pillar::Update(float railDistance, float deltaTimeSeconds)
{
    if (state_ == State::Waiting) {
        if (railDistance >= warningDistance_) {
            elapsedSeconds_ += deltaTimeSeconds;
            if (elapsedSeconds_ >= delaySeconds_) {
                state_ = State::Warning;
                elapsedSeconds_ = 0.0f;
                warningEffect_ = EffectManager::GetInstance()->PlayLoopEffect(
                    "WaterPillarWarning", { position_.x, position_.y + 0.1f, position_.z });
            }
        }
    } else if (state_ != State::Finished) {
        elapsedSeconds_ += deltaTimeSeconds;
        if (state_ == State::Warning && elapsedSeconds_ >= kWarningDurationSeconds) {
            if (warningEffect_ != kInvalidEffectHandle) {
                EffectManager::GetInstance()->StopEffect(warningEffect_);
                warningEffect_ = kInvalidEffectHandle;
            }
            state_ = State::Rising;
            elapsedSeconds_ = 0.0f;
        } else if (state_ == State::Rising && elapsedSeconds_ >= kRisingDurationSeconds) {
            state_ = State::Active;
            elapsedSeconds_ = 0.0f;
        } else if (state_ == State::Active && elapsedSeconds_ >= kActiveDurationSeconds) {
            state_ = State::Fading;
            elapsedSeconds_ = 0.0f;
        } else if (state_ == State::Fading && elapsedSeconds_ >= kFadingDurationSeconds) {
            state_ = State::Finished;
            elapsedSeconds_ = 0.0f;
        }
    }

    UpdateScale();
}

// 倍率を更新する。
void WaterPillars::Pillar::UpdateScale()
{
    float heightRatio = 0.0f;
    if (state_ == State::Warning) {
        const float previewProgress = Easing::SmoothStep((elapsedSeconds_ / kWarningDurationSeconds - 0.42f) / 0.58f);
        heightRatio = previewProgress * kPreviewHeightRatio;
    } else if (state_ == State::Rising) {
        // 6乗のイーズインで、噴き上がる終盤に加速を集中させる。
        const float easedProgress = Easing::EaseInCubic(elapsedSeconds_ / kRisingDurationSeconds);
        const float riseProgress = easedProgress * easedProgress;
        heightRatio = kPreviewHeightRatio + (1.0f - kPreviewHeightRatio) * riseProgress;
    } else if (state_ == State::Active) {
        heightRatio = 1.0f;
    } else if (state_ == State::Fading) {
        const float fadeProgress = Easing::EaseInCubic(elapsedSeconds_ / kFadingDurationSeconds);
        heightRatio = 1.0f - fadeProgress;
    }

    scale_.y = kPillarHeight * heightRatio;
}

// 当たり判定を確認する。
bool WaterPillars::Pillar::CheckCollision(const Vector3& playerPosition) const
{
    const bool isTallEnoughWhileRising =
        state_ == State::Rising && scale_.y >= kPillarHeight * kCollisionHeightRatio;
    if (state_ != State::Active && !isTallEnoughWhileRising) {
        return false;
    }

    const float offsetX = playerPosition.x - position_.x;
    const float offsetZ = playerPosition.z - position_.z;
    const bool isInsideRadius = offsetX * offsetX + offsetZ * offsetZ <= kPillarRadius * kPillarRadius;
    return isInsideRadius && playerPosition.y >= position_.y && playerPosition.y <= position_.y + scale_.y;
}

// 柱を描画する。
void WaterPillars::Pillar::Draw(WaterPillarRenderer& renderer) const
{
    if (state_ != State::Waiting && state_ != State::Finished) {
        renderer.Draw(position_, scale_, kPillarColor);
    }
}
