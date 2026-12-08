#pragma once

#include "App/Game/Stage/RailHeightRange.h"
#include "Engine/math/MathStruct.h"

class Camera;

// 操舵・飛行・レール上の自機位置を管理する。PlayerとStateには依存しない。
class PlayerMovement {
public:
    // カメラを設定する。
    void SetCamera(const Camera* camera) { camera_ = camera; }
    // レールのオフセットを返す。
    const Vector3& GetRailOffset() const { return railOffset_; }
    // レール基準位置を返す。
    const Vector3& GetRailBasePosition() const { return railBasePosition_; }
    // 飛行前方を返す。
    const Vector3& GetFlightForward() const { return railForward_; }
    // レール右を返す。
    const Vector3& GetRailRight() const { return railRight_; }
    // レール上を返す。
    const Vector3& GetRailUp() const { return railUp_; }
    // 全方位飛行モードの状態かを返す。
    bool IsAllRangeMode() const { return isAllRangeMode_; }
    // 飛行範囲へ戻る処理が進行中かを返す。
    bool IsReturningToFlightArea() const { return isReturningToFlightArea_; }
    // 前方の速度倍率を返す。
    float GetForwardSpeedMultiplier() const { return velocity_.z / kNormalMaxSpeed; }
    // マウス感度を返す。
    float GetMouseSensitivity() const { return mouseSensitivity_; }
    // 操舵入力を返す。
    const Vector2& GetSteeringInput() const { return steeringInput_; }
    // 操舵入力を設定する。
    void SetSteeringInput(const Vector2& steering) { steeringInput_ = steering; }
    // ワールド速度を返す。
    Vector3 GetWorldVelocity() const { return railForward_ * velocity_.z; }
    // レール最小高さを設定する。
    void SetRailMinimumHeight(float height) { railMinimumHeight_ = height; hasRailMinimumHeight_ = true; hasRailHeightRange_ = false; }
    // レールの高さ範囲を設定する。
    void SetRailHeightRange(const RailHeightRange& range) { railHeightRange_ = range; hasRailHeightRange_ = true; }
    // 操舵を初期状態に戻す。
    void ResetSteering() { steeringInput_ = {}; }
    // 入力を取得した呼び出し側から、操舵の要求を受け取る。
    void UpdateMovement(EulerTransform& transform, const Vector2& steering, float railResponse,
        float deltaTimeSeconds);
    // 移動を初期化する。
    void InitializeMovement(const EulerTransform& transform);
    // 位置を同期する。
    void SynchronizePosition(const EulerTransform& transform);
    // 向きを同期する。
    void SynchronizeOrientation(const EulerTransform& transform);
    // レールの位置を適用する。
    void ApplyRailPosition(EulerTransform& transform);
    // 自動移動の速度を返す。
    Vector3 GetAutomaticMovementVelocity() const;
    // レールの座標系を設定する。
    void SetRailFrame(const Vector3& railBasePosition,
        const Vector3& railRight, const Vector3& railUp, const Vector3& railForward);
    // レール領域強制を適用する。
    void ApplyRailAreaForce(const Vector3& force, float deltaTimeSeconds);
    // ブレーキを更新する。
    void UpdateBrake(bool isBraking);
    // 全方位飛行モードを有効にする。
    void EnableAllRangeMode(const EulerTransform& transform, float areaRadius, float minHeight, float maxHeight);
    // マウス感度を設定する。
    void SetMouseSensitivity(float sensitivity);
    // 操舵を更新する。
    void UpdateSteering(const Vector2& aimPosition, const Vector2& screenSizePixels,
        bool isAllRangeMode, float deltaTimeSeconds, bool isGamepad);
    // レールワールド位置を計算する。
    Vector3 CalculateRailWorldPosition(const Vector3& railOffset) const;
    // レールのオフセットへの画面を許容範囲に収める。
    Vector3 ClampRailOffsetToScreen(const Vector3& railOffset) const;

private:
    static constexpr float kRailSteeringSpeed = 0.2f;
    // 全方位移動を更新する。
    void UpdateAllRangeMove(EulerTransform& transform, Vector2 steering, float deltaTimeSeconds);
    // 飛行向きを更新する。
    void UpdateFlightOrientation(const Vector2& steering, float deltaTimeSeconds);
    // 飛行範囲復帰を更新する。
    void UpdateFlightAreaReturn(const EulerTransform& transform, Vector2& steering, float deltaTimeSeconds);
    // 飛行の高さを更新する。
    void UpdateFlightHeight(const EulerTransform& transform, float deltaTimeSeconds);
    // 飛行の位置を更新する。
    void UpdateFlightPosition(EulerTransform& transform, float deltaTimeSeconds);
    // 画面補正を計算する。
    Vector2 CalculateScreenCorrection(const Vector3& railOffset) const;
    // 画面境界を更新する。
    void UpdateScreenBounds(const Vector3& worldPosition, float& minX, float& maxX, float& minY, float& maxY) const;
    // レールのオフセットへの境界を許容範囲に収める。
    void ClampRailOffsetToBounds(Vector3& offset) const;
    // 入力後と画面内補正後に、設定された最低・最高高度を維持する。
    void EnforceHeightRange(Vector3& offset) const;
    // カメラは外部所有。Playerから設定された参照を利用する。
    const Camera* camera_ = nullptr;

    bool isAllRangeMode_ = false;
    bool isReturningToFlightArea_ = false;
    float flightAreaRadius_ = 600.0f;
    float flightMinHeight_ = 5.0f;
    float flightMaxHeight_ = 180.0f;
    float flightYaw_ = 0.0f;
    float flightPitch_ = 0.0f;
    static constexpr float kNormalMaxSpeed = 0.5f;
    Vector3 velocity_ = { 0.0f, 0.0f, kNormalMaxSpeed };
    Vector3 railBasePosition_ = { 0.0f, 0.0f, 0.0f };
    Vector3 railRight_ = { 1.0f, 0.0f, 0.0f };
    Vector3 railUp_ = { 0.0f, 1.0f, 0.0f };
    Vector3 railForward_ = { 0.0f, 0.0f, 1.0f };
    Vector3 railOffset_ = { 0.0f, 0.0f, 0.0f };

    float mouseSensitivity_ = 1.0f; // 中央からの照準のずれに掛ける倍率。
    Vector2 steeringInput_ = {}; // 補間済みの入力。Xは右向き、Yは上向きが正で、中央は0。

    float railMoveLimitX_ = 20.0f;
    float railMoveLimitY_ = 15.0f;
    float railMinimumHeight_ = 0.0f;
    bool hasRailMinimumHeight_ = false;
    RailHeightRange railHeightRange_;
    bool hasRailHeightRange_ = false;
    // 画面端に残す余白。単位はピクセル。
    float playerClampMarginX_ = 10.0f;
    float playerClampMarginY_ = 10.0f;
    // 補正判定に使う機体の半幅・半高さ。単位はワールド座標。
    float playerBoundsHalfWidth_ = 1.5f;
    float playerBoundsHalfHeight_ = 1.0f;

};
