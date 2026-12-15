// ゲームオーバー時の表示と入力を扱い、再挑戦やタイトルへの遷移につなげる。
#include "App/Scene/Result/GameOverScene.h"
#include "App/Game/Assets/AssetCatalogConfig.h"
#include "App/Game/Audio/AudioSettingsConfig.h"
#include "App/Game/UI/HudFrame.h"
#include "App/Scene/Common/SceneManager.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/Camera/Camera.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Light/LightManager.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/input/Input.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "App/Scene/Gameplay/GamePlayScene.h"
#include "App/Scene/Loading/LoadingScene.h"

#include "App/Scene/Title/TitleScene/TitleScene.h"
#include "Engine/audio/SoundManager.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace {
constexpr const char* kFontPath = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr const char* kWhiteTexture = "resources/Textures/white.png";
constexpr const char* kFeatherTexture = "resources/Textures/UI/SettingsFeather.png";
constexpr const char* kSelectedFeatherTexture = "resources/Textures/UI/SettingsSelectedFeather.png";
constexpr Vector4 kBackdropColor { 0.012f, 0.022f, 0.042f, 1.0f };
constexpr Vector4 kSlashAccentColor { 0.045f, 0.145f, 0.215f, 0.55f };
constexpr Vector4 kCleanWhite { 0.95f, 0.98f, 1.0f, 1.0f };
constexpr Vector4 kDimWhite { 0.72f, 0.80f, 0.88f, 0.90f };
constexpr Vector4 kSelectedDark { 0.015f, 0.035f, 0.065f, 1.0f };
constexpr Vector2 kCenterAnchor { 0.5f, 0.5f };
constexpr Vector2 kLeftAnchor { 0.0f, 0.5f };
constexpr Vector2 kRightAnchor { 1.0f, 0.5f };
constexpr float kOptionY[2] = { 492.0f, 558.0f };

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
    text->SetOutlineWidth(1.0f);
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
    ReloadAssetCatalogConfig();
    ReloadAudioSettingsConfig();
    RegisterAudioSoundGroup("GameOver");
    SoundManager::GetInstance()->Play("GameOver");
    camera_ = std::make_unique<Camera>();
    camera_->Initialize();
    camera_->SetTranslate({ 0.0f, 0.0f, -10.0f });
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

    selection_ = 0;
    elapsedSeconds_ = 0.0f;

    backdropSprite_ = std::make_unique<Sprite>();
    backdropSprite_->Initialize(SpriteManager::GetInstance(), whiteTexturePath);
    backdropSprite_->SetSize({ 1280.0f, 720.0f });
    backdropSprite_->SetColor(kBackdropColor);
    backdropSprite_->Update();

    slashAccentSprite_ = std::make_unique<Sprite>();
    slashAccentSprite_->Initialize(SpriteManager::GetInstance(), whiteTexturePath);
    slashAccentSprite_->SetAnchorPoint(kCenterAnchor);
    slashAccentSprite_->SetPosition({ 640.0f, 360.0f });
    slashAccentSprite_->SetSize({ 16.0f, 1100.0f });
    slashAccentSprite_->SetRotation(0.28f);
    slashAccentSprite_->SetColor(kSlashAccentColor);
    slashAccentSprite_->Update();

    HudFrame::Initialize(panelFrameSprites_, { 640.0f, 355.0f }, { 640.0f, 470.0f }, kCenterAnchor, HudFrame::kPlayerActionCyan);

    titleAccentSprite_ = std::make_unique<Sprite>();
    titleAccentSprite_->Initialize(SpriteManager::GetInstance(), whiteTexturePath);
    titleAccentSprite_->SetAnchorPoint(kCenterAnchor);
    titleAccentSprite_->SetPosition({ 640.0f, 232.0f });
    titleAccentSprite_->SetSize({ 240.0f, 3.0f });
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
        featherSprites_[i]->SetColor({ 0.92f, 0.97f, 1.0f, 0.82f });
        featherSprites_[i]->Update();
    }

    selectedFeatherSprite_ = std::make_unique<Sprite>();
    selectedFeatherSprite_->Initialize(SpriteManager::GetInstance(), selectedFeatherTexturePath);
    selectedFeatherSprite_->SetAnchorPoint(kCenterAnchor);
    selectedFeatherSprite_->SetPosition({ 640.0f, kOptionY[0] });
    selectedFeatherSprite_->SetSize({ 420.0f, 54.0f });
    selectedFeatherSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 0.96f });
    selectedFeatherSprite_->Update();

    titleText_ = CreateGameOverText("GAME OVER", { 640.0f, 184.0f }, kCenterAnchor, 54.0f, kCleanWhite);

    std::ostringstream scoreStream;
    scoreStream << std::setw(7) << std::setfill('0') << (std::max)(0, score_);
    const int progressInt = static_cast<int>(std::clamp(progressPercent_, 0.0f, 100.0f) + 0.5f);

    scoreLabelText_ = CreateGameOverText("SCORE", { 400.0f, 294.0f }, kLeftAnchor, 22.0f, HudFrame::kPlayerActionCyan);
    scoreValueText_ = CreateGameOverText(scoreStream.str(), { 880.0f, 294.0f }, kRightAnchor, 34.0f, kCleanWhite);
    progressLabelText_ = CreateGameOverText("到達率", { 400.0f, 360.0f }, kLeftAnchor, 22.0f, HudFrame::kPlayerActionCyan);
    progressValueText_ = CreateGameOverText(std::to_string(progressInt) + "%", { 880.0f, 360.0f }, kRightAnchor, 34.0f, kCleanWhite);

    optionTexts_[0] = CreateGameOverText("リトライ", { 640.0f, kOptionY[0] }, kCenterAnchor, 26.0f, kSelectedDark);
    optionTexts_[1] = CreateGameOverText("タイトルに戻る", { 640.0f, kOptionY[1] }, kCenterAnchor, 26.0f, kDimWhite);

    retryGuideText_ = CreateGameOverText("↑↓ 選択  /  ENTER・SPACE 決定  /  R リトライ  /  T タイトル",
        { 640.0f, 646.0f }, kCenterAnchor, 18.0f, kDimWhite);
}

// 再挑戦なら同じステージを開き直し、戻る操作ならタイトルへの遷移を予約する。
void GameOverScene::Update()
{
    Input* input = Input::GetInstance();
    elapsedSeconds_ += TimeManager::GetInstance()->GetUnscaledDeltaTime();

    if (input->IsKeyTrigger(DIK_UP) || input->IsKeyTrigger(DIK_W) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_UP)) {
        selection_ = (selection_ + 1) % 2;
    } else if (input->IsKeyTrigger(DIK_DOWN) || input->IsKeyTrigger(DIK_S) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN)) {
        selection_ = (selection_ + 1) % 2;
    }

    const bool confirmed = input->IsKeyTrigger(DIK_RETURN) || input->IsKeyTrigger(DIK_SPACE) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_A);
    const bool directRetry = input->IsKeyTrigger(DIK_R);
    const bool directTitle = input->IsKeyTrigger(DIK_T) || input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_B);

    if (directRetry || (confirmed && selection_ == 0)) {
        SceneManager::GetInstance()->SetNextSceneWithLoading<LoadingScene, GamePlayScene>(
            stageId_, false, shouldRetryOpening_);
        return;
    }
    if (directTitle || (confirmed && selection_ == 1)) {
        GamePlayScene::ClearCheckpoint();
        SceneManager::GetInstance()->SetNextScene(std::make_unique<TitleScene>());
        return;
    }

    const float floatY = 1.6f * std::sin(elapsedSeconds_ * 2.4f);
    selectedFeatherSprite_->SetPosition({ 640.0f, kOptionY[selection_] + floatY });
    selectedFeatherSprite_->Update();

    for (size_t i = 0; i < optionTexts_.size(); ++i) {
        const bool isSelected = static_cast<int>(i) == selection_;
        optionTexts_[i]->SetColor(isSelected ? kSelectedDark : kDimWhite);
        optionTexts_[i]->SetOutlineWidth(isSelected ? 0.0f : 1.0f);
        optionTexts_[i]->Update();
    }

    retryGuideText_->SetText(input->IsUsingGamepad()
        ? "十字キー上下 選択  /  A 決定  /  B タイトルに戻る"
        : "↑↓ 選択  /  ENTER・SPACE 決定  /  R リトライ  /  T タイトル");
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

// この実装では終了処理を行わない。
void GameOverScene::Finalize()
{
}
