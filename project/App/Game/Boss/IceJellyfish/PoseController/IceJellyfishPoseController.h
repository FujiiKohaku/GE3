#pragma once
#include "Engine/Math/MathStruct.h"
#include <array>
#include <cstddef>

class IceJellyfish;

// 共通の揺れと追従を保持し、Battleの攻撃姿勢をモデルへ反映する。
class IceJellyfishPoseController final {
public:
    static constexpr size_t kTentacleCount = 6;
    static constexpr size_t kSegmentsPerTentacle = 7;
    struct CollisionTransforms {
        Matrix4x4 core;
        std::array<std::array<Matrix4x4, kSegmentsPerTentacle>, kTentacleCount> tentacles;
    };

    // 傘アニメーションパラメーターを返す。
    static Vector4 GetBellAnimationParameters(float time);
    // アイスジェリーフィッシュ姿勢コントローラーを初期状態に戻す。
    void Reset();
    // 攻撃の姿勢と揺れを反映して、頭や触手の位置・回転・大きさを更新する。
    void Update(IceJellyfish& boss, float deltaTimeSeconds, CollisionTransforms& collisionTransforms);

private:
    // 氷柱の出現状態を、表示位置と大きさへ反映する。
    void UpdateIcePillarModelTransforms(IceJellyfish& boss);
    std::array<float, kTentacleCount> tentacleWavePhase_ {};
    std::array<float, kTentacleCount> tentacleWaveSpeed_ {};
    std::array<float, kTentacleCount> tentacleWaveAmplitude_ {};
    std::array<std::array<Vector3, kSegmentsPerTentacle>, kTentacleCount> softDirections_ {};
    float softPoseTime_ = 0.0f;
    bool softPoseInitialized_ = false;

};
