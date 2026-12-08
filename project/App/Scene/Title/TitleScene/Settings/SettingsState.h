#pragma once
#include "App/Scene/Title/Base/BaseTitleState.h"

class SettingsState final : public BaseTitleState {
public:
    // 設定画面の入力を受け付け、上下反転の切替や戻る操作を処理する。
    TitleViewState GetType() const override;
    // 入力を処理する。
    void HandleInput(TitleScene& scene, const Input& input) const override;
    // 設定の状態を更新する。
    void Update(TitleScene& scene, float) const override;
};

// 設定の状態を返す。
const BaseTitleState& GetSettingsState(TitleViewState type);
