#pragma once

#include "App/Game/Config/EnemyConfigLoader.h"
#include "Engine/math/EngineStruct.h"
#include "Engine/math/MathUtility.h"
#include <algorithm>
#include <cmath>
#include <numbers>

struct TurretEnemyPose {
    Matrix4x4 baseWorld {};
    Matrix4x4 yawWorld {};
    Matrix4x4 barrelWorld {};
    Vector3 muzzlePosition {};
    Vector3 forward {};
};

class TurretEnemyAim {
public:
    static constexpr float kDisplayScale = 3.5f;
    static constexpr float kTurnSpeedRadiansPerSecond = std::numbers::pi_v<float> * 0.5f;
    static constexpr float kMinimumPitchRadians = -std::numbers::pi_v<float> / 3.0f;
    static constexpr float kMaximumPitchRadians = std::numbers::pi_v<float> / 18.0f;
    static constexpr Vector3 kYawPivotOffset { 0.0f, 0.62f, 0.0f };
    static constexpr Vector3 kBarrelPivotOffset { 0.0f, 0.50f, 0.0f };
    static constexpr Vector3 kAimPivotOffset { 0.0f, 1.12f, 0.0f };
    static constexpr Vector3 kMuzzleLocalOffset { 0.0f, 0.03f, 2.28f };

    // 角度へ近づける。
    static float ApproachAngle(float current, float target, float deltaTimeSeconds)
    {
        return MathUtility::ApproachAngleRadians(
            current,
            target,
            EnemyConfigLoader::Get().turret.turnSpeedRadiansPerSecond * (std::max)(0.0f, deltaTimeSeconds));
    }

    // 対象角度を計算する。
    static bool CalculateTargetAngles(const Matrix4x4& baseWorld, const Vector3& targetPosition,
        float& yawRadians, float& pitchRadians)
    {
        constexpr float kTargetDistanceEpsilon = 0.0001f;
        const auto& cfg = EnemyConfigLoader::Get().turret;
        const Vector3 localTarget = MatrixMath::Transform(targetPosition, MatrixMath::Inverse(baseWorld)) -
            cfg.aimPivotOffset;
        if (!std::isfinite(localTarget.x) || !std::isfinite(localTarget.y) || !std::isfinite(localTarget.z) ||
            Vector3Length(localTarget) < kTargetDistanceEpsilon) { return false; }
        // このエンジンのY回転は、正面+Zを負のXへ回す符号規約。
        yawRadians = -std::atan2(localTarget.x, localTarget.z);
        const float horizontalDistance = std::sqrt(localTarget.x * localTarget.x + localTarget.z * localTarget.z);
        pitchRadians = std::clamp(-std::atan2(localTarget.y, horizontalDistance), cfg.minimumPitchRadians, cfg.maximumPitchRadians);
        return true;
    }

    // 姿勢を計算する。
    static TurretEnemyPose CalculatePose(const EulerTransform& transform, float yawRadians, float pitchRadians,
        float recoilDistance = 0.0f)
    {
        const auto& cfg = EnemyConfigLoader::Get().turret;
        TurretEnemyPose pose;
        pose.baseWorld = MatrixMath::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
        const Matrix4x4 yawLocal = MatrixMath::MakeAffineMatrix(Vector3 { 1.0f, 1.0f, 1.0f },
            Vector3 { 0.0f, yawRadians, 0.0f }, cfg.yawPivotOffset);
        pose.yawWorld = MatrixMath::Multiply(yawLocal, pose.baseWorld);
        const Matrix4x4 barrelLocal = MatrixMath::MakeAffineMatrix(Vector3 { 1.0f, 1.0f, 1.0f },
            Vector3 { pitchRadians, 0.0f, 0.0f }, cfg.barrelPivotOffset);
        pose.barrelWorld = MatrixMath::Multiply(barrelLocal, pose.yawWorld);
        pose.barrelWorld = MatrixMath::Multiply(MatrixMath::MakeTranslateMatrix({ 0.0f, 0.0f, -recoilDistance }), pose.barrelWorld);
        pose.muzzlePosition = MatrixMath::Transform(cfg.muzzleLocalOffset, pose.barrelWorld);
        pose.forward = Normalize(MatrixMath::Transform(Vector3 { 0.0f, 0.0f, 1.0f }, pose.barrelWorld) -
            MatrixMath::Transform(Vector3 {}, pose.barrelWorld));
        return pose;
    }
};
