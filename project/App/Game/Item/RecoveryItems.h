#pragma once

#include "Engine/3D/Object3d.h"
#include "Engine/Effect/EffectManager.h"
#include <memory>
#include <vector>

class DxrRenderer;
class Player;

class RecoveryItems {
public:
    static constexpr const char* kModelPath = "Debug/Samples/AnimatedCube/AnimatedCube.gltf";

    void Initialize(const std::vector<Vector3>& positions);
    void Update(Player& player, float deltaTimeSeconds);
    void Draw() const;
    void SubmitRaytracing(DxrRenderer& renderer) const;

private:
    struct Item {
        std::unique_ptr<Object3d> object_;
        Vector3 basePosition_ {};
        EffectHandle effectHandle_ = kInvalidEffectHandle;
        float animationTime_ = 0.0f;
        bool isCollected_ = false;
    };

    std::vector<Item> items_;
};
