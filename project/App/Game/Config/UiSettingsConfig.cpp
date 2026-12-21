// ゲーム中HUD・クリア演出UIの設定を SettingsJson/Ui/ から読み込む設定ローダー。
#include "App/Game/Config/UiSettingsConfig.h"
#include "App/Game/Config/JsonReadHelper.h"

namespace {
using namespace JsonReadHelper;
constexpr const char* kHudLayoutPath = "resources/SettingsJson/Ui/HudLayout.json";
constexpr const char* kClearResultPath = "resources/SettingsJson/Ui/ClearResult.json";
constexpr const char* kSceneUiPath = "resources/SettingsJson/Ui/SceneUi.json";

UiSettingsConfig gUiSettings;
bool gIsUiSettingsLoaded = false;

void LoadHudLayout(UiSettingsConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kHudLayoutPath, root, "UiSettingsConfig")) {
        return;
    }

    if (const auto it = root.find("ScoreHud"); it != root.end() && it->is_object()) {
        const auto& s = *it;
        ReadVec2(s, "FramePosition", dst.scoreHud.framePosition);
        ReadVec2(s, "FrameSize", dst.scoreHud.frameSize);
        ReadVec2(s, "LabelPosition", dst.scoreHud.labelPosition);
        ReadVec2(s, "ValueRightPosition", dst.scoreHud.valueRightPosition);
        ReadString(s, "LabelText", dst.scoreHud.labelText);
        ReadFloat(s, "LabelFontSize", dst.scoreHud.labelFontSize, 1.0f);
        ReadFloat(s, "ValueFontSize", dst.scoreHud.valueFontSize, 1.0f);
        ReadIntMin(s, "DisplayDigits", dst.scoreHud.displayDigits, 1);
        ReadVec4(s, "LabelColor", dst.scoreHud.labelColor);
        ReadVec4(s, "LeadingZeroColor", dst.scoreHud.leadingZeroColor);
        ReadVec4(s, "ActiveValueColor", dst.scoreHud.activeValueColor);
    }

    if (const auto it = root.find("StageObjectiveBanner"); it != root.end() && it->is_object()) {
        const auto& b = *it;
        ReadFloat(b, "PanelWidth", dst.objectiveBanner.panelWidth, 1.0f);
        ReadFloat(b, "PanelHeight", dst.objectiveBanner.panelHeight, 1.0f);
        ReadFloat(b, "TextMaxWidth", dst.objectiveBanner.textMaxWidth, 1.0f);
        ReadFloat(b, "HiddenPanelY", dst.objectiveBanner.hiddenPanelY);
        ReadFloat(b, "PanelTravel", dst.objectiveBanner.panelTravel);
        ReadFloat(b, "DelaySeconds", dst.objectiveBanner.delaySeconds, 0.0f);
        ReadFloat(b, "SlideInSeconds", dst.objectiveBanner.slideInSeconds, 0.01f);
        ReadFloat(b, "HoldSeconds", dst.objectiveBanner.holdSeconds, 0.0f);
        ReadFloat(b, "SlideOutSeconds", dst.objectiveBanner.slideOutSeconds, 0.01f);
        ReadString(b, "LabelPrefix", dst.objectiveBanner.labelPrefix);
        ReadFloat(b, "LabelFontSize", dst.objectiveBanner.labelFontSize, 1.0f);
        ReadFloat(b, "ObjectiveFontSize", dst.objectiveBanner.objectiveFontSize, 1.0f);
        ReadVec4(b, "ObjectiveColor", dst.objectiveBanner.objectiveColor);
    }

    if (const auto it = root.find("BossHpHud"); it != root.end() && it->is_object()) {
        const auto& h = *it;
        ReadFloat(h, "PanelWidth", dst.bossHpHud.panelWidth, 1.0f);
        ReadFloat(h, "PanelHeight", dst.bossHpHud.panelHeight, 1.0f);
        ReadFloat(h, "BarWidth", dst.bossHpHud.barWidth, 1.0f);
        ReadFloat(h, "BarHeight", dst.bossHpHud.barHeight, 1.0f);
        ReadFloat(h, "BarOffsetX", dst.bossHpHud.barOffsetX);
        ReadFloat(h, "BarOffsetY", dst.bossHpHud.barOffsetY);
        ReadFloat(h, "GearSize", dst.bossHpHud.gearSize, 1.0f);
        ReadFloat(h, "GearBackdropSize", dst.bossHpHud.gearBackdropSize, 1.0f);
        ReadFloat(h, "DamageFlashDurationSeconds", dst.bossHpHud.damageFlashDurationSeconds, 0.01f);
        ReadFloat(h, "ClampMarginX", dst.bossHpHud.clampMarginX, 0.0f);
        ReadFloat(h, "ClampTopY", dst.bossHpHud.clampTopY, 0.0f);
        ReadFloat(h, "ClampBottomMargin", dst.bossHpHud.clampBottomMargin, 0.0f);
        ReadFloat(h, "ScreenOffsetY", dst.bossHpHud.screenOffsetY);
        ReadString(h, "ShieldStatusLabel", dst.bossHpHud.shieldStatusLabel);
        ReadString(h, "CoreStatusLabel", dst.bossHpHud.coreStatusLabel);
        ReadVec4(h, "ShieldCyan", dst.bossHpHud.shieldCyan);
        ReadVec4(h, "CoreOrange", dst.bossHpHud.coreOrange);
        ReadVec4(h, "CoreLockedOrange", dst.bossHpHud.coreLockedOrange);
        ReadVec4(h, "PanelDark", dst.bossHpHud.panelDark);
        ReadVec4(h, "TrackDark", dst.bossHpHud.trackDark);
        ReadVec4(h, "TickDark", dst.bossHpHud.tickDark);
        ReadVec4(h, "BorderWhite", dst.bossHpHud.borderWhite);
        ReadVec4(h, "NameWhite", dst.bossHpHud.nameWhite);
        ReadVec4(h, "TrailWhite", dst.bossHpHud.trailWhite);
    }

    if (const auto it = root.find("BossNamePresentation"); it != root.end() && it->is_object()) {
        const auto& p = *it;
        ReadFloat(p, "CenterYRatio", dst.bossNamePresentation.centerYRatio, 0.05f);
        ReadFloat(p, "BackdropWidth", dst.bossNamePresentation.backdropWidth, 1.0f);
        ReadFloat(p, "BackdropHeight", dst.bossNamePresentation.backdropHeight, 1.0f);
        ReadFloat(p, "WingExtraWidth", dst.bossNamePresentation.wingExtraWidth, 0.0f);
        ReadFloat(p, "GearSize", dst.bossNamePresentation.gearSize, 1.0f);
        ReadFloat(p, "SubGearSize", dst.bossNamePresentation.subGearSize, 1.0f);
        ReadFloat(p, "CrestGearSize", dst.bossNamePresentation.crestGearSize, 1.0f);
        ReadFloat(p, "GearGlowSize", dst.bossNamePresentation.gearGlowSize, 1.0f);
        ReadFloat(p, "GearOffsetFromLine", dst.bossNamePresentation.gearOffsetFromLine, 0.0f);
        ReadFloat(p, "LineMaxHalfWidth", dst.bossNamePresentation.lineMaxHalfWidth, 10.0f);
        ReadFloat(p, "LineThickness", dst.bossNamePresentation.lineThickness, 0.5f);
        ReadFloat(p, "SubLineThickness", dst.bossNamePresentation.subLineThickness, 0.5f);
        ReadFloat(p, "DiamondSize", dst.bossNamePresentation.diamondSize, 1.0f);
        ReadFloat(p, "TitleOffsetY", dst.bossNamePresentation.titleOffsetY);
        ReadFloat(p, "SubtitleOffsetY", dst.bossNamePresentation.subtitleOffsetY);
        ReadFloat(p, "TitleFontSize", dst.bossNamePresentation.titleFontSize, 1.0f);
        ReadFloat(p, "MainFontSize", dst.bossNamePresentation.mainFontSize, 1.0f);
        ReadFloat(p, "SubtitleFontSize", dst.bossNamePresentation.subtitleFontSize, 1.0f);
        ReadFloat(p, "MainSlamStartScale", dst.bossNamePresentation.mainSlamStartScale, 1.0f);
        ReadFloat(p, "TitleLetterSpacing", dst.bossNamePresentation.titleLetterSpacing);
        ReadFloat(p, "MainLetterSpacing", dst.bossNamePresentation.mainLetterSpacing);
        ReadFloat(p, "SubtitleLetterSpacing", dst.bossNamePresentation.subtitleLetterSpacing);
        ReadFloat(p, "GearInEndSeconds", dst.bossNamePresentation.gearInEndSeconds, 0.01f);
        ReadFloat(p, "LineExpandEndSeconds", dst.bossNamePresentation.lineExpandEndSeconds, 0.02f);
        ReadFloat(p, "NameSlamEndSeconds", dst.bossNamePresentation.nameSlamEndSeconds, 0.03f);
        ReadFloat(p, "SubFadeEndSeconds", dst.bossNamePresentation.subFadeEndSeconds, 0.04f);
        ReadFloat(p, "SweepStartSeconds", dst.bossNamePresentation.sweepStartSeconds, 0.0f);
        ReadFloat(p, "SweepEndSeconds", dst.bossNamePresentation.sweepEndSeconds, 0.05f);
        ReadFloat(p, "HoldEndSeconds", dst.bossNamePresentation.holdEndSeconds, 0.1f);
        ReadFloat(p, "TotalDurationSeconds", dst.bossNamePresentation.totalDurationSeconds, 0.2f);
        ReadFloat(p, "GearFastSpinRadPerSec", dst.bossNamePresentation.gearFastSpinRadPerSec);
        ReadFloat(p, "GearSlowSpinRadPerSec", dst.bossNamePresentation.gearSlowSpinRadPerSec);
        ReadVec4(p, "MainTextColor", dst.bossNamePresentation.mainTextColor);
        ReadVec4(p, "GearColor", dst.bossNamePresentation.gearColor);
        ReadVec4(p, "SubGearColor", dst.bossNamePresentation.subGearColor);
        ReadVec4(p, "GlowCyan", dst.bossNamePresentation.glowCyan);
        ReadVec4(p, "OutlineColor", dst.bossNamePresentation.outlineColor);
        ReadVec4(p, "ShadowColor", dst.bossNamePresentation.shadowColor);
        ReadVec4(p, "BackdropColor", dst.bossNamePresentation.backdropColor);
        ReadVec4(p, "BackdropOuterColor", dst.bossNamePresentation.backdropOuterColor);
        ReadVec4(p, "LineMetalColor", dst.bossNamePresentation.lineMetalColor);
    }

    if (const auto it = root.find("RailBranchHud"); it != root.end() && it->is_object()) {
        const auto& r = *it;
        ReadString(r, "UpperRouteLabel", dst.railBranchHud.upperRouteLabel);
        ReadString(r, "LowerRouteLabel", dst.railBranchHud.lowerRouteLabel);
        ReadString(r, "SelectionStatusText", dst.railBranchHud.selectionStatusText);
        ReadString(r, "UnderwaterStatusText", dst.railBranchHud.underwaterStatusText);
        ReadString(r, "MergeStatusText", dst.railBranchHud.mergeStatusText);
        ReadString(r, "SurfaceConfirmedText", dst.railBranchHud.surfaceConfirmedText);
        ReadString(r, "SeafloorConfirmedText", dst.railBranchHud.seafloorConfirmedText);
        ReadVec2(r, "RouteFrameSize", dst.railBranchHud.routeFrameSize);
        ReadFloat(r, "UpperLabelYRatio", dst.railBranchHud.upperLabelYRatio, 0.0f);
        ReadFloat(r, "LowerLabelYRatio", dst.railBranchHud.lowerLabelYRatio, 0.0f);
        ReadFloat(r, "DividerThickness", dst.railBranchHud.dividerThickness, 0.5f);
        ReadFloat(r, "DividerSegmentWidthRatio", dst.railBranchHud.dividerSegmentWidthRatio, 0.01f);
        ReadFloat(r, "SelectionBorderThickness", dst.railBranchHud.selectionBorderThickness, 0.5f);
        ReadFloat(r, "ConfirmationDurationSeconds", dst.railBranchHud.confirmationDurationSeconds, 0.05f);
        ReadFloat(r, "ArrowCycleSeconds", dst.railBranchHud.arrowCycleSeconds, 0.05f);
        ReadFloat(r, "SelectedArrowSize", dst.railBranchHud.selectedArrowSize, 1.0f);
        ReadFloat(r, "IdleArrowSize", dst.railBranchHud.idleArrowSize, 1.0f);
        ReadFloat(r, "ArrowGap", dst.railBranchHud.arrowGap, 0.0f);
        ReadFloat(r, "PulseExtraWidth", dst.railBranchHud.pulseExtraWidth, 0.0f);
        ReadVec4(r, "SurfaceTint", dst.railBranchHud.surfaceTint);
        ReadVec4(r, "SeafloorTint", dst.railBranchHud.seafloorTint);
        ReadVec4(r, "SurfaceHighlight", dst.railBranchHud.surfaceHighlight);
        ReadVec4(r, "SeafloorHighlight", dst.railBranchHud.seafloorHighlight);
        ReadVec4(r, "InactiveLabelColor", dst.railBranchHud.inactiveLabelColor);
        ReadVec4(r, "DividerColor", dst.railBranchHud.dividerColor);
        ReadVec4(r, "SelectionBorderColor", dst.railBranchHud.selectionBorderColor);
    }

    if (const auto it = root.find("CircuitVisorHud"); it != root.end() && it->is_object()) {
        const auto& c = *it;
        ReadFloat(c, "TextureWidth", dst.circuitVisorHud.textureWidth, 1.0f);
        ReadFloat(c, "WingDrawWidth", dst.circuitVisorHud.wingDrawWidth, 1.0f);
        ReadFloat(c, "WingEdgeInset", dst.circuitVisorHud.wingEdgeInset);
        ReadFloat(c, "NodeBaseSize", dst.circuitVisorHud.nodeBaseSize, 1.0f);
        ReadFloat(c, "DamageFlashDurationSeconds", dst.circuitVisorHud.damageFlashDurationSeconds, 0.01f);
        ReadVec3(c, "NormalCyan", dst.circuitVisorHud.normalCyan);
        ReadVec3(c, "ShieldWhiteCyan", dst.circuitVisorHud.shieldWhiteCyan);
        ReadVec3(c, "OverheatOrange", dst.circuitVisorHud.overheatOrange);
        ReadVec3(c, "DamageRed", dst.circuitVisorHud.damageRed);
        ReadVec3(c, "HomingLockColor", dst.circuitVisorHud.homingLockColor);
    }
}

void LoadClearResult(ClearResultSettingsConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kClearResultPath, root, "UiSettingsConfig")) {
        return;
    }
    ReadFloat(root, "CameraMoveSeconds", dst.cameraMoveSeconds, 0.05f);
    ReadFloat(root, "PresentationFov", dst.presentationFov, 0.1f);
    ReadFloat(root, "MinimumFlightSpeedUnitsPerSecond", dst.minimumFlightSpeedUnitsPerSecond, 0.1f);
    ReadFloat(root, "TitleRevealSeconds", dst.titleRevealSeconds, 0.0f);
    ReadFloat(root, "ScoreRevealSeconds", dst.scoreRevealSeconds, 0.0f);
    ReadFloat(root, "DefeatedRevealSeconds", dst.defeatedRevealSeconds, 0.0f);
    ReadFloat(root, "ContinueRevealSeconds", dst.continueRevealSeconds, 0.0f);
    ReadFloat(root, "ExitFadeSeconds", dst.exitFadeSeconds, 0.05f);
    ReadVec2(root, "ResultPosition", dst.resultPosition);
    ReadVec2(root, "ResultSize", dst.resultSize);
    ReadVec4(root, "ResultWhite", dst.resultWhite);
    ReadVec4(root, "FadeColor", dst.fadeColor);
    ReadString(root, "TitleText", dst.titleText);
    ReadString(root, "ScoreLabel", dst.scoreLabel);
    ReadString(root, "DefeatedLabel", dst.defeatedLabel);
    ReadString(root, "ReturnPromptKeyboard", dst.returnPromptKeyboard);
    ReadString(root, "ReturnPromptGamepad", dst.returnPromptGamepad);
}

void LoadSceneUi(UiSettingsConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kSceneUiPath, root, "UiSettingsConfig")) {
        return;
    }

    if (const auto it = root.find("LoadingScene"); it != root.end() && it->is_object()) {
        const auto& l = *it;
        ReadVec2(l, "RingCenter", dst.loadingScene.ringCenter);
        ReadFloat(l, "RingBaseRadius", dst.loadingScene.ringBaseRadius, 1.0f);
        ReadFloat(l, "RingLitExpand", dst.loadingScene.ringLitExpand);
        ReadFloat(l, "FeatherBaseWidth", dst.loadingScene.featherBaseWidth, 1.0f);
        ReadFloat(l, "FeatherBaseHeight", dst.loadingScene.featherBaseHeight, 1.0f);
        ReadFloat(l, "ProgressPerSecond", dst.loadingScene.progressPerSecond, 0.05f);
        ReadFloat(l, "MaxPresentationDeltaSeconds", dst.loadingScene.maxPresentationDeltaSeconds, 0.005f);
        ReadFloat(l, "AssetProgressEnd", dst.loadingScene.assetProgressEnd, 0.1f);
        ReadFloat(l, "DlaaProgressEnd", dst.loadingScene.dlaaProgressEnd, 0.1f);
        ReadFloat(l, "EntryProgressEnd", dst.loadingScene.entryProgressEnd, 0.1f);
        ReadString(l, "LoadingText", dst.loadingScene.loadingText);
        ReadString(l, "TrainingBootText", dst.loadingScene.trainingBootText);
        ReadString(l, "DeployReadyText", dst.loadingScene.deployReadyText);
        if (const auto tipsIt = l.find("Tips"); tipsIt != l.end() && tipsIt->is_array()) {
            std::vector<std::string> parsedTips;
            for (const auto& entry : *tipsIt) {
                if (entry.is_string() && !entry.get<std::string>().empty()) {
                    parsedTips.push_back(entry.get<std::string>());
                }
            }
            if (!parsedTips.empty()) {
                dst.loadingScene.tips = std::move(parsedTips);
            }
        }
    }

    if (const auto it = root.find("GameOverScene"); it != root.end() && it->is_object()) {
        const auto& g = *it;
        ReadVec4(g, "BackdropColor", dst.gameOverScene.backdropColor);
        ReadVec4(g, "SlashAccentColor", dst.gameOverScene.slashAccentColor);
        ReadVec4(g, "CleanWhite", dst.gameOverScene.cleanWhite);
        ReadVec4(g, "DimWhite", dst.gameOverScene.dimWhite);
        ReadVec4(g, "SelectedDark", dst.gameOverScene.selectedDark);
        ReadFloat(g, "RetryOptionY", dst.gameOverScene.retryOptionY);
        ReadFloat(g, "TitleOptionY", dst.gameOverScene.titleOptionY);
        ReadString(g, "TitleText", dst.gameOverScene.titleText);
        ReadString(g, "ScoreLabel", dst.gameOverScene.scoreLabel);
        ReadString(g, "ProgressLabel", dst.gameOverScene.progressLabel);
        ReadString(g, "RetryOptionText", dst.gameOverScene.retryOptionText);
        ReadString(g, "TitleOptionText", dst.gameOverScene.titleOptionText);
        ReadString(g, "GuideKeyboard", dst.gameOverScene.guideKeyboard);
        ReadString(g, "GuideGamepad", dst.gameOverScene.guideGamepad);
    }
}
} // namespace

const UiSettingsConfig& GetUiSettingsConfig()
{
    if (!gIsUiSettingsLoaded) {
        ReloadUiSettingsConfig();
    }
    return gUiSettings;
}

void ReloadUiSettingsConfig()
{
    UiSettingsConfig loaded {};
    LoadHudLayout(loaded);
    LoadClearResult(loaded.clearResult);
    LoadSceneUi(loaded);
    gUiSettings = std::move(loaded);
    gIsUiSettingsLoaded = true;
}
