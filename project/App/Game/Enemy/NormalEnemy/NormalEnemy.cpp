// 通常敵の射撃と難易度設定を扱う。発射間隔・弾速・HPなどを設定から変更できる。
#include <algorithm>
#include <numbers>
#include "App/Game/Enemy/EnemyShootingRange.h"
#include "App/Game/Common/GameTiming.h"
#include "Engine/Time/TimeManager.h"
#include "App/Game/Enemy/NormalEnemy/NormalEnemy.h"
#include "App/Game/Config/EnemySettingsConfig.h"

#include "App/Game/Enemy/Bullet/Types/NormalEnemyBullet.h"

#include "App/Game/Player/Player.h"
#include "Engine/math/MathStruct.h"
#include "Engine/Logger/Logger.h"
#include <cmath>
#include <typeinfo>

// 通常敵の初期HP・弾速・発射間隔と、射撃に使う参照を設定する。
void NormalEnemy::Initialize(
    Model* model,
    Model* bulletModel,
    const Player* player)
{
    const auto& cfg = GetEnemySettingsConfig().normal;
    BaseEnemy::Initialize(model);
    if (typeid(*this) == typeid(NormalEnemy)) {
        transform_.scale = cfg.scale;
        object_->SetScale(transform_.scale);
    }
    SetHealth(cfg.hp);

    bulletModel_ = bulletModel;

    SetPlayer(player);
    fireIntervalSeconds_ = cfg.fireIntervalSeconds;
    fireElapsedSeconds_ = 0.0f;
    bulletSpeed_ = cfg.bulletSpeed;
    isRadialShotEnabled_ = cfg.radialShotEnabled;
}

// 基底クラスの移動・攻撃・外見更新を使って、通常敵を一フレーム進める。
void NormalEnemy::Update()
{
    BaseEnemy::Update();
}

// 設定値を検証してからHP・弾速・発射間隔へ反映し、不正な設定は従来値へ戻す。
void NormalEnemy::ApplySettings(const NormalEnemySettings& settings)
{
    NormalEnemySettings appliedSettings = settings;
    if (!IsValidNormalEnemySettings(appliedSettings)) {
        Logger::Warning("Invalid normal enemy settings; using legacy settings");
        appliedSettings = {};
    }
    SetHealth(appliedSettings.hp);
    SetFireInterval(appliedSettings.fireIntervalFrames);
    SetBulletSpeed(appliedSettings.bulletSpeedPerFrame);
    SetRadialShotEnabled(appliedSettings.isRadialShotEnabled);
    fireElapsedSeconds_ = 0.0f;
}

// 放射状射撃の有効・無効を設定する。
void NormalEnemy::SetRadialShotEnabled(bool isEnabled)
{
    isRadialShotEnabled_ = isEnabled;
}

// 弾の速度を設定する。
void NormalEnemy::SetBulletSpeed(float bulletSpeed)
{
    bulletSpeed_ = bulletSpeed;
}

// 射撃の間隔を設定する。
void NormalEnemy::SetFireInterval(int32_t fireIntervalFrames)
{
    fireIntervalSeconds_ = static_cast<float>(fireIntervalFrames) / GameTiming::kReferenceFramesPerSecond;
}

// 攻撃の発動条件を確認し、この敵の攻撃処理を進める。
void NormalEnemy::Attack()
{
    const Player* player = GetPlayer();
    if (player == nullptr) {
        return;
    }

    const Vector3 toEnemy = transform_.translate - player->GetTranslate();

    if (!IsEnemyAhead(toEnemy, player->GetFlightForward())) {
        return;
    }

    float distance = Vector3Length(toEnemy);

    if (distance <= kEnemyShootingRange) {
        const int32_t shotCount = GameTiming::AdvanceInterval(fireElapsedSeconds_,
            fireIntervalSeconds_, TimeManager::GetInstance()->GetDeltaTime(), 3);
        for (int32_t shotIndex = 0; shotIndex < shotCount; shotIndex++) {
            FireBullet();
        }
    }
}

// プレイヤーへ向かう弾と、設定に応じた放射状の追加弾を発射する。
void NormalEnemy::FireBullet()
{
    const Player* player = GetPlayer();
    if (player == nullptr) {
        return;
    }

    if (bulletModel_ == nullptr) {
        return;
    }

    const Vector3 directAim = player->GetTranslate() - transform_.translate;
    constexpr float kMinimumAimDistance = 0.0001f;
    const float distance = Vector3Length(directAim);
    if (!std::isfinite(distance) || distance <= kMinimumAimDistance) {
        return;
    }

    // 弾の到達時間からPlayerの自動前進位置を予測する。
    // 65%先読みし、補正量を現在の距離より短く抑えて狙いの反転を防ぐ。
    const auto& cfg = GetEnemySettingsConfig().normal;
    const float predictionRatio = cfg.leadPredictionRatio;
    const float maxLeadDistanceRatio = cfg.maxLeadDistanceRatio;
    Vector3 aimDirection = directAim * (1.0f / distance);
    if (bulletSpeed_ > 0.0f) {
        const float flightFrames = distance / bulletSpeed_;
        const Vector3 lead = player->GetAutomaticWorldVelocity() *
            (flightFrames * predictionRatio);
        const float leadDistance = Vector3Length(lead);
        if (std::isfinite(leadDistance) && leadDistance > kMinimumAimDistance) {
            const float leadScale = (std::min)(1.0f, distance * maxLeadDistanceRatio / leadDistance);
            aimDirection = Normalize(directAim + lead * leadScale);
        }
    }

    SpawnBullet(aimDirection, true);
    if (!isRadialShotEnabled_) {
        return;
    }

    constexpr int32_t kRadialBulletCount = 8;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kSpreadAngleDegrees = 15.0f;
    constexpr float kParallelAxisThreshold = 0.99f;
    const float spreadAngleRadians = kSpreadAngleDegrees * kPi / 180.0f;
    const float spreadCos = std::cos(spreadAngleRadians);
    const float spreadSin = std::sin(spreadAngleRadians);

    Vector3 referenceAxis = { 0.0f, 1.0f, 0.0f };
    if (std::abs(Dot(aimDirection, referenceAxis)) >= kParallelAxisThreshold) {
        referenceAxis = { 1.0f, 0.0f, 0.0f };
    }
    const Vector3 rightDirection = Normalize(Cross(referenceAxis, aimDirection));
    const Vector3 upDirection = Normalize(Cross(aimDirection, rightDirection));

    for (int32_t bulletIndex = 0; bulletIndex < kRadialBulletCount; ++bulletIndex) {
        const float angleRadians = 2.0f * kPi *
            static_cast<float>(bulletIndex) / static_cast<float>(kRadialBulletCount);
        const Vector3 radialDirection = rightDirection * std::cos(angleRadians) +
            upDirection * std::sin(angleRadians);
        const Vector3 direction = Normalize(
            aimDirection * spreadCos + radialDirection * spreadSin);
        SpawnBullet(direction, false);
    }
}

// 指定方向へ飛ぶ敵弾を生成し、弾管理へ引き渡す。
void NormalEnemy::SpawnBullet(const Vector3& direction, bool shouldPlayShotSound)
{
    auto bullet = AcquireNormalBullet(bulletModel_);
    bullet->SetTranslate(transform_.translate);
    bullet->SetVelocity(direction * bulletSpeed_);
    AddEnemyBullet(std::move(bullet), shouldPlayShotSound);
}
