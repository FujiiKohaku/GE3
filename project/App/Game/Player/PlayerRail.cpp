#include "App/Game/Player/PlayerRail.h"
#include "App/Game/Player/PlayerMovement.h"
#include "App/Game/Player/PlayerInput.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "App/Game/Stage/StageRail.h"
#include "Engine/Input/Input.h"
#include "Engine/Winapp/WinApp.h"
#include <cassert>
#include <cmath>

StageRailPose PlayerRail::GetPose(float distance) const
{
    return GetStageRail().GetPose(distance);
}

// ステージのレールを返す。
const StageRail& PlayerRail::GetStageRail() const
{
    assert(stageRail_ != nullptr);
    return *stageRail_;
}

// ステージのレールフレームを適用する。
void PlayerRail::ApplyStageRailFrame(const StageRailPose& pose, float distance)
{
    if (!movement_.IsAllRangeMode()) {
        movement_.SetRailHeightRange(GetStageRail().GetHeightRange(distance, pose.position.y));
    }
    movement_.SetRailFrame(pose.position, pose.right, pose.up, pose.forward);
}

// レールの高さ範囲を更新する。
void PlayerRail::UpdateRailHeightRange(float distance)
{
    const StageRail& stageRail = GetStageRail();
    movement_.SetRailHeightRange(stageRail.GetHeightRange(distance, stageRail.GetPositionByDistance(distance).y));
}

// レールの座標系を最新の状態にする。
StageRailPose PlayerRail::RefreshRailFrame(float distance)
{
    const StageRailPose pose = GetStageRail().GetPose(distance);
    ApplyStageRailFrame(pose, distance);
    return pose;
}

std::optional<Vector3> PlayerRail::CalculateRotation(const Vector3& forward,
    const PlayerInput& controls, const Vector2& directAim) const
{
    if (forward.x == 0.0f && forward.y == 0.0f && forward.z == 0.0f) {
        return std::nullopt;
    }
    const float horizontalLength = std::sqrt(forward.x * forward.x + forward.z * forward.z);
    Vector3 playerRotate {};
    playerRotate.x = -std::atan2(forward.y, horizontalLength);
    playerRotate.y = -std::atan2(forward.x, forward.z);
    playerRotate.z = 0.0f;

    if (controls.GetControlMode() == PlayerInput::ControlMode::Controller || Input::GetInstance()->IsUsingGamepad()) {
        const float screenWidth = static_cast<float>(
            WinApp::GetInstance()->GetClientWidth());
        const float screenHeight = static_cast<float>(
            WinApp::GetInstance()->GetClientHeight());
        if (screenWidth > 0.0f && screenHeight > 0.0f) {
            // 照準へ機首を向け、左右移動によるバンクは加えない。
            const auto& config = GetPlayerSettingsConfig();
            if (controls.IsUsingDirectGamepadControl()) {
                playerRotate.y -= directAim.x * config.aim.directAimYawRadians;
                playerRotate.x += directAim.y * config.aim.directAimPitchRadians;
            } else {
                const Vector2& steering = movement_.GetSteeringInput();
                playerRotate.y -= steering.x * config.visual.maxAimYaw;
                playerRotate.x += steering.y * config.visual.maxAimPitch;
            }
        }
    }
    return playerRotate;
}

Vector3 PlayerRail::CalculatePosition(const Vector3& railBasePosition, const Vector3& railRight,
    const Vector3& railUp) const
{
    // レール基準位置に、操作による左右・上下の移動量を足す。
    const Vector3& railOffset = movement_.GetRailOffset();
    Vector3 playerPosition = railBasePosition;
    playerPosition += railRight * railOffset.x;
    playerPosition += railUp * railOffset.y;
    return playerPosition;
}
