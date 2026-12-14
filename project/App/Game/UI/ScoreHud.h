#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <cstdint>
#include <memory>

class ScoreHud {
public:
    // スコアHUDを初期化する。
    void Initialize(const char* fontPath);
    // スコアを追加する。
    void AddScore(std::uint32_t awardedScore);
    // スコアを返す。
    std::uint32_t GetScore() const { return score_; }
    // スプライトを描画する。
    void DrawSprites() const;
    // テキストを描画する。
    void DrawText() const;

private:
    void RefreshScoreTexts();

    std::uint32_t score_ = 0;
    std::unique_ptr<Sprite> frameSprite_;
    std::unique_ptr<Text> labelText_;
    std::unique_ptr<Text> leadingZerosText_;
    std::unique_ptr<Text> valueText_;
};
