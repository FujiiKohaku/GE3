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

    // ゲームプレイカメラコントローラーに設定を反映する。
    void Configure(const std::vector<CameraRailPoint>& railPoints, bool isAllRangeMode,
        const GameplayCameraRuinsSettings& ruinsSettings);
    // ゲームプレイカメラコントローラーを更新する。
    void Update(Camera& camera, Camera& aimCamera, const StageRail& stageRail, const GameplayCameraFrame& frame);
    // 撃破追従を更新する。
    void UpdateDeathFollow(Camera& camera, const Vector3& playerPosition, float deltaTimeSeconds);
    // 後方のオフセットを設定する。
    void SetBackwardOffset(float offset) { backwardOffset_ = offset; }
    // 後方のオフセットを返す。
    float GetBackwardOffset() const { return backwardOffset_; }
    // 視野角Yを設定する。
    void SetFovY(float fovY);
    // カメラ地点を消去する。
    void ClearCameraPoint();
    // カメラ地点を設定する。
    void SetCameraPoint(const Vector3& position, const Vector3& target, float durationSeconds);
    // 追従を初期状態に戻す。
    void ResetFollow() { hasFollowState_ = false; }
    // 追従の初期値を設定する。
    void SeedFollow(const Vector3& position, const Vector3& target);
    // 視線前方の位置を返す。
    const Vector3& GetLookAheadPosition() const { return smoothedLookAheadPosition_; }
    // 追従の設定を返す。
    GameplayCameraFollowSettings& GetFollowSettings() { return followSettings_; }
    // 追従の設定を返す。
    const GameplayCameraFollowSettings& GetFollowSettings() const { return followSettings_; }

private:
    struct CameraPoint {
        Vector3 position;
        Vector3 target;
        float durationSeconds;
    };

    // 全方位を更新する。
    void UpdateAllRange(Camera& camera, Camera& aimCamera, const GameplayCameraFrame& frame, float backwardOffset);
    // カメラ地点を更新する。
    void UpdateCameraPoint(Camera& camera, const CameraPoint& point, float deltaTimeSeconds);
    // レールを更新する。
    void UpdateRail(Camera& camera, Camera& aimCamera, const StageRail& stageRail,
        const GameplayCameraFrame& frame, float backwardOffset);
    // 対象を追従する。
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
