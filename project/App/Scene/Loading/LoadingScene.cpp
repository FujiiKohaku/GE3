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
#include "Engine/MotionVector/MotionVectorRenderer.h"
#include "Engine/PostEffect/PostEffectManager.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/SrvManager/SrvManager.h"
#include "Engine/TextureManager/TextureManager.h"
#include "App/Scene/Gameplay/GamePlayScene.h"
#include "App/Scene/Common/SceneManager.h"

#include <chrono>
#include <format>
#include <iterator>

namespace {
constexpr float kProgressBarWidth = 720.0f;
constexpr float kProgressBarHeight = 28.0f;
constexpr float kProgressBarLeft = 280.0f;
constexpr float kProgressBarTop = 540.0f;
constexpr const char* kWhiteTexturePath = "resources/Textures/white.png";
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
    // 起動時から遅延ロードされたデフォルトテクスチャ
    TextureManager::GetInstance()->LoadTexture("resources/Textures/uvChecker.png");
    TextureManager::GetInstance()->LoadTexture("resources/Textures/fence.png");
    TextureManager::GetInstance()->LoadTexture("resources/Textures/BaseColor_Cube.png");
    TextureManager::GetInstance()->LoadTexture("resources/Textures/noise0.png");

    SceneManager::GetInstance()->SetPostEffectType(PostEffectType::Copy);

    backgroundSprite_ = std::make_unique<Sprite>();
    backgroundSprite_->Initialize(SpriteManager::GetInstance(), kWhiteTexturePath);
    backgroundSprite_->SetSize({ 1280.0f, 720.0f });
    backgroundSprite_->SetColor({ 0.015f, 0.02f, 0.04f, 1.0f });

    progressBackSprite_ = std::make_unique<Sprite>();
    progressBackSprite_->Initialize(SpriteManager::GetInstance(), kWhiteTexturePath);
    progressBackSprite_->SetPosition({ kProgressBarLeft, kProgressBarTop });
    progressBackSprite_->SetSize({ kProgressBarWidth, kProgressBarHeight });
    progressBackSprite_->SetColor({ 0.12f, 0.15f, 0.22f, 1.0f });

    progressSprite_ = std::make_unique<Sprite>();
    progressSprite_->Initialize(SpriteManager::GetInstance(), kWhiteTexturePath);
    progressSprite_->SetPosition({ kProgressBarLeft, kProgressBarTop });
    progressSprite_->SetSize({ 0.0f, kProgressBarHeight });
    progressSprite_->SetColor({ 0.25f, 0.75f, 1.0f, 1.0f });
    if (simulationBoot_) {
        simulationText_ = std::make_unique<Text>();
        simulationText_->Initialize("resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf");
        simulationText_->SetText("SIMULATION INITIALIZING");
        simulationText_->SetAnchorPoint({ 0.5f, 0.5f });
        simulationText_->SetPosition({ 640.0f, 560.0f });
        simulationText_->SetFontSize(26.0f);
        simulationText_->SetColor({ 0.35f, 0.90f, 1.0f, 1.0f });
        simulationText_->Update();
        progressBackSprite_->SetPosition({ 430.0f, 602.0f });
        progressBackSprite_->SetSize({ 420.0f, 3.0f });
        progressSprite_->SetPosition({ 430.0f, 602.0f });
    }

}

// 読み込みの完了を確認し、必要な文字も準備してから遷移先へ進む。
void LoadingScene::Update()
{
    const auto updateStart = std::chrono::steady_clock::now();
    auto* gamePlayScene = dynamic_cast<GamePlayScene*>(nextScene_.get());
    FpsMonitor::GetInstance().SetContext("Loading");
    if (!hasDrawnFirstFrame_) {
        hasDrawnFirstFrame_ = true;
    } else if (!hasPreparedSceneFont_) {
        if (simulationBoot_) {
            FontManager* fontManager = FontManager::GetInstance();
            const FontHandle fontHandle = fontManager->LoadFont(
                "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf");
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
    float progressWidth = kProgressBarWidth;
    float progressHeight = kProgressBarHeight;
    if (simulationBoot_) {
        progressWidth = 420.0f;
        progressHeight = 3.0f;
    }
    progressSprite_->SetSize({ progressWidth * progress, progressHeight });

    backgroundSprite_->Update();
    progressBackSprite_->Update();
    progressSprite_->Update();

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
        SceneManager::GetInstance()->SetNextScene(std::move(nextScene_));
    }
}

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

// 読み込み中の表示を画面へ描画する。
void LoadingScene::Draw2D()
{
    SpriteManager::GetInstance()->PreDraw();
    backgroundSprite_->Draw();
    progressBackSprite_->Draw();
    progressSprite_->Draw();
    if (simulationText_) {
        TextRenderer::GetInstance()->PreDraw();
        simulationText_->Draw();
    }
}

// このクラスではこの描画経路を使用しないため、処理を行わない。
void LoadingScene::Draw3D() {}
// このクラスではこの描画経路を使用しないため、処理を行わない。
void LoadingScene::DrawParticle() {}
// このクラスではこの描画経路を使用しないため、処理を行わない。
void LoadingScene::DrawImGui() {}
void LoadingScene::Finalize() {}
