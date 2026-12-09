#include "App/Scene/Title/TitleScene/Settings/SettingsState.h"
#include "App/Scene/Title/TitleScene/Settings/SettingsTransitionState.h"
#include "App/Scene/Title/TitleScene/TitleScene.h"
#include "Engine/Input/Input.h"

// 設定画面の入力を受け付け、上下反転の切替や戻る操作を処理する。
TitleViewState SettingsState::GetType() const
{ return TitleViewState::Settings; }

// 入力を処理する。
void SettingsState::HandleInput(TitleScene& scene, const Input& input) const
{
    if (scene.settingsUi_.HandleInput(input)) {
        scene.StartSettingsTransition(false);
    }
}

// 設定の状態を更新する。
void SettingsState::Update(TitleScene& scene, float) const
{ scene.UpdateSettingsCamera(); }

// 設定の状態を返す。
const BaseTitleState& GetSettingsState(TitleViewState type)
{
    static const SettingsTransitionState enterSettings(true), leaveSettings(false);
    static const SettingsState settings;
    if (type == TitleViewState::EnteringSettings) { return enterSettings; }
    if (type == TitleViewState::LeavingSettings) { return leaveSettings; }
    return settings;
}
