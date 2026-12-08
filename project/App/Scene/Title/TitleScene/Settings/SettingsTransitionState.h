#pragma once
#include "App/Scene/Title/Base/BaseTitleState.h"

class SettingsTransitionState final : public BaseTitleState {
public:
    // 設定画面を開く・閉じる方向に応じた遷移演出を進める。
    explicit SettingsTransitionState(bool isOpening);
    // 種類を返す。
    TitleViewState GetType() const override;
    // 設定遷移の状態を更新する。
    void Update(TitleScene& scene, float deltaTimeSeconds) const override;
private:
    bool isOpening_;
};

