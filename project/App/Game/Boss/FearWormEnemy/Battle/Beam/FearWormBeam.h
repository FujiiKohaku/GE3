#pragma once

#include <numbers>
#include "Engine/Math/MathStruct.h"
#include <array>
#include <cstdint>
#include <memory>

class DxrRenderer;
class Object3d;
class Player;

// ビーム本体の描画資源、姿勢とアニメーション、接触判定を扱う。
class FearWormBeam {
public:
    // フィアワームビームのインスタンスを作る。
    FearWormBeam();
    // フィアワームビームのインスタンスを破棄する。
    ~FearWormBeam();
    // フィアワームビームを初期化する。
    void Initialize();
    // フィアワームビームを初期状態に戻す。
    void Reset();
    // フィアワームビームを停止する。
    void Stop();
    // ヒットの状態を消去する。
    void ClearHitState();
    // 寸法を設定する。
    void SetDimensions(float length, float width);
    // チャージ演出の状態を設定する。
    void SetChargeVisual(bool isCharging, float progress, float elapsedSeconds);
    // 姿勢を設定する。
    void SetPose(const Vector3& position, const Vector3& direction);
    // 現在位置を返す。
    const Vector3& GetPosition() const { return position_; }
    // 方向を返す。
    const Vector3& GetDirection() const { return direction_; }
    // 長さを返す。
    float GetLength() const { return length_; }
    // 幅を返す。
    float GetWidth() const { return width_; }
    // 命中プレイヤーの状態かを返す。
    bool IsHittingPlayer() const { return isHittingPlayer_; }
    // 表示を更新する。
    void UpdateVisual(float deltaTimeSeconds);
    // 球と交差するかを返す。
    bool IntersectsSphere(const Vector3& spherePosition, float sphereRadius) const;
    // 当たり判定を確認する。
    void CheckCollision(Player* player);
    // フィアワームビームを描画する。
    void Draw();
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer);

private:
    static constexpr float kUvScrollSpeed = -6.5f;
    static constexpr float kMinimumDrawLength = 0.001f;
    static constexpr float kPlayerCollisionRadius = 1.0f;
    static constexpr int32_t kDamage = 1;
    static constexpr float kHitEffectIntervalSeconds = 0.05f;
    static constexpr size_t kChargeStreamCount = 10;

    std::unique_ptr<Object3d> object_;
    std::unique_ptr<Object3d> glowObject_;
    std::array<std::unique_ptr<Object3d>, kChargeStreamCount> chargeStreams_;
    Vector3 position_ {};
    Vector3 direction_ = { 0.0f, 0.0f, -1.0f };
    float length_ = 0.0f;
    float width_ = 0.0f;
    float uvScrollOffset_ = 0.0f;
    float hitEffectElapsedSeconds_ = 0.0f;
    bool isHittingPlayer_ = false;
    bool isCharging_ = false;
    float chargeProgress_ = 0.0f;
    float chargeElapsedSeconds_ = 0.0f;
};
