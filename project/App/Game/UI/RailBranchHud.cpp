#include "RailBranchHud.h"

#include "App/Game/Stage/StageRail.h"
#include "App/Game/UI/HudFrame.h"
#include "App/Game/Config/UiSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/FontManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr float kScreenWidth = static_cast<float>(WinApp::kClientWidth);
constexpr float kScreenHeight = static_cast<float>(WinApp::kClientHeight);
constexpr Vector2 kCenteredAnchor { 0.5f, 0.5f };
constexpr float kUnselectedFrameOpacity = 0.44f;
constexpr float kSelectedFrameOpacity = 0.94f;
constexpr float kRouteLabelFontSize = 28.0f;
constexpr float kStatusDefaultFontSize = 23.0f;
constexpr float kStatusConfirmedFontSize = 30.0f;
constexpr Vector4 kStatusTextColor { 0.7f, 0.95f, 1.0f, 1.0f };
constexpr float kMergeStatusExtraDistance = 140.0f;
constexpr float kStatusIdleYRatio = 0.17f;
constexpr float kStatusActiveYRatio = 0.085f;
constexpr float kTwoPi = MathUtility::kTwoPi;
constexpr float kArrowWaveLiftPixels = 6.0f;
constexpr float kArrowIdleAlpha = 0.82f;
constexpr float kArrowConfirmLiftPixels = 9.0f;
constexpr float kPulseExtraHeightPixels = 42.0f;

Vector2 GetUpperLabelPosition(const RailBranchHudSettingsConfig& cfg)
{
    return { kScreenWidth * 0.5f, kScreenHeight * cfg.upperLabelYRatio };
}

Vector2 GetLowerLabelPosition(const RailBranchHudSettingsConfig& cfg)
{
    return { kScreenWidth * 0.5f, kScreenHeight * cfg.lowerLabelYRatio };
}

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
    float opacity = kUnselectedFrameOpacity;
    if (isSelected) { opacity = kSelectedFrameOpacity; }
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
    const auto& cfg = GetUiSettingsConfig().railBranchHud;
    FontManager* fontManager = FontManager::GetInstance();
    const FontHandle fontHandle = fontManager->LoadFont(fontPath);
    fontManager->EnsureGlyphs(fontHandle, cfg.upperRouteLabel);
    fontManager->EnsureGlyphs(fontHandle, cfg.lowerRouteLabel);
    fontManager->EnsureGlyphs(fontHandle, cfg.selectionStatusText);
    fontManager->EnsureGlyphs(fontHandle, cfg.underwaterStatusText);
    fontManager->EnsureGlyphs(fontHandle, cfg.mergeStatusText);
    fontManager->EnsureGlyphs(fontHandle, cfg.surfaceConfirmedText);
    fontManager->EnsureGlyphs(fontHandle, cfg.seafloorConfirmedText);
}

// レール分岐HUDを初期化する。
void RailBranchHud::Initialize(const std::string& fontPath, bool isEnabled)
{
    const auto& cfg = GetUiSettingsConfig().railBranchHud;
    const Vector2 upperLabelPosition = GetUpperLabelPosition(cfg);
    const Vector2 lowerLabelPosition = GetLowerLabelPosition(cfg);
    const float dividerSegmentWidth = kScreenWidth * cfg.dividerSegmentWidthRatio;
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

    HudFrame::AddHudFramePart(selectionOverlay_, {}, { kScreenWidth, kScreenHeight * 0.5f }, cfg.surfaceTint);
    HudFrame::AddHudFramePart(selectionOverlay_, { 0.0f, kScreenHeight * 0.5f },
        { kScreenWidth, kScreenHeight * 0.5f }, cfg.seafloorTint);
    HudFrame::AddHudFramePart(selectionOverlay_, {}, { dividerSegmentWidth, cfg.dividerThickness }, cfg.dividerColor);
    HudFrame::AddHudFramePart(selectionOverlay_, { kScreenWidth - dividerSegmentWidth, 0.0f },
        { dividerSegmentWidth, cfg.dividerThickness }, cfg.dividerColor);
    HudFrame::AddHudFramePart(selectionOverlay_, {}, { kScreenWidth, cfg.selectionBorderThickness }, cfg.selectionBorderColor);
    HudFrame::AddHudFramePart(selectionOverlay_, { 0.0f, kScreenHeight - cfg.selectionBorderThickness },
        { kScreenWidth, cfg.selectionBorderThickness }, cfg.selectionBorderColor);
    HudFrame::AddHudFramePart(selectionOverlay_, {}, { cfg.selectionBorderThickness, kScreenHeight }, cfg.selectionBorderColor);
    HudFrame::AddHudFramePart(selectionOverlay_, { kScreenWidth - cfg.selectionBorderThickness, 0.0f },
        { cfg.selectionBorderThickness, kScreenHeight }, cfg.selectionBorderColor);
    HudFrame::Initialize(upperFrame_, upperLabelPosition, cfg.routeFrameSize, kCenteredAnchor, cfg.surfaceHighlight);
    HudFrame::Initialize(lowerFrame_, lowerLabelPosition, cfg.routeFrameSize, kCenteredAnchor, cfg.seafloorHighlight);
    for (int side = 0; side < 4; ++side) {
        HudFrame::AddHudFramePart(confirmationPulse_, {}, { 1.0f, 1.0f }, cfg.surfaceHighlight);
    }
    upperArrow_ = CreateFeatherArrow(false);
    lowerArrow_ = CreateFeatherArrow(true);
    UpdateDirectionArrows(false, 0.0f);

    upperText_ = std::make_unique<Text>();
    upperText_->Initialize(fontPath);
    upperText_->SetText(cfg.upperRouteLabel);
    upperText_->SetFontSize(kRouteLabelFontSize);
    upperText_->SetAnchorPoint(kCenteredAnchor);
    upperText_->SetPosition(upperLabelPosition);
    upperText_->SetOutlineWidth(2.0f);
    upperText_->Update();
    lowerText_ = std::make_unique<Text>();
    lowerText_->Initialize(fontPath);
    lowerText_->SetText(cfg.lowerRouteLabel);
    lowerText_->SetFontSize(kRouteLabelFontSize);
    lowerText_->SetAnchorPoint(kCenteredAnchor);
    lowerText_->SetPosition(lowerLabelPosition);
    lowerText_->SetOutlineWidth(2.0f);
    lowerText_->Update();
    statusText_ = std::make_unique<Text>();
    statusText_->Initialize(fontPath);
    statusText_->SetFontSize(kStatusDefaultFontSize);
    statusText_->SetAnchorPoint(kCenteredAnchor);
    statusText_->SetColor(kStatusTextColor);
    statusText_->SetOutlineWidth(2.0f);
    // 最長の案内文でバッファを確保し、選択表示時や海底への切替時の新規確保を避ける。
    statusText_->SetText(cfg.underwaterStatusText);
    statusText_->Update();
    statusText_->SetText(cfg.selectionStatusText);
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
    const auto& cfg = GetUiSettingsConfig().railBranchHud;
    static const std::string kEmptyStatus;
    const std::string* status = &kEmptyStatus;
    const bool isPreviewVisible = stageRail.IsLowerRoutePreviewVisible(distance);
    if (isPreviewVisible || distance < branchSettings.startDistance || distance >= branchSettings.endDistance) {
        confirmationSeconds_ = 0.0f;
    } else if (wasPreviewVisible_) {
        confirmedLowerRoute_ = stageRail.IsLowerRouteSelected();
        confirmationSeconds_ = cfg.confirmationDurationSeconds;
        SetFrameHighlight(upperFrame_, !confirmedLowerRoute_);
        SetFrameHighlight(lowerFrame_, confirmedLowerRoute_);
        upperText_->SetColor(cfg.surfaceHighlight);
        lowerText_->SetColor(cfg.seafloorHighlight);
        upperText_->Update();
        lowerText_->Update();
    } else {
        confirmationSeconds_ = (std::max)(0.0f, confirmationSeconds_ - TimeManager::GetInstance()->GetDeltaTime());
    }
    wasPreviewVisible_ = isPreviewVisible;
    if (isPreviewVisible) {
        arrowTime_ = std::fmod(arrowTime_ + TimeManager::GetInstance()->GetDeltaTime(), cfg.arrowCycleSeconds);
        status = &cfg.selectionStatusText;
        UpdateSelection(stageRail, branchSettings, distance, playerRailOffset, camera);
        UpdateDirectionArrows(playerRailOffset.y < branchSettings.selectionOffsetY, 0.0f);
    } else if (confirmationSeconds_ > 0.0f) {
        status = &cfg.surfaceConfirmedText;
        if (confirmedLowerRoute_) { status = &cfg.seafloorConfirmedText; }
        UpdateConfirmationPulse();
        UpdateDirectionArrows(confirmedLowerRoute_, confirmationSeconds_ / cfg.confirmationDurationSeconds);
    } else if (stageRail.IsLowerRouteActive(distance)) {
        status = &cfg.underwaterStatusText;
    } else if (stageRail.IsLowerRouteSelected() &&
        distance < branchSettings.endDistance + kMergeStatusExtraDistance) {
        status = &cfg.mergeStatusText;
    }
    float statusSize = kStatusDefaultFontSize;
    if (confirmationSeconds_ > 0.0f) { statusSize = kStatusConfirmedFontSize; }
    statusText_->SetFontSize(statusSize);
    statusText_->SetText(*status);
    float statusY = kScreenHeight * kStatusIdleYRatio;
    if (isPreviewVisible || confirmationSeconds_ > 0.0f) { statusY = kScreenHeight * kStatusActiveYRatio; }
    statusText_->SetPosition({ kScreenWidth * 0.5f, statusY });
    statusText_->Update();
}

void RailBranchHud::UpdateDirectionArrows(bool isLowerSelected, float confirmationStrength)
{
    const auto& cfg = GetUiSettingsConfig().railBranchHud;
    const Vector2 upperLabelPosition = GetUpperLabelPosition(cfg);
    const Vector2 lowerLabelPosition = GetLowerLabelPosition(cfg);
    const float phase = arrowTime_ / cfg.arrowCycleSeconds;
    const float wave = 0.5f - 0.5f * std::cos(phase * kTwoPi);
    for (bool isLower : { false, true }) {
        const bool selected = isLower == isLowerSelected;
        if (!selected && confirmationStrength > 0.0f) { continue; }

        Sprite& arrow = *(isLower ? lowerArrow_ : upperArrow_);
        Vector2 center = isLower ? lowerLabelPosition : upperLabelPosition;
        Vector4 color = isLower ? cfg.seafloorHighlight : cfg.surfaceHighlight;
        const float size = selected ? cfg.selectedArrowSize : cfg.idleArrowSize;
        // Keep both arrows in a fixed left margin, clear of the labels and aiming area.
        center.x -= (cfg.routeFrameSize.x + cfg.selectedArrowSize) * 0.5f + cfg.arrowGap;
        float lift = selected ? kArrowWaveLiftPixels * wave : 0.0f;
        color.w = selected ? 1.0f : kArrowIdleAlpha;
        if (confirmationStrength > 0.0f) {
            // Follow the pulse's outer edge instead of crossing its moving border.
            center.x -= 0.5f * cfg.pulseExtraWidth * PulseExpansion(confirmationStrength);
            lift += kArrowConfirmLiftPixels * (1.0f - confirmationStrength);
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
    const auto& cfg = GetUiSettingsConfig().railBranchHud;
    Vector2 center = GetUpperLabelPosition(cfg);
    Vector4 color = cfg.surfaceHighlight;
    if (confirmedLowerRoute_) {
        center = GetLowerLabelPosition(cfg);
        color = cfg.seafloorHighlight;
    }
    const float remaining = confirmationSeconds_ / cfg.confirmationDurationSeconds;
    const float expansion = PulseExpansion(remaining);
    color.w = remaining;
    const Vector2 size{ cfg.routeFrameSize.x + cfg.pulseExtraWidth * expansion, cfg.routeFrameSize.y + kPulseExtraHeightPixels * expansion };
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
    const auto& cfg = GetUiSettingsConfig().railBranchHud;
    const Vector2 upperLabelPosition = GetUpperLabelPosition(cfg);
    const Vector2 lowerLabelPosition = GetLowerLabelPosition(cfg);
    const float dividerSegmentWidth = kScreenWidth * cfg.dividerSegmentWidthRatio;
    const StageRailPose pose = stageRail.GetPose(distance);
    // 機体と同じ横位置と奥行きで、分岐に使う高さを画面に投影する。
    const Vector3 threshold = pose.position + pose.right * playerRailOffset.x +
        pose.up * branchSettings.selectionOffsetY + pose.forward * playerRailOffset.z;
    const Vector2 thresholdUi = WinApp::GetInstance()->ClientToUi(camera.WorldToScreen(threshold));
    float dividerY = kScreenHeight * 0.5f;
    if (std::isfinite(thresholdUi.y)) {
        dividerY = std::clamp(thresholdUi.y, upperLabelPosition.y + cfg.routeFrameSize.y,
            lowerLabelPosition.y - cfg.routeFrameSize.y);
    }

    Sprite& upperTint = *selectionOverlay_[0];
    Sprite& lowerTint = *selectionOverlay_[1];
    Sprite& leftDivider = *selectionOverlay_[2];
    Sprite& rightDivider = *selectionOverlay_[3];
    upperTint.SetSize({ kScreenWidth, dividerY });
    lowerTint.SetPosition({ 0.0f, dividerY });
    lowerTint.SetSize({ kScreenWidth, kScreenHeight - dividerY });
    leftDivider.SetPosition({ 0.0f, dividerY - cfg.dividerThickness * 0.5f });
    rightDivider.SetPosition({ kScreenWidth - dividerSegmentWidth, dividerY - cfg.dividerThickness * 0.5f });

    const bool shouldSelectLower = playerRailOffset.y < branchSettings.selectionOffsetY;
    Vector4 surfaceTint = cfg.surfaceTint;
    Vector4 seafloorTint = cfg.seafloorTint;
    Vector4 upperColor = cfg.surfaceHighlight;
    Vector4 lowerColor = cfg.inactiveLabelColor;
    constexpr float kSelectionOpacityBoost = 0.07f;
    if (shouldSelectLower) {
        seafloorTint.w += kSelectionOpacityBoost;
        upperColor = cfg.inactiveLabelColor;
        lowerColor = cfg.seafloorHighlight;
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
