#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <cstdint>
#include <memory>
#include <vector>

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
    std::uint32_t score_ = 0;
    std::vector<std::unique_ptr<Sprite>> frameSprites_;
    std::unique_ptr<Sprite> backgroundSprite_;
    std::unique_ptr<Text> labelText_;
    std::unique_ptr<Text> valueText_;
};
