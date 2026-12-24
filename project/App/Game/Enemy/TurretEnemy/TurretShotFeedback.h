#pragma once

#include "App/Game/Config/EnemyConfigLoader.h"
#include "Engine/math/Easing.h"
#include "Engine/math/MatrixMath.h"
#include <algorithm>
#include <cmath>

class TurretShotFeedback {
public:
    static constexpr float kFlashDurationSeconds = 0.07f;
    static constexpr float kRecoilKickSeconds = 0.035f;
    static constexpr float kRecoilDurationSeconds = 0.24f;
    static constexpr float kRecoilDistance = 0.20f;

    // 反動を計算する。
    static float CalculateRecoil(float elapsedSeconds)
    {
        const auto& cfg = EnemyConfigLoader::Get().turret;
        if (elapsedSeconds <= 0.0f || elapsedSeconds >= cfg.recoilDurationSeconds) { return 0.0f; }
        if (elapsedSeconds < cfg.recoilKickSeconds) {
            const float progress = elapsedSeconds / cfg.recoilKickSeconds;
            return cfg.recoilDistance * Easing::EaseOutQuad(progress);
        }
        const float progress = (elapsedSeconds - cfg.recoilKickSeconds) / (cfg.recoilDurationSeconds - cfg.recoilKickSeconds);
        return cfg.recoilDistance * (1.0f - progress) * (1.0f - progress);
    }

    // 軌跡ワールドを計算する。
    static Matrix4x4 CalculateTrailWorld(const Vector3& headPosition, const Vector3& forward,
        float length, float width)
    {
        constexpr float kParallelAxisDotThreshold = 0.99f;
        Vector3 referenceAxis { 0.0f, 1.0f, 0.0f };
        if (std::abs(Dot(forward, referenceAxis)) > kParallelAxisDotThreshold) { referenceAxis = { 1.0f, 0.0f, 0.0f }; }
        const Vector3 right = Normalize(Cross(referenceAxis, forward));
        const Vector3 up = Normalize(Cross(forward, right));
        const Vector3 origin = headPosition - forward * length;
        Matrix4x4 matrix = MatrixMath::MakeIdentity4x4();
        const Vector3 axes[3] { right * width, up * width, forward * length };
        for (int index = 0; index < 3; ++index) {
            matrix.m[index][0] = axes[index].x;
            matrix.m[index][1] = axes[index].y;
            matrix.m[index][2] = axes[index].z;
        }
        matrix.m[3][0] = origin.x;
        matrix.m[3][1] = origin.y;
        matrix.m[3][2] = origin.z;
        return matrix;
    }
};

class TurretShotCycle {
public:
    static constexpr float kInitialDelaySeconds = 0.35f;

    // タレット射撃周期を初期状態に戻す。
    void Reset()
    {
        elapsedSeconds_ = 0.0f;
        hasFired_ = false;
    }

    // タレット射撃周期を進める。
    bool Advance(bool isInRange, bool isAligned, float deltaTimeSeconds, float intervalSeconds)
    {
        if (!isInRange) { Reset(); return false; }
        if (!std::isfinite(deltaTimeSeconds) || deltaTimeSeconds <= 0.0f ||
            !std::isfinite(intervalSeconds) || intervalSeconds <= 0.0f) { return false; }
        float delaySeconds = EnemyConfigLoader::Get().turret.initialShotDelaySeconds;
        if (hasFired_) { delaySeconds = intervalSeconds; }
        if (!hasFired_ && !isAligned) { elapsedSeconds_ = 0.0f; return false; }
        constexpr float kShotDelayEpsilon = 0.000001f;
        elapsedSeconds_ = (std::min)(delaySeconds, elapsedSeconds_ + deltaTimeSeconds);
        if (!isAligned || elapsedSeconds_ + kShotDelayEpsilon < delaySeconds) { return false; }
        elapsedSeconds_ = 0.0f;
        hasFired_ = true;
        return true;
    }

private:
    float elapsedSeconds_ = 0.0f;
    bool hasFired_ = false;
};
