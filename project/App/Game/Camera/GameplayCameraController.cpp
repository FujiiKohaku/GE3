#include "GameplayCameraController.h"

#include "App/Game/Config/GameplaySettingsConfig.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Stage/StageRail.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Math/Easing.h"
#include "Engine/Math/MathUtility.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kRuinsSideEyeRightOffset = 49.0f;
constexpr float kRuinsSideEyeUpOffset = 23.0f;
constexpr float kRuinsSideEyeBackOffset = 38.0f;
constexpr float kRuinsSideTargetUpOffset = 19.0f;
constexpr float kRuinsSideTargetForwardOffset = 8.0f;
}

// ゲームプレイカメラコントローラーに設定を反映する。
void GameplayCameraController::Configure(const std::vector<CameraRailPoint>& railPoints, bool isAllRangeMode,
    const GameplayCameraRuinsSettings& ruinsSettings)
{
    cameraRail_.Configure(railPoints);
    isAllRangeMode_ = isAllRangeMode;
    ruinsSettings_ = ruinsSettings;
    hasDeathFollowState_ = false;
}

// 視野角Yを設定する。
void GameplayCameraController::SetFovY(float fovY)
{
    normalFovY_ = fovY;
    currentFovY_ = fovY;
}

// カメラ地点を消去する。
void GameplayCameraController::ClearCameraPoint()
{
    cameraPoint_.reset();
    hasCameraPointStart_ = false;
    cameraPointElapsedSeconds_ = 0.0f;
}

// カメラ地点を設定する。
void GameplayCameraController::SetCameraPoint(const Vector3& position, const Vector3& target, float durationSeconds)
{
    cameraPoint_ = CameraPoint{ position, target, durationSeconds };
    hasCameraPointStart_ = false;
    cameraPointElapsedSeconds_ = 0.0f;
}

// 追従の初期値を設定する。
void GameplayCameraController::SeedFollow(const Vector3& position, const Vector3& target)
{
    smoothedPosition_ = position;
    smoothedLookAheadPosition_ = target;
    hasFollowState_ = true;
}

// 対象を追従する。
void GameplayCameraController::FollowTargets(const Vector3& position, const Vector3& target, float blend)
{
    if (!hasFollowState_) {
        SeedFollow(position, target);
        return;
    }
    smoothedPosition_ = Lerp(smoothedPosition_, position, blend);
    smoothedLookAheadPosition_ = Lerp(smoothedLookAheadPosition_, target, blend);
}

// ゲームプレイカメラコントローラーを更新する。
void GameplayCameraController::Update(
    Camera& camera, Camera& aimCamera, const StageRail& stageRail, const GameplayCameraFrame& frame)
{
    if (isAllRangeMode_) {
        UpdateAllRange(camera, aimCamera, frame);
        return;
    }
    if (cameraPoint_ && !frame.isDebugMode) {
        UpdateCameraPoint(camera, *cameraPoint_, frame.deltaTimeSeconds);
        return;
    }
    UpdateRail(camera, aimCamera, stageRail, frame);
}

// 撃破追従を更新する。
void GameplayCameraController::UpdateDeathFollow(
    Camera& camera, const Vector3& playerPosition, float deltaTimeSeconds)
{
    const Vector3 currentCameraPosition = camera.GetTranslate();
    if (!hasDeathFollowState_) {
        hasDeathFollowState_ = true;
        deathFollowOffset_ = currentCameraPosition - playerPosition;
        deathFollowLookTarget_ = smoothedLookAheadPosition_;
    }

    const auto& cfg = GetGameplaySettingsConfig().camera;
    const float followBlend = GameTiming::CalculateFollowBlend(cfg.deathFollowRate, deltaTimeSeconds);
    const Vector3 targetCameraPosition = playerPosition + deathFollowOffset_;
    const Vector3 cameraPosition = Lerp(currentCameraPosition, targetCameraPosition, followBlend);
    deathFollowLookTarget_ = Lerp(deathFollowLookTarget_, playerPosition, followBlend);
    camera.LookAt(cameraPosition, deathFollowLookTarget_);
    camera.Update();
}

// 全方位を更新する。
void GameplayCameraController::UpdateAllRange(
    Camera& camera, Camera& aimCamera, const GameplayCameraFrame& frame)
{
    const auto& cfg = GetGameplaySettingsConfig().camera;
    currentFovY_ = MathUtility::ApproachExp(
        currentFovY_, normalFovY_, cfg.allRangeFovFollowRate, frame.deltaTimeSeconds);
    camera.SetFovY(currentFovY_);

    if (!frame.isDebugMode) {
        const Vector3 targetEye = frame.position - frame.forward * backwardOffset_ +
            Vector3{ 0.0f, kAllRangeUpwardOffset, 0.0f };
        const Vector3 targetLook = frame.position + frame.forward * cfg.allRangeLookAheadDistance;
        FollowTargets(targetEye, targetLook,
            MathUtility::ExpDecayBlend(cfg.allRangePositionFollowRate, frame.deltaTimeSeconds));
        camera.LookAt(smoothedPosition_, smoothedLookAheadPosition_);
    } else {
        ResetFollow();
    }
    camera.Update();

    aimCamera.LookAt(camera.GetTranslate(), camera.GetTranslate() + frame.forward * cfg.allRangeLookAheadDistance);
    aimCamera.SetFovY(currentFovY_);
    aimCamera.SetAspectRatio(camera.GetAspectRatio());
    aimCamera.SetFarClip(camera.GetFarClip());
    aimCamera.Update();
}

// カメラ地点を更新する。
void GameplayCameraController::UpdateCameraPoint(Camera& camera, const CameraPoint& point, float deltaTimeSeconds)
{
    if (!hasCameraPointStart_) {
        cameraPointStartPosition_ = camera.GetTranslate();
        cameraPointStartTarget_ = smoothedLookAheadPosition_;
        hasCameraPointStart_ = true;
    }
    cameraPointElapsedSeconds_ += deltaTimeSeconds;
    float durationSeconds = point.durationSeconds;
    if (durationSeconds <= 0.0f) {
        durationSeconds = 1.0f;
    }
    const float progress = (std::min)(cameraPointElapsedSeconds_ / durationSeconds, 1.0f);
    const Vector3 position = cameraPointStartPosition_ + (point.position - cameraPointStartPosition_) * progress;
    const Vector3 target = cameraPointStartTarget_ + (point.target - cameraPointStartTarget_) * progress;
    camera.LookAt(position, target);
    camera.Update();
}

// レールを更新する。
void GameplayCameraController::UpdateRail(Camera& camera, Camera& aimCamera, const StageRail& stageRail,
    const GameplayCameraFrame& frame)
{
    const auto& cfg = GetGameplaySettingsConfig().camera;
    currentFovY_ += (normalFovY_ - currentFovY_) *
        GameTiming::CalculateFollowBlend(cfg.railFovFollowRate, frame.deltaTimeSeconds);
    camera.SetFovY(currentFovY_);

    const Vector3 railCameraPosition = cameraRail_.GetBasePosition(
        frame.railDistance, frame.position, frame.railRight, frame.railUp, frame.forward);
    const float lookAheadDistance = frame.railDistance + kLookAheadDistance;
    const Vector3 lookAheadPosition = stageRail.GetPositionByDistance(lookAheadDistance);

    if (!frame.isDebugMode) {
        Vector3 cameraForward = frame.forward;
        if (hasFollowState_) {
            const Vector3 blendedForward = Lerp(smoothedForward_, frame.forward,
                GameTiming::CalculateFollowBlend(cfg.railForwardFollowRate, frame.deltaTimeSeconds));
            if (!IsNearlyZero(blendedForward)) {
                cameraForward = Normalize(blendedForward);
            }
        }
        smoothedForward_ = cameraForward;

        Vector3 targetPosition = railCameraPosition - cameraForward * backwardOffset_;
        targetPosition += frame.railUp * (kRailUpwardOffset + frame.playerRailOffset.y * followSettings_.heightFollowFactor);
        targetPosition += frame.railRight * (frame.playerRailOffset.x * cfg.horizontalFollowFactor);
        Vector3 targetLookAhead = lookAheadPosition;
        targetLookAhead += frame.railUp * (frame.playerRailOffset.y * followSettings_.lookUpFactor);
        targetLookAhead += frame.railRight * (frame.playerRailOffset.x * cfg.lookHorizontalFactor);
        FollowTargets(targetPosition, targetLookAhead,
            GameTiming::CalculateFollowBlend(cfg.railPositionFollowRate, frame.deltaTimeSeconds));

        if (ruinsSettings_.isEnabled && frame.railDistance > ruinsSettings_.startDistance &&
            frame.railDistance < ruinsSettings_.endDistance && stageRail.IsRuinsRouteActive(frame.railDistance)) {
            const float slideIn = std::clamp((frame.railDistance - ruinsSettings_.startDistance) /
                (cfg.ruinsCameraPullbackEnd - ruinsSettings_.startDistance), 0.0f, 1.0f);
            const float slideOut = std::clamp((frame.railDistance - cfg.ruinsCameraReturnStart) /
                (ruinsSettings_.endDistance - cfg.ruinsCameraReturnStart), 0.0f, 1.0f);
            const float sideBlend = Easing::SmoothStep(slideIn) * (1.0f - Easing::SmoothStep(slideOut));
            // ループ中の機体を追い回さず、軌道全体を見せる。
            const Vector3 sideEye = frame.position + frame.railRight * kRuinsSideEyeRightOffset +
                frame.railUp * kRuinsSideEyeUpOffset - frame.forward * kRuinsSideEyeBackOffset;
            const Vector3 sideTarget = frame.position + frame.railUp * kRuinsSideTargetUpOffset +
                frame.forward * kRuinsSideTargetForwardOffset;
            camera.SetFovY(std::lerp(currentFovY_, cfg.ruinsEntryFovYRadians, sideBlend));
            camera.LookAt(Lerp(smoothedPosition_, sideEye, sideBlend),
                Lerp(smoothedLookAheadPosition_, sideTarget, sideBlend));
        } else {
            camera.LookAt(smoothedPosition_, smoothedLookAheadPosition_);
        }
    } else {
        ResetFollow();
    }
    camera.Update();

    Vector3 aimPosition = railCameraPosition - frame.forward * backwardOffset_;
    aimPosition.y += kRailUpwardOffset;
    aimCamera.LookAt(aimPosition, lookAheadPosition);
    aimCamera.SetFovY(currentFovY_);
    aimCamera.SetAspectRatio(camera.GetAspectRatio());
    aimCamera.SetNearClip(camera.GetNearClip());
    aimCamera.SetFarClip(camera.GetFarClip());
    aimCamera.Update();
}
