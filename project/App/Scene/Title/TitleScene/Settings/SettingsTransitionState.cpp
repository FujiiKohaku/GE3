#include "Engine/Math/Easing.h"
#include "App/Scene/Title/TitleScene/Settings/SettingsTransitionState.h"
#include "App/Scene/Title/TitleScene/TitleScene.h"
#include "App/Game/Config/TitleConfigLoader.h"
#include "Engine/Camera/Camera.h"

namespace {
constexpr float kTitleCameraFovY = 0.64f;
}

// 設定画面を開く・閉じる方向に応じた遷移演出を進める。
SettingsTransitionState::SettingsTransitionState(bool isOpening) : isOpening_(isOpening)
{}

// 種類を返す。
TitleViewState SettingsTransitionState::GetType() const
{
    if (isOpening_) {
        return TitleViewState::EnteringSettings;
    }
    return TitleViewState::LeavingSettings;
}

// 設定遷移の状態を更新する。
void SettingsTransitionState::Update(TitleScene& scene, float deltaTimeSeconds) const
{
    scene.animationTime_ += deltaTimeSeconds;
    const float progress = Easing::Clamp01(
        scene.animationTime_ / TitleConfigLoader::Get().transitions.settingsDurationSeconds);
    float settingsAmount = 1.0f - Easing::SmoothStep(progress);
    float whipDirection = 1.0f;
    if (isOpening_) {
        settingsAmount = Easing::EaseOutBack(progress);
        whipDirection = -1.0f;
    }
    scene.UpdateSettingsTransitionCamera(settingsAmount, progress, whipDirection);
    if (progress >= 1.0f) {
        if (isOpening_) {
            scene.ChangeState(TitleViewState::Settings);
        } else {
            scene.ChangeState(TitleViewState::Title);
            scene.camera_->SetFovY(kTitleCameraFovY);
        }
    }
}

