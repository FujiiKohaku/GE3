#pragma once
#include "Engine/3D/Object3d.h"
#include <array>
#include <memory>

class Camera;
class PlayerAnimation;

// アサルト銃口を支点に、左右の浮遊砲台の姿勢・反動・描画を管理する。
class PlayerWingPods {
public:
    void Initialize(const PlayerAnimation& animation, Camera* camera);
    void SetCamera(Camera* camera);
    void Update(const PlayerAnimation& animation, const Vector3& scale, const Vector3& aimPoint,
        float deltaTimeSeconds, bool hasFired, bool isLeftShot);
    void Draw() const;

private:
    std::array<std::unique_ptr<Object3d>, 2> pods_;
    std::array<float, 2> recoil_ {};
    float phaseRadians_ = 0.0f;
};
