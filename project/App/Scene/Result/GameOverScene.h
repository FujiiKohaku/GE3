// ゲームオーバー時の表示と入力を扱い、再挑戦やタイトルへの遷移につなげる。
#pragma once
#include "App/Scene/Common/BaseScene.h"

#include "Engine/Camera/Camera.h"
#include "App/Scene/Common/SceneManager.h"

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <array>
#include <memory>
#include <string>
#include <vector>
class GameOverScene : public BaseScene {

public:
    // ゲームオーバーシーンのインスタンスを作る。
    explicit GameOverScene(const std::string& stageId = "stage01", int score = 0, float progressPercent = 0.0f,
        bool shouldRetryOpening = false)
        : stageId_(stageId), score_(score), progressPercent_(progressPercent), shouldRetryOpening_(shouldRetryOpening) {}
    // ゲームオーバー表示と再挑戦・タイトルへ戻る操作案内を準備する。
    void Initialize()override;

    // ゲームオーバーシーンの終了処理を行う。
    void Finalize() override;

    // 再挑戦なら同じステージを開き直し、戻る操作ならタイトルへの遷移を予約する。
    void Update() override;

    // 画面に重ねる2D要素を描画する。
    void Draw2D() override;
    // シーン内の3D要素を描画する。
    void Draw3D() override;
    // このシーンではこの描画経路を使用しないため、処理を行わない。
    void DrawParticle() override;
    // ImGuiの編集・確認用UIを描画する。
    void DrawImGui() override;

private:
    std::string stageId_;
    int score_ = 0;
    float progressPercent_ = 0.0f;
    bool shouldRetryOpening_ = false;
    int selection_ = 0;
    float elapsedSeconds_ = 0.0f;
    std::unique_ptr<Camera> camera_;
    std::unique_ptr<Sprite> backdropSprite_;
    std::unique_ptr<Sprite> slashAccentSprite_;
    std::vector<std::unique_ptr<Sprite>> panelFrameSprites_;
    std::unique_ptr<Sprite> titleAccentSprite_;
    std::array<std::unique_ptr<Sprite>, 3> featherSprites_;
    std::unique_ptr<Sprite> selectedFeatherSprite_;
    std::unique_ptr<Text> titleText_;
    std::unique_ptr<Text> scoreLabelText_;
    std::unique_ptr<Text> scoreValueText_;
    std::unique_ptr<Text> progressLabelText_;
    std::unique_ptr<Text> progressValueText_;
    std::array<std::unique_ptr<Text>, 2> optionTexts_;
    std::unique_ptr<Text> retryGuideText_;
};
