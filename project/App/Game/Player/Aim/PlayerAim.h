#pragma once
#include "Engine/math/MathStruct.h"

class Camera;
class Input;
struct Ray;

// 入力から照準の画面位置を決め、レイキャストで3Dの狙い先を更新する。
class PlayerAim {
public:
    static constexpr Vector2 kReticleSizeUi = { 128.0f, 128.0f };
    static constexpr float kDirectAimYawRadians = 0.45f;
    static constexpr float kDirectAimPitchRadians = 0.33f;

    static float GetGamepadAimSensitivity() { return gamepadAimSensitivity_; }
    static void AdjustGamepadAimSensitivity(float amount);

    // レティクルを画面中央に置き、射撃先の計算結果を初期化する。
    void Initialize();
    // デスクトップ上のマウス位置を、ゲームの描画領域の左上が原点の座標に変換する。
    void UpdateMouseAim();
    // 照準画像がはみ出さないよう、画面端から半分のサイズだけ内側に制限する。
    void ClampAimScreenPosition();
    // スティック入力で照準を更新し、機体へ渡す操舵入力を返す。
    Vector2 UpdateDirectGamepadControl(const Input& input, float deltaTimeSeconds);
    // 直接ゲームパッド照準を初期状態に戻す。
    void ResetDirectGamepadAim() { directGamepadAimInput_ = {}; }
    // 機体の進行方向とレールの左右・上下方向から、3D空間で狙う方向を求める。
    Vector3 GetDirectGamepadAimDirection(bool isAllRangeMode, const Vector3& forward,
        const Vector3& right, const Vector3& up) const;
    // カメラ確定後、照準を画面に投影して3Dの狙い先を更新する。
    void UpdateDirectGamepadAim(const Camera& activeCamera, const Vector3& playerPosition,
        bool isAllRangeMode, const Vector3& forward, const Vector3& right, const Vector3& up);
    // 照準方向で最も近くに当たる対象までの距離と狙い先を更新する。
    void UpdateShotPoint(const Camera& activeCamera);

    // 照準画面の位置を返す。
    const Vector2& GetAimScreenPosition() const { return aimScreenPosition_; }
    // 直接ゲームパッド照準入力を返す。
    const Vector2& GetDirectGamepadAimInput() const { return directGamepadAimInput_; }
    // 照準の距離を返す。
    float GetAimDistance() const { return aimDistance_; }
    // 照準地点を返す。
    Vector3 GetAimPoint() const { return aimPoint_; }
    // 照準レイの基準位置を返す。
    Vector3 GetAimRayOrigin() const { return aimRayOrigin_; }
    // 銃口から遠方の照準へ向かう射線上に、近距離表示用の点を置く。
    Vector3 GetNearAimPoint(const Vector3& muzzlePosition) const;

private:
    // 照準レイを作成する。
    void CreateAimRay(Ray& aimRay, const Camera& activeCamera) const;
    // からのレイを更新する。
    void UpdateFromRay(const Ray& aimRay);

    static constexpr Vector2 kHalfReticleSizeUi = {
        kReticleSizeUi.x * 0.5f,
        kReticleSizeUi.y * 0.5f
    };
    static constexpr float kAimConvergenceDistance = 220.0f;
    static constexpr float kDefaultGamepadAimSensitivity = 0.85f;
    inline static float gamepadAimSensitivity_ = kDefaultGamepadAimSensitivity;

    Vector2 aimScreenPosition_ {};
    Vector2 directGamepadAimInput_ {};
    float aimDistance_ = kAimConvergenceDistance;
    Vector3 aimPoint_ {};
    Vector3 aimRayOrigin_ {};
};
