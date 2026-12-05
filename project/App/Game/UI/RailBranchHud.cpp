#include "RailBranchHud.h"

#include "App/Game/Stage/StageRail.h"
#include "Engine/2D/Text/FontManager.h"
#include "Engine/WinApp/WinApp.h"

namespace {
const std::string kRailBranchUpperText = "↑ 海上ルート";
const std::string kRailBranchLowerText = "↓ 海中ルート";
const std::string kRailBranchSelectionStatus = "機体を上下に動かしてルートを選択";
const std::string kRailBranchUnderwaterStatus = "海中ルート ― この先で海上ルートに合流";
const std::string kRailBranchMergeStatus = "海上ルートに合流しました";
const std::string kRuinsChoice = "左へ移動で遺跡内部へ / 直進で海上ルート";
const std::string kRuinsApproach = "遺跡入口へ進入";
const std::string kRuinsActive = "遺跡内部を通過中";
}

void RailBranchHud::PrepareFont(const std::string& fontPath)
{
    FontManager* fontManager = FontManager::GetInstance();
    const FontHandle fontHandle = fontManager->LoadFont(fontPath);
    fontManager->EnsureGlyphs(fontHandle, kRailBranchUpperText);
    fontManager->EnsureGlyphs(fontHandle, kRailBranchLowerText);
    fontManager->EnsureGlyphs(fontHandle, kRailBranchSelectionStatus);
    fontManager->EnsureGlyphs(fontHandle, "左へ移動で遺跡内部へ / 直進で海上ルート 遺跡内部ルート");
    fontManager->EnsureGlyphs(fontHandle, "遺跡入口へ進入 遺跡内部を通過中");
    fontManager->EnsureGlyphs(fontHandle, kRailBranchUnderwaterStatus);
    fontManager->EnsureGlyphs(fontHandle, kRailBranchMergeStatus);
}

void RailBranchHud::Initialize(const std::string& fontPath, bool isEnabled)
{
    if (!isEnabled) {
        upperText_.reset();
        lowerText_.reset();
        statusText_.reset();
        return;
    }
    upperText_ = std::make_unique<Text>();
    upperText_->Initialize(fontPath);
    upperText_->SetText(kRailBranchUpperText);
    upperText_->SetFontSize(28.0f);
    upperText_->SetAnchorPoint({ 0.5f, 0.5f });
    upperText_->SetOutlineWidth(2.0f);
    upperText_->Update();
    lowerText_ = std::make_unique<Text>();
    lowerText_->Initialize(fontPath);
    lowerText_->SetText(kRailBranchLowerText);
    lowerText_->SetFontSize(28.0f);
    lowerText_->SetAnchorPoint({ 0.5f, 0.5f });
    lowerText_->SetOutlineWidth(2.0f);
    lowerText_->Update();
    statusText_ = std::make_unique<Text>();
    statusText_->Initialize(fontPath);
    statusText_->SetFontSize(23.0f);
    statusText_->SetAnchorPoint({ 0.5f, 0.5f });
    statusText_->SetColor({ 0.7f, 0.95f, 1.0f, 1.0f });
    statusText_->SetOutlineWidth(2.0f);
    // 最長の案内文でバッファを確保し、選択表示時や海中への切替時の新規確保を避ける。
    statusText_->SetText(kRailBranchUnderwaterStatus);
    statusText_->Update();
    statusText_->SetText(kRailBranchSelectionStatus);
    statusText_->Update();
    // 案内の開始距離までは非表示にする。確保済みバッファはそのまま保持する。
    statusText_->SetText("");
    statusText_->Update();
}

void RailBranchHud::Update(const StageRail& stageRail, const RailBranchSettings& branchSettings,
    float distance, float playerOffsetY, bool isRuinsForced)
{
    if (statusText_ == nullptr) {
        return;
    }
    const float screenWidth = static_cast<float>(WinApp::kClientWidth);
    const float screenHeight = static_cast<float>(WinApp::kClientHeight);
    const bool isLowerRoutePreviewVisible = stageRail.IsLowerRoutePreviewVisible(distance);
    static const std::string kEmptyStatus;
    const std::string* status = &kEmptyStatus;
    if (isLowerRoutePreviewVisible) {
        status = &kRailBranchSelectionStatus;
    } else if (stageRail.IsRuinsRoutePreviewVisible(distance)) {
        status = &kRuinsChoice;
        if (isRuinsForced) {
            status = &kRuinsApproach;
        }
    } else if (stageRail.IsRuinsRouteActive(distance)) {
        status = &kRuinsActive;
    } else if (stageRail.IsLowerRouteActive(distance)) {
        status = &kRailBranchUnderwaterStatus;
    } else if (stageRail.IsLowerRouteSelected() &&
        distance < branchSettings.endDistance + 140.0f) {
        status = &kRailBranchMergeStatus;
    }
    statusText_->SetText(*status);
    statusText_->SetPosition({ screenWidth * 0.5f, screenHeight * 0.17f });
    statusText_->Update();
    if (isLowerRoutePreviewVisible) {
        const bool shouldSelectLower = playerOffsetY < branchSettings.selectionOffsetY;
        Vector4 upperColor { 1.0f, 0.9f, 0.5f, 1.0f };
        Vector4 lowerColor { 0.55f, 0.7f, 0.75f, 0.7f };
        if (shouldSelectLower) {
            upperColor = { 0.7f, 0.7f, 0.65f, 0.7f };
            lowerColor = { 0.3f, 1.0f, 1.0f, 1.0f };
        }
        upperText_->SetPosition({ screenWidth * 0.5f, screenHeight * 0.3f });
        lowerText_->SetPosition({ screenWidth * 0.5f, screenHeight * 0.72f });
        upperText_->SetColor(upperColor);
        lowerText_->SetColor(lowerColor);
        upperText_->Update();
        lowerText_->Update();
    }
}

void RailBranchHud::Draw(const StageRail& stageRail, float distance)
{
    if (statusText_ == nullptr) {
        return;
    }
    if (stageRail.IsLowerRoutePreviewVisible(distance)) {
        upperText_->Draw();
        lowerText_->Draw();
    }
    statusText_->Draw();
}
