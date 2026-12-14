#pragma once
#include "App/Scene/Title/Base/BaseTitleState.h"

class TitleMenuState final : public BaseTitleState {
public:
    // タイトル待機中の入力とカメラの更新を担当する。
    TitleViewState GetType() const override;
    // 入力を処理する。
    void HandleInput(TitleScene& scene, const Input& input) const override;
    // タイトルメニューの状態を更新する。
    void Update(TitleScene& scene, float dt) const override;
};

class TutorialStartState final : public BaseTitleState {
public:
    // チュートリアルへ出発する演出の開始と進行を担当する。
    TitleViewState GetType() const override;
    // チュートリアル開始の状態に入るときの処理を行う。
    void Enter(TitleScene& scene) const override;
    // チュートリアル開始の状態を更新する。
    void Update(TitleScene& scene, float deltaTimeSeconds) const override;
};

// タイトルメニューの状態を返す。
const BaseTitleState& GetTitleMenuState(TitleViewState type);
