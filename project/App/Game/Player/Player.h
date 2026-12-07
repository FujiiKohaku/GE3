#pragma once
#include "App/Game/Player/Aim/PlayerAim.h"
#include <memory>
#include <vector>
#include <array>
#include "Engine/math/MathStruct.h"
#include <cstdint>
#include "App/Game/Player/PlayerMovement.h"
#include "Engine/3D/Model.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/Animation/AnimationActor.h"
#include "Engine/debugcamera/DebugCameraController.h"

#include "App/Game/Player/PlayerWeaponController.h"
#include "App/Game/Player/PlayerShield.h"
#include "App/Game/Player/PlayerState.h"

// Player
// Playerの姿勢と公開APIを保持し、登場・戦闘・死亡の更新を各Stateへ委譲する。

class Camera;
class Input;
class StageRail;
struct Ray;
struct StageRailPose;

// 自機の状態遷移・共有データ・描画を管理する。
class Player {
public:
    static constexpr float kDirectAimYawRadians = PlayerAim::kDirectAimYawRadians;
    static constexpr float kDirectAimPitchRadians = PlayerAim::kDirectAimPitchRadians;
    bool IsUsingDirectGamepadControl() const { return isUsingDirectGamepadControl_; }
    const Vector2& GetDirectGamepadAimInput() const { return aim_.GetDirectGamepadAimInput(); }
    void UpdateAfterCamera(float deltaTimeSeconds);
    enum class ControlMode { KeyboardAndMouse, Controller };
    Player() = default;
    ~Player();
    // 武器管理がPlayerを参照するため、コピー・ムーブを禁止する。
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;
    Player(Player&&) = delete;
    Player& operator=(Player&&) = delete;

    // 使用クラス：GamePlayScene。モデル・武器・移動・照準の初期状態を設定する。
    void Initialize(Model* model, const std::string& flightModelPath = {},
        std::optional<Animation> preparedFlightAnimation = std::nullopt);
    // 使用クラス：GamePlayScene。照準・移動・発射・描画姿勢を順に更新する。
    void Update(bool hasUpdatedFlightActions = false);
    // 敵とレールの更新前に、減速とシールドの入力を確定する。
    void UpdateFlightActionState();
    // 使用クラス：GamePlayScene。機体・移動・武器で使うカメラを揃える。
    void SetCamera(Camera* camera);
    // 設定中のカメラを返す。カメラの所有権はPlayerにない。
    Camera* GetCamera() const { return camera_; }
    // 使用クラス：GamePlayScene。デバッグカメラ中に通常操作を止めるための参照を設定する。
    void SetDebugCameraController(DebugCameraController* debugCameraController);
    // 機体のライティングを切り替える。未初期化なら何もしない。
    void SetEnableLighting(bool isEnabled);

    // 機体のワールド位置を返す。シーン配置・敵の照準・衝突判定などで参照する。
    const Vector3& GetTranslate() const { return transform_.translate; }
    // 機体の回転を返す。
    const Vector3& GetRotate() const { return transform_.rotate; }
    // 機体の拡大率を返す。
    const Vector3& GetScale() const { return transform_.scale; }
    // 使用クラス：GamePlayScene。位置を変更し、移動側の基準位置と描画姿勢にも反映する。
    void SetTranslate(const Vector3& translate);
    void SetCinematicPose(const Vector3& translate, const Vector3& rotate);
    void BeginClearFlight();
    void UpdateClearFlight(const Vector3& position, const Vector3& flightDirection, float deltaTimeSeconds);
    // 使用クラス：GamePlayScene。ロール中のZ回転を保ち、全方向飛行の内部姿勢も同期する。
    void SetRotate(const Vector3& rotate);
    // 機体の拡大率を設定する。描画オブジェクトへの反映は次のApplyTransformで行う。
    void SetScale(const Vector3& scale) { transform_.scale = scale; }
    // ステージが持つレールを参照し、その距離の姿勢と高度制限を取得する。
    void SetStageRail(const StageRail& stageRail) { stageRail_ = &stageRail; }
    StageRailPose RefreshRailFrame(float distance);
    StageRailPose UpdateRailFlight(float distance);
    StageRailPose WarpToRail(float distance);
    void UpdateRailHeightRange(float distance);
    // 初期配置や固定姿勢のレール基準を設定する。
    void SetRailFrame(const Vector3& railBasePosition, const Vector3& railRight,
        const Vector3& railUp, const Vector3& railForward);
    // 操作入力を反映したレール飛行時の機首の向きと機体位置を確定する。
    void ApplyRailPose(const Vector3& railBasePosition, const Vector3& railRight,
        const Vector3& railUp, const Vector3& forward);
    // ステージの外力をレール上の移動量へ反映する。
    void ApplyRailAreaForce(const Vector3& force);
    // 使用クラス：GamePlayScene。レール基準位置からの左右・上下の移動量を返す。
    const Vector3& GetRailOffset() const { return movement_.GetRailOffset(); }
    // ワープ先の現在位置を基準に、操作オフセットと操舵の残りをリセットする。
    void ResetRailMovementForWarp() { movement_.InitializeMovement(transform_); movement_.ResetSteering(); }
    // 操作による移動量を含まない、現在のレール基準位置。
    const Vector3& GetRailBasePosition() const { return movement_.GetRailBasePosition(); }
    void SetRailMinimumHeight(float height) { movement_.SetRailMinimumHeight(height); }
    void SetRailHeightRange(const RailHeightRange& range) { movement_.SetRailHeightRange(range); }
    // 敵の照準などに使う前進速度を返す。死亡時は0、レール飛行では通常速度を使う。
    Vector3 GetAutomaticWorldVelocity() const;
    // 使用クラス：GamePlaySceneなど。カメラ配置やエフェクトに使う飛行方向を返す。
    const Vector3& GetFlightForward() const { return movement_.GetFlightForward(); }
    void StartEngineEffects();
    void UpdateEngineEffectDirection();
    void UpdateEngineEffects(float brakeReactionStrength);
    void StopEngineEffects();
    Vector3 UpdateWeaponHeatEffects(float deltaTimeSeconds);
    void ResetWeaponHeatEffects();

    // 使用クラス：GamePlayScene。指定した飛行範囲で全方向飛行へ切り替える。
    void EnableAllRangeMode(float areaRadius, float minHeight, float maxHeight);
    // レール飛行と全方向飛行を区別するための状態を返す。
    bool IsAllRangeMode() const { return movement_.IsAllRangeMode(); }
    // 使用クラス：GamePlayScene。飛行範囲の内側への自動復帰中かを返す。
    bool IsReturningToFlightArea() const { return movement_.IsReturningToFlightArea(); }
    // 使用クラス：GamePlayScene。カメラ・噴射・ポストエフェクトの切り替えに使う。
    bool IsShieldActive() const { return shield_.IsActive(); }
    float GetShieldRatio() const { return shield_.GetChargeRatio(); }
    float GetShieldDisplayRatio() const { return shield_.GetDisplayRatio(); }
    Sphere GetShieldCollisionSphere() const { return shield_.GetCollisionSphere(transform_.translate); }
    void OnShieldBulletHit(const Vector3& bulletCenter, const Vector3& bulletMovement);
    float GetForwardSpeedMultiplier() const { return movement_.GetForwardSpeedMultiplier(); }
    void ResetHomingLock() { weaponController_.ResetHomingLock(); }
    void BlockFireUntilRelease() { weaponController_.BlockFireUntilRelease(); }
    // 使用クラス：GamePlayScene。キーボード移動とマウス操舵を切り替える。
    void SetControlMode(ControlMode mode);
    // 現在の操作方式を返す。
    ControlMode GetControlMode() const { return controlMode_; }
    // 使用クラス：GamePlayScene。マウス操舵の感度を移動側へ設定する。
    void SetMouseSensitivity(float sensitivity);
    // 現在のマウス操舵の感度を返す。
    float GetMouseSensitivity() const { return movement_.GetMouseSensitivity(); }
    // 使用クラス：GamePlayScene。照準へ機首を向けるための操舵入力を返す。
    const Vector2& GetSteeringInput() const { return movement_.GetSteeringInput(); }

    // GamePlaySceneのレティクルとオーバーヒートゲージの配置に使う照準位置を返す。
    const Vector2& GetAimScreenPosition() const { return aim_.GetAimScreenPosition(); }
    Vector3 GetNearAimPoint() const;
    // 操縦・射撃の前と、描画用カメラ更新後にパッド照準の距離を補正する。
    // 外部から現在の武器の発射を要求する。死亡・過熱・クールダウン中は発射されない。
    void FireBullet() { weaponController_.FireBullet(); }
    // 使用クラス：GameplayCollisionSystem。プレイヤー弾の衝突判定に使う一覧を返す。
    const std::vector<std::unique_ptr<PlayerBullet>>& GetBullets() const { return weaponController_.GetBullets(); }
    uint64_t GetShotsFired() const { return weaponController_.GetShotsFired(); }
    // 使用クラス：GamePlayScene。生存中の敵をロックオン候補として武器側へ渡す。
    void SetHomingTargets(const std::vector<CombatTarget*>& targets) { weaponController_.SetHomingTargets(targets); }
    // 敵の破棄前に、発射済みミサイルを含む対象への参照を無効化する。
    void ClearHomingTargets() { weaponController_.ClearHomingTargets(); }
    // 使用クラス：GamePlayScene。ロック表示用の座標を引数の一覧に書き込む。
    void GetHomingLockPositions(std::vector<Vector3>& positions) const { weaponController_.GetHomingLockPositions(positions); }
    // ホーミングミサイルが選択されているかを返す。
    bool IsHomingMissileSelected() const { return weaponController_.IsHomingMissileSelected(); }
    float GetMissileReloadRatio() const { return weaponController_.GetMissileReloadRatio(); }
    // 使用クラス：GamePlayScene。武器HUDに表示する名前を返す。
    const char* GetCurrentWeaponDisplayName() const { return weaponController_.GetCurrentWeaponName(); }
    // 使用クラス：GamePlayScene。ゲージ用の熱量を0～1で返す。
    float GetHeatRatio() const { return weaponController_.GetHeatRatio(); }
    // 使用クラス：GamePlayScene。過熱表示の切り替えに使う状態を返す。
    bool IsOverheated() const { return weaponController_.IsOverheated(); }

    // 使用クラス：GameplayCollisionSystem・GamePlayScene。被弾を判定し、死亡時は操作状態を解除する。
    bool ApplyDamage(int damage);
    // 使用クラス：GamePlayScene。回復アイテムの回復量をHPへ反映する。
    bool Heal(int amount);
    // 使用クラス：GamePlaySceneなど。HPが0以下かを返す。死亡演出の完了とは別の判定。
    bool IsDead() const { return currentHp_ <= 0; }
    // 使用クラス：GamePlayScene。落下演出後の爆発・シーン遷移へ進めるかを返す。
    bool IsDeathExplosionReady() const { return state_ == State::Dead && deadState_.IsExplosionReady(); }
    // 落下完了後、初回の爆発再生を要求したときだけ true を返す。
    bool TryPlayDeathExplosion();
    // 使用クラス：GamePlayScene。HPのHUD表示と被弾検出に使う現在値を返す。
    int GetCurrentHp() const { return currentHp_; }
    // 使用クラス：GamePlayScene。HP表示の上限を返す。
    int GetMaxHp() const { return kMaxHp; }
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    // 開発用の無敵モードを設定する。
    void SetInvincibleMode(bool isEnabled) { isInvincibleMode_ = isEnabled; }
    // 開発用の無敵モードが有効かを返す。
    bool IsInvincibleMode() const { return isInvincibleMode_; }
#endif

    // 使用クラス：GamePlayScene。弾を描画し、死亡状態や被弾中の点滅に応じて機体を描画する。
    void Draw();
    void SubmitRaytracing(DxrRenderer& renderer);
    // 機体の影を描画する。機体の非表示中は影も描かない。
    void DrawShadow(ShadowMapRenderer& renderer);
    // デバッグビルドでHP・武器・熱量を表示する。
    void DrawImGui();

private:
    friend class PlayerWeaponController;
    friend struct PlayerTestAccess;
    friend class PlayerEntryState;
    friend class PlayerBattleState;
    friend class PlayerDeadState;

    Vector3 GetEngineExhaustPosition() const;
    Vector3 GetEngineExhaustDirection() const;
    EffectHandle jetHandle_ = kInvalidEffectHandle;
    EffectHandle jetSparkHandle_ = kInvalidEffectHandle;
    void StopWeaponHeatSteam();
    EffectHandle weaponHeatSteamHandle_ = kInvalidEffectHandle;
    bool wasWeaponOverheated_ = false;
    float weaponHeatEdgeIntensity_ = 0.0f;
    float weaponOverheatFlashRemainingSeconds_ = 0.0f;
    float weaponRecoveryFlashRemainingSeconds_ = 0.0f;

    enum class State { Entry, Battle, Dead };
    void ChangeState(State state);
    State state_ = State::Entry;
    PlayerEntryState entryState_;
    PlayerBattleState battleState_;
    PlayerDeadState deadState_;

    // 照準の計算は専用クラスに委譲する。
    void InitializeAim() { aim_.Initialize(); }
    void UpdateMouseAim() { aim_.UpdateMouseAim(); }
    void ClampAimScreenPosition() { aim_.ClampAimScreenPosition(); }
    void UpdateAim(const Camera& camera) { aim_.UpdateShotPoint(camera); }
    Vector3 GetAimPoint() const { return aim_.GetAimPoint(); }
    Vector3 GetAimRayOrigin() const { return aim_.GetAimRayOrigin(); }

    // 入力方式はパッドを優先し、その他は設定された操作方式を使う。
    enum class ControlInputType { Keyboard, Mouse, Gamepad };
    struct ControlInput {
        Vector2 steering;
        float railResponse;
    };
    struct FlightActionInput {
        bool isBraking = false;
        bool shouldActivateShield = false;
    };
    static Vector2 ReadKeyboardSteering(const Input& input);
    static FlightActionInput ReadFlightActions(const Input& input, bool isEnabled);
    // 使用中のパッドを優先し、パッドでなければ設定された操作方式を選ぶ。
    ControlInputType GetControlInputType(const Input& input) const;
    // 選択された操作方式に合わせて、マウスまたはパッドの照準を更新する。
    // キーボード・マウス・パッドの違いを、移動処理が共通に扱える入力へまとめる。
    ControlInput GetControlInput(const Input& input, const Vector2& screenSizePixels, bool isAllRangeMode, float deltaTimeSeconds);
    // 照準の画面位置を機体の左右・上下の操舵入力へ変換する。
    ControlInput UpdateAimSteering(const Vector2& screenSizePixels, bool isAllRangeMode, float deltaTimeSeconds);

    // 移動・操舵・ロール・画面内補正。
    void InitializeMovement();
    // 外部から設定された機体位置を、レール基準の移動状態へ反映する。
    void SynchronizePosition();
    // 外部から設定された回転角を、全方向飛行の機首方向へ反映する。
    void SynchronizeOrientation();
    // 減速とシールドの入力をそれぞれ反映する。
    void UpdateFlightActions(Input* input, bool isDebugMode);
    // 操作入力を読み、レール飛行か全方向飛行かに応じて移動処理を選ぶ。
    void UpdateMovement(Input* input);
    // レール基準位置と操縦によるずれを合成し、画面内に収まる機体位置を決める。
    void ApplyRailPosition();
    // 死亡や操作停止時に、速度とロールなどの移動状態を解除する。
    void StopMovement();
    Vector3 GetAutomaticMovementVelocity() const;
    Vector3 GetWorldVelocity() const { return movement_.GetWorldVelocity(); }
    // 照準の中心からのずれにデッドゾーンと感度を反映し、操舵入力を滑らかにする。
    void UpdateSteering(const Vector2& aimPosition, const Vector2& screenSizePixels,
        bool isAllRangeMode, float deltaTimeSeconds, bool isGamepad = false);
    void ResetSteering() { movement_.ResetSteering(); }
    // 左右のロール開始と進行を処理し、一回転後に通常姿勢へ戻す。
    // 機体の大きさとカメラ投影を考慮し、画面からはみ出ないレール上のずれへ補正する。
    Vector3 ClampRailOffsetToScreen(const Vector3& railOffset) const;
    // レールの基準位置に左右・上下のずれを加え、ワールド位置へ変換する。
    Vector3 CalculateRailWorldPosition(const Vector3& railOffset) const;

    // HP・無敵時間。
    bool ApplyHealthDamage(int damage);
    // 被弾後の無敵時間を減らし、時間切れで通常の被弾状態へ戻す。
    void UpdateInvincibility(float deltaTimeSeconds);
    bool IsAlive() const { return state_ != State::Dead; }
    bool IsFalling() const { return state_ == State::Dead && !deadState_.IsExplosionReady(); }
    // 死亡状態と被弾中の点滅を調べ、今のフレームで機体を描画するかを返す。
    bool ShouldDraw() const;

    PlayerAim aim_;
    bool isUsingDirectGamepadControl_ = false;
    bool shouldUpdateWeaponsAfterCamera_ = false;
    void SynchronizeGamepadControlStyle(const Input& input);
    ControlInput GetDirectGamepadControl(const Input& input, float deltaTimeSeconds);

    static constexpr int kMaxHp = 10;
    int currentHp_ = kMaxHp;
    float invincibleRemainingSeconds_ = 0;
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    bool isInvincibleMode_ = false;
#endif
    static constexpr float kInvincibleDurationSeconds = 1.0f;

    ControlMode controlMode_ = ControlMode::Controller;
    const StageRail& GetStageRail() const;
    void ApplyStageRailFrame(const StageRailPose& pose, float distance);

    PlayerMovement movement_;
    const StageRail* stageRail_ = nullptr;
    PlayerShield shield_;

    // 使用クラス：本クラス。保持している位置・回転・拡大率を描画オブジェクトへ渡す。
    static float CalculateFlightVisualPitch(float pitchRadians);
    void UpdateCruiseLimbPose(Skeleton& skeleton, float steering);
    void ApplyCruisePose(Skeleton& skeleton);
    void UpdateWingFinPose(Skeleton& skeleton, float steering);
    void SetExternalPosition(const Vector3& translate, bool useFlightVisualAssist);
    void ApplyTransform(bool useFlightVisualAssist = true);

    std::unique_ptr<Object3d> object_;
    std::unique_ptr<AnimationActor> flightVisual_;
    float flightVisualBank_ = 0.0f;
    float wingFinSteering_ = 0.0f;
    struct WingFinJoint {
        int32_t index;
        Quaternion restRotation;
        float maxAngleRadians;
        bool opensOnRightSteering;
    };
    std::vector<WingFinJoint> wingFinJoints_;
    struct CruiseLimbJoint {
        int32_t index;
        Vector3 hingeAxis;
        float horizontalDegrees;
        float verticalDegrees;
    };
    std::vector<CruiseLimbJoint> cruiseLimbJoints_;
    float flightVisualVertical_ = 0.0f;
    // カメラ類は外部所有。参照先はPlayerを使用している間、有効である必要がある。
    Camera* camera_ = nullptr;
    DebugCameraController* debugCameraController_ = nullptr;
    // 機体の位置・回転・大きさを保持し、移動処理と描画で共有する。
    EulerTransform transform_;
    // 発射と弾を管理し、BattleとDeadの両方から更新する。
    PlayerWeaponController weaponController_{ *this };
    bool isDebugMode_ = false;
};
