#pragma once
#include "Engine/Math/MathStruct.h"
#include "Engine/Math/Sphere.h"
#include <array>
#include <cstdint>
#include <memory>

class Camera;
class Object3d;

class PlayerShield final {
public:
    // プレイヤーシールドのインスタンスを作る。
    PlayerShield();
    // プレイヤーシールドのインスタンスを破棄する。
    ~PlayerShield();

    // プレイヤーシールドを初期化する。
    void Initialize(Camera* camera);
    // プレイヤーシールドを初期状態に戻す。
    void Reset();
    // カメラを設定する。
    void SetCamera(Camera* camera);
    // プレイヤーシールドを更新し、展開中かつ位置が渡された場合はシールド光を要求する。
    void Update(bool shouldActivate, float deltaTimeSeconds, const Vector3* playerPosition = nullptr);
    // 当たり判定球を返す。
    Sphere GetCollisionSphere(const Vector3& playerPosition) const;
    // 弾が当たったときの処理を行う。
    void OnBulletHit(const Vector3& playerPosition, const Vector3& bulletCenter, const Vector3& bulletMovement,
        bool isHeavyDeflect = false);
    // 接触ヒットが起きたときに状態や表示を反映する。
    void OnContactHit(const Vector3& playerPosition);
    // プレイヤーシールドを描画する。
    void Draw(const Vector3& playerPosition);

    // 動作中かを返す。
    bool IsActive() const { return state_ == State::Active; }
    // ブレイク状態（耐久0）かを返す。
    bool IsBroken() const { return remainingHits_ <= 0; }
    // 残りの耐久ヒット数を返す。
    int GetRemainingHits() const { return remainingHits_; }
    // 累計の弾き回数を返す。
    uint64_t GetDeflectCount() const { return deflectCount_; }
    // 累計のブレイク回数を返す。
    uint64_t GetBreakCount() const { return breakCount_; }
    // チャージの比率を返す。
    float GetChargeRatio() const { return static_cast<float>(remainingHits_) / kMaxHits; }
    // 表示の比率を返す。
    float GetDisplayRatio() const;

private:
    static constexpr int kMaxHits = 4;
    // ヒットを消費する。
    void ConsumeHit(const Vector3& playerPosition);
    static constexpr size_t kMaxImpacts = 4;
    static constexpr size_t kShardCount = 18;

    struct Impact {
        Vector3 direction_ {};
        float remainingSeconds_ = 0.0f;
    };

    struct BreakShard {
        std::unique_ptr<Object3d> object;
        Vector3 direction {};
        Vector3 rotation {};
        Vector3 spin {};
        float speed = 0.0f;
        float lifetime = 0.0f;
    };

    std::unique_ptr<Object3d> shell_;
    std::array<BreakShard, kShardCount> breakShards_ {};
    Camera* camera_ = nullptr;
    std::array<Impact, kMaxImpacts> impacts_ {};
    size_t nextImpact_ = 0;
    int remainingHits_ = kMaxHits;
    double recoveryDelaySeconds_ = 0.0;
    double recoveryProgressSeconds_ = 0.0;
    float contactCooldownSeconds_ = 0.0f;
    float activeSeconds_ = 0.0f;
    float fadeSeconds_ = 0.0f;
    float breakRemainingSeconds_ = 0.0f;
    Vector3 breakPosition_ {};
    // 耐久が回復しても、破壊後にボタンを離すまでは展開しない。
    enum class State { Inactive, Active, AwaitingRelease };
    State state_ = State::Inactive;
    uint64_t deflectCount_ = 0;
    uint64_t breakCount_ = 0;
};
