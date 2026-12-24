// ゲーム中HUD・クリア演出UIの設定を SettingsJson/Ui/ から読み込む設定ローダー。
#include "App/Game/Config/UiConfigLoader.h"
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
        ReadFloat(s, "LabelLetterSpacing", dst.scoreHud.labelLetterSpacing);
        ReadFloat(s, "ValueFontSize", dst.scoreHud.valueFontSize, 1.0f);
        ReadFloat(s, "ValueLetterSpacing", dst.scoreHud.valueLetterSpacing);
        ReadFloat(s, "ValueOutlineWidth", dst.scoreHud.valueOutlineWidth, 0.0f);
        ReadFloat(s, "LeadingZeroGapPixels", dst.scoreHud.leadingZeroGapPixels);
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
        ReadVec4(b, "PanelColor", dst.objectiveBanner.panelColor);
        ReadVec2(b, "AccentSize", dst.objectiveBanner.accentSize);
        ReadFloat(b, "ObjectiveOutlineWidth", dst.objectiveBanner.objectiveOutlineWidth, 0.0f);
        ReadVec2(b, "AccentOffset", dst.objectiveBanner.accentOffset);
        ReadVec2(b, "LabelTextOffset", dst.objectiveBanner.labelTextOffset);
        ReadVec2(b, "ObjectiveTextOffset", dst.objectiveBanner.objectiveTextOffset);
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
        ReadFloat(h, "BossNameFontSize", dst.bossHpHud.bossNameFontSize, 1.0f);
        ReadFloat(h, "BossNameLetterSpacing", dst.bossHpHud.bossNameLetterSpacing);
        ReadFloat(h, "PhaseStatusFontSize", dst.bossHpHud.phaseStatusFontSize, 1.0f);
        ReadFloat(h, "PhaseStatusLetterSpacing", dst.bossHpHud.phaseStatusLetterSpacing);
        ReadFloat(h, "HudTextOutlineWidth", dst.bossHpHud.hudTextOutlineWidth, 0.0f);
        ReadFloat(h, "HeaderTextOffsetY", dst.bossHpHud.headerTextOffsetY);
        ReadFloat(h, "FadeFollowRate", dst.bossHpHud.fadeFollowRate, 0.1f);
        ReadFloat(h, "PhaseBreakSpinDecayPerSec", dst.bossHpHud.phaseBreakSpinDecayPerSec, 0.01f);
        ReadFloat(h, "GearBaseSpinRadPerSec", dst.bossHpHud.gearBaseSpinRadPerSec);
        ReadFloat(h, "GearBreakSpinBoostRadPerSec", dst.bossHpHud.gearBreakSpinBoostRadPerSec);
        ReadFloat(h, "TrailFollowRate", dst.bossHpHud.trailFollowRate, 0.1f);
        ReadFloat(h, "PositionFollowRate", dst.bossHpHud.positionFollowRate, 0.1f);
        ReadFloat(h, "GearCenterOffsetX", dst.bossHpHud.gearCenterOffsetX);
        ReadFloat(h, "BorderThickness", dst.bossHpHud.borderThickness, 0.5f);
        ReadFloat(h, "AccentBarWidth", dst.bossHpHud.accentBarWidth, 1.0f);
        ReadFloat(h, "AccentBarHeight", dst.bossHpHud.accentBarHeight, 0.5f);
        ReadFloat(h, "GearFlashScaleBoost", dst.bossHpHud.gearFlashScaleBoost, 0.0f);
        ReadFloat(h, "GearBreakScaleBoost", dst.bossHpHud.gearBreakScaleBoost, 0.0f);
        ReadFloat(h, "TickWidth", dst.bossHpHud.tickWidth, 0.5f);
        ReadFloat(h, "GearFlashWeight", dst.bossHpHud.gearFlashWeight, 0.0f);
        ReadFloat(h, "BottomBorderAlpha", dst.bossHpHud.bottomBorderAlpha, 0.0f);
        ReadFloat(h, "AccentFlashWeight", dst.bossHpHud.accentFlashWeight, 0.0f);
        ReadFloat(h, "GearBackdropAlpha", dst.bossHpHud.gearBackdropAlpha, 0.0f);
        ReadFloat(h, "GaugeFillFlashWeight", dst.bossHpHud.gaugeFillFlashWeight, 0.0f);
        ReadFloat(h, "ShieldTrailAlpha", dst.bossHpHud.shieldTrailAlpha, 0.0f);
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
        ReadFloat(p, "BannerOpenDurationSeconds", dst.bossNamePresentation.bannerOpenDurationSeconds, 0.01f);
        ReadFloat(p, "ImpactShockDurationSeconds", dst.bossNamePresentation.impactShockDurationSeconds, 0.01f);
        ReadFloat(p, "ImpactFlashDecaySeconds", dst.bossNamePresentation.impactFlashDecaySeconds, 0.01f);
        ReadFloat(p, "ImpactShakeFreqX", dst.bossNamePresentation.impactShakeFreqX, 0.0f);
        ReadFloat(p, "ImpactShakeAmpX", dst.bossNamePresentation.impactShakeAmpX, 0.0f);
        ReadFloat(p, "ImpactShakeFreqY", dst.bossNamePresentation.impactShakeFreqY, 0.0f);
        ReadFloat(p, "ImpactShakeAmpY", dst.bossNamePresentation.impactShakeAmpY, 0.0f);
        ReadFloat(p, "ImpactSpinBoostDurationSeconds", dst.bossNamePresentation.impactSpinBoostDurationSeconds, 0.01f);
        ReadFloat(p, "ImpactSpinBoostRadPerSec", dst.bossNamePresentation.impactSpinBoostRadPerSec);
        ReadFloat(p, "CrestGearIdleSpinRadPerSec", dst.bossNamePresentation.crestGearIdleSpinRadPerSec);
        ReadFloat(p, "CrestGearExitSpinRadPerSec", dst.bossNamePresentation.crestGearExitSpinRadPerSec);
        ReadFloat(p, "CyanPulseFreq", dst.bossNamePresentation.cyanPulseFreq, 0.0f);
        ReadFloat(p, "SweepTiltRadians", dst.bossNamePresentation.sweepTiltRadians);
        ReadVec3(p, "SweepTrailRgb", dst.bossNamePresentation.sweepTrailRgb);
        auto& bn = dst.bossNamePresentation;
        ReadFloat(p, "SubTextOutlineWidth", bn.subTextOutlineWidth, 0.0f);
        ReadVec2(p, "SubTextShadowOffset", bn.subTextShadowOffset);
        ReadFloat(p, "MainTextOutlineWidth", bn.mainTextOutlineWidth, 0.0f);
        ReadVec2(p, "MainTextShadowOffset", bn.mainTextShadowOffset);
        ReadFloat(p, "MinMainHalfWidth", bn.minMainHalfWidth, 1.0f);
        ReadFloat(p, "MinTitleHalfWidth", bn.minTitleHalfWidth, 1.0f);
        ReadFloat(p, "ExitCollapseStartRatio", bn.exitCollapseStartRatio, 0.0f);
        ReadFloat(p, "ExitCollapseEndRatio", bn.exitCollapseEndRatio, 0.01f);
        ReadFloat(p, "ExitAlphaEndRatio", bn.exitAlphaEndRatio, 0.01f);
        ReadFloat(p, "ExitShutterCollapseScale", bn.exitShutterCollapseScale, 0.0f);
        ReadFloat(p, "ExitFlashStartRatio", bn.exitFlashStartRatio, 0.0f);
        ReadFloat(p, "BannerShutterMinHeightRatio", bn.bannerShutterMinHeightRatio, 0.0f);
        ReadFloat(p, "BannerShutterOpenHeightRatio", bn.bannerShutterOpenHeightRatio, 0.0f);
        ReadFloat(p, "BannerFadeInDurationSeconds", bn.bannerFadeInDurationSeconds, 0.001f);
        ReadFloat(p, "BannerFadeOutStartRatio", bn.bannerFadeOutStartRatio, 0.0f);
        ReadFloat(p, "GearStartScale", bn.gearStartScale, 0.0f);
        ReadFloat(p, "GearScaleGain", bn.gearScaleGain, 0.0f);
        ReadFloat(p, "GearExitMinScale", bn.gearExitMinScale, 0.0f);
        ReadFloat(p, "GearExitScaleGain", bn.gearExitScaleGain, 0.0f);
        ReadFloat(p, "ExitReverseSpinBaseRatio", bn.exitReverseSpinBaseRatio, 0.0f);
        ReadFloat(p, "ExitReverseSpinAccelRatio", bn.exitReverseSpinAccelRatio, 0.0f);
        ReadFloat(p, "LineRetractEndRatio", bn.lineRetractEndRatio, 0.01f);
        ReadFloat(p, "MainTextExitEndRatio", bn.mainTextExitEndRatio, 0.01f);
        ReadFloat(p, "MainAlphaSlamSpeed", bn.mainAlphaSlamSpeed, 0.01f);
        ReadFloat(p, "Sweep1EarlyEndSeconds", bn.sweep1EarlyEndSeconds, 0.0f);
        ReadFloat(p, "Sweep2DelaySeconds", bn.sweep2DelaySeconds, 0.0f);
        ReadFloat(p, "CyanPulseBase", bn.cyanPulseBase, 0.0f);
        ReadFloat(p, "CyanPulseAmp", bn.cyanPulseAmp, 0.0f);
        ReadFloat(p, "LineInnerGapPadding", bn.lineInnerGapPadding, 0.0f);
        ReadFloat(p, "LineMinOuterSpanPadding", bn.lineMinOuterSpanPadding, 0.0f);
        ReadFloat(p, "MinLineSegmentLength", bn.minLineSegmentLength, 0.0f);
        ReadFloat(p, "GearDistanceBaseRatio", bn.gearDistanceBaseRatio, 0.0f);
        ReadFloat(p, "GearDistanceOpenRatio", bn.gearDistanceOpenRatio, 0.0f);
        ReadFloat(p, "BannerWidthStartRatio", bn.bannerWidthStartRatio, 0.0f);
        ReadFloat(p, "BannerWidthOpenRatio", bn.bannerWidthOpenRatio, 0.0f);
        ReadFloat(p, "BannerWidthExitShrink", bn.bannerWidthExitShrink, 0.0f);
        ReadFloat(p, "OuterWingWidthExitShrink", bn.outerWingWidthExitShrink, 0.0f);
        ReadFloat(p, "OuterWingHeightRatio", bn.outerWingHeightRatio, 0.0f);
        ReadFloat(p, "InnerPanelWidthRatio", bn.innerPanelWidthRatio, 0.0f);
        ReadFloat(p, "InnerPanelHeightRatio", bn.innerPanelHeightRatio, 0.0f);
        ReadFloat(p, "InnerPanelRgbDarken", bn.innerPanelRgbDarken, 0.0f);
        ReadFloat(p, "InnerPanelBlueDarken", bn.innerPanelBlueDarken, 0.0f);
        ReadFloat(p, "InnerPanelAlpha", bn.innerPanelAlpha, 0.0f);
        ReadFloat(p, "CrestBaseScaleRatio", bn.crestBaseScaleRatio, 0.0f);
        ReadFloat(p, "CrestOpenScaleRatio", bn.crestOpenScaleRatio, 0.0f);
        ReadFloat(p, "CrestExitShrinkRatio", bn.crestExitShrinkRatio, 0.0f);
        ReadFloat(p, "CrestPulseAlpha", bn.crestPulseAlpha, 0.0f);
        ReadFloat(p, "CrestImpactAlpha", bn.crestImpactAlpha, 0.0f);
        ReadFloat(p, "SlashBannerMarginX", bn.slashBannerMarginX);
        ReadFloat(p, "SlashHeightRatio", bn.slashHeightRatio, 0.0f);
        ReadFloat(p, "SlashAlpha", bn.slashAlpha, 0.0f);
        ReadFloat(p, "SlashWidth", bn.slashWidth, 0.5f);
        ReadFloat(p, "SlashTiltRadians", bn.slashTiltRadians);
        ReadFloat(p, "GoldBorderWidthRatio", bn.goldBorderWidthRatio, 0.0f);
        ReadFloat(p, "GoldBorderBaseAlpha", bn.goldBorderBaseAlpha, 0.0f);
        ReadFloat(p, "GoldBorderImpactAlpha", bn.goldBorderImpactAlpha, 0.0f);
        ReadFloat(p, "AccentLineWidthRatio", bn.accentLineWidthRatio, 0.0f);
        ReadFloat(p, "AccentPulseAlpha", bn.accentPulseAlpha, 0.0f);
        ReadFloat(p, "AccentImpactAlpha", bn.accentImpactAlpha, 0.0f);
        ReadFloat(p, "AccentLineInsetY", bn.accentLineInsetY);
        ReadFloat(p, "CornerBracketLength", bn.cornerBracketLength, 0.0f);
        ReadFloat(p, "CornerBracketThickness", bn.cornerBracketThickness, 0.5f);
        ReadFloat(p, "CornerBracketAlpha", bn.cornerBracketAlpha, 0.0f);
        ReadFloat(p, "SubLineLengthRatio", bn.subLineLengthRatio, 0.0f);
        ReadFloat(p, "SubLineGapY", bn.subLineGapY);
        ReadFloat(p, "SubLineAlpha", bn.subLineAlpha, 0.0f);
        ReadFloat(p, "DecorSubLineThickness", bn.decorSubLineThickness, 0.5f);
        ReadFloat(p, "GlowLinePulseAlpha", bn.glowLinePulseAlpha, 0.0f);
        ReadFloat(p, "GlowLineImpactAlpha", bn.glowLineImpactAlpha, 0.0f);
        ReadFloat(p, "GlowLineThicknessMultiplier", bn.glowLineThicknessMultiplier, 0.1f);
        ReadFloat(p, "GlowLineAlphaScale", bn.glowLineAlphaScale, 0.0f);
        ReadFloat(p, "GearGlowBaseScale", bn.gearGlowBaseScale, 0.0f);
        ReadFloat(p, "GearGlowPulseScale", bn.gearGlowPulseScale, 0.0f);
        ReadFloat(p, "GearGlowImpactScale", bn.gearGlowImpactScale, 0.0f);
        ReadFloat(p, "GearGlowPulseAlpha", bn.gearGlowPulseAlpha, 0.0f);
        ReadFloat(p, "GearGlowImpactAlpha", bn.gearGlowImpactAlpha, 0.0f);
        ReadFloat(p, "GearDiamondBackdropScale", bn.gearDiamondBackdropScale, 0.0f);
        ReadFloat(p, "GearBackdropAlpha", bn.gearBackdropAlpha, 0.0f);
        ReadFloat(p, "SubGearOffsetYRatio", bn.subGearOffsetYRatio);
        ReadFloat(p, "SubGearImpactColorBoost", bn.subGearImpactColorBoost, 0.0f);
        ReadFloat(p, "SubGearSpinRatio", bn.subGearSpinRatio);
        ReadFloat(p, "MainGearImpactColorBoost", bn.mainGearImpactColorBoost, 0.0f);
        ReadFloat(p, "SubTextSlideOffsetY", bn.subTextSlideOffsetY);
        ReadFloat(p, "TitleDiamondGapX", bn.titleDiamondGapX);
        ReadFloat(p, "TitleLineMaxLength", bn.titleLineMaxLength, 0.0f);
        ReadFloat(p, "TitleDiamondAlphaScale", bn.titleDiamondAlphaScale, 0.0f);
        ReadFloat(p, "TitleLineDiamondGapX", bn.titleLineDiamondGapX);
        ReadFloat(p, "TitleLineThickness", bn.titleLineThickness, 0.5f);
        ReadFloat(p, "TitleLineAlphaScale", bn.titleLineAlphaScale, 0.0f);
        ReadFloat(p, "ShockBaseWidthRatio", bn.shockBaseWidthRatio, 0.0f);
        ReadFloat(p, "ShockExpandScreenRatio", bn.shockExpandScreenRatio, 0.0f);
        ReadFloat(p, "ShockMaxExtraHeight", bn.shockMaxExtraHeight, 0.0f);
        ReadFloat(p, "ShockAlpha", bn.shockAlpha, 0.0f);
        ReadFloat(p, "SweepHalfTravelPadding", bn.sweepHalfTravelPadding);
        ReadFloat(p, "Sweep1Width", bn.sweep1Width, 1.0f);
        ReadFloat(p, "Sweep1HeightFontRatio", bn.sweep1HeightFontRatio, 0.1f);
        ReadFloat(p, "Sweep1Alpha", bn.sweep1Alpha, 0.0f);
        ReadFloat(p, "SweepCoreWidth", bn.sweepCoreWidth, 1.0f);
        ReadFloat(p, "SweepCoreHeightFontRatio", bn.sweepCoreHeightFontRatio, 0.1f);
        ReadFloat(p, "SweepCoreAlpha", bn.sweepCoreAlpha, 0.0f);
        ReadFloat(p, "SweepTrailWidth", bn.sweepTrailWidth, 1.0f);
        ReadFloat(p, "SweepTrailHeightFontRatio", bn.sweepTrailHeightFontRatio, 0.1f);
        ReadFloat(p, "SweepTrailAlpha", bn.sweepTrailAlpha, 0.0f);
        ReadFloat(p, "ExitFlashWidthStartRatio", bn.exitFlashWidthStartRatio, 0.0f);
        ReadFloat(p, "ExitFlashWidthShrinkRatio", bn.exitFlashWidthShrinkRatio, 0.0f);
        ReadFloat(p, "ExitFlashShrinkStartRatio", bn.exitFlashShrinkStartRatio, 0.0f);
        ReadFloat(p, "ExitFlashExtraHeight", bn.exitFlashExtraHeight, 0.0f);
        ReadFloat(p, "ExitFlashRedBase", bn.exitFlashRedBase, 0.0f);
        ReadFloat(p, "ExitFlashRedBoost", bn.exitFlashRedBoost, 0.0f);
        ReadFloat(p, "ExitFlashGreen", bn.exitFlashGreen, 0.0f);
        ReadFloat(p, "ExitFlashAlpha", bn.exitFlashAlpha, 0.0f);
        ReadFloat(p, "TextSweepFlashWeight", bn.textSweepFlashWeight, 0.0f);
        ReadFloat(p, "TextExitFlashWeight", bn.textExitFlashWeight, 0.0f);
        ReadFloat(p, "SubtitleAlphaScale", bn.subtitleAlphaScale, 0.0f);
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
        ReadFloat(r, "UnselectedFrameOpacity", dst.railBranchHud.unselectedFrameOpacity, 0.0f);
        ReadFloat(r, "SelectedFrameOpacity", dst.railBranchHud.selectedFrameOpacity, 0.0f);
        ReadFloat(r, "RouteLabelFontSize", dst.railBranchHud.routeLabelFontSize, 1.0f);
        ReadFloat(r, "StatusDefaultFontSize", dst.railBranchHud.statusDefaultFontSize, 1.0f);
        ReadFloat(r, "StatusConfirmedFontSize", dst.railBranchHud.statusConfirmedFontSize, 1.0f);
        ReadVec4(r, "StatusTextColor", dst.railBranchHud.statusTextColor);
        ReadFloat(r, "MergeStatusExtraDistance", dst.railBranchHud.mergeStatusExtraDistance, 0.0f);
        ReadFloat(r, "StatusIdleYRatio", dst.railBranchHud.statusIdleYRatio, 0.0f);
        ReadFloat(r, "StatusActiveYRatio", dst.railBranchHud.statusActiveYRatio, 0.0f);
        ReadFloat(r, "ArrowWaveLiftPixels", dst.railBranchHud.arrowWaveLiftPixels, 0.0f);
        ReadFloat(r, "ArrowIdleAlpha", dst.railBranchHud.arrowIdleAlpha, 0.0f);
        ReadFloat(r, "ArrowConfirmLiftPixels", dst.railBranchHud.arrowConfirmLiftPixels, 0.0f);
        ReadFloat(r, "PulseExtraHeightPixels", dst.railBranchHud.pulseExtraHeightPixels, 0.0f);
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
        ReadFloat(c, "ShieldDeflectFlashDurationSeconds", dst.circuitVisorHud.shieldDeflectFlashDurationSeconds, 0.01f);
        ReadFloat(c, "ShieldBreakFlashDurationSeconds", dst.circuitVisorHud.shieldBreakFlashDurationSeconds, 0.01f);
        ReadFloat(c, "ShieldRecoverFlashDurationSeconds", dst.circuitVisorHud.shieldRecoverFlashDurationSeconds, 0.01f);
        ReadFloat(c, "ShieldGlowFollowRate", dst.circuitVisorHud.shieldGlowFollowRate, 0.1f);
        ReadFloat(c, "ParallaxRailFactorX", dst.circuitVisorHud.parallaxRailFactorX);
        ReadFloat(c, "ParallaxMaxX", dst.circuitVisorHud.parallaxMaxX, 0.0f);
        ReadFloat(c, "ParallaxRailFactorY", dst.circuitVisorHud.parallaxRailFactorY);
        ReadFloat(c, "ParallaxMaxY", dst.circuitVisorHud.parallaxMaxY, 0.0f);
        ReadFloat(c, "ParallaxFollowRate", dst.circuitVisorHud.parallaxFollowRate, 0.1f);
        ReadVec3(c, "ShieldIceBlue", dst.circuitVisorHud.shieldIceBlue);
        ReadVec3(c, "ShieldFlashWhite", dst.circuitVisorHud.shieldFlashWhite);
        ReadFloat(c, "BaseVisorAlpha", dst.circuitVisorHud.baseVisorAlpha, 0.0f);
        ReadFloat(c, "BreathAlphaAmp", dst.circuitVisorHud.breathAlphaAmp, 0.0f);
        ReadFloat(c, "BreathFreq", dst.circuitVisorHud.breathFreq, 0.0f);
        ReadFloat(c, "OverheatPulseFreq", dst.circuitVisorHud.overheatPulseFreq, 0.0f);
        ReadFloat(c, "MinVisorAlpha", dst.circuitVisorHud.minVisorAlpha, 0.0f);
        ReadFloat(c, "MaxVisorAlpha", dst.circuitVisorHud.maxVisorAlpha, 0.0f);
        ReadFloat(c, "ImpactJitterFreqX", dst.circuitVisorHud.impactJitterFreqX, 0.0f);
        ReadFloat(c, "ImpactJitterAmpX", dst.circuitVisorHud.impactJitterAmpX, 0.0f);
        ReadFloat(c, "ImpactJitterFreqY", dst.circuitVisorHud.impactJitterFreqY, 0.0f);
        ReadFloat(c, "ImpactJitterAmpY", dst.circuitVisorHud.impactJitterAmpY, 0.0f);
        ReadFloat(c, "ShieldGlowExpandPixels", dst.circuitVisorHud.shieldGlowExpandPixels, 0.0f);
        ReadFloat(c, "ShieldDeflectExpandPixels", dst.circuitVisorHud.shieldDeflectExpandPixels, 0.0f);
        ReadFloat(c, "ShieldBreakExpandPixels", dst.circuitVisorHud.shieldBreakExpandPixels, 0.0f);
        ReadFloat(c, "DamageExpandPixels", dst.circuitVisorHud.damageExpandPixels, 0.0f);
        ReadFloat(c, "NodeStreamWaveFreq", dst.circuitVisorHud.nodeStreamWaveFreq, 0.0f);
        ReadFloat(c, "LockedNodeBaseScale", dst.circuitVisorHud.lockedNodeBaseScale, 0.1f);
        ReadFloat(c, "LockedNodePulseAmp", dst.circuitVisorHud.lockedNodePulseAmp, 0.0f);
        ReadFloat(c, "LockedNodePulseFreq", dst.circuitVisorHud.lockedNodePulseFreq, 0.0f);
        auto& cv = dst.circuitVisorHud;
        ReadFloat(c, "InitialWingAlpha", cv.initialWingAlpha, 0.0f);
        ReadFloat(c, "InitialNodeAlpha", cv.initialNodeAlpha, 0.0f);
        ReadFloat(c, "HeatBlendStartRatio", cv.heatBlendStartRatio, 0.0f);
        ReadFloat(c, "HeatBlendSpan", cv.heatBlendSpan, 0.01f);
        ReadFloat(c, "ShieldDangerThresholdRatio", cv.shieldDangerThresholdRatio, 0.01f);
        ReadFloat(c, "ShieldCriticalBlinkFreq", cv.shieldCriticalBlinkFreq, 0.0f);
        ReadFloat(c, "ShieldBreakBlinkFreq", cv.shieldBreakBlinkFreq, 0.0f);
        ReadFloat(c, "ShieldDangerColorBlend", cv.shieldDangerColorBlend, 0.0f);
        ReadFloat(c, "ShieldActiveColorBlend", cv.shieldActiveColorBlend, 0.0f);
        ReadFloat(c, "ShieldDeflectColorBlend", cv.shieldDeflectColorBlend, 0.0f);
        ReadFloat(c, "ShieldRecoverColorBlend", cv.shieldRecoverColorBlend, 0.0f);
        ReadFloat(c, "ShieldBreakColorBase", cv.shieldBreakColorBase, 0.0f);
        ReadFloat(c, "ShieldBreakColorBlinkAmp", cv.shieldBreakColorBlinkAmp, 0.0f);
        ReadFloat(c, "DamageColorBlend", cv.damageColorBlend, 0.0f);
        ReadFloat(c, "BrokenDimAlphaDelta", cv.brokenDimAlphaDelta);
        ReadFloat(c, "HeatAlphaBoost", cv.heatAlphaBoost);
        ReadFloat(c, "OverheatAlphaBoost", cv.overheatAlphaBoost);
        ReadFloat(c, "ShieldGlowAlphaBoost", cv.shieldGlowAlphaBoost);
        ReadFloat(c, "ShieldCriticalAlphaBoost", cv.shieldCriticalAlphaBoost);
        ReadFloat(c, "ShieldDeflectAlphaBoost", cv.shieldDeflectAlphaBoost);
        ReadFloat(c, "ShieldBreakAlphaBoost", cv.shieldBreakAlphaBoost);
        ReadFloat(c, "ShieldBreakAlphaBase", cv.shieldBreakAlphaBase, 0.0f);
        ReadFloat(c, "ShieldBreakAlphaBlinkAmp", cv.shieldBreakAlphaBlinkAmp, 0.0f);
        ReadFloat(c, "ShieldRecoverAlphaBoost", cv.shieldRecoverAlphaBoost);
        ReadFloat(c, "DamageAlphaBoost", cv.damageAlphaBoost);
        ReadFloat(c, "BreakJitterRatio", cv.breakJitterRatio, 0.0f);
        ReadFloat(c, "NodeStreamSlotPhaseStep", cv.nodeStreamSlotPhaseStep);
        ReadFloat(c, "NodeAlphaBaseRatio", cv.nodeAlphaBaseRatio, 0.0f);
        ReadFloat(c, "NodeAlphaWaveRatio", cv.nodeAlphaWaveRatio, 0.0f);
        ReadFloat(c, "NodeScaleBase", cv.nodeScaleBase, 0.05f);
        ReadFloat(c, "NodeScaleWaveAmp", cv.nodeScaleWaveAmp, 0.0f);
        ReadFloat(c, "NodeScaleShieldBoost", cv.nodeScaleShieldBoost, 0.0f);
        ReadFloat(c, "NodeScaleDeflectBoost", cv.nodeScaleDeflectBoost, 0.0f);
        ReadFloat(c, "LockedNodeWhiteBlend", cv.lockedNodeWhiteBlend, 0.0f);
        ReadFloat(c, "LockedNodeAlpha", cv.lockedNodeAlpha, 0.0f);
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
    ReadFloat(root, "AnticipationSeconds", dst.anticipationSeconds, 0.02f);
    ReadFloat(root, "StrikeSeconds", dst.strikeSeconds, 0.005f);
    ReadFloat(root, "FlashHoldSeconds", dst.flashHoldSeconds, 0.0f);
    ReadFloat(root, "FlashFallSeconds", dst.flashFallSeconds, 0.01f);
    ReadFloat(root, "SettleSeconds", dst.settleSeconds, 0.01f);
    ReadFloat(root, "ImpactZoom", dst.impactZoom, 1.0f);
    ReadVec2(root, "FingerUv", dst.fingerUv);
    ReadFloat(root, "AnticipationFadeMaxOpacity", dst.anticipationFadeMaxOpacity, 0.0f);
    ReadVec3(root, "AnticipationFadeRgb", dst.anticipationFadeRgb);
    ReadVec3(root, "ImpactFlashRgb", dst.impactFlashRgb);
    ReadFloat(root, "AnticipationZoomOutAmount", dst.anticipationZoomOutAmount, 0.0f);
    ReadFloat(root, "ResultAngleRadians", dst.resultAngleRadians);
    ReadVec4(root, "ResultInkColor", dst.resultInkColor);
    ReadVec4(root, "ResultAccentColor", dst.resultAccentColor);
    ReadFloat(root, "TitleOffsetY", dst.titleOffsetY);
    ReadFloat(root, "StageOffsetY", dst.stageOffsetY);
    ReadFloat(root, "ScoreOffsetY", dst.scoreOffsetY);
    ReadFloat(root, "DefeatedOffsetY", dst.defeatedOffsetY);
    ReadFloat(root, "TitleBandHeight", dst.titleBandHeight, 1.0f);
    ReadFloat(root, "StageBandHeight", dst.stageBandHeight, 1.0f);
    ReadFloat(root, "ScoreBandHeight", dst.scoreBandHeight, 1.0f);
    ReadFloat(root, "DefeatedBandHeight", dst.defeatedBandHeight, 1.0f);
    ReadFloat(root, "ReturnBandHeight", dst.returnBandHeight, 1.0f);
    ReadFloat(root, "TitleFontSize", dst.titleFontSize, 1.0f);
    ReadFloat(root, "StageFontSize", dst.stageFontSize, 1.0f);
    ReadFloat(root, "ScoreLabelFontSize", dst.scoreLabelFontSize, 1.0f);
    ReadFloat(root, "ScoreValueFontSize", dst.scoreValueFontSize, 1.0f);
    ReadFloat(root, "DefeatedLabelFontSize", dst.defeatedLabelFontSize, 1.0f);
    ReadFloat(root, "DefeatedValueFontSize", dst.defeatedValueFontSize, 1.0f);
    ReadFloat(root, "ReturnFontSize", dst.returnFontSize, 1.0f);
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
        ReadVec2(l, "TipPanelPosition", dst.loadingScene.tipPanelPosition);
        ReadVec2(l, "TipPanelSize", dst.loadingScene.tipPanelSize);
        ReadVec4(l, "TipPanelColor", dst.loadingScene.tipPanelColor);
        ReadVec2(l, "TipAccentPosition", dst.loadingScene.tipAccentPosition);
        ReadVec2(l, "TipAccentSize", dst.loadingScene.tipAccentSize);
        ReadVec4(l, "TipAccentColor", dst.loadingScene.tipAccentColor);
        ReadFloat(l, "ProgressTextOffsetY", dst.loadingScene.progressTextOffsetY);
        ReadFloat(l, "ProgressFontSize", dst.loadingScene.progressFontSize, 1.0f);
        ReadFloat(l, "ProgressLetterSpacing", dst.loadingScene.progressLetterSpacing);
        ReadVec4(l, "ProgressTextColor", dst.loadingScene.progressTextColor);
        ReadFloat(l, "LoadingTextOffsetY", dst.loadingScene.loadingTextOffsetY);
        ReadFloat(l, "LoadingTextFontSize", dst.loadingScene.loadingTextFontSize, 1.0f);
        ReadFloat(l, "LoadingTextLetterSpacing", dst.loadingScene.loadingTextLetterSpacing);
        ReadVec4(l, "LoadingTextColor", dst.loadingScene.loadingTextColor);
        ReadFloat(l, "TipTextFontSize", dst.loadingScene.tipTextFontSize, 1.0f);
        ReadVec4(l, "TipTextColor", dst.loadingScene.tipTextColor);
        ReadFloat(l, "LeadingPulseSpeed", dst.loadingScene.leadingPulseSpeed, 0.0f);
        ReadFloat(l, "LeadingPulseRadiusOffset", dst.loadingScene.leadingPulseRadiusOffset);
        ReadFloat(l, "FeatherBaseScale", dst.loadingScene.featherBaseScale, 0.1f);
        ReadFloat(l, "FeatherLitScaleGain", dst.loadingScene.featherLitScaleGain);
        ReadFloat(l, "FeatherPulseScaleGain", dst.loadingScene.featherPulseScaleGain);
        ReadVec4(l, "FeatherUnlitColor", dst.loadingScene.featherUnlitColor);
        ReadVec4(l, "FeatherLitColor", dst.loadingScene.featherLitColor);
        ReadFloat(l, "FeatherPulseRedShift", dst.loadingScene.featherPulseRedShift);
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
        ReadVec2(g, "SlashAccentSize", dst.gameOverScene.slashAccentSize);
        ReadFloat(g, "SlashAccentRotation", dst.gameOverScene.slashAccentRotation);
        ReadVec2(g, "PanelFramePosition", dst.gameOverScene.panelFramePosition);
        ReadVec2(g, "PanelFrameSize", dst.gameOverScene.panelFrameSize);
        ReadVec2(g, "TitleAccentPosition", dst.gameOverScene.titleAccentPosition);
        ReadVec2(g, "TitleAccentSize", dst.gameOverScene.titleAccentSize);
        ReadVec4(g, "FeatherColor", dst.gameOverScene.featherColor);
        ReadVec2(g, "SelectedFeatherSize", dst.gameOverScene.selectedFeatherSize);
        ReadVec4(g, "SelectedFeatherColor", dst.gameOverScene.selectedFeatherColor);
        ReadFloat(g, "TitlePosY", dst.gameOverScene.titlePosY);
        ReadFloat(g, "TitleFontSize", dst.gameOverScene.titleFontSize, 1.0f);
        ReadIntMin(g, "ScoreDigitWidth", dst.gameOverScene.scoreDigitWidth, 1);
        ReadFloat(g, "StatLabelX", dst.gameOverScene.statLabelX);
        ReadFloat(g, "StatValueX", dst.gameOverScene.statValueX);
        ReadFloat(g, "ScoreRowY", dst.gameOverScene.scoreRowY);
        ReadFloat(g, "ProgressRowY", dst.gameOverScene.progressRowY);
        ReadFloat(g, "StatLabelFontSize", dst.gameOverScene.statLabelFontSize, 1.0f);
        ReadFloat(g, "StatValueFontSize", dst.gameOverScene.statValueFontSize, 1.0f);
        ReadFloat(g, "OptionFontSize", dst.gameOverScene.optionFontSize, 1.0f);
        ReadFloat(g, "GuidePosY", dst.gameOverScene.guidePosY);
        ReadFloat(g, "GuideFontSize", dst.gameOverScene.guideFontSize, 1.0f);
        ReadFloat(g, "SelectedFeatherFloatAmplitude", dst.gameOverScene.selectedFeatherFloatAmplitude, 0.0f);
        ReadFloat(g, "SelectedFeatherFloatSpeed", dst.gameOverScene.selectedFeatherFloatSpeed, 0.0f);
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
