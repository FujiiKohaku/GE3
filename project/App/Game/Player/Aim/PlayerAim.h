#pragma once
#include "Engine/math/MathStruct.h"

class Camera;
class Input;
struct Ray;

// 入力から照準の画面位置を決め、レイキャストで3Dの狙い先を更新する。
class PlayerAim {
public:
    static constexpr Vector2 kReticleSizeUi = { 128.0f, 128.0f };
    static constexpr float kDirectAimYawRadians = 0.45f;
    static constexpr float kDirectAimPitchRadians = 0.33f;

    void Initialize();
    void UpdateMouseAim();
    void ClampAimScreenPosition();
    // スティック入力で照準を更新し、機体へ渡す操舵入力を返す。
    Vector2 UpdateDirectGamepadControl(const Input& input, float deltaTimeSeconds);
    void ResetDirectGamepadAim() { directGamepadAimInput_ = {}; }
    Vector3 GetDirectGamepadAimDirection(bool isAllRangeMode, const Vector3& forward,
        const Vector3& right, const Vector3& up) const;
    void UpdateDirectGamepadAim(const Camera& activeCamera, const Vector3& playerPosition,
        bool isAllRangeMode, const Vector3& forward, const Vector3& right, const Vector3& up);
    void UpdateShotPoint(const Camera& activeCamera);

    const Vector2& GetAimScreenPosition() const { return aimScreenPosition_; }
    const Vector2& GetDirectGamepadAimInput() const { return directGamepadAimInput_; }
    float GetAimDistance() const { return aimDistance_; }
    Vector3 GetAimPoint() const { return aimPoint_; }
    Vector3 GetAimRayOrigin() const { return aimRayOrigin_; }
    Vector3 GetNearAimPoint(const Vector3& muzzlePosition) const;

private:
    void CreateAimRay(Ray& aimRay, const Camera& activeCamera) const;
    void UpdateFromRay(const Ray& aimRay);

    static constexpr Vector2 kHalfReticleSizeUi = {
        kReticleSizeUi.x * 0.5f,
        kReticleSizeUi.y * 0.5f
    };
    static constexpr float kAimConvergenceDistance = 220.0f;

    Vector2 aimScreenPosition_ {};
    Vector2 directGamepadAimInput_ {};
    float aimDistance_ = kAimConvergenceDistance;
    Vector3 aimPoint_ {};
    Vector3 aimRayOrigin_ {};
};
