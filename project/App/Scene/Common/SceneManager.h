// 現在と次のシーンを管理し、シーン切替と描画・ポストエフェクト設定の受け渡しを行う。
#pragma once
#include "App/Scene/Common/BaseScene.h"
#include "App/Scene/Common/PageTransition.h"
#include "Engine/Math/MathStruct.h"
#include <memory>
#include <vector>

#include "Engine/PostEffect/PostEffectType.h"
#include "Engine/PostEffect/Fog/FogData.h"
#include "Engine/PostEffect/PostEffectSettings.h"
#include <unordered_map>
#include <algorithm>
#include <cmath>

inline constexpr Vector4 kDefaultSceneClearColor { 0.4f, 0.7f, 1.0f, 1.0f };
inline constexpr Vector4 kDefaultSceneFogColor { 0.58f, 0.80f, 0.96f, 1.0f };
inline constexpr DistanceFogData kDefaultSceneDistanceFog { 380.0f, 720.0f, 1.0f, 1.2f };

struct AtmospherePreset {
    float exposure = 1.0f;
    DistanceFogData distanceFog = kDefaultSceneDistanceFog;
    bool shouldApplyFogColor = false;
    Vector4 fogColor = kDefaultSceneFogColor;
};

struct PostEffectInfo {
    PostEffectType type = PostEffectType::Copy;
    PostEffectStage stage = PostEffectStage::BeforeParticle;
    bool enabled = true;
    int priority = 0;
};

class Renderer;
class PostEffectManager;
class VolumetricLightRenderer;
class FogVolumeManager;

// Abstract Factory: シーン間の循環依存を防ぐため、具象シーン生成を SceneManager から抽象化する。
class ISceneFactory {
public:
    virtual ~ISceneFactory() = default;
    virtual std::unique_ptr<BaseScene> CreateTitleScene(bool afterClear = false) = 0;
    virtual std::unique_ptr<BaseScene> CreateGameOverScene(
        const std::string& stageId,
        uint32_t score,
        float progressPercent,
        bool shouldRetryOpening) = 0;
    virtual std::unique_ptr<BaseScene> CreateGamePlayScene(
        const std::string& stageId,
        bool shouldStartInTraining = false,
        bool shouldStartInOpening = false) = 0;
    virtual std::unique_ptr<BaseScene> CreateStage01TrainingScene() = 0;
    virtual std::unique_ptr<BaseScene> CreateLoadingScene(
        std::unique_ptr<BaseScene> targetScene,
        bool simulationBoot = false) = 0;
    virtual void ClearGameplayCheckpoint() = 0;
};

class SceneManager {
public:
    // レンダラーを設定する。
    void SetRenderer(Renderer* renderer) { renderer_ = renderer; }
    // レンダラーを返す。
    Renderer* GetRenderer() const { return renderer_; }
    // ポーズメニュー開くを設定する。
    void SetPauseMenuOpen(bool open) { isPauseMenuOpen_ = open; }
    // ポーズメニューが開いているかを返す。
    bool IsPauseMenuOpen() const { return isPauseMenuOpen_; }
    bool WantsMouseCursor() const { return scene_ && scene_->WantsMouseCursor(); }
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    // 開発カーソルが必要かを返す。
    bool WantsDevelopmentCursor() const { return scene_ && scene_->WantsDevelopmentCursor(); }
#endif
    // 霧ボリュームマネージャーを返す。
    FogVolumeManager* GetFogVolumeManager() const;
    // 体積ライトレンダラーを返す。
    VolumetricLightRenderer* GetVolumetricLightRenderer() const;
    static constexpr float kDefaultCameraShakeStrength = 0.008f;

    // 共有インスタンスを返す。
    static SceneManager* GetInstance()
    {
        static SceneManager instance;
        return &instance;
    }

    // unique_ptrで受け取る
    void SetNextScene(std::unique_ptr<BaseScene> nextScene)
    {
        nextScene_ = std::move(nextScene);
    }

    // ロード画面を挟んでシーン遷移するテンプレート関数
    template <typename TLoadingScene, typename TTargetScene, typename... Args>
    void SetNextSceneWithLoading(Args&&... args)
    {
        auto targetScene = std::make_unique<TTargetScene>(std::forward<Args>(args)...);
        auto loadingScene = std::make_unique<TLoadingScene>(std::move(targetScene));
        SetNextScene(std::move(loadingScene));
    }

    // シーン生成ファクトリを登録する（Game::Initialize で1回登録）。
    void SetSceneFactory(std::unique_ptr<ISceneFactory> factory) { sceneFactory_ = std::move(factory); }
    void RequestTitleScene(bool afterClear = false)
    {
        if (sceneFactory_) { SetNextScene(sceneFactory_->CreateTitleScene(afterClear)); }
    }
    void RequestGameOverScene(
        const std::string& stageId, uint32_t score, float progressPercent, bool shouldRetryOpening)
    {
        if (sceneFactory_) {
            SetNextScene(sceneFactory_->CreateGameOverScene(stageId, score, progressPercent, shouldRetryOpening));
        }
    }
    void RequestGamePlaySceneWithLoading(
        const std::string& stageId,
        bool shouldStartInTraining = false,
        bool shouldStartInOpening = false,
        bool simulationBoot = false)
    {
        if (sceneFactory_) {
            auto target = sceneFactory_->CreateGamePlayScene(stageId, shouldStartInTraining, shouldStartInOpening);
            SetNextScene(sceneFactory_->CreateLoadingScene(std::move(target), simulationBoot));
        }
    }
    void RequestStage01TrainingWithLoading(bool simulationBoot = true)
    {
        if (sceneFactory_) {
            auto target = sceneFactory_->CreateStage01TrainingScene();
            SetNextScene(sceneFactory_->CreateLoadingScene(std::move(target), simulationBoot));
        }
    }
    void ClearGameplayCheckpoint()
    {
        if (sceneFactory_) { sceneFactory_->ClearGameplayCheckpoint(); }
    }

    // 放射状ブラーの設定を検証し、適用できる場合だけ変更する。
    bool SetRadialBlurSettings(const RadialBlurSettings& settings);
    // 放射状ぼかしの設定を返す。
    const RadialBlurSettings& GetRadialBlurSettings() const { return radialBlurSettings_; }
    // ポストエフェクトパラメーターを設定する。
    void SetPostEffectParameters(PostEffectType type, const Vector3& parameters) { if (std::isfinite(parameters.x) && std::isfinite(parameters.y) && std::isfinite(parameters.z)) { effectParameters_[type] = parameters; } }
    // 画面効果を探し、その設定値を参照する。見つからない場合はnullptrを返す。
    const Vector3* FindPostEffectParameters(PostEffectType type) const;
    // シーン全体の霧や空気感に関する設定をまとめて適用する。
    void ApplyAtmospherePreset(const AtmospherePreset& preset);
    // 渡された一覧で画面効果の適用順と設定を更新する。
    void ApplyPostEffectChain(const std::vector<PostEffectInfo>& effects);
    // 予約されたシーンへの切替と、現在のシーンの更新を行う。
    void Update();
    // 保持しているシーンを終了し、シーン固有のリソースを解放する。
    void Finalize();
    // ImGuiの編集・確認用UIを描画する。
    void DrawImGui();
    // 画面に重ねる2D要素を描画する。
    void Draw2D();
    // シーン内の3D要素を描画する。
    void Draw3D();
    // 描画対象をレイトレーシング用のシーンへ登録する。
    bool SubmitRaytracingScene(DxrRenderer& renderer);
    // 現在のシーンに、影を落とす物体の描画を依頼する。
    void DrawShadow(ShadowMapRenderer& renderer);
    // 影の設定を返す。
    ShadowSettings GetShadowSettings() const;
    // このシーンで使用するパーティクルを描画する。
    void DrawParticle();
    // PostEffectTypeのセッターとゲッター
    void SetPostEffectType(PostEffectType postEffectType);
    // ポストエフェクトの種類を返す。
    PostEffectType GetPostEffectType() const;
    // 画面効果をチェーンへ追加し、同じ種類がある場合の扱いを調整する。
    void AddPostEffect(
        PostEffectType type,
        PostEffectStage stage = PostEffectStage::BeforeParticle);
    // 指定した種類の画面効果を適用対象から外す。
    void RemovePostEffect(PostEffectType type);
    // ポストエフェクトを消去する。
    void ClearPostEffects();
    // ポストエフェクトの有効・無効を設定する。
    void SetPostEffectEnabled(PostEffectType type, bool enable);
    // ポストエフェクトを返す。
    const std::vector<PostEffectInfo>& GetPostEffects() const;
    // ポストエフェクト中心を設定する。
    void SetPostEffectCenter(const Vector2& center);
    // ポストエフェクト中心を返す。
    const Vector2& GetPostEffectCenter() const;
    // カメラ揺れの強さを設定し、許可された値に収める。
    void SetCameraShakeStrength(float strength);
    // カメラ揺れの強度を返す。
    float GetCameraShakeStrength() const;
    // ペイントの進行度を設定する。
    void SetPaintProgress(float progress) { if (std::isfinite(progress)) { paintProgress_ = std::clamp(progress, 0.0f, 1.0f); } }
    // ペイントの進行度を返す。
    float GetPaintProgress() const { return paintProgress_; }
    // ペイント強さを設定する。
    void SetPaintIntensity(float intensity) { if (std::isfinite(intensity)) { paintIntensity_ = (std::max)(0.0f, intensity); } }
    // ペイント強さを返す。
    float GetPaintIntensity() const { return paintIntensity_; }
    // ペイントシードを設定する。
    void SetPaintSeed(float seed) { if (std::isfinite(seed)) { paintSeed_ = seed; } }
    // ペイントシードを返す。
    float GetPaintSeed() const { return paintSeed_; }
    static constexpr int kMaxPaintPatternType = 3;
    // ペイントのパターンの種類を設定する。
    void SetPaintPatternType(int type) { if (type >= 0 && type <= kMaxPaintPatternType) { paintPatternType_ = type; } }
    // ペイントのパターンの種類を返す。
    int GetPaintPatternType() const { return paintPatternType_; }
    // ペイントの色を設定する。
    void SetPaintColor(const Vector3& color) { if (std::isfinite(color.x) && std::isfinite(color.y) && std::isfinite(color.z)) { paintColor_ = color; } }
    // ペイントの色を返す。
    const Vector3& GetPaintColor() const { return paintColor_; }
    // ビネットの強度を設定する。
    void SetVignetteStrength(float strength) { if (std::isfinite(strength)) { vignetteStrength_ = (std::max)(0.0f, strength); } }
    // ビネットの強度を返す。
    float GetVignetteStrength() const { return vignetteStrength_; }
    // ソニックブームの進行度を設定する。
    void SetSonicBoomProgress(float progress) { if (std::isfinite(progress)) { sonicBoomProgress_ = std::clamp(progress, 0.0f, 1.0f); } }
    // ソニックブームの進行度を返す。
    float GetSonicBoomProgress() const { return sonicBoomProgress_; }
    // ソニックブーム中心を設定する。
    void SetSonicBoomCenter(const Vector2& center) { if (std::isfinite(center.x) && std::isfinite(center.y)) { sonicBoomCenter_ = center; } }
    // ソニックブーム中心を返す。
    const Vector2& GetSonicBoomCenter() const { return sonicBoomCenter_; }
    // ブラックホール中心を設定する。
    void SetBlackHoleCenter(const Vector2& center) { if (std::isfinite(center.x) && std::isfinite(center.y)) { blackHoleCenter_ = center; } }
    // ブラックホール中心を返す。
    const Vector2& GetBlackHoleCenter() const { return blackHoleCenter_; }
    // ブラックホールの半径を設定する。
    void SetBlackHoleRadius(float radius) { if (std::isfinite(radius)) { blackHoleRadius_ = (std::max)(0.0f, radius); } }
    // ブラックホールの半径を返す。
    float GetBlackHoleRadius() const { return blackHoleRadius_; }
    // ブラックホールの強度を設定する。
    void SetBlackHoleStrength(float strength) { if (std::isfinite(strength)) { blackHoleStrength_ = (std::max)(0.0f, strength); } }
    // ブラックホールの強度を返す。
    float GetBlackHoleStrength() const { return blackHoleStrength_; }
    // 水エフェクト強さを設定する。
    void SetWaterEffectIntensity(float intensity) { if (std::isfinite(intensity)) { waterEffectIntensity_ = (std::max)(0.0f, intensity); } }
    // 水エフェクト強さを返す。
    float GetWaterEffectIntensity() const { return waterEffectIntensity_; }
    // ブースト火花強さを設定する。
    void SetBoostSparkIntensity(float intensity) { if (std::isfinite(intensity)) { boostSparkIntensity_ = (std::max)(0.0f, intensity); } }
    // ブースト火花強さを返す。
    float GetBoostSparkIntensity() const { return boostSparkIntensity_; }
    // ブースト火花経過秒を設定する。
    void SetBoostSparkElapsedSeconds(float elapsedSeconds) { if (std::isfinite(elapsedSeconds)) { boostSparkElapsedSeconds_ = (std::max)(0.0f, elapsedSeconds); } }
    // ブースト火花経過秒を返す。
    float GetBoostSparkElapsedSeconds() const { return boostSparkElapsedSeconds_; }
    // シーンクリアの色を設定する。
    void SetSceneClearColor(const Vector4& color) { if (std::isfinite(color.x) && std::isfinite(color.y) && std::isfinite(color.z) && std::isfinite(color.w)) { sceneClearColor_ = color; } }
    // シーンクリアの色を返す。
    const Vector4& GetSceneClearColor() const { return sceneClearColor_; }
    // シーン霧の色を設定する。
    void SetSceneFogColor(const Vector4& color) { if (std::isfinite(color.x) && std::isfinite(color.y) && std::isfinite(color.z) && std::isfinite(color.w)) { sceneFogColor_ = color; } }
    // シーン霧の色を返す。
    const Vector4& GetSceneFogColor() const { return sceneFogColor_; }
    // シーンの距離霧を設定する。
    void SetSceneDistanceFog(const DistanceFogData& fog)
    {
        if (!std::isfinite(fog.start) || !std::isfinite(fog.end) ||
            !std::isfinite(fog.density) || !std::isfinite(fog.curve) ||
            fog.start < 0.0f || fog.end <= fog.start || fog.density < 0.0f || fog.curve <= 0.0f) { return; }
        sceneDistanceFog_ = fog;
        ++sceneFogRevision_;
    }
    // シーンの距離霧を返す。
    const DistanceFogData& GetSceneDistanceFog() const { return sceneDistanceFog_; }
    // 現在のシーンを表示するときの露出を設定する。
    void SetSceneExposure(float exposure);
    // シーン露出を返す。
    float GetSceneExposure() const { return sceneExposure_; }
    // シーン露出リビジョンを返す。
    uint64_t GetSceneExposureRevision() const { return sceneExposureRevision_; }
    // シーン霧リビジョンを返す。
    uint64_t GetSceneFogRevision() const { return sceneFogRevision_; }
    // シーンリビジョンを返す。
    uint64_t GetSceneRevision() const { return sceneRevision_; }

private:
    bool isPauseMenuOpen_ = false;
    Renderer* renderer_ = nullptr; // Borrowed; cleared before Game destroys the renderer.
    // ポストエフェクトマネージャーを返す。
    PostEffectManager* GetPostEffectManager() const;
    // シーンマネージャーのインスタンスを作る。
    SceneManager() = default;
    // シーンマネージャーのインスタンスを破棄する。
    ~SceneManager() = default;

    // コピー構築を禁止する。
    SceneManager(const SceneManager&) = delete;
    // コピー代入を禁止する。
    SceneManager& operator=(const SceneManager&) = delete;
    PostEffectType postEffectType_ = PostEffectType::Copy;
    std::vector<PostEffectInfo> postEffects_;
    Vector2 postEffectCenter_ = { 0.5f, 0.5f };
    float cameraShakeStrength_ = kDefaultCameraShakeStrength;
    float vignetteStrength_ = 1.0f;
    float sonicBoomProgress_ = 0.0f;
    Vector2 sonicBoomCenter_ = { 0.5f, 0.5f };
    Vector2 blackHoleCenter_ = { 0.5f, 0.5f };
    float blackHoleRadius_ = 0.16f;
    float blackHoleStrength_ = 1.0f;
    float waterEffectIntensity_ = 0.0f;
    float boostSparkIntensity_ = 0.0f;
    float boostSparkElapsedSeconds_ = 0.0f;
    RadialBlurSettings radialBlurSettings_;
    std::unordered_map<PostEffectType, Vector3> effectParameters_;
    PageTransition::RevealOverlay pageReveal_;
    float paintProgress_ = 0.0f;
    float paintIntensity_ = 0.0f;
    float paintSeed_ = 0.0f;
    int paintPatternType_ = 0;
    Vector3 paintColor_ = { 0.95f, 0.10f, 0.58f };
    Vector4 sceneClearColor_ = kDefaultSceneClearColor;
    Vector4 sceneFogColor_ = kDefaultSceneFogColor;
    DistanceFogData sceneDistanceFog_ = kDefaultSceneDistanceFog;
    uint64_t sceneFogRevision_ = 1;
    float sceneExposure_ = 1.0f;
    uint64_t sceneExposureRevision_ = 1;

private:
    std::unique_ptr<ISceneFactory> sceneFactory_;
    std::unique_ptr<BaseScene> scene_;
    uint64_t sceneRevision_ = 0;
    std::unique_ptr<BaseScene> nextScene_;
    std::unique_ptr<BaseScene> retiredScene_;
};
