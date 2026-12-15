#include "RailBranchHud.h"

#include "App/Game/Stage/StageRail.h"
#include "App/Game/UI/HudFrame.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/FontManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>

namespace {
const std::string kRailBranchUpperText = "海上ルート";
const std::string kRailBranchLowerText = "海底ルート";
const std::string kRailBranchSelectionStatus = "機体を上下に動かしてルートを選択";
const std::string kRailBranchUnderwaterStatus = "海底ルート ― この先で海上ルートに合流";
const std::string kRailBranchMergeStatus = "海上ルートに合流しました";
const std::string kSurfaceConfirmed = "海上ルートに決定";
const std::string kSeafloorConfirmed = "海底ルートに決定";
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
constexpr Vector4 kDividerColor { 0.78f, 0.95f, 1.0f, 0.95f };
constexpr Vector4 kSelectionBorderColor { 0.63f, 0.91f, 1.0f, 0.76f };
constexpr float kDividerThickness = 5.0f;
constexpr float kDividerSegmentWidth = kScreenWidth * 0.43f;
constexpr float kSelectionBorderThickness = 4.0f;
constexpr float kConfirmationDuration = 0.86f;
constexpr float kArrowCycleSeconds = 0.92f;
constexpr float kSelectedArrowSize = 84.0f;
constexpr float kIdleArrowSize = 64.0f;
constexpr float kArrowGap = 10.0f;
constexpr float kPulseExtraWidth = 84.0f;

std::unique_ptr<Sprite> CreateFeatherArrow(bool pointsDown)
{
    auto arrow = std::make_unique<Sprite>();
    arrow->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/HudRouteFeather.png");
    arrow->SetAnchorPoint(kCenteredAnchor);
    arrow->SetIsFlipY(pointsDown);
    return arrow;
}

float PulseExpansion(float remaining)
{
    return 1.0f - remaining * remaining * remaining;
}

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
    fontManager->EnsureGlyphs(fontHandle, kSurfaceConfirmed);
    fontManager->EnsureGlyphs(fontHandle, kSeafloorConfirmed);
}

// レール分岐HUDを初期化する。
void RailBranchHud::Initialize(const std::string& fontPath, bool isEnabled)
{
    selectionOverlay_.clear();
    upperFrame_.clear();
    lowerFrame_.clear();
    confirmationPulse_.clear();
    upperArrow_.reset();
    lowerArrow_.reset();
    wasPreviewVisible_ = false;
    confirmedLowerRoute_ = false;
    confirmationSeconds_ = 0.0f;
    arrowTime_ = 0.0f;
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
    HudFrame::AddHudFramePart(selectionOverlay_, {}, { kScreenWidth, kSelectionBorderThickness }, kSelectionBorderColor);
    HudFrame::AddHudFramePart(selectionOverlay_, { 0.0f, kScreenHeight - kSelectionBorderThickness },
        { kScreenWidth, kSelectionBorderThickness }, kSelectionBorderColor);
    HudFrame::AddHudFramePart(selectionOverlay_, {}, { kSelectionBorderThickness, kScreenHeight }, kSelectionBorderColor);
    HudFrame::AddHudFramePart(selectionOverlay_, { kScreenWidth - kSelectionBorderThickness, 0.0f },
        { kSelectionBorderThickness, kScreenHeight }, kSelectionBorderColor);
    HudFrame::Initialize(upperFrame_, kUpperLabelPosition, kRouteFrameSize, kCenteredAnchor, kSurfaceHighlight);
    HudFrame::Initialize(lowerFrame_, kLowerLabelPosition, kRouteFrameSize, kCenteredAnchor, kSeafloorHighlight);
    for (int side = 0; side < 4; ++side) {
        HudFrame::AddHudFramePart(confirmationPulse_, {}, { 1.0f, 1.0f }, kSurfaceHighlight);
    }
    upperArrow_ = CreateFeatherArrow(false);
    lowerArrow_ = CreateFeatherArrow(true);
    UpdateDirectionArrows(false, 0.0f);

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
    const bool isPreviewVisible = stageRail.IsLowerRoutePreviewVisible(distance);
    if (isPreviewVisible || distance < branchSettings.startDistance || distance >= branchSettings.endDistance) {
        confirmationSeconds_ = 0.0f;
    } else if (wasPreviewVisible_) {
        confirmedLowerRoute_ = stageRail.IsLowerRouteSelected();
        confirmationSeconds_ = kConfirmationDuration;
        SetFrameHighlight(upperFrame_, !confirmedLowerRoute_);
        SetFrameHighlight(lowerFrame_, confirmedLowerRoute_);
        upperText_->SetColor(kSurfaceHighlight);
        lowerText_->SetColor(kSeafloorHighlight);
        upperText_->Update();
        lowerText_->Update();
    } else {
        confirmationSeconds_ = (std::max)(0.0f, confirmationSeconds_ - TimeManager::GetInstance()->GetDeltaTime());
    }
    wasPreviewVisible_ = isPreviewVisible;
    if (isPreviewVisible) {
        arrowTime_ = std::fmod(arrowTime_ + TimeManager::GetInstance()->GetDeltaTime(), kArrowCycleSeconds);
        status = &kRailBranchSelectionStatus;
        UpdateSelection(stageRail, branchSettings, distance, playerRailOffset, camera);
        UpdateDirectionArrows(playerRailOffset.y < branchSettings.selectionOffsetY, 0.0f);
    } else if (confirmationSeconds_ > 0.0f) {
        status = &kSurfaceConfirmed;
        if (confirmedLowerRoute_) { status = &kSeafloorConfirmed; }
        UpdateConfirmationPulse();
        UpdateDirectionArrows(confirmedLowerRoute_, confirmationSeconds_ / kConfirmationDuration);
    } else if (stageRail.IsLowerRouteActive(distance)) {
        status = &kRailBranchUnderwaterStatus;
    } else if (stageRail.IsLowerRouteSelected() &&
        distance < branchSettings.endDistance + 140.0f) {
        status = &kRailBranchMergeStatus;
    }
    float statusSize = 23.0f;
    if (confirmationSeconds_ > 0.0f) { statusSize = 30.0f; }
    statusText_->SetFontSize(statusSize);
    statusText_->SetText(*status);
    float statusY = kScreenHeight * 0.17f;
    if (isPreviewVisible || confirmationSeconds_ > 0.0f) { statusY = kScreenHeight * 0.085f; }
    statusText_->SetPosition({ kScreenWidth * 0.5f, statusY });
    statusText_->Update();
}

void RailBranchHud::UpdateDirectionArrows(bool isLowerSelected, float confirmationStrength)
{
    const float phase = arrowTime_ / kArrowCycleSeconds;
    const float wave = 0.5f - 0.5f * std::cos(phase * 6.2831853f);
    for (bool isLower : { false, true }) {
        const bool selected = isLower == isLowerSelected;
        if (!selected && confirmationStrength > 0.0f) { continue; }

        Sprite& arrow = *(isLower ? lowerArrow_ : upperArrow_);
        Vector2 center = isLower ? kLowerLabelPosition : kUpperLabelPosition;
        Vector4 color = isLower ? kSeafloorHighlight : kSurfaceHighlight;
        const float size = selected ? kSelectedArrowSize : kIdleArrowSize;
        // Keep both arrows in a fixed left margin, clear of the labels and aiming area.
        center.x -= (kRouteFrameSize.x + kSelectedArrowSize) * 0.5f + kArrowGap;
        float lift = selected ? 6.0f * wave : 0.0f;
        color.w = selected ? 1.0f : 0.82f;
        if (confirmationStrength > 0.0f) {
            // Follow the pulse's outer edge instead of crossing its moving border.
            center.x -= 0.5f * kPulseExtraWidth * PulseExpansion(confirmationStrength);
            lift += 9.0f * (1.0f - confirmationStrength);
            color.w = confirmationStrength;
        }
        center.y += isLower ? lift : -lift;
        arrow.SetPosition(center);
        arrow.SetSize({ size, size });
        arrow.SetColor(color);
        arrow.Update();
    }
}

void RailBranchHud::UpdateConfirmationPulse()
{
    Vector2 center = kUpperLabelPosition;
    Vector4 color = kSurfaceHighlight;
    if (confirmedLowerRoute_) {
        center = kLowerLabelPosition;
        color = kSeafloorHighlight;
    }
    const float remaining = confirmationSeconds_ / kConfirmationDuration;
    const float expansion = PulseExpansion(remaining);
    color.w = remaining;
    const Vector2 size{ kRouteFrameSize.x + kPulseExtraWidth * expansion, kRouteFrameSize.y + 42.0f * expansion };
    const Vector2 topLeft{ center.x - size.x * 0.5f, center.y - size.y * 0.5f };
    constexpr float kPulseBorderThickness = 5.0f;
    confirmationPulse_[0]->SetPosition(topLeft);
    confirmationPulse_[1]->SetPosition({ topLeft.x, topLeft.y + size.y - kPulseBorderThickness });
    confirmationPulse_[2]->SetPosition(topLeft);
    confirmationPulse_[3]->SetPosition({ topLeft.x + size.x - kPulseBorderThickness, topLeft.y });
    confirmationPulse_[0]->SetSize({ size.x, kPulseBorderThickness });
    confirmationPulse_[1]->SetSize({ size.x, kPulseBorderThickness });
    confirmationPulse_[2]->SetSize({ kPulseBorderThickness, size.y });
    confirmationPulse_[3]->SetSize({ kPulseBorderThickness, size.y });
    for (const auto& part : confirmationPulse_) {
        part->SetColor(color);
        part->Update();
    }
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
    if (statusText_ == nullptr) { return; }
    if (stageRail.IsLowerRoutePreviewVisible(distance)) {
        HudFrame::Draw(selectionOverlay_);
        upperArrow_->Draw();
        lowerArrow_->Draw();
        HudFrame::Draw(upperFrame_);
        HudFrame::Draw(lowerFrame_);
    } else if (confirmationSeconds_ > 0.0f) {
        if (confirmedLowerRoute_) {
            lowerArrow_->Draw();
            HudFrame::Draw(lowerFrame_);
        } else {
            upperArrow_->Draw();
            HudFrame::Draw(upperFrame_);
        }
        HudFrame::Draw(confirmationPulse_);
    }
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
    } else if (confirmationSeconds_ > 0.0f) {
        if (confirmedLowerRoute_) {
            lowerText_->Draw();
        } else {
            upperText_->Draw();
        }
    }
    statusText_->Draw();
}
