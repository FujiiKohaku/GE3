#pragma once

#include "App/Game/Camera/CameraRail.h"
#include <optional>

class Camera;
class StageRail;

struct GameplayCameraFrame {
    Vector3 position{};
    Vector3 forward{};
    Vector3 railRight{};
    Vector3 railUp{};
    Vector3 playerRailOffset{};
    float railDistance = 0.0f;
    float deltaTimeSeconds = 0.0f;
    float brakeReactionStrength = 0.0f;
    float brakeFovStrength = 0.0f;
    float brakeKickRemainingSeconds = 0.0f;
    bool isDebugMode = false;
    const StageRail* nextRail = nullptr;
};

struct GameplayCameraFollowSettings {
    float heightFollowFactor = 0.3f;
    float lookUpFactor = 0.595f;
};

struct GameplayCameraRuinsSettings {
    bool isEnabled = false;
    float startDistance = 0.0f;
    float endDistance = 0.0f;
};

class GameplayCameraController {
public:
    static constexpr float kRailUpwardOffset = 1.0f;
    static constexpr float kAllRangeUpwardOffset = 2.0f;
    static constexpr float kLookAheadDistance = 30.0f;
    static constexpr float kBrakeKickDurationSeconds = 0.32f;

    void Configure(const std::vector<CameraRailPoint>& railPoints, bool isAllRangeMode,
        const GameplayCameraRuinsSettings& ruinsSettings);
    void Update(Camera& camera, Camera& aimCamera, const StageRail& stageRail, const GameplayCameraFrame& frame);
    void UpdateDeathFollow(Camera& camera, const Vector3& playerPosition, float deltaTimeSeconds);
    void SetBackwardOffset(float offset) { backwardOffset_ = offset; }
    float GetBackwardOffset() const { return backwardOffset_; }
    void SetFovY(float fovY);
    void ClearCameraPoint();
    void SetCameraPoint(const Vector3& position, const Vector3& target, float durationSeconds);
    void ResetFollow() { hasFollowState_ = false; }
    void SeedFollow(const Vector3& position, const Vector3& target);
    const Vector3& GetLookAheadPosition() const { return smoothedLookAheadPosition_; }
    GameplayCameraFollowSettings& GetFollowSettings() { return followSettings_; }
    const GameplayCameraFollowSettings& GetFollowSettings() const { return followSettings_; }

private:
    struct CameraPoint {
        Vector3 position;
        Vector3 target;
        float durationSeconds;
    };

    void UpdateAllRange(Camera& camera, Camera& aimCamera, const GameplayCameraFrame& frame, float backwardOffset);
    void UpdateCameraPoint(Camera& camera, const CameraPoint& point, float deltaTimeSeconds);
    void UpdateRail(Camera& camera, Camera& aimCamera, const StageRail& stageRail,
        const GameplayCameraFrame& frame, float backwardOffset);
    void FollowTargets(const Vector3& position, const Vector3& target, float blend);

    CameraRail cameraRail_;
    GameplayCameraFollowSettings followSettings_;
    GameplayCameraRuinsSettings ruinsSettings_;
    bool isAllRangeMode_ = false;
    float backwardOffset_ = 35.0f;
    float normalFovY_ = 0.45f;
    float currentFovY_ = 0.45f;
    bool hasFollowState_ = false;
    Vector3 smoothedPosition_{};
    Vector3 smoothedLookAheadPosition_{};
    Vector3 smoothedForward_{ 0.0f, 0.0f, 1.0f };

    bool hasDeathFollowState_ = false;
    Vector3 deathFollowOffset_ {};
    Vector3 deathFollowLookTarget_ {};

    std::optional<CameraPoint> cameraPoint_;
    bool hasCameraPointStart_ = false;
    float cameraPointElapsedSeconds_ = 0.0f;
    Vector3 cameraPointStartPosition_{};
    Vector3 cameraPointStartTarget_{};
};
