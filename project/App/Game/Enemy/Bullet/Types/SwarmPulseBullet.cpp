// 群れの敵が撃つ弾。進行方向に対して横へ揺れる軌道を計算する。
#include "App/Game/Common/GameTiming.h"
#include "Engine/Time/TimeManager.h"
#include "App/Game/Enemy/Bullet/Types/SwarmPulseBullet.h"

#include "Engine/math/MathStruct.h"
#include "Engine/math/MathUtility.h"
#include "Engine/Time/TimeManager.h"
#include <cmath>

namespace {
constexpr Vector3 kBulletScale { 0.22f, 0.22f, 0.22f };
constexpr float kMaxLifeTimeSeconds = 20.0f;
constexpr float kCollisionRadius = 1.0f;
constexpr int kDamage = 1;
constexpr Vector4 kBulletColor { 1.0f, 0.0f, 0.0f, 1.0f };
constexpr float kVerticalWaveRatio = 0.55f;
constexpr float kSpinSpeedRadiansPerSecond = 13.2f;
}

// 群れ用の弾の色や材質と、波状移動の初期状態を準備する。
void SwarmPulseBullet::Initialize(Model* model)
{
    transform_.scale = kBulletScale;
    // 波状軌道の途中で時間切れにならないよう余裕を持たせる。
    SetMaxLifeTime(kMaxLifeTimeSeconds);
    SetCollisionRadius(kCollisionRadius);
    SetDamage(kDamage);

    EnemyBullet::Initialize(model);
    SetEnableLighting(false);
    SetPixelShaderPath("resources/Shaders/3D/Object3D/DanmakuBullet/Render.PS.hlsl");
    SetTransparent(true);
    SetTransparentDepthWrite(true);
    SetCastShadow(false);
    SetColor(kBulletColor);
}

// 位置を設定する。
void SwarmPulseBullet::SetTranslate(const Vector3& translate)
{
    pathPosition_ = translate;
    EnemyBullet::SetTranslate(translate);
}

// 進行速度から、弾を揺らすための横方向などを求める。
void SwarmPulseBullet::SetSwarmVelocity(const Vector3& velocity)
{
    velocity_ = velocity;

    MathUtility::BuildOrthonormalBasis(velocity_, waveSide_, waveUp_);
}

// 弾ごとの揺れの開始角度を設定し、弾幕にずれを付ける。
void SwarmPulseBullet::SetWavePhase(float phase)
{
    wavePhase_ = phase;
}

// 移動処理を進めて位置を更新する。
void SwarmPulseBullet::Move()
{
    const float timeScale = GetTimeScale();
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime() * timeScale;
    if (deltaTimeSeconds <= 0.0f) {
        return;
    }
    const float referenceStep = GameTiming::CalculateReferenceStep(deltaTimeSeconds);
    waveTime_ += deltaTimeSeconds;

    pathPosition_.x += velocity_.x * referenceStep;
    pathPosition_.y += velocity_.y * referenceStep;
    pathPosition_.z += velocity_.z * referenceStep;

    float waveAngle = waveTime_ * waveFrequency_ + wavePhase_;
    float sideOffset = std::sin(waveAngle) * waveAmplitude_;
    float upOffset = std::cos(waveAngle) * waveAmplitude_ * kVerticalWaveRatio;

    transform_.translate = pathPosition_;
    transform_.translate += waveSide_ * sideOffset;
    transform_.translate += waveUp_ * upOffset;
    transform_.rotate.z += kSpinSpeedRadiansPerSecond * deltaTimeSeconds;
}
