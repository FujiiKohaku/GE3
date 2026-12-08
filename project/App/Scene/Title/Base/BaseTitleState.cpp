#include "BaseTitleState.h"
#include "App/Scene/Title/TitleScene/TitleScene.h"
#include "App/Scene/Title/TitleScene/Menu/TitleMenuStates.h"
#include "App/Scene/Title/TitleScene/StageSelect/StageSelectStates.h"
#include "App/Scene/Title/TitleScene/Settings/SettingsState.h"

// 状態へ入るたびに、画面遷移用の経過時間をリセットする。
void BaseTitleState::Enter(TitleScene& scene) const { scene.animationTime_ = 0.0f; }

// 指定状態に対応する共有の振る舞いを返す。状態オブジェクトを毎回作り直さない。
const BaseTitleState& GetTitleState(TitleViewState type)
{
    switch (type) {
    case TitleViewState::Title:
    case TitleViewState::StartingTutorial:
        return GetTitleMenuState(type);
    case TitleViewState::EnteringStageSelect:
    case TitleViewState::StageSelect:
    case TitleViewState::LeavingStageSelect:
    case TitleViewState::ConfirmingStage:
        return GetStageSelectState(type);
    case TitleViewState::EnteringSettings:
    case TitleViewState::Settings:
    case TitleViewState::LeavingSettings:
        return GetSettingsState(type);
    }
    return GetTitleMenuState(TitleViewState::Title);
}
