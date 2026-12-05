#pragma once

#include "Engine/3D/Object3d.h"
#include <memory>
#include <vector>

class FishSchool {
public:
    void Initialize();
    void UpdateMotion(const Vector3& railPosition, const Vector3& forward,
        const Vector3& railRight, float seaHeight, float deltaTimeSeconds);
    void UpdateModels();
    void Draw() const;
    void SubmitRaytracing(DxrRenderer& renderer) const;

private:
    static constexpr float kInitialCooldownSeconds = 5.0f;

    std::vector<std::unique_ptr<Object3d>> fish_;
    float elapsedSeconds_ = 0.0f;
    float crossingSeconds_ = 0.0f;
    float cooldownSeconds_ = kInitialCooldownSeconds;
    bool isActive_ = false;
    bool isCrossingFromLeft_ = true;
};
