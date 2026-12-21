#pragma once
#include "Engine/math/MathStruct.h"
#include <optional>

class PlayerInput;
class PlayerMovement;
class StageRail;
struct StageRailPose;

// ステージのレールと操舵から、機体に適用する姿勢と位置を求める。
class PlayerRail {
public:
    explicit PlayerRail(PlayerMovement& movement) : movement_(movement) {}
    void SetStageRail(const StageRail& stageRail) { stageRail_ = &stageRail; }
    StageRailPose GetPose(float distance) const;
    void ApplyStageRailFrame(const StageRailPose& pose, float distance);
    void UpdateRailHeightRange(float distance);
    StageRailPose RefreshRailFrame(float distance);
    std::optional<Vector3> CalculateRotation(const Vector3& forward,
        const PlayerInput& controls, const Vector2& directAim) const;
    Vector3 CalculatePosition(const Vector3& railBasePosition, const Vector3& railRight,
        const Vector3& railUp) const;

private:
    const StageRail& GetStageRail() const;
    PlayerMovement& movement_;
    const StageRail* stageRail_ = nullptr;
};
