#include "App/Game/Player/PlayerMovement.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Development/DevelopmentToolWindow.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/WinApp/WinApp.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr float kScreenCorrectionTolerancePixels = 0.01f;
constexpr float kProjectionDeterminantTolerance = 0.0001f;
constexpr float kProjectedAxisLengthSquaredTolerance = 0.0001f;
constexpr float kRailUpVerticalTolerance = 0.0001f;

// 中央付近の小さな入力を無視し、意図しない操舵を防ぐ。
float ApplySteeringDeadZone(float value)
{
    const float deadZone = GetPlayerSettingsConfig().movement.deadZone;
    const float magnitude = std::abs(value);
    if (magnitude <= deadZone) {
        return 0.0f;
    }
    // デッドゾーンの外側を0～1へ引き伸ばし、元の左右・上下の符号を戻す。
    return std::copysign((magnitude - deadZone) / (1.0f - deadZone), value);
}
}

// 移動を初期化する。
void PlayerMovement::InitializeMovement(const EulerTransform& transform)
{
    railBasePosition_ = transform.translate;
    railOffset_ = {};
}

// 位置を同期する。
void PlayerMovement::SynchronizePosition(const EulerTransform& transform)
{
    // 現在のオフセットを維持し、次のレール位置計算でも設定位置を再現する。
    railBasePosition_ = transform.translate - railRight_ * railOffset_.x -
        railUp_ * railOffset_.y - railForward_ * railOffset_.z;
}

// 向きを同期する。
void PlayerMovement::SynchronizeOrientation(const EulerTransform& transform)
{
    if (!IsAllRangeMode()) {
        return;
    }
    flightYaw_ = -transform.rotate.y;
    flightPitch_ = -transform.rotate.x;
    railForward_ = MathUtility::PitchYawToDirection(flightPitch_, flightYaw_);
    MathUtility::BuildOrthonormalBasis(railForward_, railRight_, railUp_);
}

// レールの位置を適用する。
void PlayerMovement::ApplyRailPosition(EulerTransform& transform)
{
    if (!IsAllRangeMode()) {
        transform.translate = CalculateRailWorldPosition(railOffset_);
    }
}

// 自動移動の速度を返す。
Vector3 PlayerMovement::GetAutomaticMovementVelocity() const
{
    return railForward_ * GetPlayerSettingsConfig().movement.cruiseSpeed;
}

// レールの座標系を設定する。
void PlayerMovement::SetRailFrame(const Vector3& railBasePosition,
    const Vector3& railRight, const Vector3& railUp, const Vector3& railForward)
{
    railBasePosition_ = railBasePosition;
    railRight_ = railRight;
    railUp_ = railUp;
    railForward_ = railForward;
}

// レール領域強制を適用する。
void PlayerMovement::ApplyRailAreaForce(const Vector3& force, float deltaTimeSeconds)
{
    const float referenceStep = GameTiming::CalculateReferenceStep(deltaTimeSeconds);
    railOffset_.x += force.x * referenceStep;
    railOffset_.y += force.y * referenceStep;
    railOffset_ = ClampRailOffsetToScreen(railOffset_);
}

// 全方位飛行モードを有効にする。
void PlayerMovement::EnableAllRangeMode(const EulerTransform& transform, float areaRadius, float minHeight, float maxHeight)
{
    flightMode_ = FlightMode::AllRange;
    flightAreaRadius_ = areaRadius;
    flightMinHeight_ = minHeight;
    flightMaxHeight_ = maxHeight;
    // 切り替え前の機体姿勢を引き継ぎ、飛行方向と直交する左右・上下の軸を作る。
    flightYaw_ = -transform.rotate.y;
    flightPitch_ = -transform.rotate.x;
    railForward_ = MathUtility::PitchYawToDirection(flightPitch_, flightYaw_);
    MathUtility::BuildOrthonormalBasis(railForward_, railRight_, railUp_);
    railOffset_ = {};
    ResetSteering();
}

// 全方位移動を更新する。
void PlayerMovement::UpdateAllRangeMove(EulerTransform& transform, Vector2 steering, float deltaTimeSeconds)
{
    UpdateFlightOrientation(steering, deltaTimeSeconds);
    UpdateFlightAreaReturn(transform, steering, deltaTimeSeconds);
    UpdateFlightHeight(transform, deltaTimeSeconds);
    UpdateFlightPosition(transform, deltaTimeSeconds);
}

// 飛行向きを更新する。
void PlayerMovement::UpdateFlightOrientation(const Vector2& steering, float deltaTimeSeconds)
{
    const auto& movement = GetPlayerSettingsConfig().movement;
    flightYaw_ += steering.x * movement.yawSpeedRadiansPerSecond * deltaTimeSeconds;
    flightPitch_ = std::clamp(
        flightPitch_ + steering.y * movement.pitchSpeed * deltaTimeSeconds, -movement.maxPitch, movement.maxPitch);
}

// 飛行範囲復帰を更新する。
void PlayerMovement::UpdateFlightAreaReturn(const EulerTransform& transform, Vector2& steering, float deltaTimeSeconds)
{
    const auto& movement = GetPlayerSettingsConfig().movement;
    // 追従カメラも範囲内に収まるよう、機体が端に達する前に内側への旋回を始める。
    const float horizontalDistance = std::sqrt(
        transform.translate.x * transform.translate.x +
        transform.translate.z * transform.translate.z);
    // 復帰開始と終了の距離に差を設け、境界付近で状態が頻繁に切り替わるのを防ぐ。
    if (horizontalDistance > flightAreaRadius_ - movement.returnStartInset) {
        flightMode_ = FlightMode::Returning;
    } else if (horizontalDistance < flightAreaRadius_ - movement.returnEndInset) {
        flightMode_ = FlightMode::AllRange;
    }
    if (IsReturningToFlightArea()) {
        // 先に加えた手動の左右旋回を取り消し、原点方向へ自動旋回させる。
        flightYaw_ -= steering.x * movement.yawSpeedRadiansPerSecond * deltaTimeSeconds;
        const float inwardYaw = std::atan2(-transform.translate.x, -transform.translate.z);
        const float yawDifference = std::remainder(
            inwardYaw - flightYaw_, 2.0f * std::numbers::pi_v<float>);
        flightYaw_ += std::clamp(yawDifference, -movement.returnYawRadiansPerSecond * deltaTimeSeconds,
            movement.returnYawRadiansPerSecond * deltaTimeSeconds);
        steering.x = std::clamp(yawDifference, -1.0f, 1.0f);
    }
    flightYaw_ = std::remainder(flightYaw_, 2.0f * std::numbers::pi_v<float>);
}

// 飛行の高さを更新する。
void PlayerMovement::UpdateFlightHeight(const EulerTransform& transform, float deltaTimeSeconds)
{
    const auto& movement = GetPlayerSettingsConfig().movement;
    // 高度の端へ向かう場合だけ、反対向きの緩やかなピッチへ近づける。
    if (transform.translate.y < flightMinHeight_ + movement.heightCorrectionBand && flightPitch_ < 0.0f) {
        flightPitch_ = MathUtility::ApproachExp(flightPitch_, movement.heightCorrectionPitchRadians,
            movement.heightCorrectionResponsePerSecond, deltaTimeSeconds);
    }
    if (transform.translate.y > flightMaxHeight_ - movement.heightCorrectionBand && flightPitch_ > 0.0f) {
        flightPitch_ = MathUtility::ApproachExp(flightPitch_, -movement.heightCorrectionPitchRadians,
            movement.heightCorrectionResponsePerSecond, deltaTimeSeconds);
    }
}

// 飛行の位置を更新する。
void PlayerMovement::UpdateFlightPosition(EulerTransform& transform, float deltaTimeSeconds)
{
    const auto& movement = GetPlayerSettingsConfig().movement;
    railForward_ = MathUtility::PitchYawToDirection(flightPitch_, flightYaw_);
    MathUtility::BuildOrthonormalBasis(railForward_, railRight_, railUp_);
    // 60FPS基準の前進量を経過秒数に換算し、フレームレートに応じて移動させる。
    transform.translate += railForward_ * (movement.cruiseSpeed * GameTiming::kReferenceFramesPerSecond * deltaTimeSeconds);
    const float distanceAfterMove = std::sqrt(
        transform.translate.x * transform.translate.x +
        transform.translate.z * transform.translate.z);
    if (distanceAfterMove > flightAreaRadius_) {
        // 自動復帰でも範囲外へ出た場合は、水平位置を円の境界へ戻す。
        const float correction = flightAreaRadius_ / distanceAfterMove;
        transform.translate.x *= correction;
        transform.translate.z *= correction;
    }
    transform.translate.y = std::clamp(
        transform.translate.y, flightMinHeight_, flightMaxHeight_);
    railBasePosition_ = transform.translate;
    transform.rotate.x = -flightPitch_;
    transform.rotate.y = -flightYaw_;
}

// マウス感度を返す。
float PlayerMovement::GetMouseSensitivity() const
{
    if (mouseSensitivity_.has_value()) {
        return *mouseSensitivity_;
    }
    return GetPlayerSettingsConfig().movement.defaultMouseSensitivity;
}

// マウス感度を設定する。
void PlayerMovement::SetMouseSensitivity(float sensitivity)
{
    const auto& movement = GetPlayerSettingsConfig().movement;
    // 極端に小さい・大きい感度にならないよう、設定値を制限する。
    mouseSensitivity_ = std::clamp(sensitivity, movement.minMouseSensitivity, movement.maxMouseSensitivity);
}

// 操舵を更新する。
void PlayerMovement::UpdateSteering(const Vector2& aimPosition, const Vector2& screenSizePixels,
    bool isAllRangeMode, float deltaTimeSeconds, bool isGamepad)
{
    const float screenWidth = screenSizePixels.x;
    const float screenHeight = screenSizePixels.y;
    if (screenWidth <= 0.0f || screenHeight <= 0.0f) {
        // 画面サイズが無効なら、ゼロ除算を避けて現在の操舵入力を維持する。
        return;
    }

    // 照準をアナログスティックとして扱い、画面中央からのずれを入力へ変換する。
    // 中央は0、右端・上端は+1、左端・下端は-1。Yは画面座標と向きが逆になる。
    float inputX = (aimPosition.x - screenWidth * 0.5f) /(screenWidth * 0.5f);
    float inputY = (screenHeight * 0.5f - aimPosition.y) /(screenHeight * 0.5f);

    // 感度を掛けて-1～1へ制限し、中央付近の微小なずれを取り除く。
    // 照準の移動速度と機体の追従を分離する。パッドは照準のずれをそのまま操舵に使う。
    float sensitivity = GetMouseSensitivity();
    if (isGamepad) { sensitivity = 1.0f; }
    inputX = std::clamp(inputX * sensitivity, -1.0f, 1.0f);
    inputY = std::clamp(inputY * sensitivity, -1.0f, 1.0f);
    // パッドのデッドゾーンはInputで適用済み。低感度でも細かな操作を残す。
    if (!isGamepad) {
        inputX = ApplySteeringDeadZone(inputX);
        inputY = ApplySteeringDeadZone(inputY);
    }

    // パッドは入力へ即時追従し、照準の移動・中央復帰にさらに遅れを重ねない。
    if (isGamepad) {
        steeringInput_ = { inputX, inputY };
        return;
    }
    // マウスのレール移動は即時追従し、全方向飛行では経過秒数から追従率を求める。
    // 全方向飛行の追従率は、フレームレートによる旋回感の差を抑えるため時間ベースにする。
    if (isAllRangeMode) {
        const float response = GetPlayerSettingsConfig().movement.mouseFlightResponsePerSecond;
        steeringInput_.x = MathUtility::ApproachExp(steeringInput_.x, inputX, response, deltaTimeSeconds);
        steeringInput_.y = MathUtility::ApproachExp(steeringInput_.y, inputY, response, deltaTimeSeconds);
    } else {
        steeringInput_ = { inputX, inputY };
    }
}

// 画面補正を計算する。
Vector2 PlayerMovement::CalculateScreenCorrection(const Vector3& railOffset) const
{
    Vector2 correction {};
    correction.x = 0.0f;
    correction.y = 0.0f;

    if (camera_ == nullptr) {
        return correction;
    }

    Vector3 playerPosition = CalculateRailWorldPosition(railOffset);
    Vector2 screenPosition = camera_->WorldToScreen(playerPosition);

    float minX = screenPosition.x;
    float maxX = screenPosition.x;
    float minY = screenPosition.y;
    float maxY = screenPosition.y;

    const auto& movement = GetPlayerSettingsConfig().movement;

    // 機体の中心だけでなく、レールの左右・上下に広がる矩形の4隅も投影する。
    Vector3 rightExtent = railRight_ * movement.boundsHalfWidth;
    Vector3 upExtent = railUp_ * movement.boundsHalfHeight;

    UpdateScreenBounds(playerPosition + rightExtent + upExtent, minX, maxX, minY, maxY);
    UpdateScreenBounds(playerPosition + rightExtent - upExtent, minX, maxX, minY, maxY);
    UpdateScreenBounds(playerPosition - rightExtent + upExtent, minX, maxX, minY, maxY);
    UpdateScreenBounds(playerPosition - rightExtent - upExtent, minX, maxX, minY, maxY);

    // 画面端の余白を除いた範囲を、機体を収める領域とする。
    const Vector2 clampMarginPixels = WinApp::GetInstance()->UiToClient({movement.clampMarginX, movement.clampMarginY});
    float leftLimit = clampMarginPixels.x;
    float rightLimit = static_cast<float>(WinApp::GetInstance()->GetClientWidth()) - clampMarginPixels.x;

    float topLimit = clampMarginPixels.y;
    float bottomLimit = static_cast<float>(WinApp::GetInstance()->GetClientHeight()) - clampMarginPixels.y;

    // はみ出した側を画面内へ戻す量を求める。まだワールド座標の移動量には変換しない。
    if (minX < leftLimit) {
        correction.x = leftLimit - minX;
    } else if (maxX > rightLimit) {
        correction.x = rightLimit - maxX;
    }

    if (minY < topLimit) {
        correction.y = topLimit - minY;
    } else if (maxY > bottomLimit) {
        correction.y = bottomLimit - maxY;
    }

    return correction;
}

// レールワールド位置を計算する。
Vector3 PlayerMovement::CalculateRailWorldPosition(const Vector3& railOffset) const
{
    // 基準位置に、レールの左右・上下・前後方向の移動量を足す。
    return railBasePosition_ + railRight_ * railOffset.x + railUp_ * railOffset.y + railForward_ * railOffset.z;
}

// レールのオフセットへの画面を許容範囲に収める。
Vector3 PlayerMovement::ClampRailOffsetToScreen(const Vector3& railOffset) const
{
    Vector3 correctedRailOffset = railOffset;
    // 先にレール上の移動範囲へ制限する。前後方向のオフセットは使わない。
    ClampRailOffsetToBounds(correctedRailOffset);

    if (camera_ == nullptr) {
        return correctedRailOffset;
    }

    // 投影による誤差を減らすため、補正を最大3回繰り返す。
    // カメラが未設定なら上の移動範囲の制限だけで終了する。
    constexpr int kCorrectionCount = 3;
    for (int correctionIndex = 0; correctionIndex < kCorrectionCount; ++correctionIndex) {
        Vector2 screenCorrection = CalculateScreenCorrection(correctedRailOffset);

        if (std::fabs(screenCorrection.x) < kScreenCorrectionTolerancePixels &&
            std::fabs(screenCorrection.y) < kScreenCorrectionTolerancePixels) {
            break;
        }

        // 左右・上下へそれぞれ1単位動かした場合の、画面上の変化量を調べる。
        Vector2 baseScreen = camera_->WorldToScreen(CalculateRailWorldPosition(correctedRailOffset));

        Vector3 rightOffset = correctedRailOffset;
        rightOffset.x += 1.0f;
        Vector2 rightScreen = camera_->WorldToScreen(CalculateRailWorldPosition(rightOffset));

        Vector3 upOffset = correctedRailOffset;
        upOffset.y += 1.0f;
        Vector2 upScreen = camera_->WorldToScreen(CalculateRailWorldPosition(upOffset));

        float rightScreenX = rightScreen.x - baseScreen.x;
        float rightScreenY = rightScreen.y - baseScreen.y;
        float upScreenX = upScreen.x - baseScreen.x;
        float upScreenY = upScreen.y - baseScreen.y;

        // 画面上の補正量を、レールの左右・上下の移動量へ変換するための行列式。
        float determinant = rightScreenX * upScreenY - rightScreenY * upScreenX;

        if (std::fabs(determinant) > kProjectionDeterminantTolerance) {
            float offsetX = (screenCorrection.x * upScreenY - screenCorrection.y * upScreenX) / determinant;
            float offsetY = (rightScreenX * screenCorrection.y - rightScreenY * screenCorrection.x) / determinant;

            correctedRailOffset.x += offsetX;
            correctedRailOffset.y += offsetY;
        } else {
            // 投影した2方向がほぼ重なる場合は、各方向への成分を使って補正する。
            float rightLengthSquared = rightScreenX * rightScreenX + rightScreenY * rightScreenY;
            if (rightLengthSquared > kProjectedAxisLengthSquaredTolerance) {
                float offsetX = (screenCorrection.x * rightScreenX + screenCorrection.y * rightScreenY) / rightLengthSquared;
                correctedRailOffset.x += offsetX;
            }

            float upLengthSquared = upScreenX * upScreenX + upScreenY * upScreenY;
            if (upLengthSquared > kProjectedAxisLengthSquaredTolerance) {
                float offsetY = (screenCorrection.x * upScreenX + screenCorrection.y * upScreenY) / upLengthSquared;
                correctedRailOffset.y += offsetY;
            }
        }

        // 画面内補正でレールの移動範囲を超えないよう、もう一度制限する。
        ClampRailOffsetToBounds(correctedRailOffset);
    }

    return correctedRailOffset;
}

// 画面境界を更新する。
void PlayerMovement::UpdateScreenBounds(const Vector3& worldPosition, float& minX, float& maxX, float& minY, float& maxY) const
{
    if (camera_ == nullptr) {
        return;
    }

    // ワールド座標を画面へ投影し、左右・上下の最小値と最大値を更新する。
    Vector2 screenPosition = camera_->WorldToScreen(worldPosition);
    minX = (std::min)(minX, screenPosition.x);
    maxX = (std::max)(maxX, screenPosition.x);
    minY = (std::min)(minY, screenPosition.y);
    maxY = (std::max)(maxY, screenPosition.y);
}

// 入力を取得した呼び出し側から、操舵の要求を受け取る。
void PlayerMovement::UpdateMovement(EulerTransform& transform, const Vector2& steering, float railResponse,
    float deltaTimeSeconds)
{
    if (IsAllRangeMode()) {
        UpdateAllRangeMove(transform, steering, deltaTimeSeconds);
    } else {
        const float railSteeringSpeed = GetPlayerSettingsConfig().movement.railSteeringSpeed;
        Vector3 nextRailOffset = railOffset_;
        nextRailOffset.x += steering.x * railSteeringSpeed * railResponse
            * GameTiming::CalculateReferenceStep(deltaTimeSeconds);
        nextRailOffset.y += steering.y * railSteeringSpeed * railResponse
            * GameTiming::CalculateReferenceStep(deltaTimeSeconds);
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
        if (DevelopmentToolWindow::GetInstance().IsAutopilotEnabled()) {
            // カメラの中心線と自機の移動平面の交点を目標にする。
            Vector2 target{};
            if (camera_) {
                const auto& view = camera_->GetViewMatrix();
                const Vector3 direction{ view.m[0][2], view.m[1][2], view.m[2][2] };
                const Vector3 origin = camera_->GetTranslate() - railBasePosition_;
                const float alignment = Dot(direction, railForward_);
                constexpr float kMinAlignment = 0.25f;
                if (alignment > kMinAlignment) {
                    const float distance = (railOffset_.z - Dot(origin, railForward_)) / alignment;
                    if (distance > 0.0f) {
                        const Vector3 center = origin + direction * distance;
                        target = { Dot(center, railRight_), Dot(center, railUp_) };
                    }
                }
            }
            const float centerRatePerSecond = GetPlayerSettingsConfig().movement.autopilotCenterRatePerSecond;
            nextRailOffset.x = MathUtility::ApproachExp(railOffset_.x, target.x, centerRatePerSecond, deltaTimeSeconds);
            nextRailOffset.y = MathUtility::ApproachExp(railOffset_.y, target.y, centerRatePerSecond, deltaTimeSeconds);
        }
#endif
        railOffset_ = ClampRailOffsetToScreen(nextRailOffset);
    }
    transform.rotate.z = 0.0f;
}

// レールのオフセットへの境界を許容範囲に収める。
void PlayerMovement::ClampRailOffsetToBounds(Vector3& offset) const
{
    const auto& movement = GetPlayerSettingsConfig().movement;
    offset.x = std::clamp(offset.x, -movement.railMoveLimitX, movement.railMoveLimitX);
    if (heightLimit_ != HeightLimit::Range) {
        offset.y = std::clamp(offset.y, -movement.railMoveLimitY, movement.railMoveLimitY);
    }
    offset.z = 0.0f;
    EnforceHeightRange(offset);
}

// 入力後と画面内補正後に、設定された最低・最高高度を維持する。
void PlayerMovement::EnforceHeightRange(Vector3& offset) const
{
    if (heightLimit_ == HeightLimit::Range) {
        const float baseHeight = railBasePosition_.y + railRight_.y * offset.x;
        offset.y = railHeightRange_.ClampOffset(offset.y, baseHeight, railUp_.y);
        return;
    }
    if (heightLimit_ == HeightLimit::Minimum && railUp_.y > kRailUpVerticalTolerance) {
        const float railMoveLimitY = GetPlayerSettingsConfig().movement.railMoveLimitY;
        const float minimumOffset = (railMinimumHeight_ - railBasePosition_.y - railRight_.y * offset.x) / railUp_.y;
        offset.y = (std::max)(offset.y, (std::min)(minimumOffset, railMoveLimitY));
    }
}
