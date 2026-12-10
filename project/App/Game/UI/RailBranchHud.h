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
    // フォントを準備する。
    static void PrepareFont(const std::string& fontPath);
    // レール分岐HUDを初期化する。
    void Initialize(const std::string& fontPath, bool isEnabled);
    // レール分岐HUDを更新する。
    void Update(const StageRail& stageRail, const RailBranchSettings& branchSettings,
        float distance, const Vector3& playerRailOffset, const Camera& camera);
    // スプライトを描画する。
    void DrawSprites(const StageRail& stageRail, float distance);
    // テキストを描画する。
    void DrawText(const StageRail& stageRail, float distance);

private:
    // 選択を更新する。
    void UpdateSelection(const StageRail& stageRail, const RailBranchSettings& branchSettings,
        float distance, const Vector3& playerRailOffset, const Camera& camera);
    void UpdateConfirmationPulse();
    void UpdateDirectionArrows(bool isLowerSelected, float confirmationStrength);

    std::vector<std::unique_ptr<Sprite>> selectionOverlay_;
    std::vector<std::unique_ptr<Sprite>> upperFrame_;
    std::vector<std::unique_ptr<Sprite>> lowerFrame_;
    std::vector<std::unique_ptr<Sprite>> confirmationPulse_;
    std::vector<std::unique_ptr<Sprite>> upperArrow_;
    std::vector<std::unique_ptr<Sprite>> lowerArrow_;
    std::unique_ptr<Text> upperText_;
    std::unique_ptr<Text> lowerText_;
    std::unique_ptr<Text> statusText_;
    bool wasPreviewVisible_ = false;
    bool confirmedLowerRoute_ = false;
    float confirmationSeconds_ = 0.0f;
    float arrowTime_ = 0.0f;
};
