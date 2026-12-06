#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <cstdint>
#include <memory>
#include <vector>

class ScoreHud {
public:
    void Initialize(const char* fontPath);
    void AddScore(std::uint32_t awardedScore);
    std::uint32_t GetScore() const { return score_; }
    void DrawSprites() const;
    void DrawText() const;

private:
    std::uint32_t score_ = 0;
    std::vector<std::unique_ptr<Sprite>> frameSprites_;
    std::unique_ptr<Sprite> backgroundSprite_;
    std::unique_ptr<Text> labelText_;
    std::unique_ptr<Text> valueText_;
};
