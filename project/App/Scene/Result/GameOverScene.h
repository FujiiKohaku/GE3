// ゲームオーバー時の表示と入力を扱い、再挑戦やタイトルへの遷移につなげる。
#pragma once
#include "App/Scene/Common/BaseScene.h"

#include "Engine/Camera/Camera.h"
#include "App/Scene/Common/SceneManager.h"

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <memory>
#include <string>
class GameOverScene : public BaseScene {

public:
    // ゲームオーバーシーンのインスタンスを作る。
    explicit GameOverScene(const std::string& stageId = "stage01")
        : stageId_(stageId) {}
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
    std::unique_ptr<Camera> camera_;
    std::unique_ptr<Sprite> titleSprite_;
    std::unique_ptr<Text> retryGuideText_;
    std::unique_ptr<Sprite> creditSprite_;
};
