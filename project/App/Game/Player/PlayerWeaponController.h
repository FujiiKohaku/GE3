#pragma once
#include "Engine/math/MathStruct.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Player/PlayerBullet/PlayerBullet.h"
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

class DxrRenderer;

class CombatTarget;

// PlayerWeaponController
// 選択中の武器を切り替え、発射・発熱・ロックオンと生成済みのプレイヤー弾を管理する。

class Model;
class Camera;
class Input;
class Player;

class PlayerWeaponController {
public:
    static constexpr size_t kMaxLockCount = 6;
    static constexpr float kHomingFireIntervalSeconds = 4.0f;
    // 機体の姿勢と状態を参照する。参照先のPlayerは、この管理クラスより長く生存する必要がある。
    explicit PlayerWeaponController(const Player& player);
    // 前回の戦闘状態をリセットし、弾モデルを読み込む。設定済みのカメラは維持する。
    void Initialize();
    // 新しいカメラを記録し、すでに発射済みの弾にも同じカメラを設定する。
    void SetCamera(Camera* camera);
    // 武器切替・冷却・ミサイル間隔を更新し、選択中の武器へ射撃入力を渡す。
    void UpdateInput(Input* input, bool isDebugMode);
    // ボタンをすべて離すまで射撃とロックを受け付けない。
    void BlockFireUntilRelease();
    // 現在の武器へ発射を要求し、その武器固有の過熱やクールダウン判定を使う。
    bool FireBullet();
    // 所有しているプレイヤー弾を更新し、消滅した弾を取り除く。
    void UpdateBullets();
    void DrawBullets();
    void SubmitRaytracing(DxrRenderer& renderer);
    const std::vector<std::unique_ptr<PlayerBullet>>& GetBullets() const { return bullets_; }
    uint64_t GetShotsFired() const { return shotsFired_; }
    void SetHomingTargets(const std::vector<CombatTarget*>& targets);
    void ClearHomingTargets();
    // 追尾ミサイル選択中だけ、ロック表示に必要な敵の位置を書き出す。
    void GetHomingLockPositions(std::vector<Vector3>& positions) const;
    void ResetHomingLock();
    bool IsHomingMissileSelected() const { return currentWeapon_ == kWeaponHomingMissile; }
    float GetMissileReloadRatio() const;
    const char* GetCurrentWeaponName() const;
    float GetHeatRatio() const { return heatGauge_; }
    // 照準表示用の基準位置。交互発射でも照準が左右に揺れないよう中央を使う。
    Vector3 CalculateMuzzlePosition() const;
    bool IsOverheated() const { return isOverheated_; }
#ifdef _DEBUG
    // 照準レイと銃口からの射線を線で表示し、狙いのずれを確認できるようにする。
    void DrawAimDebugLines();
#endif

private:
    friend bool RunPlayerWeaponResetTests();
    friend bool RunPlayerWeaponPolymorphismTests();
    friend bool RunHomingInvalidationTests();
    friend bool RunFearWormStateTests();
    friend struct PlayerWeaponHeatTestAccess;
    struct FireInput {
        bool isHeld;       // 有効な長押し
        bool isTriggered;  // 有効な押した瞬間
    };
    struct HomingTarget {
        CombatTarget* target = nullptr;
        int32_t partIndex = 0;
        bool operator==(const HomingTarget&) const = default;
    };
    struct HomingLockCandidate {
        HomingTarget target;
        float screenDistanceSquared;
    };
    FireInput ReadFireInput(Input* input);
    void ResetCombatState();
    void UpdateAssaultInput(float deltaTimeSeconds, bool isFireHeld, bool isTriggered);
    void UpdateHomingInput(bool isFireHeld);
    void UpdateAssaultHeat(float deltaTimeSeconds, bool isAssaultFireActive);
    void AddShotHeat();
    int GetShotDamage(int baseDamage) const;
    bool UpdateHomingFireInput(bool isFireHeld, bool isEnabled, Camera* camera,
        const Vector3& position, const Vector3& forward, const Vector2& aimPosition);
    void UpdateHomingTargets(bool isLocking, Camera* camera, const Vector3& position,
        const Vector3& forward, const Vector2& aimPosition);
    static bool CompareHomingLockCandidates(const HomingLockCandidate& left, const HomingLockCandidate& right);
    void RemoveInvalidHomingLocks();
    void GetLockedPositions(std::vector<Vector3>& positions) const;
    // 生存・弾モデル・カメラ・デバッグ状態から射撃の基本条件を確認する。
    bool CanFire(bool isDebugMode) const;
    // 入力機器のいずれかで射撃ボタンが押されているかを確認する。
    bool IsPhysicalFireHeld(Input* input) const;
    enum WeaponType {
        kWeaponAssault = 0,
        kWeaponHomingMissile,
        kWeaponCount
    };
    // ホイール・方向キー・数字キーの入力を武器の選択番号へ反映する。
    void UpdateWeaponSwitch(Input* input);
    void UpdateCooldowns(float deltaTimeSeconds);
    bool IsWeaponReady() const;
    void StartCooldown();
    int GetRequestedShotCount(bool isHeld, bool isTriggered, float deltaTimeSeconds);
    // 武器に弾を生成させ、熱量の色・銃口位置・照準方向・機体速度を反映して所有する。
    void FireSingleBullet(const HomingTarget& homingTarget);
    Vector3 CalculateShotMuzzlePosition() const;

    const EulerTransform& transform_;
    const Player& player_;
    Model* bulletModel_ = nullptr;
    Camera* camera_ = nullptr;
    std::vector<std::unique_ptr<PlayerBullet>> bullets_;
    uint64_t shotsFired_ = 0;
    bool isFireBlocked_ = false;
    std::shared_ptr<std::vector<CombatTarget*>> homingTargets_ = std::make_shared<std::vector<CombatTarget*>>();
    std::vector<HomingTarget> lockedTargets_;
    bool wasHomingFireHeld_ = false;
    float heatGauge_ = 0.0f; // 熱量ゲージ（0〜1）
    bool isOverheated_ = false;
    //熱量が満タンになってから、オーバーヒートするまでの残り猶予時間
    float graceRemainingSeconds_ = 0.0f;
    static constexpr float kGraceDurationSeconds = 30.0f / GameTiming::kReferenceFramesPerSecond;
    static constexpr float kAssaultShotHeat = 0.020f;
    static constexpr float kCoolingPerSecond = 0.45f;
    static constexpr float kOverheatCoolingPerSecond = 0.35f;
    static constexpr float kMaxForwardDistance = 250.0f;
    static constexpr float kBulletSpawnOffsetY = 0.3f;
    static constexpr float kBulletSpawnOffsetZ = 4.0f;
    static constexpr float kAssaultBulletSpeed = 5.8f;
    int currentWeapon_ = kWeaponAssault;
    static constexpr float kAssaultFireIntervalSeconds = 3.0f / GameTiming::kReferenceFramesPerSecond;
    static constexpr int kAssaultBaseDamage = 1;
    float assaultCooldownSeconds_ = 0.0f;
    bool isNextAssaultShotLeft_ = true;
    double homingCooldownRemainingSeconds_ = 0.0;
#ifdef _DEBUG
    bool shouldDrawDebugLines_ = false;
    Vector3 debugAimRayOrigin_ = {};
    Vector3 debugAimPoint_ = {};
    Vector3 debugMuzzlePosition_ = {};
    Vector3 debugDrawRayOrigin_ = {};
    Vector3 debugDrawAimPoint_ = {};
#endif
};

