#include "Engine/Math/Easing.h"
#include "App/Scene/Title/TitleScene/Menu/TitleMenuStates.h"
#include "App/Scene/Title/TitleScene/TitleScene.h"
#include "App/Game/Config/TitleSettingsConfig.h"
#include "Engine/Input/Input.h"
#include "Engine/audio/SoundManager.h"
#include "App/Scene/Common/SceneManager.h"
#include "App/Scene/Loading/LoadingScene.h"
#include "App/Scene/Gameplay/GamePlayScene.h"

// タイトル待機中の入力とカメラの更新を担当する。
TitleViewState TitleMenuState::GetType() const
{ return TitleViewState::Title; }

// 入力を処理する。
void TitleMenuState::HandleInput(TitleScene& scene, const Input& input) const
{
    /* 調整用の OPEN OCEAN 直行入力を無効化。
    if (input.IsKeyTrigger(DIK_O)) {
        SoundManager::GetInstance()->Play("UiConfirm");
        SceneManager::GetInstance()->SetNextScene(std::make_unique<LoadingScene>(
            std::make_unique<GamePlayScene>("stage04")));
    }
    */
    if (input.IsKeyTrigger(DIK_SPACE) || input.IsKeyTrigger(DIK_RETURN) ||
        input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_A)) {
        scene.StartGame();
    } else if (input.IsKeyTrigger(DIK_TAB) || input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_Y)) {
        scene.StartSettingsTransition(true);
    }
}

// タイトルメニューの状態を更新する。
void TitleMenuState::Update(TitleScene& scene, float dt) const
{ scene.UpdateTitleCamera(dt); }

// チュートリアルへ出発する演出の開始と進行を担当する。
TitleViewState TutorialStartState::GetType() const
{ return TitleViewState::StartingTutorial; }

// チュートリアル開始の状態に入るときの処理を行う。
void TutorialStartState::Enter(TitleScene& scene) const
{
    BaseTitleState::Enter(scene);
    scene.InitializeTutorialAnimation();
}

// チュートリアル開始の状態を更新する。
void TutorialStartState::Update(TitleScene& scene, float deltaTimeSeconds) const
{
    scene.animationTime_ += deltaTimeSeconds;
    const float progress = Easing::Clamp01(
        scene.animationTime_ / GetTitleSettingsConfig().transitions.tutorialStartDurationSeconds);
    scene.UpdateTutorialStartPresentation(progress);
    if (progress >= 1.0f && !scene.stageTransitionQueued_) {
        scene.stageTransitionQueued_ = true;
        SceneManager::GetInstance()->SetNextScene(std::make_unique<LoadingScene>(
            GamePlayScene::CreateStage01Training(), true));
    }
}

// タイトルメニューの状態を返す。
const BaseTitleState& GetTitleMenuState(TitleViewState type)
{
    static const TitleMenuState title;
    static const TutorialStartState tutorial;
    if (type == TitleViewState::StartingTutorial) { return tutorial; }
    return title;
}
