// タイトル・ステージ選択・設定の状態ごとに、入力と遷移中の更新を切り替える。
#pragma once

class TitleScene;
class Input;

enum class TitleViewState {
    Title, StartingTutorial, EnteringStageSelect, StageSelect, LeavingStageSelect,
    ConfirmingStage, EnteringSettings, Settings, LeavingSettings
};

struct TitleTransitionSettings {
    static constexpr float kStageEnterDurationSeconds = 3.20f;
    static constexpr float kStageReturnDurationSeconds = 2.20f;
    static constexpr float kSettingsDurationSeconds = 0.46f;
    static constexpr float kStageConfirmDurationSeconds = 0.82f;
    static constexpr float kTutorialStartDurationSeconds = 1.4f;
};

class BaseTitleState {
public:
    // 基準タイトルの状態のインスタンスを破棄する。
    virtual ~BaseTitleState() = default;
    // 種類を返す。
    virtual TitleViewState GetType() const = 0;
    // 状態へ入るたびに、画面遷移用の経過時間をリセットする。
    virtual void Enter(TitleScene& scene) const;
    // この実装では処理入力を行わない。
    virtual void HandleInput(TitleScene&, const Input&) const {}
    // 基準タイトルの状態を更新する。
    virtual void Update(TitleScene& scene, float dt) const = 0;
    // この実装では終了を行わない。
    virtual void Exit(TitleScene&) const {}
};

// 指定状態に対応する共有の振る舞いを返す。状態オブジェクトを毎回作り直さない。
const BaseTitleState& GetTitleState(TitleViewState type);
