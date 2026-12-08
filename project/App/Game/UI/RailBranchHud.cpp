#include "RailBranchHud.h"

#include "App/Game/Stage/StageRail.h"
#include "App/Game/UI/HudFrame.h"
#include "Engine/2D/Text/FontManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>

namespace {
const std::string kRailBranchUpperText = "↑ 海上ルート";
const std::string kRailBranchLowerText = "↓ 海底ルート";
const std::string kRailBranchSelectionStatus = "機体を上下に動かしてルートを選択";
const std::string kRailBranchUnderwaterStatus = "海底ルート ― この先で海上ルートに合流";
const std::string kRailBranchMergeStatus = "海上ルートに合流しました";
constexpr float kScreenWidth = static_cast<float>(WinApp::kClientWidth);
constexpr float kScreenHeight = static_cast<float>(WinApp::kClientHeight);
constexpr Vector2 kCenteredAnchor { 0.5f, 0.5f };
constexpr Vector2 kRouteFrameSize { 246.0f, 52.0f };
constexpr Vector2 kUpperLabelPosition { kScreenWidth * 0.5f, kScreenHeight * 0.24f };
constexpr Vector2 kLowerLabelPosition { kScreenWidth * 0.5f, kScreenHeight * 0.79f };
constexpr Vector4 kSurfaceTint { 0.29f, 0.65f, 0.91f, 0.11f };
constexpr Vector4 kSeafloorTint { 0.02f, 0.33f, 0.44f, 0.13f };
constexpr Vector4 kSurfaceHighlight { 0.88f, 0.96f, 1.0f, 1.0f };
constexpr Vector4 kSeafloorHighlight { 0.39f, 0.98f, 1.0f, 1.0f };
constexpr Vector4 kInactiveLabel { 0.72f, 0.83f, 0.89f, 1.0f };
constexpr Vector4 kDividerColor { 0.63f, 0.91f, 1.0f, 0.64f };
constexpr float kDividerThickness = 2.0f;
constexpr float kDividerSegmentWidth = kScreenWidth * 0.37f;

// フレーム強調を設定する。
void SetFrameHighlight(const std::vector<std::unique_ptr<Sprite>>& frame, bool isSelected)
{
    float opacity = 0.44f;
    if (isSelected) { opacity = 0.94f; }
    for (const auto& part : frame) {
        Vector4 color = part->GetColor();
        color.w = opacity;
        part->SetColor(color);
    }
}
}

// フォントを準備する。
void RailBranchHud::PrepareFont(const std::string& fontPath)
{
    FontManager* fontManager = FontManager::GetInstance();
    const FontHandle fontHandle = fontManager->LoadFont(fontPath);
    fontManager->EnsureGlyphs(fontHandle, kRailBranchUpperText);
    fontManager->EnsureGlyphs(fontHandle, kRailBranchLowerText);
    fontManager->EnsureGlyphs(fontHandle, kRailBranchSelectionStatus);
    fontManager->EnsureGlyphs(fontHandle, kRailBranchUnderwaterStatus);
    fontManager->EnsureGlyphs(fontHandle, kRailBranchMergeStatus);
}

// レール分岐HUDを初期化する。
void RailBranchHud::Initialize(const std::string& fontPath, bool isEnabled)
{
    selectionOverlay_.clear();
    upperFrame_.clear();
    lowerFrame_.clear();
    if (!isEnabled) {
        upperText_.reset();
        lowerText_.reset();
        statusText_.reset();
        return;
    }

    HudFrame::AddHudFramePart(selectionOverlay_, {}, { kScreenWidth, kScreenHeight * 0.5f }, kSurfaceTint);
    HudFrame::AddHudFramePart(selectionOverlay_, { 0.0f, kScreenHeight * 0.5f },
        { kScreenWidth, kScreenHeight * 0.5f }, kSeafloorTint);
    HudFrame::AddHudFramePart(selectionOverlay_, {}, { kDividerSegmentWidth, kDividerThickness }, kDividerColor);
    HudFrame::AddHudFramePart(selectionOverlay_, { kScreenWidth - kDividerSegmentWidth, 0.0f },
        { kDividerSegmentWidth, kDividerThickness }, kDividerColor);
    HudFrame::Initialize(upperFrame_, kUpperLabelPosition, kRouteFrameSize, kCenteredAnchor, kSurfaceHighlight);
    HudFrame::Initialize(lowerFrame_, kLowerLabelPosition, kRouteFrameSize, kCenteredAnchor, kSeafloorHighlight);

    upperText_ = std::make_unique<Text>();
    upperText_->Initialize(fontPath);
    upperText_->SetText(kRailBranchUpperText);
    upperText_->SetFontSize(28.0f);
    upperText_->SetAnchorPoint(kCenteredAnchor);
    upperText_->SetPosition(kUpperLabelPosition);
    upperText_->SetOutlineWidth(2.0f);
    upperText_->Update();
    lowerText_ = std::make_unique<Text>();
    lowerText_->Initialize(fontPath);
    lowerText_->SetText(kRailBranchLowerText);
    lowerText_->SetFontSize(28.0f);
    lowerText_->SetAnchorPoint(kCenteredAnchor);
    lowerText_->SetPosition(kLowerLabelPosition);
    lowerText_->SetOutlineWidth(2.0f);
    lowerText_->Update();
    statusText_ = std::make_unique<Text>();
    statusText_->Initialize(fontPath);
    statusText_->SetFontSize(23.0f);
    statusText_->SetAnchorPoint(kCenteredAnchor);
    statusText_->SetColor({ 0.7f, 0.95f, 1.0f, 1.0f });
    statusText_->SetOutlineWidth(2.0f);
    // 最長の案内文でバッファを確保し、選択表示時や海底への切替時の新規確保を避ける。
    statusText_->SetText(kRailBranchUnderwaterStatus);
    statusText_->Update();
    statusText_->SetText(kRailBranchSelectionStatus);
    statusText_->Update();
    // 案内の開始距離までは非表示にする。確保済みバッファはそのまま保持する。
    statusText_->SetText("");
    statusText_->Update();
}

// レール分岐HUDを更新する。
void RailBranchHud::Update(const StageRail& stageRail, const RailBranchSettings& branchSettings,
    float distance, const Vector3& playerRailOffset, const Camera& camera)
{
    if (statusText_ == nullptr) {
        return;
    }
    static const std::string kEmptyStatus;
    const std::string* status = &kEmptyStatus;
    if (stageRail.IsLowerRoutePreviewVisible(distance)) {
        status = &kRailBranchSelectionStatus;
        UpdateSelection(stageRail, branchSettings, distance, playerRailOffset, camera);
    } else if (stageRail.IsLowerRouteActive(distance)) {
        status = &kRailBranchUnderwaterStatus;
    } else if (stageRail.IsLowerRouteSelected() &&
        distance < branchSettings.endDistance + 140.0f) {
        status = &kRailBranchMergeStatus;
    }
    statusText_->SetText(*status);
    statusText_->SetPosition({ kScreenWidth * 0.5f, kScreenHeight * 0.17f });
    statusText_->Update();
}

// 選択を更新する。
void RailBranchHud::UpdateSelection(const StageRail& stageRail, const RailBranchSettings& branchSettings,
    float distance, const Vector3& playerRailOffset, const Camera& camera)
{
    const StageRailPose pose = stageRail.GetPose(distance);
    // 機体と同じ横位置と奥行きで、分岐に使う高さを画面に投影する。
    const Vector3 threshold = pose.position + pose.right * playerRailOffset.x +
        pose.up * branchSettings.selectionOffsetY + pose.forward * playerRailOffset.z;
    const Vector2 thresholdUi = WinApp::GetInstance()->ClientToUi(camera.WorldToScreen(threshold));
    float dividerY = kScreenHeight * 0.5f;
    if (std::isfinite(thresholdUi.y)) {
        dividerY = std::clamp(thresholdUi.y, kUpperLabelPosition.y + kRouteFrameSize.y,
            kLowerLabelPosition.y - kRouteFrameSize.y);
    }

    Sprite& upperTint = *selectionOverlay_[0];
    Sprite& lowerTint = *selectionOverlay_[1];
    Sprite& leftDivider = *selectionOverlay_[2];
    Sprite& rightDivider = *selectionOverlay_[3];
    upperTint.SetSize({ kScreenWidth, dividerY });
    lowerTint.SetPosition({ 0.0f, dividerY });
    lowerTint.SetSize({ kScreenWidth, kScreenHeight - dividerY });
    leftDivider.SetPosition({ 0.0f, dividerY - kDividerThickness * 0.5f });
    rightDivider.SetPosition({ kScreenWidth - kDividerSegmentWidth, dividerY - kDividerThickness * 0.5f });

    const bool shouldSelectLower = playerRailOffset.y < branchSettings.selectionOffsetY;
    Vector4 surfaceTint = kSurfaceTint;
    Vector4 seafloorTint = kSeafloorTint;
    Vector4 upperColor = kSurfaceHighlight;
    Vector4 lowerColor = kInactiveLabel;
    constexpr float kSelectionOpacityBoost = 0.07f;
    if (shouldSelectLower) {
        seafloorTint.w += kSelectionOpacityBoost;
        upperColor = kInactiveLabel;
        lowerColor = kSeafloorHighlight;
    } else {
        surfaceTint.w += kSelectionOpacityBoost;
    }
    upperTint.SetColor(surfaceTint);
    lowerTint.SetColor(seafloorTint);
    for (const auto& part : selectionOverlay_) { part->Update(); }
    SetFrameHighlight(upperFrame_, !shouldSelectLower);
    SetFrameHighlight(lowerFrame_, shouldSelectLower);
    upperText_->SetColor(upperColor);
    lowerText_->SetColor(lowerColor);
    upperText_->Update();
    lowerText_->Update();
}

// スプライトを描画する。
void RailBranchHud::DrawSprites(const StageRail& stageRail, float distance)
{
    if (statusText_ == nullptr || !stageRail.IsLowerRoutePreviewVisible(distance)) { return; }
    HudFrame::Draw(selectionOverlay_);
    HudFrame::Draw(upperFrame_);
    HudFrame::Draw(lowerFrame_);
}

// テキストを描画する。
void RailBranchHud::DrawText(const StageRail& stageRail, float distance)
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
