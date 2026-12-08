// 次のステージのリソースや文字を準備し、読み込みが完了したらプレイ画面へ切り替える。
#include "App/Scene/Loading/LoadingScene.h"

#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "App/Game/Tutorial/TutorialController.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/SkinningObject3dManager.h"
#include "Engine/3D/SkyBox/SkyBoxManager.h"
#include "Engine/Debug/DebugRenderer.h"
#include "Engine/Debug/Profiler/FpsMonitor.h"
#include "Engine/DirectXCommon/DirectXCommon.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Light/LightManager.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Math/Easing.h"
#include "Engine/MotionVector/MotionVectorRenderer.h"
#include "Engine/PostEffect/PostEffectManager.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/SrvManager/SrvManager.h"
#include "Engine/TextureManager/TextureManager.h"
#include "App/Scene/Gameplay/GamePlayScene.h"
#include "App/Scene/Common/SceneManager.h"

#include <algorithm>
#include <chrono>
#include <format>
#include <iterator>

namespace {
constexpr const char* kLoadingBackdropPath = "resources/Textures/UI/Loading/FlightBackdrop.png";
constexpr const char* kProgressRingShaderPath = "resources/Shaders/Sprite/LoadingProgress/ProgressRing.PS.hlsl";
constexpr const char* kLoadingFontPath = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr float kProgressPerSecond = 1.20f;
constexpr float kMaxPresentationDeltaSeconds = 0.05f;
constexpr float kAssetProgressEnd = 0.90f;
constexpr float kDlaaProgressEnd = 0.93f;
constexpr float kEntryProgressEnd = 0.96f;
constexpr auto kShaderWarmUpBudget = std::chrono::milliseconds(2);
constexpr float kShaderWarmUpProgressWeight = 0.15f;
constexpr float kAssetWarmUpProgressWeight = 0.50f;

using MaterialPass = Object3dManager::MaterialPass;
struct MaterialWarmUpEntry {
    const char* pixelShaderPath;
    bool isTransparent;
    MaterialPass pass;
};

constexpr MaterialWarmUpEntry kStage01Materials[] = {
    { "resources/Shaders/Object3D/MountainRuins/Render.PS.hlsl", false, MaterialPass::Scene },
    { "resources/Shaders/Object3D/FloatingRuins/Render.PS.hlsl", false, MaterialPass::Scene },
    { "resources/Shaders/Object3D/RuinsEnemy/Render.PS.hlsl", false, MaterialPass::Scene },
    { "resources/Shaders/Object3D/ShadowStandard/Render.PS.hlsl", false, MaterialPass::Scene },
    { "resources/Shaders/Object3D/TurretBullet/Render.PS.hlsl", true, MaterialPass::Scene },
    { "resources/Shaders/Object3D/Transparent/Unlit.PS.hlsl", true, MaterialPass::TransparentComposition },
    { "resources/Shaders/Object3D/Transparent/Danmaku.PS.hlsl", true, MaterialPass::TransparentComposition },
    { "resources/Shaders/Object3D/Toon/Render.PS.hlsl", false, MaterialPass::Scene },
};
struct PostEffectWarmUpEntry {
    PostEffectType type;
    DXGI_FORMAT outputFormat;
};

constexpr PostEffectWarmUpEntry kStage01PostEffects[] = {
    { PostEffectType::DepthOutline, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::Vignette, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::CameraShake, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::FXAA, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB },
};
constexpr const char* kStage01HudShaders[] = {
    "resources/Shaders/Sprite/Overheat/Sprite.PS.hlsl",
    "resources/Shaders/Sprite/WeaponIcon/Sprite.PS.hlsl",
    "resources/Shaders/Sprite/PlayerHpArc/PlayerHpArc.PS.hlsl",
    "resources/Shaders/Sprite/PlayerShieldPips/PlayerShieldPips.PS.hlsl",
};
constexpr std::size_t kStage01PostEffectStart = std::size(kStage01Materials);
constexpr std::size_t kStage01HudStart = kStage01PostEffectStart + std::size(kStage01PostEffects);
constexpr std::size_t kStage01MotionVectorIndex = kStage01HudStart + std::size(kStage01HudShaders);
constexpr std::size_t kStage01ShaderWarmUpCount = kStage01MotionVectorIndex + 1;

// 上ステージ01パイプラインをあらかじめ準備する。
void WarmUpStage01Pipeline(std::size_t index)
{
    if (index < kStage01PostEffectStart) {
        const auto& entry = kStage01Materials[index];
        Object3dManager::GetInstance()->WarmUpMaterialPipeline(
            entry.pixelShaderPath, entry.isTransparent, entry.pass);
    } else if (index < kStage01HudStart) {
        const auto& entry = kStage01PostEffects[index - kStage01PostEffectStart];
        auto* renderer = SceneManager::GetInstance()->GetRenderer();
        renderer->GetPostEffectManager()->GetCopyImageRenderer()->WarmUpPipeline(
            entry.type, entry.outputFormat);
    } else if (index < kStage01MotionVectorIndex) {
        SpriteGraphicsPipelineDesc desc;
        desc.pixelShaderPath = kStage01HudShaders[index - kStage01HudStart];
        SpriteManager::GetInstance()->GetRenderManager()->WarmUpPipeline(desc);
    } else {
        SceneManager::GetInstance()->GetRenderer()->GetMotionVectorRenderer()->WarmUpAlphaMaskPipeline();
    }
}
}

// 読み込み画面を準備し、遷移先に必要なリソースの読み込みを開始する。
void LoadingScene::Initialize()
{
    loadingStart_ = std::chrono::steady_clock::now();
    previousPresentationUpdate_ = loadingStart_;
    // 起動時から遅延ロードされたデフォルトテクスチャ
    TextureManager::GetInstance()->LoadTexture("resources/Textures/BaseColor_Cube.png");

    SceneManager::GetInstance()->SetPostEffectType(PostEffectType::Copy);

    loadingScreenSprite_ = std::make_unique<Sprite>();
    loadingScreenSprite_->Initialize(SpriteManager::GetInstance(), kLoadingBackdropPath);
    loadingScreenSprite_->SetSize({ 1280.0f, 720.0f });
    loadingScreenSprite_->SetPixelShaderPath(kProgressRingShaderPath);
    loadingScreenSprite_->Update();

    loadingText_ = std::make_unique<Text>();
    loadingText_->Initialize(kLoadingFontPath);
    if (simulationBoot_) {
        loadingText_->SetText("SIMULATION INITIALIZING");
    } else {
        loadingText_->SetText("読み込み中…");
    }
    loadingText_->SetAnchorPoint({ 0.5f, 0.5f });
    loadingText_->SetPosition({ 640.0f, 491.0f });
    loadingText_->SetFontSize(21.0f);
    loadingText_->SetLetterSpacing(3.0f);
    loadingText_->SetColor({ 0.55f, 0.59f, 0.66f, 1.0f });
    loadingText_->Update();
}

// 読み込みの完了を確認し、必要な文字も準備してから遷移先へ進む。
void LoadingScene::Update()
{
    const auto updateStart = std::chrono::steady_clock::now();
    FpsMonitor::GetInstance().SetContext("Loading");
    auto* gamePlayScene = dynamic_cast<GamePlayScene*>(nextScene_.get());
    if (gamePlayScene != nullptr && entryStep_ != EntryStep::LoadResources) {
        UpdateSceneEntry(*gamePlayScene);
        return;
    }
    if (!hasDrawnFirstFrame_) {
        hasDrawnFirstFrame_ = true;
    } else if (!hasPreparedSceneFont_) {
        if (simulationBoot_) {
            FontManager* fontManager = FontManager::GetInstance();
            const FontHandle fontHandle = fontManager->LoadFont(
                kLoadingFontPath);
            fontManager->EnsureGlyphs(fontHandle, TutorialController::GetGlyphText());
        }
        if (gamePlayScene != nullptr) {
            gamePlayScene->PrepareLoadingFont();
            if (gamePlayScene->GetStageId() == "stage01") {
                shaderWarmUpCount_ = kStage01ShaderWarmUpCount;
                gamePlayScene->BeginLoadingResources();
            }
        }
        // このフレームの描画前にアトラス更新・転送を終えてから、次の準備へ進む。
        hasPreparedSceneFont_ = true;
    } else if (!gameResourcesInitialized_) {
        EffectManager* effectManager = EffectManager::GetInstance();
        if (!effectManager->IsInitialized()) {
            DirectXCommon* dxCommon = DirectXCommon::GetInstance();
            Object3dManager::GetInstance()->Initialize(dxCommon);
            SkinningObject3dManager::GetInstance()->Initialize(dxCommon);
            SkyBoxManager::GetInstance()->Initialize(dxCommon);
            LightManager::GetInstance()->Initialize(dxCommon);
            DebugRenderer::GetInstance()->Initialize();
            effectManager->Initialize(
                dxCommon,
                SrvManager::GetInstance(),
                nullptr);
        }
        effectManager->BeginWarmUp();
        gameResourcesInitialized_ = true;
    } else {
        EffectManager::GetInstance()->UpdateWarmUp();
        if (gamePlayScene != nullptr && !gamePlayScene->AreLoadingResourcesReady()) {
            gamePlayScene->UpdateLoadingResources();
        } else {
            UpdateShaderWarmUp();
        }
    }

    float progress = 0.0f;
    if (gameResourcesInitialized_) {
        progress = EffectManager::GetInstance()->GetWarmUpProgress();
        if (shaderWarmUpCount_ != 0) {
            const float shaderProgress =
                static_cast<float>(nextShaderWarmUpIndex_) / static_cast<float>(shaderWarmUpCount_);
            progress = progress * (1.0f - kShaderWarmUpProgressWeight) +
                shaderProgress * kShaderWarmUpProgressWeight;
            if (gamePlayScene->HasLoadingAssets()) {
                progress = progress * (1.0f - kAssetWarmUpProgressWeight) +
                    gamePlayScene->GetLoadingResourceProgress() * kAssetWarmUpProgressWeight;
            }
        }
    }
    const auto updateEnd = std::chrono::steady_clock::now();
    const double updateMs = std::chrono::duration<double, std::milli>(updateEnd - updateStart).count();
    if (updateMs > maxLoadingUpdateMs_) {
        maxLoadingUpdateMs_ = updateMs;
    }
    if (gameResourcesInitialized_ &&
        EffectManager::GetInstance()->IsWarmUpComplete() &&
        nextShaderWarmUpIndex_ == shaderWarmUpCount_ &&
        (gamePlayScene == nullptr || gamePlayScene->AreLoadingResourcesReady())) {
        if (shaderWarmUpCount_ != 0) {
            const double elapsedMs = std::chrono::duration<double, std::milli>(updateEnd - loadingStart_).count();
            Logger::Log(std::format("[StageLoading] stage=stage01 elapsedMs={:.3f} maxUpdateMs={:.3f}",
                elapsedMs, maxLoadingUpdateMs_));
        }
        if (gamePlayScene == nullptr) {
            SceneManager::GetInstance()->SetNextScene(std::move(nextScene_));
            return;
        }

        // 最後にステージの初期化と初回描画があるため、表示は満タンにしない。
        loadingText_->SetText("出撃準備中…");
        if (simulationBoot_) { loadingText_->SetText("PREPARING FLIGHT"); }
        loadingText_->Update();
        loadingScreenSprite_->SetEffectThreshold(kAssetProgressEnd);
        entryStep_ = EntryStep::WarmUpDlaa;
        return;
    }
    UpdatePresentation(progress, updateEnd);
}

// シーン登場を更新する。
void LoadingScene::UpdateSceneEntry(GamePlayScene& gamePlayScene)
{
    if (entryStep_ == EntryStep::WarmUpDlaa) {
        FpsScope scope("Loading.Entry.DLAA");
        Renderer* renderer = SceneManager::GetInstance()->GetRenderer();
        if (renderer != nullptr) { renderer->WarmUpDlaa(); }
        loadingScreenSprite_->SetEffectThreshold(kDlaaProgressEnd);
        entryStep_ = EntryStep::PrepareBulletTrails;
        return;
    }

    FpsScope scope("Loading.Entry.BulletTrails");
    gamePlayScene.PrepareEnemyBulletTrails();
    loadingScreenSprite_->SetEffectThreshold(kEntryProgressEnd);
    SceneManager::GetInstance()->SetNextScene(std::move(nextScene_));
}

// 演出を更新する。
void LoadingScene::UpdatePresentation(float progress, std::chrono::steady_clock::time_point now)
{
    using Seconds = std::chrono::duration<float>;
    const float deltaSeconds = std::min(Seconds(now - previousPresentationUpdate_).count(), kMaxPresentationDeltaSeconds);
    const float targetProgress = Easing::Clamp01(progress) * kAssetProgressEnd;
    displayedProgress_ = std::clamp(targetProgress, displayedProgress_,
        displayedProgress_ + kProgressPerSecond * deltaSeconds);
    previousPresentationUpdate_ = now;
    loadingScreenSprite_->SetEffectThreshold(displayedProgress_);
}

// シェーダーウォームアップ上を更新する。
void LoadingScene::UpdateShaderWarmUp()
{
    if (nextShaderWarmUpIndex_ == shaderWarmUpCount_) {
        return;
    }

    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const auto deadline = start + kShaderWarmUpBudget;
    do {
        WarmUpStage01Pipeline(nextShaderWarmUpIndex_);
        ++nextShaderWarmUpIndex_;
    } while (nextShaderWarmUpIndex_ < shaderWarmUpCount_ && Clock::now() < deadline);
    const auto elapsed = Clock::now() - start;
    shaderWarmUpCpuMs_ += std::chrono::duration<double, std::milli>(elapsed).count();

    if (nextShaderWarmUpIndex_ == shaderWarmUpCount_) {
        Logger::Log(std::format("[StageShaderWarmUp] stage=stage01 pipelines={} cpuMs={:.3f}",
            shaderWarmUpCount_, shaderWarmUpCpuMs_));
    }
}

// 画面に重ねる2D要素を描画する。
void LoadingScene::Draw2D()
{
    SpriteManager::GetInstance()->PreDraw();
    loadingScreenSprite_->Draw();
    TextRenderer::GetInstance()->PreDraw();
    loadingText_->Draw();
}

// このクラスではこの描画経路を使用しないため、処理を行わない。
void LoadingScene::Draw3D() {}
// このクラスではこの描画経路を使用しないため、処理を行わない。
void LoadingScene::DrawParticle() {}
// このクラスではこの描画経路を使用しないため、処理を行わない。
void LoadingScene::DrawImGui() {}
// この実装では終了処理を行わない。
void LoadingScene::Finalize() {}
