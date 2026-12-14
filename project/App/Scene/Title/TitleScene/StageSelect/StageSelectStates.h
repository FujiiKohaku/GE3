#pragma once
#include "App/Scene/Title/Base/BaseTitleState.h"

class StageSelectState final : public BaseTitleState {
public:
    // ステージ選択中の左右移動・決定・タイトルへ戻る入力を受け付ける。
    TitleViewState GetType() const override;
    // 入力を処理する。
    void HandleInput(TitleScene& scene, const Input& input) const override;
    // ステージ選択の状態を更新する。
    void Update(TitleScene& scene, float dt) const override;
};

class StageSelectTransitionState final : public BaseTitleState {
public:
    // タイトルとステージ選択の間を行き来する遷移演出を進める。
    explicit StageSelectTransitionState(bool isEntering);
    // 種類を返す。
    TitleViewState GetType() const override;
    // ステージ選択遷移の状態に入るときの処理を行う。
    void Enter(TitleScene& scene) const override;
    // ステージ選択遷移の状態を更新する。
    void Update(TitleScene& scene, float deltaTimeSeconds) const override;
private:
    bool isEntering_;
};

class StageConfirmState final : public BaseTitleState {
public:
    // 選択決定音を鳴らし、ステージへの出発演出を進める。
    TitleViewState GetType() const override;
    // ステージConfirmの状態に入るときの処理を行う。
    void Enter(TitleScene& scene) const override;
    // ステージConfirmの状態を更新する。
    void Update(TitleScene& scene, float deltaTimeSeconds) const override;
};

// ステージ選択の状態を返す。
const BaseTitleState& GetStageSelectState(TitleViewState type);
