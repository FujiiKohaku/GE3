#pragma once
#include "App/Game/Player/Aim/PlayerAim.h"
#include "App/Game/Player/PlayerMovement.h"
#include "App/Game/Player/PlayerShield.h"
#include "App/Game/Player/PlayerState.h"
#include "App/Game/Player/PlayerWeaponController.h"
#include "Engine/Animation/PlayAnimation.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/math/MathStruct.h"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Player
// Playerの姿勢と公開APIを保持し、登場・戦闘・死亡の更新を各Stateへ委譲する。

class AnimationActor;
class Camera;
class DebugCameraController;
class Input;
class Model;
class Object3d;
class StageRail;
class Skeleton;
struct Ray;
struct StageRailPose;

// 自機の状態遷移・共有データ・描画を管理する。
class Player : public IPlayerWeaponHost {
public:
    static constexpr float kDirectAimYawRadians = PlayerAim::kDirectAimYawRadians;
    static constexpr float kDirectAimPitchRadians = PlayerAim::kDirectAimPitchRadians;
    // による直接ゲームパッド操作の状態かを返す。
    bool IsUsingDirectGamepadControl() const { return isUsingDirectGamepadControl_; }
    // 直接ゲームパッド照準入力を返す。
    const Vector2& GetDirectGamepadAimInput() const { return aim_.GetDirectGamepadAimInput(); }
    // 描画用カメラが確定した後、機首から照準を投影して発射する。
    void UpdateAfterCamera(float deltaTimeSeconds);
    enum class ControlMode { KeyboardAndMouse, Controller };
    // 武器管理がPlayerを参照するため、コピー・ムーブを禁止する。
    Player();
    // プレイヤーのインスタンスを破棄する。
    ~Player();
    // 武器管理がPlayerを参照するため、コピー・ムーブを禁止する。
    Player(const Player&) = delete;
    // コピー代入を禁止する。
    Player& operator=(const Player&) = delete;
    // 武器管理がPlayerを参照するため、コピー・ムーブを禁止する。
    Player(Player&&) = delete;
    // ムーブ代入を禁止する。
    Player& operator=(Player&&) = delete;

    // 使用クラス：GamePlayScene。モデル・武器・移動・照準の初期状態を設定する。
    void Initialize(Model* model, const std::string& flightModelPath = {},
        std::optional<Animation> preparedFlightAnimation = std::nullopt);
    // 使用クラス：GamePlayScene。照準・移動・発射・描画姿勢を順に更新する。
    void Update(bool hasUpdatedFlightActions = false);
    // 敵とレールの更新前に、シールドの入力を確定する。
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
    // 演出姿勢を設定する。
    void SetCinematicPose(const Vector3& translate, const Vector3& rotate, float rollProgress, bool rollRight);
    void SetSettingsPresentation(float progress, bool isActive = false);
    std::optional<std::array<Vector2, 2>> GetSettingsWingScreenMatch() const;
    // クリア飛行を開始する。
    void BeginClearFlight();
    // クリア飛行を更新する。
    void UpdateClearFlight(const Vector3& position, const Vector3& flightDirection, float deltaTimeSeconds);
    // 使用クラス：GamePlayScene。ロール中のZ回転を保ち、全方向飛行の内部姿勢も同期する。
    void SetRotate(const Vector3& rotate);
    // 機体の拡大率を設定する。描画オブジェクトへの反映は次のApplyTransformで行う。
    void SetScale(const Vector3& scale) { transform_.scale = scale; }
    // ステージが持つレールを参照し、その距離の姿勢と高度制限を取得する。
    void SetStageRail(const StageRail& stageRail) { stageRail_ = &stageRail; }
    // レールの座標系を最新の状態にする。
    StageRailPose RefreshRailFrame(float distance);
    // レール飛行を更新する。
    StageRailPose UpdateRailFlight(float distance);
    // へのレールを指定位置へ移す。
    StageRailPose WarpToRail(float distance);
    // レールの高さ範囲を更新する。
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
    // レール最小高さを設定する。
    void SetRailMinimumHeight(float height) { movement_.SetRailMinimumHeight(height); }
    // レールの高さ範囲を設定する。
    void SetRailHeightRange(const RailHeightRange& range) { movement_.SetRailHeightRange(range); }
    // 敵の照準などに使う前進速度を返す。死亡時は0、レール飛行では通常速度を使う。
    Vector3 GetAutomaticWorldVelocity() const;
    // 使用クラス：GamePlaySceneなど。カメラ配置やエフェクトに使う飛行方向を返す。
    const Vector3& GetFlightForward() const override { return movement_.GetFlightForward(); }
    // エンジンエフェクトを開始する。
    void StartEngineEffects();
    // エンジンエフェクトの方向を更新する。
    void UpdateEngineEffectDirection();
    // エンジンエフェクトを更新する。
    void UpdateEngineEffects();
    // エンジンエフェクトを停止する。
    void StopEngineEffects();
    // 武器熱量エフェクトを更新する。
    Vector3 UpdateWeaponHeatEffects(float deltaTimeSeconds);
    // 武器熱量エフェクトを初期状態に戻す。
    void ResetWeaponHeatEffects();

    // 使用クラス：GamePlayScene。指定した飛行範囲で全方向飛行へ切り替える。
    void EnableAllRangeMode(float areaRadius, float minHeight, float maxHeight);
    // レール飛行と全方向飛行を区別するための状態を返す。
    bool IsAllRangeMode() const { return movement_.IsAllRangeMode(); }
    // 使用クラス：GamePlayScene。飛行範囲の内側への自動復帰中かを返す。
    bool IsReturningToFlightArea() const { return movement_.IsReturningToFlightArea(); }
    // 使用クラス：GamePlayScene。カメラ・噴射・ポストエフェクトの切り替えに使う。
    bool IsShieldActive() const { return shield_.IsActive(); }
    // シールドがブレイク状態（耐久0）かを返す。
    bool IsShieldBroken() const { return shield_.IsBroken(); }
    // シールドの残り耐久ヒット数を返す。
    int GetShieldRemainingHits() const { return shield_.GetRemainingHits(); }
    // シールドの累計弾き回数を返す。
    uint64_t GetShieldDeflectCount() const { return shield_.GetDeflectCount(); }
    // シールドの累計ブレイク回数を返す。
    uint64_t GetShieldBreakCount() const { return shield_.GetBreakCount(); }
    // シールドの比率を返す。
    float GetShieldRatio() const { return shield_.GetChargeRatio(); }
    // シールド表示の比率を返す。
    float GetShieldDisplayRatio() const { return shield_.GetDisplayRatio(); }
    // シールド当たり判定球を返す。
    Sphere GetShieldCollisionSphere() const { return shield_.GetCollisionSphere(transform_.translate); }
    // シールド弾ヒットが起きたときに状態や表示を反映する。
    void OnShieldBulletHit(const Vector3& bulletCenter, const Vector3& bulletMovement, bool isHeavyDeflect = false);
    // 前方の速度倍率を返す。
    // 追尾ロックを初期状態に戻す。
    void ResetHomingLock() { weaponController_.ResetHomingLock(); }
    // ホーミングミサイルのクールダウンを即時完了させる。
    void ResetHomingCooldown() { weaponController_.ResetHomingCooldown(); }
    // 射撃までの解除を遮る。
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
    const Vector2& GetAimScreenPosition() const override { return aim_.GetAimScreenPosition(); }
    // 銃口から遠方の照準へ向かう射線上に、近距離表示用の点を置く。
    Vector3 GetNearAimPoint() const;
    // 操縦・射撃の前と、描画用カメラ更新後にパッド照準の距離を補正する。
    // 外部から現在の武器の発射を要求する。死亡・過熱・クールダウン中は発射されない。
    void FireBullet() { weaponController_.FireBullet(); }
    void SetAssaultSight(IAssaultSight* sight) { weaponController_.SetAssaultSight(sight); }
    // 使用クラス：GameplayCollisionSystem。プレイヤー弾の衝突判定に使う一覧を返す。
    const std::vector<std::unique_ptr<PlayerBullet>>& GetBullets() const { return weaponController_.GetBullets(); }
    // 射撃発射済みを返す。
    uint64_t GetShotsFired() const { return weaponController_.GetShotsFired(); }
    // 使用クラス：GamePlayScene。生存中の敵をロックオン候補として武器側へ渡す。
    void SetHomingTargets(const std::vector<CombatTarget*>& targets) { weaponController_.SetHomingTargets(targets); }
    // 敵の破棄前に、発射済みミサイルを含む対象への参照を無効化する。
    void ClearHomingTargets() { weaponController_.ClearHomingTargets(); }
    // 使用クラス：GamePlayScene。ロック表示用の座標を引数の一覧に書き込む。
    void GetHomingLockPositions(std::vector<Vector3>& positions) const { weaponController_.GetHomingLockPositions(positions); }
    // ホーミングミサイルが選択されているかを返す。
    bool IsHomingMissileSelected() const { return weaponController_.IsHomingMissileSelected(); }
    // ミサイル再読み込みの比率を返す。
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
    bool IsDead() const override { return currentHp_ <= 0; }
    // 使用クラス：GamePlayScene。落下演出後の爆発・シーン遷移へ進めるかを返す。
    bool IsDeathExplosionReady() const { return state_ == State::Dead && deadState_.IsExplosionReady(); }
    // 落下完了後、初回の爆発再生を要求したときだけ true を返す。
    bool TryPlayDeathExplosion();
    // 使用クラス：GamePlayScene。HPのHUD表示と被弾検出に使う現在値を返す。
    int GetCurrentHp() const { return currentHp_; }
    // 使用クラス：GamePlayScene。HP表示の上限を返す。
    int GetMaxHp() const;
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    // 開発用の無敵モードを設定する。
    void SetInvincibleMode(bool isEnabled) { isInvincibleMode_ = isEnabled; }
    // 開発用の無敵モードが有効かを返す。
    bool IsInvincibleMode() const { return isInvincibleMode_; }
#endif

    // 使用クラス：GamePlayScene。弾を描画し、死亡状態や被弾中の点滅に応じて機体を描画する。
    void Draw();
    // レイトレーシングの描画対象に登録する。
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

    // エンジン排気の位置を返す。
    Vector3 GetEngineExhaustPosition() const;
    // エンジン排気の方向を返す。
    Vector3 GetEngineExhaustDirection() const;
    EffectHandle jetHandle_ = kInvalidEffectHandle;
    EffectHandle jetSparkHandle_ = kInvalidEffectHandle;
    // 武器熱量蒸気を停止する。
    void StopWeaponHeatSteam();
    EffectHandle weaponHeatSteamHandle_ = kInvalidEffectHandle;
    bool wasWeaponOverheated_ = false;
    float weaponHeatEdgeIntensity_ = 0.0f;
    float weaponOverheatFlashRemainingSeconds_ = 0.0f;
    float weaponRecoveryFlashRemainingSeconds_ = 0.0f;

    enum class State { Entry, Battle, Dead };
    // 状態の切替と開始処理を一か所で行う。
    void ChangeState(State state);
    State state_ = State::Entry;
    PlayerEntryState entryState_;
    PlayerBattleState battleState_;
    PlayerDeadState deadState_;

    // 照準の計算は専用クラスに委譲する。
    void InitializeAim() { aim_.Initialize(); }
    // マウス照準を更新する。
    void UpdateMouseAim() { aim_.UpdateMouseAim(); }
    // 照準画面の位置を許容範囲に収める。
    void ClampAimScreenPosition() { aim_.ClampAimScreenPosition(); }
    // 照準を更新する。
    void UpdateAim(const Camera& camera) { aim_.UpdateShotPoint(camera); }
    const EulerTransform& GetWeaponTransform() const override { return transform_; }
    std::optional<Vector3> GetAssaultMuzzlePosition(bool isLeft) const override;
    // 照準地点を返す。
    Vector3 GetAimPoint() const override { return aim_.GetAimPoint(); }
    // 照準レイの基準位置を返す。
    Vector3 GetAimRayOrigin() const override { return aim_.GetAimRayOrigin(); }

    // 入力方式はパッドを優先し、その他は設定された操作方式を使う。
    enum class ControlInputType { Keyboard, Mouse, Gamepad };
    struct ControlInput {
        Vector2 steering;
        float railResponse;
    };
    struct FlightActionInput {
        bool shouldActivateShield = false;
    };
    // キーボード操舵を読み取る。
    static Vector2 ReadKeyboardSteering(const Input& input);
    // 飛行行動を読み取る。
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
    // シールドの入力を反映する。
    void UpdateFlightActions(Input* input, bool isDebugMode);
    // 操作入力を読み、レール飛行か全方向飛行かに応じて移動処理を選ぶ。
    void UpdateMovement(Input* input);
    // レール基準位置と操縦によるずれを合成し、画面内に収まる機体位置を決める。
    void ApplyRailPosition();
    // 死亡や操作停止時に、速度とロールなどの移動状態を解除する。
    void StopMovement();
    // 自動移動の速度を返す。
    Vector3 GetAutomaticMovementVelocity() const;
    // ワールド速度を返す。
    Vector3 GetWorldVelocity() const override { return movement_.GetWorldVelocity(); }
    // 照準の中心からのずれにデッドゾーンと感度を反映し、操舵入力を滑らかにする。
    void UpdateSteering(const Vector2& aimPosition, const Vector2& screenSizePixels,
        bool isAllRangeMode, float deltaTimeSeconds, bool isGamepad = false);
    // 操舵を初期状態に戻す。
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
    // 生存しているかを返す。
    bool IsAlive() const { return state_ != State::Dead; }
    // 落下の状態かを返す。
    bool IsFalling() const { return state_ == State::Dead && !deadState_.IsExplosionReady(); }
    // 死亡状態と被弾中の点滅を調べ、今のフレームで機体を描画するかを返す。
    bool ShouldDraw() const;

    PlayerAim aim_;
    bool isUsingDirectGamepadControl_ = false;
    bool shouldUpdateWeaponsAfterCamera_ = false;
    // ゲームパッド操作スタイルを同期する。
    void SynchronizeGamepadControlStyle(const Input& input);
    // 直接ゲームパッド操作を返す。
    ControlInput GetDirectGamepadControl(const Input& input, float deltaTimeSeconds);

    static constexpr int kMaxHp = 10;
    int currentHp_ = kMaxHp;
    float invincibleRemainingSeconds_ = 0;
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    bool isInvincibleMode_ = false;
#endif

    ControlMode controlMode_ = ControlMode::Controller;
    // ステージのレールを返す。
    const StageRail& GetStageRail() const;
    // ステージのレールフレームを適用する。
    void ApplyStageRailFrame(const StageRailPose& pose, float distance);

    PlayerMovement movement_;
    const StageRail* stageRail_ = nullptr;
    PlayerShield shield_;

    // 使用クラス：本クラス。保持している位置・回転・拡大率を描画オブジェクトへ渡す。
    static float CalculateFlightVisualPitch(float pitchRadians);
    // 巡航脚姿勢を更新する。
    void UpdateCruiseLimbPose(Skeleton& skeleton, float steering);
    // 巡航姿勢を適用する。
    void ApplyCruisePose(Skeleton& skeleton);
    void ApplyFlightClip(Skeleton& skeleton, const Animation& clip, float time, float weight, bool additive = false);
    void AdvanceFlightClips(float deltaTime);
    // 翼ひれ姿勢を更新する。
    void UpdateWingFinPose(Skeleton& skeleton, float steering);
    // 外部の位置を設定する。
    void SetExternalPosition(const Vector3& translate, bool useFlightVisualAssist);
    // 機体の位置・回転・拡大率を描画オブジェクトへ反映する。
    void ApplyTransform(bool useFlightVisualAssist = true);

    std::unique_ptr<Object3d> object_;
    std::unique_ptr<AnimationActor> flightVisual_;
    float flightVisualBank_ = 0.0f;
    float settingsPresentationProgress_ = 1.0f;
    std::optional<EulerTransform> settingsVisualTransform_;
    Animation settingsOpenAnimation_;
    enum FlightClipIndex : size_t {
        Wingbeat, BankLeft, BankRight, UnusedFlightClip, Climb, Dive, HitReact, DeathFall, RollLeft, RollRight, FlightClipCount
    };
    // モデルに収録されたクリップ番号を維持する。
    static constexpr std::array kCruisePoseClips{ BankLeft, BankRight, Climb, Dive };
    std::array<Animation, FlightClipCount> flightClips_;
    std::array<float, HitReact> flightClipTimes_ {};
    float hitClipTime_ = -1.0f;
    float wingFinSteering_ = 0.0f;
    struct WingFinJoint {
        int32_t index;
        Quaternion restRotation;
        Vector3 restTranslation;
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
