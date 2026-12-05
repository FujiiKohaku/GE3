#pragma once

#include "Engine/3D/Object3d.h"
#include <memory>
#include <vector>

class Seabirds {
public:
    void Initialize();
    void UpdateMotion(const Vector3& railPosition, const Vector3& forward,
        const Vector3& railRight, float seaHeight, float deltaTimeSeconds);
    void UpdateModels();
    void Draw() const;
    void SubmitRaytracing(DxrRenderer& renderer) const;

private:
    std::vector<std::unique_ptr<Object3d>> birds_;
    float elapsedSeconds_ = 0.0f;
};
