#pragma once
#include "Engine/math/MathStruct.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Player/PlayerBullet/PlayerBullet.h"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

class DxrRenderer;

class CombatTarget;
struct Sphere;

// PlayerWeaponController
// 選択中の武器を切り替え、発射・発熱・ロックオンと生成済みのプレイヤー弾を管理する。

class Model;
class Camera;
class Input;

// PlayerWeaponController が機体側から参照する最小インターフェース（Player との循環依存を防ぐ）。
class IPlayerWeaponHost {
public:
    virtual ~IPlayerWeaponHost() = default;
    virtual const EulerTransform& GetWeaponTransform() const = 0;
    virtual bool IsDead() const = 0;
    virtual const Vector3& GetFlightForward() const = 0;
    virtual const Vector2& GetAimScreenPosition() const = 0;
    virtual Vector3 GetAimPoint() const = 0;
    virtual Vector3 GetAimRayOrigin() const = 0;
    virtual Vector3 GetWorldVelocity() const = 0;
    virtual std::optional<Vector3> GetAssaultMuzzlePosition(bool) const { return std::nullopt; }
};

class IAssaultSight {
public:
    virtual ~IAssaultSight() = default;
    virtual bool IsAssaultPathBlocked(const Sphere& bullet, const Vector3& movement) = 0;
};

class PlayerWeaponController {
public:
    // 機体の姿勢と状態を参照する。参照先のホストは、この管理クラスより長く生存する必要がある。
    explicit PlayerWeaponController(const IPlayerWeaponHost& player);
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
    // 弾を描画する。
    void DrawBullets();
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer);
    // 弾を返す。
    const std::vector<std::unique_ptr<PlayerBullet>>& GetBullets() const { return bullets_; }
    // 射撃発射済みを返す。
    uint64_t GetShotsFired() const { return shotsFired_; }
    // 現在の候補一覧を共有データへ反映し、弾が対象の生存を確認できるようにする。
    void SetHomingTargets(const std::vector<CombatTarget*>& targets);
    void SetAssaultSight(IAssaultSight* sight) { assaultSight_ = sight; }
    // 追尾対象を消去する。
    void ClearHomingTargets();
    // 追尾ミサイル選択中だけ、ロック表示に必要な敵の位置を書き出す。
    void GetHomingLockPositions(std::vector<Vector3>& positions) const;
    // ロック対象と前回の押下状態を消し、次の射撃入力を新しく受け付ける。
    void ResetHomingLock();
    // ホーミングミサイルのクールダウンを即時完了させる（QTE・演出用）。
    void ResetHomingCooldown() { homingCooldownRemainingSeconds_ = 0.0; }
    // 誘導ミサイル選択中の状態かを返す。
    bool IsHomingMissileSelected() const { return currentWeapon_ == kWeaponHomingMissile; }
    // ミサイル再読み込みの比率を返す。
    float GetMissileReloadRatio() const;
    // 現在武器の名前を返す。
    const char* GetCurrentWeaponName() const;
    // 熱量の比率を返す。
    float GetHeatRatio() const { return heatGauge_; }
    // Player の照準表示用に、機体中央を基準としたワールド座標を返す。
    // 左右交互に発射しても、照準表示は左右に揺れない。
    Vector3 CalculateMuzzlePosition() const;
    // プレイヤー武器コントローラーがオーバーヒート中かを返す。
    bool IsOverheated() const { return isOverheated_; }
#ifdef _DEBUG
    // 照準レイと銃口からの射線を線で表示し、狙いのずれを確認できるようにする。
    void DrawAimDebugLines();
#endif

private:
    // プレイヤー武器リセットテストを実行する。
    friend bool RunPlayerWeaponResetTests();
    // プレイヤー武器ポリモーフィズムテストを実行する。
    friend bool RunPlayerWeaponPolymorphismTests();
    // 追尾無効化テストを実行する。
    friend bool RunHomingInvalidationTests();
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();
    friend struct PlayerWeaponHeatTestAccess;
    struct FireInput {
        bool isHeld;       // 有効な長押し
        bool isTriggered;  // 有効な押した瞬間
    };
    struct HomingTarget {
        CombatTarget* target = nullptr;
        int32_t partIndex = 0;
        // 各メンバーを比較して同じ値かを返す。
        bool operator==(const HomingTarget&) const = default;
    };
    struct HomingLockCandidate {
        HomingTarget target;
        float screenDistanceSquared;
    };
    // 射撃入力を読み取る。
    FireInput ReadFireInput(Input* input);
    // 戦闘の状態を初期状態に戻す。
    void ResetCombatState();
    // アサルトは押した瞬間と、押し続けた時間に応じて連射する。
    void UpdateAssaultInput(float deltaTimeSeconds, bool isFireHeld, bool isTriggered);
    // ホーミングは押している間にロックし、離した瞬間に発射する。
    void UpdateHomingInput(bool isFireHeld);
    // 連射中の過熱猶予と、射撃停止中・過熱中の冷却を進める。
    void UpdateAssaultHeat(float deltaTimeSeconds, bool isAssaultFireActive);
    // アサルト一発分の熱量を加え、満タンになったときの猶予を準備する。
    void AddShotHeat();
    // 熱量が高いほど威力を増やす。発射時点の熱量でその弾の威力を決める。
    int GetShotDamage(int baseDamage) const;
    // 押下中のロック更新と、ボタンを離した瞬間の発射要求を判定する。
    bool UpdateHomingFireInput(bool isFireHeld, bool isEnabled, Camera* camera,
        const Vector3& position, const Vector3& forward, const Vector2& aimPosition);
    // 前方距離と画面上の照準との近さを調べ、条件を満たす部位を上限数までロックする。
    void UpdateHomingTargets(bool isLocking, Camera* camera, const Vector3& position,
        const Vector3& forward, const Vector2& aimPosition);
    // ロック対象の管理と発射タイミング。
    static bool CompareHomingLockCandidates(const HomingLockCandidate& left, const HomingLockCandidate& right);
    // 無効追尾ロックを取り除く。
    void RemoveInvalidHomingLocks();
    // 生存中のロック対象の位置を集め、画面のロックマーカー表示に使う。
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
    // クールダウンの残り時間を減らし、0未満になった場合は0に揃える。
    void UpdateCooldowns(float deltaTimeSeconds);
    // 選択中の武器が発射可能かどうかを返す。クールダウン中はfalse。
    bool IsWeaponReady() const;
    // 発射後に、選択中の武器のクールダウンを開始する。
    void StartCooldown();
    // 要求済み射撃の数を返す。
    int GetRequestedShotCount(bool isHeld, bool isTriggered, float deltaTimeSeconds);
    // 武器に弾を生成させ、熱量の色・銃口位置・照準方向・機体速度を反映して所有する。
    void FireSingleBullet(const HomingTarget& homingTarget);
    struct ConeRayTarget {
        Vector3 point;
        float weight;
    };
    std::optional<ConeRayTarget> FindConeRayPoint(const Sphere& muzzle, float speedPerFrame,
        const Vector3& rayOrigin, const Vector3& aimPoint) const;
    IAssaultSight* assaultSight_ = nullptr;
    // 発射処理で使う、今回の弾が実際に出るワールド座標を返す。
    Vector3 CalculateShotMuzzlePosition() const;

    const EulerTransform& transform_;
    const IPlayerWeaponHost& player_;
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
    int currentWeapon_ = kWeaponAssault;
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

