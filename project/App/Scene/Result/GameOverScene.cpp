// ゲームオーバー時の表示と入力を扱い、再挑戦やタイトルへの遷移につなげる。
#include "App/Scene/Result/GameOverScene.h"
#include "App/Game/Config/AssetCatalogConfigLoader.h"
#include "App/Game/Config/AudioConfigLoader.h"
#include "App/Game/UI/HudFrame.h"
#include "App/Game/Config/UiConfigLoader.h"
#include "App/Scene/Common/SceneManager.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/Camera/Camera.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Light/LightManager.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/input/Input.h"
#include "Engine/2D/Text/TextRenderer.h"

#include "Engine/audio/SoundManager.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace {
constexpr const char* kFontPath = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr Vector2 kCenterAnchor { 0.5f, 0.5f };
constexpr Vector2 kLeftAnchor { 0.0f, 0.5f };
constexpr Vector2 kRightAnchor { 1.0f, 0.5f };
constexpr float kDefaultOutlineWidth = 1.0f;
constexpr Vector3 kCameraPosition { 0.0f, 0.0f, -10.0f };
constexpr Vector2 kScreenSize { 1280.0f, 720.0f };
constexpr float kScreenCenterX = 640.0f;
constexpr float kScreenCenterY = 360.0f;
constexpr float kMaxProgressPercent = 100.0f;
constexpr int kOptionCount = 2;

std::unique_ptr<Text> CreateGameOverText(const std::string& content, const Vector2& position,
    const Vector2& anchor, float fontSize, const Vector4& color)
{
    auto text = std::make_unique<Text>();
    text->Initialize(kFontPath);
    text->SetText(content);
    text->SetPosition(position);
    text->SetAnchorPoint(anchor);
    text->SetFontSize(fontSize);
    text->SetColor(color);
    text->SetOutlineWidth(kDefaultOutlineWidth);
    text->Update();
    return text;
}
}

GameOverScene::GameOverScene(const std::string& stageId, int score, float progressPercent, bool shouldRetryOpening)
    : stageId_(stageId), score_(score), progressPercent_(progressPercent), shouldRetryOpening_(shouldRetryOpening) {}

GameOverScene::~GameOverScene() = default;

// ゲームオーバー表示と再挑戦・タイトルへ戻る操作案内を準備する。
void GameOverScene::Initialize()
{
    AssetCatalogConfigLoader::Reload();
    AudioConfigLoader::Reload();
    RegisterAudioSoundGroup("GameOver");
    SoundManager::GetInstance()->Play("GameOver");
    camera_ = std::make_unique<Camera>();
    camera_->Initialize();
    camera_->SetTranslate(kCameraPosition);
    camera_->SetRotate({ 0.0f, 0.0f, 0.0f });
    camera_->Update();
    Object3dManager::GetInstance()->SetDefaultCamera(camera_.get());
    LightManager::GetInstance()->SetDirectional({ 1, 1, 1, 1 }, { 0, -1, 0 }, 1.0f);
    const std::string skyboxPath = ResolveTextureAssetPath("Skybox");
    const std::string whiteTexturePath = ResolveTextureAssetPath("White");
    const std::string featherTexturePath = ResolveTextureAssetPath("UiFeather");
    const std::string selectedFeatherTexturePath = ResolveTextureAssetPath("UiFeatherSelected");
    TextureManager::GetInstance()->LoadTexture(skyboxPath);
    Object3dManager::GetInstance()->SetEnvironmentTexture(TextureManager::GetInstance()->GetSrvHandleGPU(skyboxPath));

    const auto& cfg = UiConfigLoader::Get().gameOverScene;
    selection_ = 0;
    elapsedSeconds_ = 0.0f;

    backdropSprite_ = std::make_unique<Sprite>();
    backdropSprite_->Initialize(SpriteManager::GetInstance(), whiteTexturePath);
    backdropSprite_->SetSize(kScreenSize);
    backdropSprite_->SetColor(cfg.backdropColor);
    backdropSprite_->Update();

    slashAccentSprite_ = std::make_unique<Sprite>();
    slashAccentSprite_->Initialize(SpriteManager::GetInstance(), whiteTexturePath);
    slashAccentSprite_->SetAnchorPoint(kCenterAnchor);
    slashAccentSprite_->SetPosition({ kScreenCenterX, kScreenCenterY });
    slashAccentSprite_->SetSize(cfg.slashAccentSize);
    slashAccentSprite_->SetRotation(cfg.slashAccentRotation);
    slashAccentSprite_->SetColor(cfg.slashAccentColor);
    slashAccentSprite_->Update();

    HudFrame::Initialize(panelFrameSprites_, cfg.panelFramePosition, cfg.panelFrameSize, kCenterAnchor, HudFrame::kPlayerActionCyan);

    titleAccentSprite_ = std::make_unique<Sprite>();
    titleAccentSprite_->Initialize(SpriteManager::GetInstance(), whiteTexturePath);
    titleAccentSprite_->SetAnchorPoint(kCenterAnchor);
    titleAccentSprite_->SetPosition(cfg.titleAccentPosition);
    titleAccentSprite_->SetSize(cfg.titleAccentSize);
    titleAccentSprite_->SetColor(HudFrame::kPlayerActionCyan);
    titleAccentSprite_->Update();

    constexpr Vector2 kFeatherBasePos[3] = {
        { 336.0f, 152.0f },
        { 948.0f, 178.0f },
        { 936.0f, 548.0f }
    };
    constexpr Vector2 kFeatherSize[3] = {
        { 118.0f, 59.0f },
        { 96.0f, 48.0f },
        { 108.0f, 54.0f }
    };
    constexpr float kFeatherRotation[3] = { -0.32f, 0.42f, -0.22f };
    for (size_t i = 0; i < featherSprites_.size(); ++i) {
        featherSprites_[i] = std::make_unique<Sprite>();
        featherSprites_[i]->Initialize(SpriteManager::GetInstance(), featherTexturePath);
        featherSprites_[i]->SetAnchorPoint(kCenterAnchor);
        featherSprites_[i]->SetPosition(kFeatherBasePos[i]);
        featherSprites_[i]->SetSize(kFeatherSize[i]);
        featherSprites_[i]->SetRotation(kFeatherRotation[i]);
        featherSprites_[i]->SetColor(cfg.featherColor);
        featherSprites_[i]->Update();
    }

    selectedFeatherSprite_ = std::make_unique<Sprite>();
    selectedFeatherSprite_->Initialize(SpriteManager::GetInstance(), selectedFeatherTexturePath);
    selectedFeatherSprite_->SetAnchorPoint(kCenterAnchor);
    selectedFeatherSprite_->SetPosition({ kScreenCenterX, cfg.retryOptionY });
    selectedFeatherSprite_->SetSize(cfg.selectedFeatherSize);
    selectedFeatherSprite_->SetColor(cfg.selectedFeatherColor);
    selectedFeatherSprite_->Update();

    titleText_ = CreateGameOverText(cfg.titleText, { kScreenCenterX, cfg.titlePosY }, kCenterAnchor, cfg.titleFontSize, cfg.cleanWhite);

    std::ostringstream scoreStream;
    scoreStream << std::setw(cfg.scoreDigitWidth) << std::setfill('0') << (std::max)(0, score_);
    const int progressInt = static_cast<int>(std::clamp(progressPercent_, 0.0f, kMaxProgressPercent) + 0.5f);

    scoreLabelText_ = CreateGameOverText(cfg.scoreLabel, { cfg.statLabelX, cfg.scoreRowY }, kLeftAnchor, cfg.statLabelFontSize, HudFrame::kPlayerActionCyan);
    scoreValueText_ = CreateGameOverText(scoreStream.str(), { cfg.statValueX, cfg.scoreRowY }, kRightAnchor, cfg.statValueFontSize, cfg.cleanWhite);
    progressLabelText_ = CreateGameOverText(cfg.progressLabel, { cfg.statLabelX, cfg.progressRowY }, kLeftAnchor, cfg.statLabelFontSize, HudFrame::kPlayerActionCyan);
    progressValueText_ = CreateGameOverText(std::to_string(progressInt) + "%", { cfg.statValueX, cfg.progressRowY }, kRightAnchor, cfg.statValueFontSize, cfg.cleanWhite);

    optionTexts_[0] = CreateGameOverText(cfg.retryOptionText, { kScreenCenterX, cfg.retryOptionY }, kCenterAnchor, cfg.optionFontSize, cfg.selectedDark);
    optionTexts_[1] = CreateGameOverText(cfg.titleOptionText, { kScreenCenterX, cfg.titleOptionY }, kCenterAnchor, cfg.optionFontSize, cfg.dimWhite);

    retryGuideText_ = CreateGameOverText(cfg.guideKeyboard,
        { kScreenCenterX, cfg.guidePosY }, kCenterAnchor, cfg.guideFontSize, cfg.dimWhite);
}

// 再挑戦なら同じステージを開き直し、戻る操作ならタイトルへの遷移を予約する。
void GameOverScene::Update()
{
    Input* input = Input::GetInstance();
    elapsedSeconds_ += TimeManager::GetInstance()->GetUnscaledDeltaTime();

    if (input->IsKeyTrigger(DIK_UP) || input->IsKeyTrigger(DIK_W) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_UP)) {
        selection_ = (selection_ + 1) % kOptionCount;
    } else if (input->IsKeyTrigger(DIK_DOWN) || input->IsKeyTrigger(DIK_S) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN)) {
        selection_ = (selection_ + 1) % kOptionCount;
    }

    const bool confirmed = input->IsKeyTrigger(DIK_RETURN) || input->IsKeyTrigger(DIK_SPACE) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_A);
    const bool directRetry = input->IsKeyTrigger(DIK_R);
    const bool directTitle = input->IsKeyTrigger(DIK_T) || input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_B);

    if (directRetry || (confirmed && selection_ == 0)) {
        SceneManager::GetInstance()->RequestGamePlaySceneWithLoading(stageId_, false, shouldRetryOpening_);
        return;
    }
    if (directTitle || (confirmed && selection_ == 1)) {
        SceneManager::GetInstance()->ClearGameplayCheckpoint();
        SceneManager::GetInstance()->RequestTitleScene();
        return;
    }

    const auto& cfg = UiConfigLoader::Get().gameOverScene;
    const float optionY = (selection_ == 0) ? cfg.retryOptionY : cfg.titleOptionY;
    const float floatY = cfg.selectedFeatherFloatAmplitude * std::sin(elapsedSeconds_ * cfg.selectedFeatherFloatSpeed);
    selectedFeatherSprite_->SetPosition({ kScreenCenterX, optionY + floatY });
    selectedFeatherSprite_->Update();

    for (size_t i = 0; i < optionTexts_.size(); ++i) {
        const bool isSelected = static_cast<int>(i) == selection_;
        optionTexts_[i]->SetColor(isSelected ? cfg.selectedDark : cfg.dimWhite);
        optionTexts_[i]->SetOutlineWidth(isSelected ? 0.0f : kDefaultOutlineWidth);
        optionTexts_[i]->Update();
    }

    retryGuideText_->SetText(input->IsUsingGamepad() ? cfg.guideGamepad : cfg.guideKeyboard);
    retryGuideText_->Update();
}

// 画面に重ねるスプライトや文字を描画する。
void GameOverScene::Draw2D()
{
    SpriteManager::GetInstance()->PreDraw();
    backdropSprite_->Draw();
    slashAccentSprite_->Draw();
    HudFrame::Draw(panelFrameSprites_);
    titleAccentSprite_->Draw();
    for (const auto& feather : featherSprites_) {
        feather->Draw();
    }
    selectedFeatherSprite_->Draw();

    TextRenderer::GetInstance()->PreDraw();
    titleText_->Draw();
    scoreLabelText_->Draw();
    scoreValueText_->Draw();
    progressLabelText_->Draw();
    progressValueText_->Draw();
    for (const auto& option : optionTexts_) {
        option->Draw();
    }
    retryGuideText_->Draw();
}

// シーン内の3D要素を描画する。
void GameOverScene::Draw3D()
{
    Object3dManager::GetInstance()->PreDraw();
}

// このシーンではこの描画経路を使用しないため、処理を行わない。
void GameOverScene::DrawParticle()
{
}

// このシーンではこの描画経路を使用しないため、処理を行わない。
void GameOverScene::DrawImGui()
{
}

// シーン終了時に共有カメラ登録を解除する。
void GameOverScene::Finalize()
{
    Object3dManager::GetInstance()->SetDefaultCamera(nullptr);
}
