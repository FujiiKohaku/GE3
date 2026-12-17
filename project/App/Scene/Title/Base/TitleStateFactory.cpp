// TitleViewState から各ステート実装を解決するファクトリ実装。
#include "App/Scene/Title/Base/TitleStateFactory.h"

#include "App/Scene/Title/TitleScene/Menu/TitleMenuStates.h"
#include "App/Scene/Title/TitleScene/Settings/SettingsState.h"
#include "App/Scene/Title/TitleScene/StageSelect/StageSelectStates.h"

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
