// クリア時の表示と入力を扱い、次の画面へ移るまでの結果画面を構成する。
#include "App/Scene/Result/ClearScene.h"
#include "App/Game/Config/AssetCatalogConfigLoader.h"
#include "App/Game/Config/AudioConfigLoader.h"
#include "App/Scene/Common/SceneManager.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/Camera/Camera.h"
#include "Engine/TextureManager/TextureManager.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Light/LightManager.h"
#include "Engine/input/Input.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "App/Scene/Gameplay/GamePlayScene.h"

#include "App/Scene/Title/TitleScene/TitleScene.h"
#include "Engine/audio/SoundManager.h"

namespace {
constexpr const char* kFontPath = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr Vector2 kGuidePosition { 640.0f, 650.0f };
constexpr Vector2 kCenterAnchor { 0.5f, 0.5f };
constexpr float kGuideFontSize = 26.0f;
constexpr float kGuideOutlineWidth = 1.0f;
constexpr Vector3 kCameraPosition { 0.0f, 0.0f, -10.0f };
constexpr Vector2 kScreenSize { 1280.0f, 720.0f };
}

ClearScene::ClearScene() = default;
ClearScene::~ClearScene() = default;

// クリア画面の画像・文字・配置を準備する。
void ClearScene::Initialize()
{
    returnGuideText_ = std::make_unique<Text>();
    returnGuideText_->Initialize(kFontPath);
    returnGuideText_->SetPosition(kGuidePosition);
    returnGuideText_->SetAnchorPoint(kCenterAnchor);
    returnGuideText_->SetFontSize(kGuideFontSize);
    returnGuideText_->SetOutlineWidth(kGuideOutlineWidth);
    AssetCatalogConfigLoader::Reload();
    AudioConfigLoader::Reload();
    RegisterAudioSoundGroup("Clear");
    SoundManager::GetInstance()->Play("StageClear");
    camera_ = std::make_unique<Camera>();
    camera_->Initialize();
    camera_->SetTranslate(kCameraPosition);
    camera_->SetRotate({ 0.0f, 0.0f, 0.0f });
    camera_->Update();
    Object3dManager::GetInstance()->SetDefaultCamera(camera_.get());
    LightManager::GetInstance()->SetDirectional({ 1, 1, 1, 1 }, { 0, -1, 0 }, 1.0f);
    const std::string skyboxPath = ResolveTextureAssetPath("Skybox");
    TextureManager::GetInstance()->LoadTexture(skyboxPath);
    Object3dManager::GetInstance()->SetEnvironmentTexture(TextureManager::GetInstance()->GetSrvHandleGPU(skyboxPath));

    titleSprite_ = std::make_unique<Sprite>();
    titleSprite_->Initialize(SpriteManager::GetInstance(), ResolveTextureAssetPath("ClearLogo"));
    titleSprite_->SetSize(kScreenSize);
}

// クリア画面の入力を受け付け、選ばれた画面への遷移を予約する。
void ClearScene::Update()
{
    if (Input::GetInstance()->IsKeyTrigger(DIK_SPACE) ||
        Input::GetInstance()->IsGamepadButtonTrigger(XINPUT_GAMEPAD_A) ||
        Input::GetInstance()->IsGamepadButtonTrigger(XINPUT_GAMEPAD_B)) {
        SceneManager::GetInstance()->SetNextScene(std::make_unique<TitleScene>(TitleScene::Entry::AfterClear));
    }
    titleSprite_->Update();
    if (Input::GetInstance()->IsUsingGamepad()) {
        returnGuideText_->SetText("タイトルへ戻る [A / B]");
    } else {
        returnGuideText_->SetText("タイトルへ戻る [SPACE]");
    }
    returnGuideText_->Update();
}

// 画面に重ねるスプライトや文字を描画する。
void ClearScene::Draw2D()
{
    SpriteManager::GetInstance()->PreDraw();
    titleSprite_->Draw();
    TextRenderer::GetInstance()->PreDraw();
    returnGuideText_->Draw();
    ;
}

// シーン内の3D要素を描画する。
void ClearScene::Draw3D()
{
    Object3dManager::GetInstance()->PreDraw();
}

// このシーンではこの描画経路を使用しないため、処理を行わない。
void ClearScene::DrawParticle()
{
}

// このシーンではこの描画経路を使用しないため、処理を行わない。
void ClearScene::DrawImGui()
{
}

// シーン終了時に共有カメラ登録を解除する。
void ClearScene::Finalize()
{
    Object3dManager::GetInstance()->SetDefaultCamera(nullptr);
}
