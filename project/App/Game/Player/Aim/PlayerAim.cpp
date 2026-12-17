#include "App/Game/Player/Aim/PlayerAim.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/Camera/Camera.h"
#include "Engine/CollisionManager/CollisionManager.h"
#include "Engine/Development/DevelopmentToolWindow.h"
#include "Engine/Input/Input.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/math/MatrixMath.h"
#include <algorithm>
#include <cmath>
#include <numbers>

void PlayerAim::AdjustGamepadAimSensitivity(float amount)
{
    const auto& aim = GetPlayerSettingsConfig().aim;
    if (std::isfinite(amount)) {
        gamepadAimSensitivity_ = std::clamp(gamepadAimSensitivity_ + amount,
            aim.minGamepadAimSensitivity, aim.maxGamepadAimSensitivity);
    }
}

//、同じスティック入力から操舵と照準方向を作る。
Vector2 PlayerAim::UpdateDirectGamepadControl(const Input& input, float deltaTimeSeconds)
{
    const auto& aim = GetPlayerSettingsConfig().aim;
    Vector2 steering { input.GetGamepadLeftStickX(), input.GetGamepadLeftStickY() };


    //上下操作を反転する設定がONならスティックのYを反転させる。
    if (input.IsGamepadPitchInverted())
    { steering.y = -steering.y; }

    //スティックをどれだけ倒しているかを計算
    const float magnitude = std::sqrt(steering.x * steering.x + steering.y * steering.y);
    //少し倒したときの入力を弱めて、細かく操作しやすくしている
    const float response = aim.minStickResponse +
        (1.0f - aim.minStickResponse) * (std::min)(magnitude, 1.0f);
    //倍率をかけて方向をそのままにしたまま傾きの数値を調整している。
    steering.x *= response;
    steering.y *= response;
    // 中立ではすぐに正面へ戻り始め、指定した時間で照準のずれを半分にする。
    float aimSpeedPerSecond = aim.directAimFollowSpeedPerSecond;
    if (magnitude == 0.0f) {
        aimSpeedPerSecond = aim.directAimReturnSpeedPerSecond;
    }

    //FPSに依存せず指定した速さで目標に近づくためにやっている計算
    const float followRate = 1.0f - std::exp(-aimSpeedPerSecond * (std::max)(0.0f, deltaTimeSeconds));
    const float sensitivity = GetGamepadAimSensitivity();

    //感度を-1.0から1.0の値でクランプする
    //感度が高い場合はsteeringの数値が低くてもすぐ反応する。例: steering 0.2* 感度2倍 =0.4
    const Vector2 targetAimInput {
        std::clamp(steering.x * sensitivity, -1.0f, 1.0f),
        std::clamp(steering.y * sensitivity, -1.0f, 1.0f)
    };


    // 3D空間の狙い先を求めるため、照準入力を滑らかに更新する。
    directGamepadAimInput_.x += (targetAimInput.x - directGamepadAimInput_.x) * followRate;
    directGamepadAimInput_.y += (targetAimInput.y - directGamepadAimInput_.y) * followRate;
    return steering;
}



// 機体の進行方向とレールの左右・上下方向から、3D空間で狙う方向を求める。
Vector3 PlayerAim::GetDirectGamepadAimDirection(bool isAllRangeMode, const Vector3& forward, const Vector3& right, const Vector3& up) const
{
    //全飛行モードだったら機体の進行方向をそのまま狙う方向にする
    if (isAllRangeMode)
    { return forward; }
    const auto& aim = GetPlayerSettingsConfig().aim;
    const float yawRadians = directGamepadAimInput_.x * aim.directAimYawRadians;
    const float pitchRadians = directGamepadAimInput_.y * aim.directAimPitchRadians;
    return Normalize(forward + right * std::tan(yawRadians) + up * std::tan(pitchRadians));
}

// カメラ確定後、照準を画面に投影して3Dの狙い先を更新する。
void PlayerAim::UpdateDirectGamepadAim(const Camera& activeCamera,
    const Vector3& playerPosition, bool isAllRangeMode, const Vector3& forward,
    const Vector3& right, const Vector3& up)
{
    const auto& aim = GetPlayerSettingsConfig().aim;
    const Vector3 forwardPoint = playerPosition +
        GetDirectGamepadAimDirection(isAllRangeMode, forward, right, up) * aim.aimConvergenceDistance;
    aimScreenPosition_ = activeCamera.WorldToScreen(forwardPoint);
    ClampAimScreenPosition();
    UpdateShotPoint(activeCamera);
}

// 銃口から遠方の照準へ向かう射線上に、近距離表示用の点を置く。
Vector3 PlayerAim::GetNearAimPoint(const Vector3& muzzlePosition) const
{
    const auto& aim = GetPlayerSettingsConfig().aim;
    constexpr float kMinAimDistance = 0.0001f;
    const Vector3 aimOffset = aimPoint_ - muzzlePosition;
    const float aimDistance = Vector3Length(aimOffset);
    if (aimDistance <= kMinAimDistance) { return muzzlePosition; }
    const float nearDistance = (std::min)(aim.nearAimDistance, aimDistance * aim.nearAimMaxDistanceRatio);
    return muzzlePosition + aimOffset * (nearDistance / aimDistance);
}

// レティクルを画面中央に置き、射撃先の計算結果を初期化する。
void PlayerAim::Initialize()
{
    const auto& aim = GetPlayerSettingsConfig().aim;
    aimScreenPosition_.x = static_cast<float>(WinApp::GetInstance()->GetClientWidth()) / 2.0f;
    aimScreenPosition_.y = static_cast<float>(WinApp::GetInstance()->GetClientHeight()) / 2.0f;
    aimDistance_ = aim.aimConvergenceDistance;
    aimPoint_ = {};
    aimRayOrigin_ = {};
}
// 照準画像がはみ出さないよう、画面端から半分のサイズだけ内側に制限する。
void PlayerAim::ClampAimScreenPosition()
{
    const Vector2 halfAimSizePixels = WinApp::GetInstance()->UiToClient(GetPlayerSettingsConfig().aim.halfReticleSizeUi);

    //画面の左側から照準が出ないようにする
    if (aimScreenPosition_.x < halfAimSizePixels.x) {
        aimScreenPosition_.x = halfAimSizePixels.x;
    }
    //画面の右側から照準が出ないようにする
    if (aimScreenPosition_.x > static_cast<float>(WinApp::GetInstance()->GetClientWidth()) - halfAimSizePixels.x) {
        aimScreenPosition_.x = static_cast<float>(WinApp::GetInstance()->GetClientWidth()) - halfAimSizePixels.x;
    }
    //画面の上側から照準が出ないようにする
    if (aimScreenPosition_.y < halfAimSizePixels.y) {
        aimScreenPosition_.y = halfAimSizePixels.y;
    }
    //画面の下側から照準が出ないようにする
    if (aimScreenPosition_.y > static_cast<float>(WinApp::GetInstance()->GetClientHeight()) - halfAimSizePixels.y) {
        aimScreenPosition_.y = static_cast<float>(WinApp::GetInstance()->GetClientHeight()) - halfAimSizePixels.y;
    }
}

// デスクトップ上のマウス位置を、ゲームの描画領域の左上が原点の座標に変換する。
void PlayerAim::UpdateMouseAim()
{
    const auto* winApp = WinApp::GetInstance();
    const float clientWidth = static_cast<float>(winApp->GetClientWidth());
    const float clientHeight = static_cast<float>(winApp->GetClientHeight());
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    const auto& devTool = DevelopmentToolWindow::GetInstance();
    if (devTool.IsAutopilotEnabled()) {
        // 自動操縦ON時：画面中央付近を緩やかな8の字で安定飛行させる。
        const float t = static_cast<float>(TimeManager::GetInstance()->GetTotalTime());
        aimScreenPosition_ = {
            clientWidth * 0.5f + std::sin(t * 1.1f) * 90.0f,
            clientHeight * 0.5f + std::sin(t * 0.7f) * 45.0f
        };
        return;
    }
    if (devTool.ShouldBlockGameMouseInput()) {
        // 開発ウィンドウ操作中やカーソルが画面外のときは中央デッドゾーンへ戻し、右上への暴走を防ぐ。
        aimScreenPosition_ = { clientWidth * 0.5f, clientHeight * 0.5f };
        return;
    }
#endif
    const HWND windowHandle = winApp->GetHwnd();
    POINT mousePosition = {};
    GetCursorPos(&mousePosition);
    ScreenToClient(windowHandle, &mousePosition);
    aimScreenPosition_ = { static_cast<float>(mousePosition.x), static_cast<float>(mousePosition.y) };
}

// 画面上の照準を通って奥へ伸びるレイを作り、引数のaimRayに結果を書き込む。
// 簡単に言うと判定に使う目に見えない線を作成する関数
void PlayerAim::CreateAimRay(Ray& aimRay, const Camera& activeCamera) const
{
    // 現在の照準位置を取得する
    const float aimScreenX = aimScreenPosition_.x;
    const float aimScreenY = aimScreenPosition_.y;

    // 画面の幅と高さを取得する
    float screenWidth = static_cast<float>(WinApp::GetInstance()->GetClientWidth());
    float screenHeight = static_cast<float>(WinApp::GetInstance()->GetClientHeight());

    // ピクセル座標をNDCへ変換する。画面中央は(0, 0)、左上は(-1, 1)。
    // 画面座標は下向きが正なので、Yを反転する。
    float ndcX = (2.0f * aimScreenX / screenWidth) - 1.0f;
    float ndcY = 1.0f - (2.0f * aimScreenY / screenHeight);

    // 描画時の座標変換を逆にたどるため、投影行列とビュー行列の逆行列を用意する。
    Matrix4x4 inverseProjection = MatrixMath::Inverse(activeCamera.GetProjectionMatrix());
    Matrix4x4 inverseView = MatrixMath::Inverse(activeCamera.GetViewMatrix());

    // 同じ照準位置のニア面とファー面に点を置く。Zの0と1はNDCの奥行き。
    Vector3 nearPoint = { ndcX, ndcY, 0.0f };
    Vector3 farPoint = { ndcX, ndcY, 1.0f };

    // 逆投影で、NDCからカメラ基準の3D座標へ戻す。
    nearPoint = MatrixMath::Transform(nearPoint, inverseProjection);
    farPoint = MatrixMath::Transform(farPoint, inverseProjection);

    // 逆ビュー変換で、カメラ基準の座標からワールド座標へ戻す。
    nearPoint = MatrixMath::Transform(nearPoint, inverseView);
    farPoint = MatrixMath::Transform(farPoint, inverseView);

    // ニア面の点を始点にする。方向は手前から奥へ向け、長さを1に揃える。
    aimRay.origin = nearPoint;
    aimRay.direction = Normalize(farPoint - nearPoint);
}
// からのレイを更新する。
void PlayerAim::UpdateFromRay(const Ray& aimRay)
{

    // 何も当たらなければ基準距離を使い、当たれば命中点までの距離を使う。
    float targetDistance = GetPlayerSettingsConfig().aim.aimConvergenceDistance;
    RaycastHit hit{};
    if (CollisionManager::GetInstance()->Raycast(aimRay, hit)) {
        targetDistance = hit.distance;
    }

    aimDistance_ = targetDistance;
    aimRayOrigin_ = aimRay.origin;
    aimPoint_ = aimRay.origin + aimRay.direction * aimDistance_;
}
// 照準方向で最も近くに当たる対象までの距離と狙い先を更新する。
void PlayerAim::UpdateShotPoint(const Camera& activeCamera)
{
    Ray aimRay {};
    CreateAimRay(aimRay, activeCamera);
    UpdateFromRay(aimRay);
}
