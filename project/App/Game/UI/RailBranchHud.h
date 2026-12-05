#pragma once

#include "Engine/2D/Text/Text.h"
#include <memory>
#include <string>

class StageRail;
struct RailBranchSettings;

class RailBranchHud {
public:
    static void PrepareFont(const std::string& fontPath);
    void Initialize(const std::string& fontPath, bool isEnabled);
    void Update(const StageRail& stageRail, const RailBranchSettings& branchSettings,
        float distance, float playerOffsetY, bool isRuinsForced);
    void Draw(const StageRail& stageRail, float distance);

private:
    std::unique_ptr<Text> upperText_;
    std::unique_ptr<Text> lowerText_;
    std::unique_ptr<Text> statusText_;
};
