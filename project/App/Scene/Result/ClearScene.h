// クリア時の表示と入力を扱い、次の画面へ移るまでの結果画面を構成する。
#pragma once
#include "App/Scene/Common/BaseScene.h"

#include "Engine/Camera/Camera.h"
#include "App/Scene/Common/SceneManager.h"

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <memory>
class ClearScene : public BaseScene {
public:
    // クリア画面の画像・文字・配置を準備する。
    void Initialize() override;

    // クリア画面の終了処理を行う。
    void Finalize() override;

    // クリア画面の入力を受け付け、選ばれた画面への遷移を予約する。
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
    std::unique_ptr<Camera> camera_;
    std::unique_ptr<Sprite> titleSprite_;
    std::unique_ptr<Sprite> creditSprite_;
    std::unique_ptr<Text> returnGuideText_;
};
