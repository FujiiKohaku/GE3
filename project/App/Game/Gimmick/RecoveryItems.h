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

    // 再生中のループエフェクトを停止して破棄する。
    ~RecoveryItems();
    // RecoveryItemsを初期化する。
    void Initialize(const std::vector<Vector3>& positions);
    // RecoveryItemsを更新する。
    void Update(Player& player, float deltaTimeSeconds);
    // RecoveryItemsを描画する。
    void Draw() const;
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer) const;

private:
    struct Item {
        std::unique_ptr<Object3d> object_;
        Vector3 basePosition_ {};
        EffectHandle effectHandle_ = kInvalidEffectHandle;
        float animationTime_ = 0.0f;
        bool isCollected_ = false;
    };

    void StopAllEffects();

    std::vector<Item> items_;
};
