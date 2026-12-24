#include "App/Game/Gimmick/WaterPillars.h"
#include "App/Game/Config/GimmickConfigLoader.h"
#include "App/Game/Player/Player.h"
#include "Engine/Math/Easing.h"
#include <algorithm>

// 水柱のインスタンスを作る。
WaterPillars::WaterPillars(Camera& camera)
{
    renderer_.Initialize(&camera);
}

// 再生中の予告ループエフェクトを停止して破棄する。
WaterPillars::~WaterPillars()
{
    for (Pillar& pillar : pillars_) {
        if (pillar.warningEffect_ != kInvalidEffectHandle) {
            EffectManager::GetInstance()->StopEffect(pillar.warningEffect_);
            pillar.warningEffect_ = kInvalidEffectHandle;
        }
    }
}

// 水柱を追加する。
void WaterPillars::Add(const Vector3& position, float triggerDistance, float delaySeconds)
{
    pillars_.emplace_back(position, triggerDistance, delaySeconds);
}

// 水柱を更新し、プレイヤーのHPにダメージが入ったかを返す。
bool WaterPillars::Update(float railDistance, float deltaTimeSeconds, Player& player)
{
    const auto& cfg = GimmickConfigLoader::Get().waterPillars;
    renderer_.Update(deltaTimeSeconds);
    bool hasDamagedPlayer = false;
    for (Pillar& pillar : pillars_) {
        pillar.Update(railDistance, deltaTimeSeconds);
        if (pillar.CheckCollision(player.GetTranslate()) && player.ApplyDamage(cfg.contactDamage)) {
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
      warningDistance_((std::max)(0.0f, triggerDistance - GimmickConfigLoader::Get().waterPillars.warningLeadDistance)),
      delaySeconds_(delaySeconds),
      scale_ { GimmickConfigLoader::Get().waterPillars.pillarRadius, 0.0f, GimmickConfigLoader::Get().waterPillars.pillarRadius }
{
}

// 出現距離に到達してから、予告・上昇・維持・消失の順に状態を進める。
void WaterPillars::Pillar::Update(float railDistance, float deltaTimeSeconds)
{
    const auto& cfg = GimmickConfigLoader::Get().waterPillars;
    if (state_ == State::Waiting) {
        if (railDistance >= warningDistance_) {
            elapsedSeconds_ += deltaTimeSeconds;
            if (elapsedSeconds_ >= delaySeconds_) {
                state_ = State::Warning;
                elapsedSeconds_ = 0.0f;
                warningEffect_ = EffectManager::GetInstance()->PlayLoopEffect(
                    "WaterPillarWarning", { position_.x, position_.y + cfg.warningEffectHeightOffset, position_.z });
            }
        }
    } else if (state_ != State::Finished) {
        elapsedSeconds_ += deltaTimeSeconds;
        if (state_ == State::Warning && elapsedSeconds_ >= cfg.warningDurationSeconds) {
            if (warningEffect_ != kInvalidEffectHandle) {
                EffectManager::GetInstance()->StopEffect(warningEffect_);
                warningEffect_ = kInvalidEffectHandle;
            }
            state_ = State::Rising;
            elapsedSeconds_ = 0.0f;
        } else if (state_ == State::Rising && elapsedSeconds_ >= cfg.risingDurationSeconds) {
            state_ = State::Active;
            elapsedSeconds_ = 0.0f;
        } else if (state_ == State::Active && elapsedSeconds_ >= cfg.activeDurationSeconds) {
            state_ = State::Fading;
            elapsedSeconds_ = 0.0f;
        } else if (state_ == State::Fading && elapsedSeconds_ >= cfg.fadingDurationSeconds) {
            state_ = State::Finished;
            elapsedSeconds_ = 0.0f;
        }
    }

    UpdateScale();
}

// 倍率を更新する。
void WaterPillars::Pillar::UpdateScale()
{
    const auto& cfg = GimmickConfigLoader::Get().waterPillars;
    float heightRatio = 0.0f;
    if (state_ == State::Warning) {
        const float previewProgress = Easing::SmoothStep(
            (elapsedSeconds_ / cfg.warningDurationSeconds - cfg.warningPreviewStartRatio) / cfg.warningPreviewDurationRatio);
        heightRatio = previewProgress * cfg.previewHeightRatio;
    } else if (state_ == State::Rising) {
        // 6乗のイーズインで、噴き上がる終盤に加速を集中させる。
        const float easedProgress = Easing::EaseInCubic(elapsedSeconds_ / cfg.risingDurationSeconds);
        const float riseProgress = easedProgress * easedProgress;
        heightRatio = cfg.previewHeightRatio + (1.0f - cfg.previewHeightRatio) * riseProgress;
    } else if (state_ == State::Active) {
        heightRatio = 1.0f;
    } else if (state_ == State::Fading) {
        const float fadeProgress = Easing::EaseInCubic(elapsedSeconds_ / cfg.fadingDurationSeconds);
        heightRatio = 1.0f - fadeProgress;
    }

    scale_.y = cfg.pillarHeight * heightRatio;
}

// 当たり判定を確認する。
bool WaterPillars::Pillar::CheckCollision(const Vector3& playerPosition) const
{
    const auto& cfg = GimmickConfigLoader::Get().waterPillars;
    const bool isTallEnoughWhileRising =
        state_ == State::Rising && scale_.y >= cfg.pillarHeight * cfg.collisionHeightRatio;
    if (state_ != State::Active && !isTallEnoughWhileRising) {
        return false;
    }

    const float offsetX = playerPosition.x - position_.x;
    const float offsetZ = playerPosition.z - position_.z;
    const bool isInsideRadius = offsetX * offsetX + offsetZ * offsetZ <= cfg.pillarRadius * cfg.pillarRadius;
    return isInsideRadius && playerPosition.y >= position_.y && playerPosition.y <= position_.y + scale_.y;
}

// 柱を描画する。
void WaterPillars::Pillar::Draw(WaterPillarRenderer& renderer) const
{
    if (state_ != State::Waiting && state_ != State::Finished) {
        renderer.Draw(position_, scale_, GimmickConfigLoader::Get().waterPillars.pillarColor);
    }
}
