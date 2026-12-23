// 一定時間プレイヤーを追尾し、その後は現在の方向へ進む敵弾を扱う。
#include "App/Game/Enemy/Bullet/Types/TrackingEnemyBullet.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Player/Player.h"
#include "Engine/math/MathStruct.h"
#include "Engine/Time/TimeManager.h"
#include <cmath>
#include <algorithm>

namespace {
constexpr float kLaunchDuration = 0.45f;     // 打ち上げフェーズの時間（秒）
constexpr float kLaunchUpSpeed = 0.55f;      // ボスの体から見える程度に短く打ち上げる
constexpr float kMissileStartSpeed = 0.15f;  // 追尾開始時の初速
constexpr float kMissileMaxSpeed = 1.35f;    // 追尾時の最高速度
constexpr float kAccelDuration = 1.50f;      // 最高速度に達するまでの加速時間（秒）
constexpr float kTrackingRate = 0.060f;      // 従来値から20%上げた追尾旋回率
constexpr float kTrackingDuration = 1.50f;   // 追尾する最大時間（秒）
constexpr float kPassCheckDelay = 0.25f;     // プレイヤー方向へ向き直るまで通過判定を待つ
constexpr float kMaximumLeadSeconds = 1.0f;
constexpr Vector3 kBulletScale { 0.45f, 0.45f, 0.45f };
constexpr float kMaxLifeTimeSeconds = 20.0f;
constexpr float kCollisionRadius = 1.8f;
constexpr int kDamage = 2;
constexpr float kMinOrientationSpeed = 0.001f;
}

// 追尾時間や旋回に使う状態を初期化し、追尾弾の見た目を設定する。
void TrackingEnemyBullet::Initialize(Model* model)
{
    transform_.scale = kBulletScale; // ミサイルらしく少し目立たせる
    // 追尾終了後もプレイヤー後方へ抜けるまでは飛び続ける。
    SetMaxLifeTime(kMaxLifeTimeSeconds);
    SetCollisionRadius(kCollisionRadius);
    SetDamage(kDamage);                                // 追尾ミサイルなので通常弾より少し高ダメージ

    EnemyBullet::Initialize(model);
    SetPixelShaderPath("resources/Shaders/3D/Object3D/DanmakuBullet/Render.PS.hlsl");
    SetTransparent(true);
    SetTransparentDepthWrite(true);
    SetCastShadow(false);
}

// 追尾の経過時間を進め、通常の弾更新へつなげる。
void TrackingEnemyBullet::Update()
{
    if (!IsAlive()) {
        return;
    }

    // 移動および寿命処理（内部でMoveが呼ばれる）
    EnemyBullet::Update();

    // 進行方向を向くように回転を設定
    if (Vector3Length(velocity_) > kMinOrientationSpeed) {
        Vector3 dir = NormalizeSafe(velocity_);
        transform_.rotate.x = -std::asin(dir.y);
        transform_.rotate.y = std::atan2(dir.x, dir.z);
    }
}

// 移動処理を進めて位置を更新する。
void TrackingEnemyBullet::Move()
{
    const float timeScale = GetTimeScale();
    const float frameSeconds = TimeManager::GetInstance()->GetDeltaTime();
    const float deltaTimeSeconds = frameSeconds * timeScale;
    if (deltaTimeSeconds <= 0.0f) {
        return;
    }
    Vector3 targetRailVelocity {};
    if (player_ != nullptr) {
        const Vector3 railPosition = player_->GetRailBasePosition();
        if (hasPreviousTargetRailPosition_) {
            targetRailVelocity = (railPosition - previousTargetRailPosition_) * (1.0f / frameSeconds);
        }
        previousTargetRailPosition_ = railPosition;
        hasPreviousTargetRailPosition_ = true;
    }

    if (launchTimer_ < kLaunchDuration) {
        launchTimer_ += deltaTimeSeconds;
        // 打ち上げフェーズ（EaseOutの減速上昇）
        float t = std::clamp(launchTimer_ / kLaunchDuration, 0.0f, 1.0f);
        float easeOut = 1.0f - (t * t); // イージング（後半ほど減速）
        velocity_ = { 0.0f, kLaunchUpSpeed * easeOut, 0.0f };
    } else {
        // 追尾・加速フェーズ
        if (!isTracking_ && !isPassed_) {
            isTracking_ = true;
        }

        if (player_ != nullptr) {
            Vector3 toPlayer = player_->GetTranslate() - transform_.translate;

            // プレイヤーを通り過ぎたか、あるいは追尾制限時間を過ぎた場合に追尾終了
            if (isTracking_ && !isPassed_) {
                trackingTimer_ += deltaTimeSeconds;

                float dot = Dot(NormalizeSafe(toPlayer), NormalizeSafe(velocity_));
                // 打ち上げ直後の上向き速度を「通過した」と誤判定しないよう、
                // プレイヤー方向へ向き直る時間を確保してから通過判定を行う。
                bool hasPassedPlayer = trackingTimer_ >= kPassCheckDelay && dot < 0.0f;
                if (hasPassedPlayer || trackingTimer_ >= kTrackingDuration) {
                    isPassed_ = true;
                    isTracking_ = false;
                }
            }

            if (isTracking_) {
                // 加速イージング (EaseInQuad)
                float accelT = std::min(1.0f, trackingTimer_ / kAccelDuration);
                float easeIn = accelT * accelT;
                float currentSpeed = kMissileStartSpeed + (kMissileMaxSpeed - kMissileStartSpeed) * easeIn;

                // レール上の実測速度から接近時間を見積もり、現在位置より先を狙う。
                const Vector3 directDirection = NormalizeSafe(toPlayer);
                const float cruiseSpeed = kMissileMaxSpeed * GameTiming::kReferenceFramesPerSecond * timeScale;
                const float closingSpeed = cruiseSpeed - Dot(targetRailVelocity, directDirection);
                const float leadSeconds = (std::min)(kMaximumLeadSeconds,
                    Vector3Length(toPlayer) / (std::max)(closingSpeed, 1.0f));
                const Vector3 aimOffset = toPlayer + targetRailVelocity * leadSeconds;
                Vector3 targetDirection = Dot(aimOffset, directDirection) > 0.0f
                    ? NormalizeSafe(aimOffset) : directDirection;
                Vector3 targetVelocity = targetDirection * currentSpeed;

                const float trackingBlend = GameTiming::CalculateFollowBlend(kTrackingRate, deltaTimeSeconds);
                velocity_ = Lerp(velocity_, targetVelocity, trackingBlend);
            }
        }
    }

    // 座標更新
    transform_.translate += velocity_ * GameTiming::CalculateReferenceStep(deltaTimeSeconds);
}
