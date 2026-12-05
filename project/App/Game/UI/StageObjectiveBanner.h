#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <memory>
#include <string>

class StageObjectiveBanner {
public:
    void Initialize(const std::string& stageName, const std::string& objective);
    void Update(float deltaTimeSeconds);
    void DrawSprites();
    void DrawText();

private:
    std::unique_ptr<Sprite> panelSprite_;
    std::unique_ptr<Sprite> accentSprite_;
    std::unique_ptr<Text> labelText_;
    std::unique_ptr<Text> objectiveText_;
    float elapsedSeconds_ = 0.0f;
    bool isVisible_ = false;
};
