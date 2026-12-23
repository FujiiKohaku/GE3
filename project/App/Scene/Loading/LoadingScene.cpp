// 次のステージのリソースや文字を準備し、読み込みが完了したらプレイ画面へ切り替える。
#include "App/Scene/Loading/LoadingScene.h"

#include "App/Game/Config/UiSettingsConfig.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/Text.h"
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
#include "Engine/Math/MathUtility.h"
#include "Engine/MotionVector/MotionVectorRenderer.h"
#include "Engine/PostEffect/PostEffectManager.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/SrvManager/SrvManager.h"
#include "Engine/TextureManager/TextureManager.h"
#include "App/Scene/Common/SceneManager.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>
#include <iterator>
#include <numbers>

namespace {
constexpr const char* kLoadingBackdropPath = "resources/Textures/UI/Loading/FeatherRingBackdrop.png";
constexpr const char* kLoadingFeatherPath = "resources/Textures/UI/Loading/LoadingFeatherBlade.png";
constexpr const char* kWhiteTexturePath = "resources/Textures/white.png";
constexpr const char* kLoadingFontPath = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr auto kShaderWarmUpBudget = std::chrono::milliseconds(2);
constexpr float kShaderWarmUpProgressWeight = 0.15f;
constexpr float kAssetWarmUpProgressWeight = 0.50f;

constexpr Vector2 kScreenSize { 1280.0f, 720.0f };
constexpr Vector2 kCenterAnchor { 0.5f, 0.5f };
constexpr Vector2 kTipPanelPosition { 640.0f, 628.0f };
constexpr Vector2 kTipPanelSize { 740.0f, 44.0f };
constexpr Vector4 kTipPanelColor { 0.015f, 0.032f, 0.062f, 0.84f };
constexpr Vector2 kTipAccentPosition { 640.0f, 606.0f };
constexpr Vector2 kTipAccentSize { 320.0f, 2.0f };
constexpr Vector4 kTipAccentColor { 0.24f, 0.90f, 1.0f, 0.95f };
constexpr float kProgressTextOffsetY = -10.0f;
constexpr float kProgressFontSize = 48.0f;
constexpr float kProgressLetterSpacing = 1.5f;
constexpr Vector4 kProgressTextColor { 0.96f, 0.99f, 1.0f, 1.0f };
constexpr float kLoadingTextOffsetY = 34.0f;
constexpr float kLoadingTextFontSize = 15.5f;
constexpr float kLoadingTextLetterSpacing = 2.0f;
constexpr Vector4 kLoadingTextColor { 0.45f, 0.88f, 0.98f, 0.95f };
constexpr float kTipTextFontSize = 15.5f;
constexpr Vector4 kTipTextColor { 0.84f, 0.92f, 0.98f, 0.95f };

constexpr float kLeadingPulseSpeed = 10.0f;
constexpr float kLeadingPulseRadiusOffset = 4.0f;
constexpr float kFeatherBaseScale = 0.88f;
constexpr float kFeatherLitScaleGain = 0.16f;
constexpr float kFeatherPulseScaleGain = 0.05f;
constexpr Vector4 kFeatherUnlitColor { 0.14f, 0.24f, 0.36f, 0.40f };
constexpr Vector4 kFeatherLitColor { 0.90f, 0.98f, 1.00f, 1.00f };
constexpr float kFeatherPulseRedShift = 0.18f;
constexpr float kPercentScale = 100.0f;
constexpr int kMaxPercent = 100;

using MaterialPass = Object3dManager::MaterialPass;
struct MaterialWarmUpEntry {
    const char* pixelShaderPath;
    bool isTransparent;
    MaterialPass pass;
};

constexpr MaterialWarmUpEntry kStage01Materials[] = {
    { "resources/Shaders/3D/Object3D/MountainRuins/Render.PS.hlsl", false, MaterialPass::Scene },
    { "resources/Shaders/3D/Object3D/FloatingRuins/Render.PS.hlsl", false, MaterialPass::Scene },
    { "resources/Shaders/3D/Object3D/RuinsEnemy/Render.PS.hlsl", false, MaterialPass::Scene },
    { "resources/Shaders/3D/Object3D/ShadowStandard/Render.PS.hlsl", false, MaterialPass::Scene },
    { "resources/Shaders/3D/Object3D/TurretBullet/Render.PS.hlsl", true, MaterialPass::Scene },
    { "resources/Shaders/3D/Object3D/Transparent/Unlit.PS.hlsl", true, MaterialPass::TransparentComposition },
    { "resources/Shaders/3D/Object3D/Transparent/Danmaku.PS.hlsl", true, MaterialPass::TransparentComposition },
    { "resources/Shaders/3D/Object3D/Transparent/FearWormBeam.PS.hlsl", true, MaterialPass::TransparentComposition },
    { "resources/Shaders/3D/Object3D/FearWormBeam/Render.PS.hlsl", true, MaterialPass::Scene },
    { "resources/Shaders/3D/Object3D/ElectricGate/Render.PS.hlsl", true, MaterialPass::Scene },
    { "resources/Shaders/3D/Object3D/Toon/Render.PS.hlsl", false, MaterialPass::Scene },
};
struct PostEffectWarmUpEntry {
    PostEffectType type;
    DXGI_FORMAT outputFormat;
};

constexpr PostEffectWarmUpEntry kStage01PostEffects[] = {
    { PostEffectType::DepthOutline, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::Vignette, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::CameraShake, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::Paint, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::smoothing, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::RainDrops, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::ElectricGateShock, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::GaussianFilter, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::GrayScale, DXGI_FORMAT_R16G16B16A16_FLOAT },
    { PostEffectType::FXAA, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB },
};
constexpr const char* kStage01HudShaders[] = {
    "resources/Shaders/2D/Sprite/Overheat/Sprite.PS.hlsl",
    "resources/Shaders/2D/Sprite/WeaponReticle/Sprite.PS.hlsl",
    "resources/Shaders/2D/Sprite/NearReticle/Sprite.PS.hlsl",
    "resources/Shaders/2D/Sprite/WeaponIcon/Sprite.PS.hlsl",
    "resources/Shaders/2D/Sprite/PlayerHpArc/PlayerHpArc.PS.hlsl",
    "resources/Shaders/2D/Sprite/PlayerShieldPips/PlayerShieldPips.PS.hlsl",
};
constexpr std::size_t kStage01PostEffectStart = std::size(kStage01Materials);
constexpr std::size_t kStage01HudStart = kStage01PostEffectStart + std::size(kStage01PostEffects);
constexpr std::size_t kStage01SpriteAddIndex = kStage01HudStart + std::size(kStage01HudShaders);
constexpr std::size_t kStage01MotionVectorIndex = kStage01SpriteAddIndex + 1;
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
    } else if (index < kStage01SpriteAddIndex) {
        SpriteGraphicsPipelineDesc desc;
        desc.pixelShaderPath = kStage01HudShaders[index - kStage01HudStart];
        SpriteManager::GetInstance()->GetRenderManager()->WarmUpPipeline(desc);
    } else if (index == kStage01SpriteAddIndex) {
        SpriteGraphicsPipelineDesc desc;
        desc.blendMode = kBlendModeAdd;
        SpriteManager::GetInstance()->GetRenderManager()->WarmUpPipeline(desc);
    } else {
        SceneManager::GetInstance()->GetRenderer()->GetMotionVectorRenderer()->WarmUpAlphaMaskPipeline();
    }
}
}

LoadingScene::LoadingScene(std::unique_ptr<BaseScene> nextScene, bool simulationBoot)
    : nextScene_(std::move(nextScene)), simulationBoot_(simulationBoot) {}

LoadingScene::~LoadingScene() = default;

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
    loadingScreenSprite_->SetSize(kScreenSize);
    loadingScreenSprite_->Update();

    for (auto& feather : featherRingSprites_) {
        feather = std::make_unique<Sprite>();
        feather->Initialize(SpriteManager::GetInstance(), kLoadingFeatherPath);
        feather->SetAnchorPoint(kCenterAnchor);
    }

    tipPanelSprite_ = std::make_unique<Sprite>();
    tipPanelSprite_->Initialize(SpriteManager::GetInstance(), kWhiteTexturePath);
    tipPanelSprite_->SetAnchorPoint(kCenterAnchor);
    tipPanelSprite_->SetPosition(kTipPanelPosition);
    tipPanelSprite_->SetSize(kTipPanelSize);
    tipPanelSprite_->SetColor(kTipPanelColor);
    tipPanelSprite_->Update();

    tipAccentSprite_ = std::make_unique<Sprite>();
    tipAccentSprite_->Initialize(SpriteManager::GetInstance(), kWhiteTexturePath);
    tipAccentSprite_->SetAnchorPoint(kCenterAnchor);
    tipAccentSprite_->SetPosition(kTipAccentPosition);
    tipAccentSprite_->SetSize(kTipAccentSize);
    tipAccentSprite_->SetColor(kTipAccentColor);
    tipAccentSprite_->Update();

    const auto& cfg = GetUiSettingsConfig().loadingScene;
    progressPercentText_ = std::make_unique<Text>();
    progressPercentText_->Initialize(kLoadingFontPath);
    progressPercentText_->SetAnchorPoint(kCenterAnchor);
    progressPercentText_->SetPosition({ cfg.ringCenter.x, cfg.ringCenter.y + kProgressTextOffsetY });
    progressPercentText_->SetFontSize(kProgressFontSize);
    progressPercentText_->SetLetterSpacing(kProgressLetterSpacing);
    progressPercentText_->SetColor(kProgressTextColor);
    progressPercentText_->SetText("0%");
    progressPercentText_->Update();

    loadingText_ = std::make_unique<Text>();
    loadingText_->Initialize(kLoadingFontPath);
    loadingText_->SetText(simulationBoot_ ? cfg.trainingBootText : cfg.loadingText);
    loadingText_->SetAnchorPoint(kCenterAnchor);
    loadingText_->SetPosition({ cfg.ringCenter.x, cfg.ringCenter.y + kLoadingTextOffsetY });
    loadingText_->SetFontSize(kLoadingTextFontSize);
    loadingText_->SetLetterSpacing(kLoadingTextLetterSpacing);
    loadingText_->SetColor(kLoadingTextColor);
    loadingText_->Update();

    static std::size_t sNextTipIndex = 0;
    const std::string selectedTip = cfg.tips.empty()
        ? std::string {}
        : cfg.tips[sNextTipIndex % cfg.tips.size()];
    ++sNextTipIndex;
    tipText_ = std::make_unique<Text>();
    tipText_->Initialize(kLoadingFontPath);
    tipText_->SetAnchorPoint(kCenterAnchor);
    tipText_->SetPosition(kTipPanelPosition);
    tipText_->SetFontSize(kTipTextFontSize);
    tipText_->SetColor(kTipTextColor);
    tipText_->SetText(selectedTip);
    tipText_->Update();

    lastDisplayedPercent_ = -1;
    elapsedPresentationSeconds_ = 0.0f;
    UpdateFeatherRingVisual(0.0f, 0.0f);
}

// 読み込みの完了を確認し、必要な文字も準備してから遷移先へ進む。
void LoadingScene::Update()
{
    const auto updateStart = std::chrono::steady_clock::now();
    FpsMonitor::GetInstance().SetContext("Loading");
    BaseScene* loadableScene = (nextScene_ && nextScene_->SupportsProgressiveLoading()) ? nextScene_.get() : nullptr;
    if (loadableScene != nullptr && entryStep_ != EntryStep::LoadResources) {
        UpdateSceneEntry(*loadableScene);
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
        if (loadableScene != nullptr) {
            loadableScene->PrepareLoadingFont();
            shaderWarmUpCount_ = kStage01ShaderWarmUpCount;
            loadableScene->BeginLoadingResources();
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
        if (loadableScene != nullptr && !loadableScene->AreLoadingResourcesReady()) {
            loadableScene->UpdateLoadingResources();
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
            if (loadableScene != nullptr && loadableScene->HasLoadingAssets()) {
                progress = progress * (1.0f - kAssetWarmUpProgressWeight) +
                    loadableScene->GetLoadingResourceProgress() * kAssetWarmUpProgressWeight;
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
        (loadableScene == nullptr || loadableScene->AreLoadingResourcesReady())) {
        if (shaderWarmUpCount_ != 0) {
            const double elapsedMs = std::chrono::duration<double, std::milli>(updateEnd - loadingStart_).count();
            const std::string stageName = (loadableScene != nullptr) ? loadableScene->GetLoadingStageLabel() : std::string("none");
            Logger::Log(std::format("[StageLoading] stage={} elapsedMs={:.3f} maxUpdateMs={:.3f}",
                stageName, elapsedMs, maxLoadingUpdateMs_));
        }
        if (loadableScene == nullptr) {
            SceneManager::GetInstance()->SetNextScene(std::move(nextScene_));
            return;
        }

        // 最後にステージの初期化と初回描画があるため、表示は満タンにしない。
        const auto& cfg = GetUiSettingsConfig().loadingScene;
        loadingText_->SetText(cfg.deployReadyText);
        loadingText_->Update();
        UpdateFeatherRingVisual(cfg.assetProgressEnd, elapsedPresentationSeconds_);
        entryStep_ = EntryStep::WarmUpDlaa;
        return;
    }
    UpdatePresentation(progress, updateEnd);
}

// シーン登場を更新する。
void LoadingScene::UpdateSceneEntry(BaseScene& loadableScene)
{
    const auto& cfg = GetUiSettingsConfig().loadingScene;
    if (entryStep_ == EntryStep::WarmUpDlaa) {
        FpsScope scope("Loading.Entry.DLAA");
        Renderer* renderer = SceneManager::GetInstance()->GetRenderer();
        if (renderer != nullptr) { renderer->WarmUpDlaa(); }
        UpdateFeatherRingVisual(cfg.dlaaProgressEnd, elapsedPresentationSeconds_);
        entryStep_ = EntryStep::PrepareBulletTrails;
        return;
    }

    FpsScope scope("Loading.Entry.BulletTrails");
    loadableScene.PrepareEnemyBulletTrails();
    UpdateFeatherRingVisual(cfg.entryProgressEnd, elapsedPresentationSeconds_);
    SceneManager::GetInstance()->SetNextScene(std::move(nextScene_));
}

// 演出を更新する。
void LoadingScene::UpdatePresentation(float progress, std::chrono::steady_clock::time_point now)
{
    const auto& cfg = GetUiSettingsConfig().loadingScene;
    using Seconds = std::chrono::duration<float>;
    const float deltaSeconds = (std::min)(Seconds(now - previousPresentationUpdate_).count(), cfg.maxPresentationDeltaSeconds);
    elapsedPresentationSeconds_ += deltaSeconds;
    const float targetProgress = Easing::Clamp01(progress) * cfg.assetProgressEnd;
    displayedProgress_ = std::clamp(targetProgress, displayedProgress_,
        displayedProgress_ + cfg.progressPerSecond * deltaSeconds);
    previousPresentationUpdate_ = now;
    UpdateFeatherRingVisual(displayedProgress_, elapsedPresentationSeconds_);
}

// 16枚の羽リングと中央パーセント表示を更新する。
void LoadingScene::UpdateFeatherRingVisual(float progress, float elapsedSeconds)
{
    const auto& cfg = GetUiSettingsConfig().loadingScene;
    const float clamped = std::clamp(progress, 0.0f, 1.0f);
    const float litCount = clamped * static_cast<float>(kFeatherRingCount);
    constexpr float kTwoPi = MathUtility::kTwoPi;

    for (std::size_t i = 0; i < kFeatherRingCount; ++i) {
        const float angle = kTwoPi * static_cast<float>(i) / static_cast<float>(kFeatherRingCount);
        const float lit = Easing::Clamp01(litCount - static_cast<float>(i));
        const float easedLit = Easing::SmoothStep(lit);
        const bool isLeading = lit > 0.0f && lit < 1.0f;
        const float pulse = isLeading ? (0.5f + 0.5f * std::sin(elapsedSeconds * kLeadingPulseSpeed)) : 0.0f;

        const float radius = cfg.ringBaseRadius + cfg.ringLitExpand * easedLit + kLeadingPulseRadiusOffset * pulse;
        const float scale = kFeatherBaseScale + kFeatherLitScaleGain * easedLit + kFeatherPulseScaleGain * pulse;
        const Vector2 position {
            cfg.ringCenter.x + std::sin(angle) * radius,
            cfg.ringCenter.y - std::cos(angle) * radius
        };

        // 未点灯の暗いスレートブルーから純白〜シアン発光へ補間する。
        Vector4 color = MathUtility::LerpColor(kFeatherUnlitColor, kFeatherLitColor, easedLit);
        color.x -= kFeatherPulseRedShift * pulse;

        auto& feather = *featherRingSprites_[i];
        feather.SetPosition(position);
        feather.SetSize({ cfg.featherBaseWidth * scale, cfg.featherBaseHeight * scale });
        feather.SetRotation(-angle);
        feather.SetColor(color);
        feather.Update();
    }

    const int percent = std::clamp(static_cast<int>(clamped * kPercentScale + 0.5f), 0, kMaxPercent);
    if (percent != lastDisplayedPercent_) {
        lastDisplayedPercent_ = percent;
        progressPercentText_->SetText(std::to_string(percent) + "%");
        progressPercentText_->Update();
    }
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
    for (const auto& feather : featherRingSprites_) {
        feather->Draw();
    }
    tipPanelSprite_->Draw();
    tipAccentSprite_->Draw();
    TextRenderer::GetInstance()->PreDraw();
    progressPercentText_->Draw();
    loadingText_->Draw();
    tipText_->Draw();
}

// このクラスではこの描画経路を使用しないため、処理を行わない。
void LoadingScene::Draw3D() {}
// このクラスではこの描画経路を使用しないため、処理を行わない。
void LoadingScene::DrawParticle() {}
// このクラスではこの描画経路を使用しないため、処理を行わない。
void LoadingScene::DrawImGui() {}
// この実装では終了処理を行わない。
void LoadingScene::Finalize() {}
