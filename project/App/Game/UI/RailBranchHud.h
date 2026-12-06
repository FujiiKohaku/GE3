#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <memory>
#include <string>
#include <vector>

class Camera;
class StageRail;
struct RailBranchSettings;

class RailBranchHud {
public:
    static void PrepareFont(const std::string& fontPath);
    void Initialize(const std::string& fontPath, bool isEnabled);
    void Update(const StageRail& stageRail, const RailBranchSettings& branchSettings,
        float distance, const Vector3& playerRailOffset, const Camera& camera);
    void DrawSprites(const StageRail& stageRail, float distance);
    void DrawText(const StageRail& stageRail, float distance);

private:
    void UpdateSelection(const StageRail& stageRail, const RailBranchSettings& branchSettings,
        float distance, const Vector3& playerRailOffset, const Camera& camera);

    std::vector<std::unique_ptr<Sprite>> selectionOverlay_;
    std::vector<std::unique_ptr<Sprite>> upperFrame_;
    std::vector<std::unique_ptr<Sprite>> lowerFrame_;
    std::unique_ptr<Text> upperText_;
    std::unique_ptr<Text> lowerText_;
    std::unique_ptr<Text> statusText_;
};
