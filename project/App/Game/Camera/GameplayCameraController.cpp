#include "GameplayCameraController.h"

#include "App/Game/Common/GameTiming.h"
#include "App/Game/Stage/StageRail.h"
#include "Engine/Camera/Camera.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kBrakeFovReduction = 0.07f;
constexpr float kRailFovFollowRate = 0.1f;
constexpr float kRailPositionFollowRate = 0.2f;
constexpr float kRailForwardFollowRate = 0.2f;
constexpr float kHorizontalFollowFactor = 0.2f;
constexpr float kLookHorizontalFactor = 0.35f;
constexpr float kAllRangeFovFollowRate = 8.0f;
constexpr float kAllRangePositionFollowRate = 9.0f;
constexpr float kAllRangeLookAheadDistance = 60.0f;
constexpr float kDeathFollowRate = 0.15f;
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
    // 制動開始時に強く寄り、その後は滑らかに元の距離へ戻す。
    constexpr float kBrakeDistanceReduction = 0.16f;
    constexpr float kBrakeKickReduction = 0.18f;
    const float brakeKickProgress = 1.0f - frame.brakeKickRemainingSeconds / kBrakeKickDurationSeconds;
    const float brakeKickRemainingRatio = 1.0f - std::clamp(brakeKickProgress, 0.0f, 1.0f);
    float brakeKickStrength = brakeKickRemainingRatio * brakeKickRemainingRatio * brakeKickRemainingRatio;
    if (frame.isDebugMode) {
        brakeKickStrength = 0.0f;
    }
    const float backwardOffset = backwardOffset_ *
        (1.0f - kBrakeDistanceReduction * frame.brakeReactionStrength - kBrakeKickReduction * brakeKickStrength);

    if (isAllRangeMode_) {
        UpdateAllRange(camera, aimCamera, frame, backwardOffset);
        return;
    }
    if (cameraPoint_ && !frame.isDebugMode) {
        UpdateCameraPoint(camera, *cameraPoint_, frame.deltaTimeSeconds);
        return;
    }
    UpdateRail(camera, aimCamera, stageRail, frame, backwardOffset);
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

    const float followBlend = GameTiming::CalculateFollowBlend(kDeathFollowRate, deltaTimeSeconds);
    const Vector3 targetCameraPosition = playerPosition + deathFollowOffset_;
    const Vector3 cameraPosition = Lerp(currentCameraPosition, targetCameraPosition, followBlend);
    deathFollowLookTarget_ = Lerp(deathFollowLookTarget_, playerPosition, followBlend);
    camera.LookAt(cameraPosition, deathFollowLookTarget_);
    camera.Update();
}

// 全方位を更新する。
void GameplayCameraController::UpdateAllRange(
    Camera& camera, Camera& aimCamera, const GameplayCameraFrame& frame, float backwardOffset)
{
    currentFovY_ += (normalFovY_ - currentFovY_) *
        (1.0f - std::exp(-kAllRangeFovFollowRate * frame.deltaTimeSeconds));
    const float renderFovY = currentFovY_ * (1.0f - kBrakeFovReduction * frame.brakeFovStrength);
    camera.SetFovY(renderFovY);

    if (!frame.isDebugMode) {
        const Vector3 targetEye = frame.position - frame.forward * backwardOffset +
            Vector3{ 0.0f, kAllRangeUpwardOffset, 0.0f };
        const Vector3 targetLook = frame.position + frame.forward * kAllRangeLookAheadDistance;
        FollowTargets(targetEye, targetLook, 1.0f - std::exp(-kAllRangePositionFollowRate * frame.deltaTimeSeconds));
        camera.LookAt(smoothedPosition_, smoothedLookAheadPosition_);
    } else {
        ResetFollow();
    }
    camera.Update();

    aimCamera.LookAt(camera.GetTranslate(), camera.GetTranslate() + frame.forward * kAllRangeLookAheadDistance);
    aimCamera.SetFovY(renderFovY);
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
    const GameplayCameraFrame& frame, float backwardOffset)
{
    currentFovY_ += (normalFovY_ - currentFovY_) *
        GameTiming::CalculateFollowBlend(kRailFovFollowRate, frame.deltaTimeSeconds);
    const float renderFovY = currentFovY_ * (1.0f - kBrakeFovReduction * frame.brakeFovStrength);
    camera.SetFovY(renderFovY);

    const Vector3 railCameraPosition = cameraRail_.GetBasePosition(
        frame.railDistance, frame.position, frame.railRight, frame.railUp, frame.forward);
    const float lookAheadDistance = frame.railDistance + kLookAheadDistance;
    const float distancePastRailEnd = lookAheadDistance - stageRail.GetTotalLength();
    // 自機が出口を通る前から、先読みだけを次のレールへつなぐ。
    const Vector3 lookAheadPosition = frame.nextRail && distancePastRailEnd > 0.0f
        ? frame.nextRail->GetPositionByDistance(distancePastRailEnd)
        : stageRail.GetPositionByDistance(lookAheadDistance);

    if (!frame.isDebugMode) {
        Vector3 cameraForward = frame.forward;
        if (hasFollowState_) {
            const Vector3 blendedForward = Lerp(smoothedForward_, frame.forward,
                GameTiming::CalculateFollowBlend(kRailForwardFollowRate, frame.deltaTimeSeconds));
            if (!IsNearlyZero(blendedForward)) {
                cameraForward = Normalize(blendedForward);
            }
        }
        smoothedForward_ = cameraForward;

        Vector3 targetPosition = railCameraPosition - cameraForward * backwardOffset;
        targetPosition += frame.railUp * (kRailUpwardOffset + frame.playerRailOffset.y * followSettings_.heightFollowFactor);
        targetPosition += frame.railRight * (frame.playerRailOffset.x * kHorizontalFollowFactor);
        Vector3 targetLookAhead = lookAheadPosition;
        targetLookAhead += frame.railUp * (frame.playerRailOffset.y * followSettings_.lookUpFactor);
        targetLookAhead += frame.railRight * (frame.playerRailOffset.x * kLookHorizontalFactor);
        FollowTargets(targetPosition, targetLookAhead,
            GameTiming::CalculateFollowBlend(kRailPositionFollowRate, frame.deltaTimeSeconds));

        if (ruinsSettings_.isEnabled && frame.railDistance > ruinsSettings_.startDistance &&
            frame.railDistance < ruinsSettings_.endDistance && stageRail.IsRuinsRouteActive(frame.railDistance)) {
            constexpr float kCameraPullbackEnd = 6080.0f;
            constexpr float kCameraReturnStart = 6148.0f;
            const float slideIn = std::clamp((frame.railDistance - ruinsSettings_.startDistance) /
                (kCameraPullbackEnd - ruinsSettings_.startDistance), 0.0f, 1.0f);
            const float slideOut = std::clamp((frame.railDistance - kCameraReturnStart) /
                (ruinsSettings_.endDistance - kCameraReturnStart), 0.0f, 1.0f);
            const float sideBlend = slideIn * slideIn * (3.0f - 2.0f * slideIn) *
                (1.0f - slideOut * slideOut * (3.0f - 2.0f * slideOut));
            // ループ中の機体を追い回さず、軌道全体を見せる。
            const Vector3 sideEye = frame.position + frame.railRight * 49.0f +
                frame.railUp * 23.0f - frame.forward * 38.0f;
            const Vector3 sideTarget = frame.position + frame.railUp * 19.0f + frame.forward * 8.0f;
            constexpr float kRuinsEntryFovYRadians = 0.76f;
            camera.SetFovY(std::lerp(renderFovY, kRuinsEntryFovYRadians, sideBlend));
            camera.LookAt(Lerp(smoothedPosition_, sideEye, sideBlend),
                Lerp(smoothedLookAheadPosition_, sideTarget, sideBlend));
        } else {
            camera.LookAt(smoothedPosition_, smoothedLookAheadPosition_);
        }
    } else {
        ResetFollow();
    }
    camera.Update();

    Vector3 aimPosition = railCameraPosition - frame.forward * backwardOffset;
    aimPosition.y += kRailUpwardOffset;
    aimCamera.LookAt(aimPosition, lookAheadPosition);
    aimCamera.SetFovY(renderFovY);
    aimCamera.SetAspectRatio(camera.GetAspectRatio());
    aimCamera.SetNearClip(camera.GetNearClip());
    aimCamera.SetFarClip(camera.GetFarClip());
    aimCamera.Update();
}
