#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <memory>
#include <string>

class StageObjectiveBanner {
public:
    // ステージ目標バナーを初期化する。
    void Initialize(const std::string& stageName, const std::string& objective);
    // ステージ目標バナーを更新する。
    void Update(float deltaTimeSeconds);
    // スプライトを描画する。
    void DrawSprites();
    // テキストを描画する。
    void DrawText();

private:
    std::unique_ptr<Sprite> panelSprite_;
    std::unique_ptr<Sprite> accentSprite_;
    std::unique_ptr<Text> labelText_;
    std::unique_ptr<Text> objectiveText_;
    float elapsedSeconds_ = 0.0f;
    bool isVisible_ = false;
};
