#pragma once
#include "MathStruct.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace MathUtility {
inline constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
inline constexpr float kDegreesToRadians = std::numbers::pi_v<float> / 180.0f;
inline constexpr float kRadiansToDegrees = 180.0f / std::numbers::pi_v<float>;

inline constexpr float DegreesToRadians(float degrees)
{
    return degrees * kDegreesToRadians;
}

inline constexpr float RadiansToDegrees(float radians)
{
    return radians * kRadiansToDegrees;
}

inline Vector3 CrossVector(const Vector3& first, const Vector3& second)
{
    return {
        first.y * second.z - first.z * second.y,
        first.z * second.x - first.x * second.z,
        first.x * second.y - first.y * second.x
    };
}

inline Vector3 TransformDirection(
    const Vector3& direction,
    const Matrix4x4& matrix)
{
    return {
        direction.x * matrix.m[0][0] +
            direction.y * matrix.m[1][0] +
            direction.z * matrix.m[2][0],
        direction.x * matrix.m[0][1] +
            direction.y * matrix.m[1][1] +
            direction.z * matrix.m[2][1],
        direction.x * matrix.m[0][2] +
            direction.y * matrix.m[1][2] +
            direction.z * matrix.m[2][2]
    };
}

inline Vector3 GetMatrixTranslation(const Matrix4x4& matrix)
{
    return {
        matrix.m[3][0],
        matrix.m[3][1],
        matrix.m[3][2]
    };
}

inline Quaternion MultiplyQuaternion(
    const Quaternion& first,
    const Quaternion& second)
{
    return {
        first.w * second.x +
            first.x * second.w +
            first.y * second.z -
            first.z * second.y,
        first.w * second.y -
            first.x * second.z +
            first.y * second.w +
            first.z * second.x,
        first.w * second.z +
            first.x * second.y -
            first.y * second.x +
            first.z * second.w,
        first.w * second.w -
            first.x * second.x -
            first.y * second.y -
            first.z * second.z
    };
}

inline Quaternion QuaternionFromTo(
    const Vector3& fromDirection,
    const Vector3& toDirection)
{
    Vector3 from = NormalizeSafe(fromDirection);
    Vector3 to = NormalizeSafe(toDirection);
    float directionDot = std::clamp(Dot(from, to), -1.0f, 1.0f);

    if (directionDot >= 0.9999f) {
        return { 0.0f, 0.0f, 0.0f, 1.0f };
    }

    if (directionDot <= -0.9999f) {
        Vector3 rotationAxis =
            CrossVector(from, { 1.0f, 0.0f, 0.0f });
        if (Vector3LengthSquared(rotationAxis) <= 0.0001f) {
            rotationAxis =
                CrossVector(from, { 0.0f, 1.0f, 0.0f });
        }
        rotationAxis = NormalizeSafe(rotationAxis);
        return {
            rotationAxis.x,
            rotationAxis.y,
            rotationAxis.z,
            0.0f
        };
    }

    Vector3 rotationAxis = CrossVector(from, to);
    Quaternion rotation = {
        rotationAxis.x,
        rotationAxis.y,
        rotationAxis.z,
        1.0f + directionDot
    };
    return Normalize(rotation);
}

inline float MoveTowardFloat(
    float currentValue,
    float targetValue,
    float maximumDelta)
{
    if (currentValue < targetValue) {
        const float increasedValue =
            currentValue + maximumDelta;
        if (increasedValue > targetValue) {
            return targetValue;
        }
        return increasedValue;
    }
    if (currentValue > targetValue) {
        const float decreasedValue =
            currentValue - maximumDelta;
        if (decreasedValue < targetValue) {
            return targetValue;
        }
        return decreasedValue;
    }
    return targetValue;
}

inline bool TrySampleTriangleSurface(
    const Vector3& vertexA,
    const Vector3& vertexB,
    const Vector3& vertexC,
    float worldX,
    float worldZ,
    float& surfaceHeight,
    Vector3& surfaceNormal)
{
    const float denominator =
        (vertexB.z - vertexC.z) *
            (vertexA.x - vertexC.x) +
        (vertexC.x - vertexB.x) *
            (vertexA.z - vertexC.z);
    if (std::abs(denominator) <= 0.000001f) {
        return false;
    }

    const float weightA =
        ((vertexB.z - vertexC.z) *
             (worldX - vertexC.x) +
         (vertexC.x - vertexB.x) *
             (worldZ - vertexC.z)) /
        denominator;
    const float weightB =
        ((vertexC.z - vertexA.z) *
             (worldX - vertexC.x) +
         (vertexA.x - vertexC.x) *
             (worldZ - vertexC.z)) /
        denominator;
    const float weightC = 1.0f - weightA - weightB;
    const float tolerance = -0.0001f;
    if (weightA < tolerance ||
        weightB < tolerance ||
        weightC < tolerance) {
        return false;
    }

    surfaceHeight =
        vertexA.y * weightA +
        vertexB.y * weightB +
        vertexC.y * weightC;
    surfaceNormal =
        NormalizeSafe(
            CrossVector(
                vertexB - vertexA,
                vertexC - vertexA));
    if (surfaceNormal.y < 0.0f) {
        surfaceNormal = surfaceNormal * -1.0f;
    }
    return true;
}

inline Vector4 LerpColor(const Vector4& from, const Vector4& to, float weight)
{
    return {
        from.x + (to.x - from.x) * weight,
        from.y + (to.y - from.y) * weight,
        from.z + (to.z - from.z) * weight,
        from.w + (to.w - from.w) * weight
    };
}

inline Vector3 LerpVector3Clamped(const Vector3& from, const Vector3& to, float weight)
{
    const float k = std::clamp(weight, 0.0f, 1.0f);
    return {
        from.x + (to.x - from.x) * k,
        from.y + (to.y - from.y) * k,
        from.z + (to.z - from.z) * k
    };
}

inline Vector2 Clamp2DWithMargin(
    const Vector2& pos,
    float width,
    float height,
    float marginX,
    float marginY)
{
    return {
        std::clamp(pos.x, marginX, (std::max)(marginX, width - marginX)),
        std::clamp(pos.y, marginY, (std::max)(marginY, height - marginY))
    };
}

// 最短回転方向で2つの角度（ラジアン）を補間する。
inline float LerpAngleRadians(float from, float to, float blend)
{
    return from + std::remainder(to - from, kTwoPi) * blend;
}

// 指数減衰の補間係数を求める。
inline float ExpDecayBlend(float response, float deltaTime)
{
    return 1.0f - std::exp(-response * deltaTime);
}

// フレームレートに依存しない指数減衰で現在値を目標値へ近づける。
inline float ApproachExp(float current, float target, float response, float deltaTime)
{
    return std::lerp(current, target, ExpDecayBlend(response, deltaTime));
}

inline Vector3 ApproachExp(const Vector3& current, const Vector3& target, float response, float deltaTime)
{
    return Lerp(current, target, ExpDecayBlend(response, deltaTime));
}

// 空気抵抗（指数減衰）による移動距離積分 (1 - exp(-k * t)) / k を求める。
inline float AirDragIntegral(float dragRate, float elapsedSeconds)
{
    if (dragRate <= 0.000001f) {
        return elapsedSeconds;
    }
    return (1.0f - std::exp(-dragRate * elapsedSeconds)) / dragRate;
}

// 進行方向から右手系の直交基底 (right, up) を構築する。
inline void BuildOrthonormalBasis(const Vector3& forward, Vector3& outRight, Vector3& outUp)
{
    Vector3 normalizedForward = NormalizeSafe(forward);
    if (IsNearlyZero(normalizedForward)) {
        normalizedForward = { 0.0f, 0.0f, 1.0f };
    }
    const Vector3 referenceUp = (std::abs(normalizedForward.y) > 0.99f)
        ? Vector3 { 1.0f, 0.0f, 0.0f }
        : Vector3 { 0.0f, 1.0f, 0.0f };
    outRight = NormalizeSafe(Cross(referenceUp, normalizedForward));
    if (IsNearlyZero(outRight)) {
        outRight = { 1.0f, 0.0f, 0.0f };
    }
    outUp = NormalizeSafe(Cross(normalizedForward, outRight));
    if (IsNearlyZero(outUp)) {
        outUp = { 0.0f, 1.0f, 0.0f };
    }
}

// 方向ベクトルからローカル+Z基準のオイラー角 { pitch, yaw, 0 } を求める。
inline Vector3 DirectionToPitchYaw(const Vector3& direction)
{
    const float horizontalLength = std::hypot(direction.x, direction.z);
    return {
        -std::atan2(direction.y, horizontalLength),
        -std::atan2(direction.x, direction.z),
        0.0f
    };
}

// ピッチ角・ヨー角（ラジアン）から単位方向ベクトルを求める。
inline Vector3 PitchYawToDirection(float pitchRadians, float yawRadians)
{
    const float cosPitch = std::cos(pitchRadians);
    return {
        std::sin(yawRadians) * cosPitch,
        std::sin(pitchRadians),
        std::cos(yawRadians) * cosPitch
    };
}

// 回転を含む変換行列からオイラー角 (pitch, yaw, roll) を抽出する。
inline Vector3 ExtractEulerAngles(const Matrix4x4& matrix)
{
    const Vector3 right = Normalize(TransformDirection({ 1.0f, 0.0f, 0.0f }, matrix));
    const Vector3 up = Normalize(TransformDirection({ 0.0f, 1.0f, 0.0f }, matrix));
    const Vector3 forward = Normalize(TransformDirection({ 0.0f, 0.0f, 1.0f }, matrix));
    return {
        std::atan2(up.z, forward.z),
        std::asin(std::clamp(right.z, -1.0f, 1.0f)),
        std::atan2(-right.y, right.x)
    };
}

// 点から線分へ下ろした最近接点のパラメータ (0〜1) を求める。
inline float ClosestSegmentParameter(
    const Vector3& point, const Vector3& segmentStart, const Vector3& segmentEnd)
{
    const Vector3 segment = segmentEnd - segmentStart;
    const float lengthSquared = Vector3LengthSquared(segment);
    if (lengthSquared <= 0.000001f) {
        return 0.0f;
    }
    return std::clamp(Dot(point - segmentStart, segment) / lengthSquared, 0.0f, 1.0f);
}

// 点から線分上の最近接点を求める。
inline Vector3 ClosestPointOnSegment(
    const Vector3& point, const Vector3& segmentStart, const Vector3& segmentEnd)
{
    const float t = ClosestSegmentParameter(point, segmentStart, segmentEnd);
    return segmentStart + (segmentEnd - segmentStart) * t;
}

inline float ApproachAngleRadians(float current, float target, float maxStepRadians)
{
    const float difference = std::remainder(target - current, kTwoPi);
    const float step = (std::max)(0.0f, maxStepRadians);
    return std::remainder(current + std::clamp(difference, -step, step), kTwoPi);
}
}
