// 敵弾に共通する描画設定と、プレイヤーへの命中時に返す演出の種類を定義する。
#include "App/Game/Enemy/Bullet/Common/EnemyBullet.h"
#include "App/Game/Config/EnemyConfigLoader.h"
#include <algorithm>

// 共通の弾を初期化し、敵弾の材質や霧設定を適用する。
void EnemyBullet::Initialize(Model* model)
{
    BaseBullet::Initialize(model);
    SetEnableLighting(false);
    SetColor({ 1.0f, 0.0f, 0.0f, 1.0f });
    GetObject3d()->SetSpecularStrength(0.0f);
}

// 位置を設定する。
void EnemyBullet::SetTranslate(const Vector3& translate)
{
    BaseBullet::SetTranslate(translate);
    trailPoints_[0] = translate;
    trailPointCount_ = 1;
    hasFlashedApproachWarning_ = false;
    approachFlashSeconds_ = 0.0f;
    approachColorStrength_ = 0.0f;
    if (auto* object = GetObject3d()) {
        object->SetSpecularStrength(0.0f);
    }
}

void EnemyBullet::UpdateApproachWarning(const Vector3& playerPosition, const Vector3& playerForward,
    const Vector3& playerMovement, float deltaTimeSeconds)
{
    const auto& bulletCfg = EnemyConfigLoader::Get().common.bullet;
    const float warningSeconds = bulletCfg.approachWarningSeconds;
    const float flashLeadSeconds = bulletCfg.approachFlashLeadSeconds;
    const float flashDurationSeconds = bulletCfg.approachFlashDurationSeconds;
    constexpr float kDepthStepEpsilon = 0.000001f;
    const float depth = Dot(GetPosition() - playerPosition, playerForward);
    const float depthStep = Dot(GetPosition() - GetPreviousPosition() - playerMovement, playerForward);
    if (!hasFlashedApproachWarning_ && std::abs(depthStep) > kDepthStepEpsilon) {
        // 自機の前後方向に投影した座標がそろう時刻を求める。
        const float secondsToDepth = -depth * deltaTimeSeconds / depthStep;
        if (secondsToDepth >= -deltaTimeSeconds && secondsToDepth <= warningSeconds) {
            const float progress = std::clamp((warningSeconds - secondsToDepth)
                / (std::max)(warningSeconds - flashLeadSeconds, kDepthStepEpsilon), 0.0f, 1.0f);
            const float eased = progress * progress * progress *
                (progress * (progress * 6.0f - 15.0f) + 10.0f);
            approachColorStrength_ = std::clamp(eased, approachColorStrength_, 1.0f);
            if (secondsToDepth <= flashLeadSeconds) {
                approachColorStrength_ = 1.0f;
                hasFlashedApproachWarning_ = true;
                approachFlashSeconds_ = flashDurationSeconds;
            }
        }
    }
    float strength = approachColorStrength_;
    if (approachFlashSeconds_ > 0.0f) {
        strength = 1.0f + approachFlashSeconds_ / flashDurationSeconds;
        approachFlashSeconds_ = (std::max)(0.0f, approachFlashSeconds_ - deltaTimeSeconds);
    }
    // 敵弾の非ライティング材質では、この値を警告色とフラッシュに使う。
    GetObject3d()->SetSpecularStrength(strength);
}

// 軌跡を更新する。
void EnemyBullet::UpdateTrail()
{
    constexpr float kMinMovementSquared = 0.000001f;
    constexpr float kMaxStraightErrorSquared = 0.0025f;
    const Vector3& head = GetPosition();
    if (trailPointCount_ == 0) {
        trailPoints_[0] = GetPreviousPosition();
        trailPointCount_ = 1;
    }

    Vector3& lastPoint = trailPoints_[trailPointCount_ - 1];
    const Vector3 movement = head - lastPoint;
    if (Dot(movement, movement) <= kMinMovementSquared) { return; }

    if (trailPointCount_ >= 2) {
        const Vector3 previousSegment = lastPoint - trailPoints_[trailPointCount_ - 2];
        const Vector3 chord = previousSegment + movement;
        const Vector3 deviation = Cross(previousSegment, chord);
        // Keep turns and collapse near-straight segments to a single span.
        if (Dot(previousSegment, movement) > 0.0f &&
            Dot(deviation, deviation) <= kMaxStraightErrorSquared * Dot(chord, chord)) {
            lastPoint = head;
            return;
        }
    }

    if (trailPointCount_ == trailPoints_.size()) {
        for (size_t index = 1; index < trailPointCount_; ++index) {
            trailPoints_[index - 1] = trailPoints_[index];
        }
        --trailPointCount_;
    }
    trailPoints_[trailPointCount_] = head;
    ++trailPointCount_;
}

// 標準の敵弾では追加の画面演出を要求しない。
EnemyBulletHitEffect EnemyBullet::OnHitPlayer(const Vector3&)
{
    return EnemyBulletHitEffect::None;
}
