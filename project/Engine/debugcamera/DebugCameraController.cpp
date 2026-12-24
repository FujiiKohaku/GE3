#include "DebugCameraController.h"
#include "Engine/input/Input.h"
#include "Engine/Time/TimeManager.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kDebugCameraMinFarClip = 3000.0f;
constexpr float kMinMoveSpeed = 1.0f;
constexpr float kMaxMoveSpeed = 1200.0f;
constexpr float kWheelZoomFactor = 1.25f;
constexpr float kWheelDeltaPerNotch = 120.0f;
constexpr float kMaxUnscaledDeltaSeconds = 0.1f;
constexpr float kShiftSpeedMultiplier = 5.0f;
constexpr float kMaxPitchRadians = 1.5f;
}

void DebugCameraController::SetTargetCamera(Camera* camera)
{
    targetCamera_ = camera;
}

void DebugCameraController::SetDebugMode(bool isDebugMode)
{
    if (isDebugMode_ == isDebugMode) return;
    if (targetCamera_ != nullptr) {
        if (isDebugMode) {
            normalFarClip_ = targetCamera_->GetFarClip();
            targetCamera_->SetFarClip((std::max)(normalFarClip_, kDebugCameraMinFarClip));
        } else {
            targetCamera_->SetFarClip(normalFarClip_);
        }
    }
    isDebugMode_ = isDebugMode;
}

void DebugCameraController::SetMoveSpeed(float speed)
{
    if (std::isfinite(speed)) {
        moveSpeed_ = std::clamp(speed, kMinMoveSpeed, kMaxMoveSpeed);
    }
}

void DebugCameraController::Update()
{
    if (targetCamera_ == nullptr) {
        return;
    }

    /* デバッグカメラのキー切替を無効化。
    if (Input::GetInstance()->IsKeyPressed(DIK_F1)) {
        if (!isToggleKeyPressed_) {
            SetDebugMode(!isDebugMode_);
            isToggleKeyPressed_ = true;
        }
    } else {
        isToggleKeyPressed_ = false;
    }
    */

    if (!isDebugMode_) {
        return;
    }

    const bool isUsingImGuiMouse =
#ifdef USE_IMGUI
        ImGui::GetIO().WantCaptureMouse;
#else
        false;
#endif
    if (!isUsingImGuiMouse) {
        const LONG wheel = Input::GetInstance()->GetMouseWheel();
        if (wheel != 0) {
            moveSpeed_ = std::clamp(
                moveSpeed_ * std::pow(kWheelZoomFactor, static_cast<float>(wheel) / kWheelDeltaPerNotch),
                kMinMoveSpeed, kMaxMoveSpeed);
        }
    }
    const float deltaTime = std::clamp(
        TimeManager::GetInstance()->GetUnscaledDeltaTime(), 0.0f, kMaxUnscaledDeltaSeconds);
    const float moveSpeed = moveSpeed_ * deltaTime *
        (Input::GetInstance()->IsKeyPressed(DIK_LSHIFT) ||
         Input::GetInstance()->IsKeyPressed(DIK_RSHIFT) ? kShiftSpeedMultiplier : 1.0f);
    const float rotateSpeed = 0.05f;
    const float mouseSensitivity = 0.001f;

    Vector3 move;
    move.x = 0.0f;
    move.y = 0.0f;
    move.z = 0.0f;

    Vector3 cameraTranslate = targetCamera_->GetTranslate();
    Vector3 cameraRotate = targetCamera_->GetRotate();

    if (Input::GetInstance()->IsKeyPressed(DIK_W)) {
        move.z += moveSpeed;
    }

    if (Input::GetInstance()->IsKeyPressed(DIK_S)) {
        move.z -= moveSpeed;
    }

    if (Input::GetInstance()->IsKeyPressed(DIK_A)) {
        move.x -= moveSpeed;
    }

    if (Input::GetInstance()->IsKeyPressed(DIK_D)) {
        move.x += moveSpeed;
    }

    if (Input::GetInstance()->IsKeyPressed(DIK_Q)) {
        move.y -= moveSpeed;
    }

    if (Input::GetInstance()->IsKeyPressed(DIK_E)) {
        move.y += moveSpeed;
    }

    if (isArrowKeyRotationEnabled_) {
        if (Input::GetInstance()->IsKeyPressed(DIK_LEFT)) {
            cameraRotate.y += rotateSpeed;
        }

        if (Input::GetInstance()->IsKeyPressed(DIK_RIGHT)) {
            cameraRotate.y -= rotateSpeed;
        }

        if (Input::GetInstance()->IsKeyPressed(DIK_UP)) {
            cameraRotate.x += rotateSpeed;
        }

        if (Input::GetInstance()->IsKeyPressed(DIK_DOWN)) {
            cameraRotate.x -= rotateSpeed;
        }
    }

    if (isUsingImGuiMouse) {
        Input::GetInstance()->ResetMouseDelta();
        return;
    }

    if (Input::GetInstance()->IsMousePressed(rotationMouseButton_)) {
        cameraRotate.y += static_cast<float>(Input::GetInstance()->GetMouseDeltaX()) * mouseSensitivity;
        cameraRotate.x -= static_cast<float>(Input::GetInstance()->GetMouseDeltaY()) * mouseSensitivity;
    }

    if (cameraRotate.x > kMaxPitchRadians) {
        cameraRotate.x = kMaxPitchRadians;
    }

    if (cameraRotate.x < -kMaxPitchRadians) {
        cameraRotate.x = -kMaxPitchRadians;
    }

    cameraTranslate.x += move.x * std::cos(cameraRotate.y) - move.z * std::sin(cameraRotate.y);
    cameraTranslate.y += move.y;
    cameraTranslate.z += move.x * std::sin(cameraRotate.y) + move.z * std::cos(cameraRotate.y);

    targetCamera_->SetTranslate(cameraTranslate);
    targetCamera_->SetRotate(cameraRotate);
}
