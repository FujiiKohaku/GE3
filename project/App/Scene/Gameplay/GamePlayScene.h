// ステージ進行の中心。プレイヤー・敵・ボス・背景・HUD・演出を組み合わせて更新する。
#pragma once
#include "Engine/PostEffect/VolumetricCloud/VolumetricCloudSettings.h"
#if defined(ENABLE_DEVELOPMENT_TOOLS)
#include "externals/json.hpp"
#include "Engine/Development/CodexEditorClient.h"
#include "Engine/debugcamera/DebugCameraController.h"
#endif

#include "App/Game/Camera/CameraPreferences.h"
#include "App/Game/Camera/GameplayCameraController.h"
#include "App/Game/Collision/GameplayCollisionSystem.h"
#include "App/Game/Enemy/Bullet/EnemyBulletManager.h"
#include "App/Game/Enemy/Bullet/EnemyBulletTrailRenderer.h"
#include "App/Game/Enemy/EnemySpawner.h"
#include "App/Game/Gimmick/RecoveryItems.h"
#include "App/Game/Player/Player.h"
#include "App/Game/Player/PlayerHud.h"
#include "App/Game/Stage/FishSchool.h"
#include "App/Game/Stage/Seabirds.h"
#include "App/Game/Stage/StageCatalog.h"
#include "App/Game/Stage/StageFloor.h"
#include "App/Game/Stage/StageRail.h"
#include "App/Game/Stage/StageUnderwaterPresentation.h"
#include "App/Game/Tutorial/TutorialController.h"
#include "App/Game/UI/BossHpHud.h"
#include "App/Game/UI/BossNamePresentation.h"
#include "App/Game/UI/CircuitVisorHud.h"
#include "App/Game/UI/RailBranchHud.h"
#include "App/Game/UI/ScoreHud.h"
#include "App/Game/UI/StageObjectiveBanner.h"
#include "App/Scene/Common/BaseScene.h"
#include "App/Scene/Common/SceneManager.h"
#include "Engine/Animation/PlayAnimation.h"
#include "Engine/LevelEditor/LevelData.h"
#include "Pause/PauseMenu.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class BaseBoss;
class BaseEnemy;
class BossEncounterController;
class Camera;
class DebugCameraController;
class EditorManager;
class ElectricGate;
class EnemyBullet;
class Input;
class Model;
class Object3d;
class SavePoint;
class SceneObjectManager;
class SkinningObject3d;
class SkyBox;
class Sprite;
class Text;
class TutorialCommPanel;
class WaterPillars;

namespace GamePlaySceneTuning {
// Named tuning values; keep literals and their types unchanged.
inline constexpr Vector4 kGetShadowSettingslightColor = { 0.90f, 0.96f, 1.0f, 1.0f };
inline constexpr Vector4 kGetShadowSettingsambientColor = { 0.40f, 0.52f, 0.68f, 0.24f };
inline constexpr float kDefaultsRailSpeedDefault = 0.5f;
inline constexpr float kDefaultsCameraOffsetY = 5.0f;
inline constexpr float kDefaultsCameraOffsetZ = 30.0f;
inline constexpr float kDefaultsPointRadiusDefault = 10.0f;
inline constexpr float kDefaultsSpotDistanceDefault = 7.0f;
inline constexpr float kDefaultsCollisionDrawDistanceDefault = 500.0f;
inline constexpr float kDefaultsPaintEffectDurationDefault = 5.5f;
}

struct LevelData;

class GamePlayScene : public BaseScene, private IAssaultSight {
public:
    // ゲームプレイシーンのインスタンスを作る。
    explicit GamePlayScene(const std::string& stageId = "stage01", bool shouldStartInTraining = false,
        bool shouldStartInOpening = false);
    ~GamePlayScene() override;

    // ステージ01訓練を作成する。
    static std::unique_ptr<GamePlayScene> CreateStage01Training();

    bool SupportsProgressiveLoading() const override { return true; }
    // 分岐案内の文字をロード画面で準備する。シーン初期化前に呼び出せる。
    void PrepareLoadingFont() const override;
    // ロードリソースを開始する。
    void BeginLoadingResources() override;
    // 敵弾軌跡を準備する。
    void PrepareEnemyBulletTrails() override;
    // ロードリソースを更新する。
    void UpdateLoadingResources() override;
    // ロードリソースの進行度を返す。
    float GetLoadingResourceProgress() const override;
    // ロードリソースの準備ができているかを返す。
    bool AreLoadingResourcesReady() const override;
    // ロードアセットがあるかを返す。
    bool HasLoadingAssets() const override { return !loadingAssets_.empty(); }
    std::string GetLoadingStageLabel() const override { return stageId_; }
    // ステージのIDを返す。
    const std::string& GetStageId() const { return stageId_; }
    // リソース先読みの有効・無効を設定する。
    void SetResourcePreloadEnabled(bool isEnabled) { isResourcePreloadEnabled_ = isEnabled; }
    // ステージ開始演出を有効にするかを設定する。
    void SetStageOpeningEnabled(bool isEnabled) { isStageOpeningEnabled_ = isEnabled; }
    // レベルメッシュカリングの有効・無効を設定する。
    void SetLevelMeshCullingEnabled(bool isEnabled) { isLevelMeshCullingEnabled_ = isEnabled; }
    // 海視錐台カリングの有効・無効を設定する。
    void SetOceanFrustumCullingEnabled(bool isEnabled) { isOceanFrustumCullingEnabled_ = isEnabled; }
    // 海詳細波LODの有効・無効を設定する。
    void SetOceanFineWaveLodEnabled(bool isEnabled) { isOceanFineWaveLodEnabled_ = isEnabled; }
    // レベルメッシュ変換キャッシュの有効・無効を設定する。
    void SetLevelMeshTransformCachingEnabled(bool isEnabled) { isLevelMeshTransformCachingEnabled_ = isEnabled; }
    // 敵弾障害物大まかなの段階の有効・無効を設定する。
    void SetEnemyBulletObstacleBroadPhaseEnabled(bool isEnabled) { isEnemyBulletObstacleBroadPhaseEnabled_ = isEnabled; }

    // チェックポイント保存状態を初期化する。
    static void ClearCheckpoint();
    // ステージ設定を読み、機体・敵・ボス・背景・UIと演出をプレイ開始状態へ揃える。
    void Initialize() override;

    // プレイ専用の演出や外部登録を終了し、シーンのリソースを片付ける。
    void Finalize() override;

    // ポーズや演出の状態を確認し、レール・機体・敵・判定・カメラ・UIを更新する。
    void Update() override;

    // 照準・HP・得点・通信パネルなど、画面に重ねる情報を描画する。
    void Draw2D() override;
    // 背景・ステージ・機体・敵などの立体物を、各描画経路へ渡す。
    void Draw3D() override;
    // レイトレーシングに参加する立体物を登録する。通常描画の可視判定とは別に扱う。
    bool SubmitRaytracingScene(DxrRenderer& renderer) override;
    // 影を生成するためにモデルを描画する。
    void DrawShadow(ShadowMapRenderer& renderer) override;
    // 影の設定を返す。
    ShadowSettings GetShadowSettings() const override { return stageSettings_.shadows; }
    // このシーンで使用するパーティクルを描画する。
    void DrawParticle() override;
    // ImGuiの編集・確認用UIを描画する。
    void DrawImGui() override;
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    // 開発カーソルが必要かを返す。
    bool WantsDevelopmentCursor() const override { return enemyPlacementOpen_ || enemyPlacementToolbarHovered_; }
#endif
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    // F2 開発ツールウィンドウへスプライン・ワープマップのデータ供給とワープ処理を登録する。
    void RegisterSplineWarpTool();
    // 開発ツールから指定したレール距離へ安全にワープする。
    void WarpToRailDistanceForDev(float targetDistance);
#endif
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    // 開発用パネルへこのシーンを登録し、内部状態の確認や設定変更を受け付ける。
    void RegisterDevelopmentPanel();
    // 開発用パネルに表示する操作項目をJSONとして組み立てる。
    nlohmann::json GetDevelopmentControls() const;
    // 開発パネルからの真偽値変更を、共通の設定反映処理へ渡す。
    bool SetDevelopmentBool(const std::string& key, bool isEnabled);
    // 開発パネルからの数値変更を、共通の設定反映処理へ渡す。
    bool SetDevelopmentNumber(const std::string& key, double value);
    // 開発パネルで指定されたコマンドを実行する。
    bool ExecuteDevelopmentCommand(const std::string& key);
    // シーンの現在状態を、開発パネル向けのJSONへまとめる。
    nlohmann::json GetDevelopmentState() const;
    // シーンの開発用状態をJSON文字列に変換する。
    std::string GetDevelopmentStateJson() const;
    // 指定されたキーと値を調べ、対応する検証用設定や操作へ反映する。
    bool ApplyDevelopmentAction(const std::string& key, const std::string& value);
#endif

private:
#if defined(KOHAKU_RENDER_TESTS)
    friend class ShadowTestStage;
    // ゲームプレイライフサイクルテストを実行する。
    friend bool RunGameplayLifecycleTests();
#endif
    // プレイヤーと敵の当たり判定
    static constexpr float kPlayerEnemyCollisionRadius = 2.0f;
    static constexpr float kPlayerBulletEnemyCollisionRadius = 4.0f;


    // カメラシェイク
    static constexpr float kCameraShakeFadeDuration = 5.0f;
    static constexpr float kPlayerDamageShakeDurationSeconds = 0.8f;
    static constexpr float kPlayerDamageShakeStrength = 0.0085f;
    static constexpr float kShieldDeflectShakeDurationSeconds = 0.09f;
    static constexpr float kShieldDeflectShakeCooldownSeconds = 0.14f;
    static constexpr float kShieldDeflectShakeStrength = 0.0022f;
    static constexpr float kPlayerDamageFlashDurationSeconds = 0.35f;
    static constexpr float kPlayerDamageFlashStrength = 0.85f;

    // 水柱ヒット時の画面水滴
    static constexpr float kWaterDropEffectDuration = 4.0f;

    std::string stageId_ = "stage01";
    bool shouldStartInTraining_ = false;
    StageSettings stageSettings_;
    enum class LoadingAssetType { Texture, LinearTexture, Model, FlightAnimation };
    struct LoadingAsset {
        LoadingAssetType type;
        std::string path;
    };
    // ステージの設定を読み込む。
    void LoadStageSettings();
    std::vector<LoadingAsset> loadingAssets_;
    std::unique_ptr<LevelData> preparedLevelData_;
    std::vector<LevelData::SwarmWaveData> swarmWaves_;
    std::optional<Animation> preparedFlightAnimation_;
    std::size_t nextLoadingAssetIndex_ = 0;
    double loadingAssetCpuMs_ = 0.0;
    double maxLoadingAssetCpuMs_ = 0.0;
    std::string slowestLoadingAsset_;
    bool hasLoadedStageSettings_ = false;
    bool hasPreparedEnemyBulletTrails_ = false;
    bool isResourcePreloadEnabled_ = true;

    // 配置データの種類に応じてモデル・障害物・トリガーなどを生成する。
    void CreateLevelObjects(const LevelData& levelData);
    // レベルから生成したオブジェクトと、それに付随する判定情報を破棄する。
    void ClearLevelObjects();
    // 衝突システムの結果を受け取り、得点・ダメージ演出・ステージイベントへ反映する。
    void CheckCollision(const Vector3& previousPlayerPosition);
    // ペイント弾の命中を受けて、画面に付着したような表示を開始する。
    void StartPaintHitEffect();
    // 水滴が画面に付く演出を開始する。
    void StartWaterDropEffect();
    // 水滴演出の経過時間と表示の強さを更新する。
    void UpdateWaterDropEffect();
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    // 開発中に障害物・敵・トリガーの当たり判定を可視化する。
    void DrawCollisionDebug();
#endif
    // HUD と水中演出を、カメラ更新後の情報で更新する。
    void UpdateRailBranchPresentation(float distance);
    // 水面照明の設定を返す。
    StageUnderwaterLightingSettings GetSurfaceLightingSettings() const;
    // エンカウンターが所有しているボスを参照する。シーン自身はボスを所有しない。
    BaseBoss* GetActiveBoss() const;

    // Updateメソッドの処理分割用ヘルパー関数
    float AdvanceRailDistance();
    // ステージオープニングを開始する。
    void BeginStageOpening();
    // 描画オープニング敵が必要かを返す。
    bool ShouldDrawOpeningEnemy(const BaseEnemy& enemy) const;
    // ステージオープニング撤退を開始する。
    void BeginStageOpeningRetreat();
    // ステージオープニングを完了する。
    void FinishStageOpening();
    // ステージオープニング戦闘を消去する。
    void ClearStageOpeningCombat();
    // 機体とレールに追従する視点を作り、旋回によるカメラ演出を加える。
    void ConfigureMainGameplayCamera();
    // ボス遭遇に設定を反映する。
    void ConfigureBossEncounter(const std::string& bossType, float spawnDistance,
        const Vector3& spawnPosition, bool shouldExtendRail);
    // ステージ1の浮上完了地点へ移動する確認用処理。
    void WarpToSurfaceExit();
    // レール上の基準姿勢とプレイヤー操作を合わせて機体の位置・向きを更新する。
    StageRailPose UpdatePlayerTransform(float railDistance, bool isRuinsEntry = false);
    // 大遺跡の手前で、既存の進路に沿いながら機体を縦の弧で飛ばす。
    StageRailPose UpdateRuinsEntry(float nextRailDistance);
    // 機体とレールに追従する視点を作り、旋回によるカメラ演出を加える。
    void UpdateCamera(const Vector3& position, const Vector3& forward,
        const Vector3& railRight, const Vector3& railUp, float railDistance);
    // 被弾や演出による揺れの強さを更新し、画面効果に反映する。
    void UpdateCameraShakePostEffect();
    // 衝突判定後のHP変化から、赤い周辺効果と短い被弾シェイクを更新する。
    void UpdatePlayerDamagePostEffects();
    // ゲームプレイ中のコントローラー振動を要求する。
    void TriggerGameplayRumble(float leftMotor, float rightMotor, float durationSeconds);
    // プレイ中の画面効果を組み合わせる。
    void ConfigureGameplayPostEffects();
    // ステージに指定された照明・霧・画面効果のプリセットを適用する。
    void ApplyStageVisualPreset();
    // 開発用パネルで指定した照明設定を描画へ反映する。
    void ApplyDevelopmentLighting();
    // プレイ専用の画面効果を解除し、次の画面へ設定を残さないようにする。
    void ResetGameplayPostEffects();
    // 機体に追従している噴射エフェクトを停止し、参照を解除する。
    // ボスの部位HPを表示用の割合へ変換し、HPバーの表示状態を更新する。
    void InitializeStageObjectiveBanner();
    // レールの向きと床の高さに合わせて、通過式チェックポイントを配置する。
    void InitializeSavePoints();
    // レールに直交する向きで、電撃ゲートの見た目確認用オブジェクトを配置する。
    void InitializeElectricGates();
    // ステージ内で出現する水柱の配置と出現条件を準備する。
    void InitializeWaterPillars();

    std::unique_ptr<SceneObjectManager> sceneObjectManager_;
    bool IsAssaultPathBlocked(const Sphere& bullet, const Vector3& movement) override;
    std::unique_ptr<GameplayCollisionSystem> gameplayCollisionSystem_;
    bool isEnemyBulletObstacleBroadPhaseEnabled_ = true;
    bool isDashVerification_ = false;
    int dashVerificationPhase_ = -1;

    int test_ = 0;
    std::unique_ptr<EditorManager> editorManager_;
    std::unique_ptr<StageRail> stageRail_;
    bool isStageOpeningActive_ = false;
    bool shouldStartInOpening_ = false;
    std::vector<std::unique_ptr<BaseEnemy>> mainEnemiesAfterOpening_;
    bool isStageOpeningEnabled_ = true;
    bool isStageOpeningRetreating_ = false;
    GameplayCameraController gameplayCamera_;
    RailBranchHud railBranchHud_;
    StageUnderwaterPresentation underwaterPresentation_;
    float railDistance_ = 0.0f;
    float railSpeed_ = GamePlaySceneTuning::kDefaultsRailSpeedDefault;
    // カメラ / デバッグカメラコントローラー
    std::unique_ptr<Camera> camera_;
    std::unique_ptr<DebugCameraController> debugCameraController_;
    // 3dオブジェクト

    StageFloor stageFloor_;
    FishSchool fishSchool_;
    Seabirds seabirds_;
    std::unique_ptr<WaterPillars> waterPillars_;
    std::unique_ptr<Object3d> droneObj_;
    std::unique_ptr<SkyBox> skyBox_;
    std::unique_ptr<SkinningObject3d> skinningPlayer_;
    std::vector<std::unique_ptr<Object3d>> levelObjects_;
    bool isLevelMeshCullingEnabled_ = true;
    bool isOceanFrustumCullingEnabled_ = true;
    bool isOceanFineWaveLodEnabled_ = true;
    bool isLevelMeshTransformCachingEnabled_ = true;
    std::vector<DestructibleLevelObject> destructibleLevelObjects_;
    std::vector<StageTrigger> stageTriggers_;

    RecoveryItems recoveryItems_;
    struct SavedCheckpoint {
        std::string stageId;
        float railDistance = 0.0f;
        bool isActive = false;
    };
    static SavedCheckpoint savedCheckpoint_;
    std::vector<std::unique_ptr<SavePoint>> savePoints_;
    std::vector<std::unique_ptr<ElectricGate>> electricGates_;

    // player
    std::unique_ptr<Player> player_;
    static inline Player::ControlMode controlMode_ = Player::ControlMode::Controller;
    static inline float mouseSensitivity_ = 1.0f;

    // 2dオブジェクト
    std::unique_ptr<Sprite> testSprite_;
    PlayerHud playerHud_;
    StageObjectiveBanner stageObjectiveBanner_;
    BossHpHud bossHpHud_;
    BossNamePresentation bossNamePresentation_;
    CircuitVisorHud circuitVisorHud_;
    ScoreHud scoreHud_;

    Vector3 cameraRotate_ = { 0.0f, 0.0f, 0.0f };
    Vector3 ruinsEntryStartOffset_ {};
    EnemySpawner enemySpawner_;
    Vector3 cameraOffset_ = {
        0.0f,
        GamePlaySceneTuning::kDefaultsCameraOffsetY,
        -GamePlaySceneTuning::kDefaultsCameraOffsetZ
    };

    float followX_ = 0.35f;
    float followY_ = 0.35f;
    // エネミー配列
    std::vector<std::unique_ptr<BaseEnemy>> enemies_;
    EnemyBulletManager enemyBulletManager_;
    EnemyBulletTrailRenderer enemyBulletTrailRenderer_;

    // エイム用仮想カメラ
    std::unique_ptr<Camera> aimCamera_;

    // エネミー・弾モデル
    Model* enemyModel_ = nullptr;
    Model* enemyBulletModel_ = nullptr;

    // カメラオフセット定数
    CameraPreferences cameraPreferences_;
    bool cameraSaveSucceeded_ = true;
    // カメラ環境設定を適用する。
    void ApplyCameraPreferences();
    // 追従カメラをレールより少し低い位置に置く。
    // center so the player is framed against the horizon instead of seen
    // from above.

    // カメラパラメータ (プレイヤー上下移動連動用)

    // ボス戦用
    std::unique_ptr<BossEncounterController> bossController_;
    bool showIceJellyfishCollision_ = true;
    bool isLightEnabled_ = true;
    Vector4 lightColor_ = GamePlaySceneTuning::kGetShadowSettingslightColor;
    float lightIntensity_ = 0.90f;
    Vector3 lightDir_ = { -0.35f, -0.82f, 0.45f };
    Vector4 ambientColor_ = GamePlaySceneTuning::kGetShadowSettingsambientColor;
    bool pointEnabled_ = true;
    Vector4 pointColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vector3 pointPos_ = { 0.0f, 2.0f, 0.0f };
    float pointIntensity_ = 1.0f;
    float pointRadius_ = GamePlaySceneTuning::kDefaultsPointRadiusDefault;
    float pointDecay_ = 1.0f;
    bool spotEnabled_ = true;
    Vector4 spotColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vector3 spotPos_ = { 0.0f, 0.0f, 0.0f };
    Vector3 spotDir_ = { -1.0f, 0.0f, 0.0f };
    float spotIntensity_ = 4.0f;
    float spotDistance_ = GamePlaySceneTuning::kDefaultsSpotDistanceDefault;
    float spotDecay_ = 2.0f;
    float spotAngleDeg_ = 60.0f;
    float spotFalloffStartDeg_ = 30.0f;
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    bool isDevelopmentPaused_ = false;
    bool stepDevelopmentFrame_ = false;
    bool showRailDebug_ = false;
    bool showCollisionDebug_ = false;
    bool showPlayerCollision_ = true;
    bool showEnemyCollision_ = true;
    bool showStageCollision_ = true;
    bool showBulletCollision_ = false;
    bool collisionOverlay_ = true;
    float collisionDrawDistance_ = GamePlaySceneTuning::kDefaultsCollisionDrawDistanceDefault;
#endif
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    // 敵配置エディターを描画する。
    void DrawEnemyPlacementEditor();
    // Codex用の配置チャットを描画する。
    void DrawCodexPlacementChat(nlohmann::ordered_json* enemy);
    // 敵配置のモードを設定する。
    void SetEnemyPlacementMode(bool enabled);
    bool enemyPlacementOpen_ = false;
    bool enemyPlacementToolbarHovered_ = false;
    DebugCameraController enemyPlacementCamera_;
    Vector3 enemyPlacementReturnPosition_{};
    Vector3 enemyPlacementReturnRotation_{};
    nlohmann::ordered_json enemyPlacementLayout_;
    std::string enemyPlacementSource_;
    std::string enemyPlacementStatus_;
    int selectedEnemyPlacement_ = -1;
    bool enemyPlacementDirty_ = false;
    bool placingNewEnemy_ = false;
    int selectedSwarmWave_ = 0;
    int newEnemyType_ = 0;
    float newEnemyDistance_ = 80.0f;
    int strafeEditPoint_ = 0;
    int strafePreviewSelection_ = -1;
    float strafePreviewTime_ = 0.0f;
    bool strafePreviewPlaying_ = false;
    bool strafePreviewActive_ = false;
    bool strafePreviewVisible_ = false;
    std::unique_ptr<Object3d> strafePreviewModel_;
    CodexEditorClient codexPlacementClient_;
    bool codexPlacementChatOpen_ = false;
    bool codexPlacementTargetWave_ = false;
    bool codexPendingWave_ = false;
    bool codexUndoWave_ = false;
    char codexPlacementInput_[2048]{};
    std::vector<std::pair<std::string, std::string>> codexPlacementHistory_;
    nlohmann::ordered_json codexPendingEnemy_;
    nlohmann::ordered_json codexUndoEnemy_;
    nlohmann::ordered_json codexAppliedEnemy_;
    int codexPendingIndex_ = -1;
    int codexUndoIndex_ = -1;
#endif

    // カメラシェイク演出用
    float cameraShakeTime_ = 0.0f;
    float shieldShakeCooldownSeconds_ = 0.0f;
    float cameraShakeStrength_ = 0.0f;
    float cameraShakeDuration_ = 0.0f;

    // ペイントポストエフェクト用
    bool isPaintEffectActive_ = false;
    float paintEffectTimer_ = 0.0f;
    float paintEffectDuration_ = GamePlaySceneTuning::kDefaultsPaintEffectDurationDefault;

    // 水柱ヒット時の画面水滴用
    float waterDropEffectTimer_ = 0.0f;

    // 被弾フラッシュ・バイザー演出用
    float damageFlashRemainingSeconds_ = 0.0f;
    float damageChromaticRemainingSeconds_ = 0.0f;
    float visorGlitchRemainingSeconds_ = 0.0f;
    float visorGlitchDamageTint_ = 0.0f;
    float visorCrackFlashRemainingSeconds_ = 0.0f;
    float shieldVisorGlow_ = 0.0f;
    float shieldDeflectPulseRemainingSeconds_ = 0.0f;
    float shieldBreakEffectRemainingSeconds_ = 0.0f;
    uint64_t lastShieldDeflectCount_ = 0;
    uint64_t lastShieldBreakCount_ = 0;
    bool hasLastShieldCounters_ = false;
    float electricGateShockRemainingSeconds_ = 0.0f;
    float lowHpPulseElapsedSeconds_ = 0.0f;
    int lastPlayerHp_ = 0;
    float gameplayRumbleRemainingSeconds_ = 0.0f;
    float gameplayRumbleLeft_ = 0.0f;
    float gameplayRumbleRight_ = 0.0f;

    // プレイヤー爆発後、ゲームオーバー画面へ移るまでの待機時間
    float playerDeathAfterExplosionTimer_ = 0.0f;

    // ステージを描画したまま機体へ回り込み、リザルトを重ねる。
    void BeginClearPresentation();
    // クリア演出を更新する。
    void UpdateClearPresentation();
    // クリアカメラを更新する。
    void UpdateClearCamera(float deltaTimeSeconds);
    // クリア演出を描画する。
    void DrawClearPresentation() const;
    float clearPresentationSeconds_ = 0.0f;
    bool hasSkippedClearResults_ = false;
    float clearExitSeconds_ = -1.0f;
    std::uint32_t defeatedTargetCount_ = 0;
    Vector3 clearCameraStartPosition_ {};
    Vector3 clearCameraStartRotation_ {};
    Vector3 clearCameraStartTarget_ {};
    Vector3 clearFlightStartPosition_ {};
    Vector3 clearFlightDirection_ {};
    float clearFlightSpeedUnitsPerSecond_ = 0.0f;
    Vector3 clearPlayerBoundsCenter_ {};
    float clearPlayerBoundsRadius_ = 1.0f;
    float clearCameraStartFov_ = 0.45f;
    std::unique_ptr<Sprite> clearFadeSprite_;
    std::unique_ptr<Sprite> clearIllustration_;
    std::vector<std::unique_ptr<Sprite>> clearStars_;
    std::unique_ptr<Sprite> clearTitleBand_;
    std::unique_ptr<Sprite> clearStageBand_;
    std::unique_ptr<Sprite> clearScoreBand_;
    std::unique_ptr<Sprite> clearDefeatedBand_;
    std::unique_ptr<Sprite> clearReturnBand_;
    std::unique_ptr<Text> clearTitleText_;
    std::unique_ptr<Text> clearStageText_;
    std::unique_ptr<Text> clearScoreLabel_;
    std::unique_ptr<Text> clearScoreValue_;
    std::unique_ptr<Text> clearDefeatedLabel_;
    std::unique_ptr<Text> clearDefeatedValue_;
    std::unique_ptr<Text> clearReturnText_;


    // ポーズメニュー（TABキー）関連
    CloudWake cloudWake_ {};
    void UpdateCloudWake(float deltaTimeSeconds);
    bool isPaused_ = false;
    std::vector<PostEffectInfo> prePausePostEffects_;
    // ポーズ前の画面効果を保存し、再開時に登録順・有効状態も復元する。
    void SetPaused(bool isPaused);
    PauseMenu pauseMenu_;
    // ポーズメニュー行動を処理する。
    void HandlePauseMenuAction(PauseMenuAction action);
    // ポーズマウス感度を調整する。
    void AdjustPauseMouseSensitivity(float amount);
    // ポーズ操作のモードのオンとオフを切り替える。
    void TogglePauseControlMode();
    // ポーズカメラプリセットを順に切り替える。
    void CyclePauseCameraPreset(int direction);
    // ポーズカメラの距離を調整する。
    void AdjustPauseCameraDistance(float amount);
    // ポーズカメラ視野角を調整する。
    void AdjustPauseCameraFov(float amount);
    // 訓練の開始・成功・完了を示す表示と演出を準備する。
    void InitializeTutorialPresentation();
    // チュートリアルの進行に合わせて案内を切り替え、開始や完了の演出を進める。
    bool UpdateTutorialPresentation();
    std::unique_ptr<Text> tutorialTitleText_;
    std::unique_ptr<TutorialCommPanel> tutorialCommPanel_;
    TutorialController tutorialController_;
    std::shared_ptr<int> tutorialDefeatedTargets_;
    int tutorialTargetStep_ = -1;
    float tutorialGateDistance_ = -1.0f;
    std::unique_ptr<Text> tutorialSkipText_;
    std::unique_ptr<Sprite> tutorialExitOverlay_;
    float tutorialExitTime_ = -1.0f;
    float tutorialIntroTime_ = 0.0f;
    bool tutorialExitQueued_ = false;
    // チュートリアルHUDを初期化する。
    void InitializeTutorialHud();
    // チュートリアル練習を更新する。
    void UpdateTutorialPractice(const Input& input);
    // 接続済み訓練アセットを予約する。
    void QueueConnectedTrainingAssets();
    // 接続済み訓練を開始する。
    void BeginConnectedTraining();
    // 接続済み訓練を完了する。
    void FinishConnectedTraining();
    enum class OpeningQtePhase {
        Inactive,
        ShieldPending,
        ShieldEntry,
        ShieldIncoming,
        ShieldRelease,
        ShieldSuccess,
        HomingPending,
        HomingEntry,
        HomingSwitchWeapon,
        HomingLock,
        HomingBarrage,
        HomingClear,
        Completed
    };
    void ResetOpeningQteState();
    void UpdateOpeningQte(const Input& input);
    void EnsureOpeningQteUi();
    void ShowOpeningQteKeycap(
        const Vector2& center,
        const std::string& keyLabel,
        const std::string& counterText,
        float actionMode,
        float inputShape,
        const Vector4& accentColor,
        bool attachWings = true);
    void ClearOpeningQtePromptText();
    void UpdateOpeningQteRingFeather(const Vector2& ringCenter, float offsetRadius, const Vector4& tint);
    void TriggerOpeningQteRumble(const Input& input, float leftMotor, float rightMotor, float durationSeconds);
    void UpdateOpeningQteShieldPhase(
        const Input& input,
        float unscaledDt,
        float scaledDt,
        float& targetTimeScale,
        float& targetVignette);
    void UpdateOpeningQteHomingPhase(
        const Input& input,
        float& targetTimeScale,
        float& targetVignette);
    void DrawOpeningQteSprites() const;
    void DrawOpeningQteText() const;
    bool IsOpeningQteRunning() const {
        return openingQtePhase_ != OpeningQtePhase::Inactive &&
            openingQtePhase_ != OpeningQtePhase::Completed;
    }
    OpeningQtePhase openingQtePhase_ = OpeningQtePhase::Inactive;
    std::unique_ptr<EnemyBullet> shieldPracticeBullet_;
    std::unique_ptr<Sprite> openingQteRingSprite_;
    std::unique_ptr<Sprite> openingQteBadgeSprite_;
    std::unique_ptr<Sprite> openingQteSwitchPlateSprite_;
    std::unique_ptr<Sprite> openingQteLeftFeatherSprite_;
    std::unique_ptr<Sprite> openingQteRightFeatherSprite_;
    std::unique_ptr<Sprite> openingQteRingFeatherSprite_;
    std::unique_ptr<Sprite> openingQteAssaultIconSprite_;
    std::unique_ptr<Sprite> openingQteHomingIconSprite_;
    std::unique_ptr<Sprite> openingQteAimGuideSprite_;
    std::array<std::unique_ptr<Sprite>, 4> openingQteTargetGuides_{};
    std::unique_ptr<Text> openingQtePromptText_;
    std::unique_ptr<Text> openingQteSubText_;
    std::unique_ptr<Text> openingQteAimGuideLabelText_;
    bool isOpeningQteRingVisible_ = false;
    bool isOpeningQteBadgeVisible_ = false;
    bool isOpeningQteFeathersVisible_ = false;
    bool isOpeningQteWeaponPreviewVisible_ = false;
    bool isOpeningQteAimGuideVisible_ = false;
    std::array<bool, 4> openingQteTargetGuideVisible_{};
    float openingQtePhaseSeconds_ = 0.0f;
    float openingQteHitstopSeconds_ = 0.0f;
    float openingQteVignetteStrength_ = 0.0f;
    float openingQteShieldHighlight_ = 0.0f;
    float openingQteMissFlashSeconds_ = 0.0f;
    float openingQteRumbleRemainingSeconds_ = 0.0f;
    float openingQteRumbleLeft_ = 0.0f;
    float openingQteRumbleRight_ = 0.0f;
    float shieldPracticeDistance_ = 0.0f;
    Vector3 shieldPracticeDirection_{};
    bool openingQteJustChimePlayed_ = false;
    bool openingQteFullLockChimePlayed_ = false;
    size_t openingQtePreviousLockCount_ = 0;
    uint64_t openingQteShotsBeforeLock_ = 0;
    std::vector<BaseEnemy*> openingQteFormationEnemies_;
    // 接続済み訓練形状を作成する。
    void CreateConnectedTrainingGeometry(const StageRailPose& gatePose);
    // 接続済み訓練演出を更新する。
    void UpdateConnectedTrainingPresentation(const Input& input);
    // 接続済み訓練の距離を進める。
    float AdvanceConnectedTrainingDistance(float frameScale) const;
    // 接続済み訓練形状を描画する。
    void DrawConnectedTrainingGeometry();
    bool ShouldDrawLevelObject(const Object3d& object) const;
    // 接続済み訓練が有効かを返す。
    bool IsConnectedTrainingActive() const { return isConnectedTrainingActive_; }
    bool isConnectedTrainingActive_ = false;
    StageRailPose trainingGatePose_;
    std::vector<std::unique_ptr<Object3d>> connectedTrainingObjects_;
    Object3d* trainingRift_ = nullptr;
    float trainingRiftOpeningSeconds_ = 0.0f;
    bool isConnectedTrainingExiting_ = false;

    uint32_t bossSpotLightHandle_ = 0xffffffffu;
    uint32_t bossPointLightHandle_ = 0xffffffffu;
};
