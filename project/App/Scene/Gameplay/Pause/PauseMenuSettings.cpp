#include "App/Scene/Gameplay/Pause/PauseMenuSettings.h"

#include "externals/json.hpp"
#include <array>
#include <cmath>
#include <fstream>
#include <limits>

namespace {
using Json = nlohmann::json;
constexpr float kMinSettingNumber = std::numeric_limits<float>::lowest();
constexpr float kMaxSettingNumber = (std::numeric_limits<float>::max)();

Vector4 ReadColor(const Json& settings, const char* key, const Vector4& fallback)
{
    std::array<float, 4> components {};
    const auto value = settings.find(key);
    if (value == settings.end() || !value->is_array() || value->size() != components.size()) {
        return fallback;
    }
    for (size_t index = 0; index < components.size(); ++index) {
        const auto& component = (*value)[index];
        if (!component.is_number()) {
            return fallback;
        }
        const double number = component.get<double>();
        if (!std::isfinite(number) || number < 0.0 || number > 1.0) {
            return fallback;
        }
        components[index] = static_cast<float>(number);
    }
    return { components[0], components[1], components[2], components[3] };
}

float ReadNumber(const Json& value, float fallback, float minimum, float maximum = kMaxSettingNumber)
{
    if (!value.is_number()) {
        return fallback;
    }
    const double number = value.get<double>();
    if (!std::isfinite(number) || number < minimum || number > maximum) {
        return fallback;
    }
    return static_cast<float>(number);
}

float ReadNumber(const Json& settings, const char* key, float fallback, float minimum,
    float maximum = kMaxSettingNumber)
{
    const auto value = settings.find(key);
    if (value == settings.end()) {
        return fallback;
    }
    return ReadNumber(*value, fallback, minimum, maximum);
}

PauseMenuRowLayout ReadRowLayout(const Json& settings)
{
    PauseMenuRowLayout rows = kDefaultPauseMenuRowLayout;
    const auto centers = settings.find("RowCentersYPixels");
    if (centers != settings.end() && centers->is_array() && centers->size() == rows.rowCentersYPixels.size()) {
        for (size_t index = 0; index < rows.rowCentersYPixels.size(); ++index) {
            rows.rowCentersYPixels[index] = ReadNumber((*centers)[index], rows.rowCentersYPixels[index], 0.0f);
        }
    }

    constexpr float kMinimumRowOffsetPixels = std::numeric_limits<float>::lowest();
    rows.rowOffsetFromSlashPixels = ReadNumber(
        settings, "RowOffsetFromSlashPixels", rows.rowOffsetFromSlashPixels, kMinimumRowOffsetPixels);
    rows.rowWidthPixels = ReadNumber(settings, "RowWidthPixels", rows.rowWidthPixels, 1.0f);
    rows.rowHeightPixels = ReadNumber(settings, "RowHeightPixels", rows.rowHeightPixels, 1.0f);
    rows.detailWidthPixels = ReadNumber(settings, "DetailWidthPixels", rows.detailWidthPixels, 1.0f);
    rows.detailHeightPixels = ReadNumber(settings, "DetailHeightPixels", rows.detailHeightPixels, 1.0f);
    rows.detailRightInsetPixels = ReadNumber(
        settings, "DetailRightInsetPixels", rows.detailRightInsetPixels, 0.0f);
    rows.adjustmentButtonWidthPixels = ReadNumber(
        settings, "AdjustmentButtonWidthPixels", rows.adjustmentButtonWidthPixels, 1.0f);

    // 詳細欄を行の内側に収め、左右のクリック領域が重ならないようにする。
    if (rows.detailWidthPixels + rows.detailRightInsetPixels > rows.rowWidthPixels ||
        rows.detailHeightPixels > rows.rowHeightPixels ||
        rows.adjustmentButtonWidthPixels > rows.detailWidthPixels * 0.5f) {
        return kDefaultPauseMenuRowLayout;
    }
    return rows;
}

Vector2 ReadVector2(const Json& settings, const char* key, const Vector2& fallback, float minimum)
{
    const auto value = settings.find(key);
    if (value == settings.end() || !value->is_array() || value->size() != 2) {
        return fallback;
    }
    return { ReadNumber((*value)[0], fallback.x, minimum), ReadNumber((*value)[1], fallback.y, minimum) };
}

int ReadSegmentCount(const Json& settings, int fallback)
{
    const auto value = settings.find("SegmentCount");
    if (value == settings.end() || !value->is_number_integer()) {
        return fallback;
    }
    const float count = ReadNumber(*value, static_cast<float>(fallback), 1.0f,
        static_cast<float>(PauseMenuGaugeSettings::kMaximumSegmentCount));
    return static_cast<int>(count);
}

void ReadFeather(const Json& settings, PauseMenuFeatherSettings& feather)
{
    feather.startPositionPixels = ReadVector2(settings, "StartPositionPixels", feather.startPositionPixels, kMinSettingNumber);
    feather.velocityPixelsPerSecond = ReadVector2(
        settings, "VelocityPixelsPerSecond", feather.velocityPixelsPerSecond, kMinSettingNumber);
    feather.sizePixels = ReadNumber(settings, "SizePixels", feather.sizePixels, 1.0f);
    feather.baseRotationRadians = ReadNumber(settings, "BaseRotationRadians", feather.baseRotationRadians, kMinSettingNumber);
    feather.spinRadiansPerSecond = ReadNumber(settings, "SpinRadiansPerSecond", feather.spinRadiansPerSecond, kMinSettingNumber);
    constexpr float kMinPositiveDurationSeconds = 0.001f;
    feather.durationSeconds = ReadNumber(settings, "DurationSeconds", feather.durationSeconds, kMinPositiveDurationSeconds);
}

void ReadFeather(const Json& settings, PauseMenuScatterFeatherSettings& feather)
{
    ReadFeather(settings, feather.motion);
    feather.flutterAmplitudePixels = ReadNumber(settings, "FlutterAmplitudePixels", feather.flutterAmplitudePixels, 0.0f);
    feather.flutterRadiansPerSecond = ReadNumber(settings, "FlutterRadiansPerSecond", feather.flutterRadiansPerSecond, 0.0f);
    feather.flutterPhaseRadians = ReadNumber(settings, "FlutterPhaseRadians", feather.flutterPhaseRadians, kMinSettingNumber);
    feather.maximumAlpha = ReadNumber(settings, "MaximumAlpha", feather.maximumAlpha, 0.0f, 1.0f);
}

template<class Feather, size_t kCount>
void ReadFeathers(const Json& settings, const char* key, std::array<Feather, kCount>& feathers)
{
    const auto entries = settings.find(key);
    if (entries == settings.end() || !entries->is_array() || entries->size() != feathers.size()) {
        return;
    }
    for (size_t index = 0; index < feathers.size(); ++index) {
        if ((*entries)[index].is_object()) {
            ReadFeather((*entries)[index], feathers[index]);
        }
    }
}

void ReadStyle(const Json& data, PauseMenuSettings::Style& style)
{
    style.backdropColor = ReadColor(data, "BackdropColor", style.backdropColor);
    style.selectedRowColor = ReadColor(data, "SelectedRowColor", style.selectedRowColor);
    style.wingPanelColor = ReadColor(data, "WingPanelColor", style.wingPanelColor);
    style.diagonalAccentColor = ReadColor(data, "DiagonalAccentColor", style.diagonalAccentColor);
    style.unselectedRowColor = ReadColor(data, "UnselectedRowColor", style.unselectedRowColor);
    style.selectedLabelColor = ReadColor(data, "SelectedLabelColor", style.selectedLabelColor);
    style.unselectedLabelColor = ReadColor(data, "UnselectedLabelColor", style.unselectedLabelColor);
    style.selectedDetailColor = ReadColor(data, "SelectedDetailColor", style.selectedDetailColor);
    style.detailColor = ReadColor(data, "DetailColor", style.detailColor);
    style.selectedDetailTextColor = ReadColor(data, "SelectedDetailTextColor", style.selectedDetailTextColor);
    style.detailTextColor = ReadColor(data, "DetailTextColor", style.detailTextColor);
    style.hintColor = ReadColor(data, "HintColor", style.hintColor);
    style.labelColor = ReadColor(data, "LabelColor", style.labelColor);
    style.dividerColor = ReadColor(data, "DividerColor", style.dividerColor);
    style.adjustmentColor = ReadColor(data, "AdjustmentColor", style.adjustmentColor);
    style.gaugeInactiveColor = ReadColor(data, "GaugeInactiveColor", style.gaugeInactiveColor);
    style.accentColor = ReadColor(data, "AccentColor", style.accentColor);
}

void ReadGauge(const Json& data, PauseMenuGaugeSettings& gauge)
{
    gauge.segmentCount = ReadSegmentCount(data, gauge.segmentCount);
    gauge.segmentSizePixels = ReadVector2(data, "SegmentSizePixels", gauge.segmentSizePixels, 1.0f);
    gauge.segmentSpacingPixels = ReadNumber(data, "SegmentSpacingPixels", gauge.segmentSpacingPixels, 0.0f);
    gauge.leftInsetPixels = ReadNumber(data, "LeftInsetPixels", gauge.leftInsetPixels, 0.0f);
    gauge.labelRightInsetPixels = ReadNumber(data, "LabelRightInsetPixels", gauge.labelRightInsetPixels, 0.0f);
    gauge.segmentRotationRadians = ReadNumber(data, "SegmentRotationRadians", gauge.segmentRotationRadians, kMinSettingNumber);
}

void ReadSelection(const Json& data, PauseMenuSelectionSettings& selection)
{
    selection.featherExtraWidthPixels = ReadNumber(data, "FeatherExtraWidthPixels", selection.featherExtraWidthPixels, 0.0f);
    selection.featherHeightPixels = ReadNumber(data, "FeatherHeightPixels", selection.featherHeightPixels, 1.0f);
    selection.featherCenterOffsetXPixels = ReadNumber(data, "FeatherCenterOffsetXPixels", selection.featherCenterOffsetXPixels, kMinSettingNumber);
    selection.slideStartOffsetXPixels = ReadNumber(data, "SlideStartOffsetXPixels", selection.slideStartOffsetXPixels, kMinSettingNumber);
    selection.strongReactionScale = ReadNumber(data, "StrongReactionScale", selection.strongReactionScale, 0.0f);
    constexpr float kMinPositiveDurationSeconds = 0.001f;
    selection.flashDurationSeconds = ReadNumber(data, "FlashDurationSeconds", selection.flashDurationSeconds, kMinPositiveDurationSeconds);
    selection.flashColor = ReadColor(data, "FlashColor", selection.flashColor);
    selection.burstColor = ReadColor(data, "BurstColor", selection.burstColor);
    selection.burstAirDragRate = ReadNumber(data, "BurstAirDragRate", selection.burstAirDragRate, 0.01f);
    selection.burstStrongSpeedScale = ReadNumber(data, "BurstStrongSpeedScale", selection.burstStrongSpeedScale, 0.0f);
    selection.burstStrongSizeScale = ReadNumber(data, "BurstStrongSizeScale", selection.burstStrongSizeScale, 0.0f);
    selection.burstGravityAcceleration = ReadNumber(data, "BurstGravityAcceleration", selection.burstGravityAcceleration, kMinSettingNumber);
    selection.burstFadeInSeconds = ReadNumber(data, "BurstFadeInSeconds", selection.burstFadeInSeconds, kMinPositiveDurationSeconds);
    selection.burstFadeOutStartRatio = ReadNumber(data, "BurstFadeOutStartRatio", selection.burstFadeOutStartRatio, 0.0f, 0.99f);
    selection.burstFadeOutDurationRatio = ReadNumber(data, "BurstFadeOutDurationRatio", selection.burstFadeOutDurationRatio, kMinPositiveDurationSeconds);
    selection.burstWidthBaseRatio = ReadNumber(data, "BurstWidthBaseRatio", selection.burstWidthBaseRatio, 0.0f);
    selection.burstWidthPopRatio = ReadNumber(data, "BurstWidthPopRatio", selection.burstWidthPopRatio, 0.0f);
    selection.dampingRate = ReadNumber(data, "DampingRate", selection.dampingRate, 0.0f);
    selection.scaleXAmplitude = ReadNumber(data, "ScaleXAmplitude", selection.scaleXAmplitude, 0.0f);
    selection.scaleXFrequency = ReadNumber(data, "ScaleXFrequency", selection.scaleXFrequency, 0.0f);
    selection.scaleYAmplitude = ReadNumber(data, "ScaleYAmplitude", selection.scaleYAmplitude, 0.0f);
    selection.scaleYFrequency = ReadNumber(data, "ScaleYFrequency", selection.scaleYFrequency, 0.0f);
    selection.slideDecayRate = ReadNumber(data, "SlideDecayRate", selection.slideDecayRate, 0.0f);
    selection.tiltAmplitude = ReadNumber(data, "TiltAmplitude", selection.tiltAmplitude, kMinSettingNumber);
    selection.tiltFrequency = ReadNumber(data, "TiltFrequency", selection.tiltFrequency, 0.0f);
    selection.idleFloatAmplitude = ReadNumber(data, "IdleFloatAmplitude", selection.idleFloatAmplitude, 0.0f);
    selection.idleFloatFrequency = ReadNumber(data, "IdleFloatFrequency", selection.idleFloatFrequency, 0.0f);
    selection.idleTiltAmplitude = ReadNumber(data, "IdleTiltAmplitude", selection.idleTiltAmplitude, 0.0f);
    selection.idleTiltFrequency = ReadNumber(data, "IdleTiltFrequency", selection.idleTiltFrequency, 0.0f);
    selection.flashBaseScale = ReadNumber(data, "FlashBaseScale", selection.flashBaseScale, 0.1f);
    selection.flashExpandScale = ReadNumber(data, "FlashExpandScale", selection.flashExpandScale, 0.0f);
    selection.rowSlideFollowRatio = ReadNumber(data, "RowSlideFollowRatio", selection.rowSlideFollowRatio, 0.0f);
    ReadFeathers(data, "BurstFeathers", selection.burstFeathers);
}

void ReadTransition(const Json& data, PauseMenuTransitionSettings& transition)
{
    constexpr float kMinPositiveSettingValue = 0.001f;
    transition.durationSeconds = ReadNumber(data, "DurationSeconds", transition.durationSeconds, kMinPositiveSettingValue);
    transition.coverSeconds = ReadNumber(data, "CoverSeconds", transition.coverSeconds, kMinPositiveSettingValue);
    transition.revealDelayProgress = ReadNumber(data, "RevealDelayProgress", transition.revealDelayProgress, kMinPositiveSettingValue, 1.0f);
    transition.flashEndProgress = ReadNumber(data, "FlashEndProgress", transition.flashEndProgress, 0.0f, 1.0f);
    transition.controlsProgress = ReadNumber(data, "ControlsProgress", transition.controlsProgress, 0.0f, 1.0f);
    transition.fadeColor = ReadColor(data, "FadeColor", transition.fadeColor);
    transition.scatterColor = ReadColor(data, "ScatterColor", transition.scatterColor);
    transition.scatterAirDragRate = ReadNumber(data, "ScatterAirDragRate", transition.scatterAirDragRate, 0.01f);
    transition.scatterGravityAcceleration = ReadNumber(data, "ScatterGravityAcceleration", transition.scatterGravityAcceleration, kMinSettingNumber);
    transition.scatterFadeInSeconds = ReadNumber(data, "ScatterFadeInSeconds", transition.scatterFadeInSeconds, kMinPositiveSettingValue);
    transition.scatterFadeOutStartRatio = ReadNumber(data, "ScatterFadeOutStartRatio", transition.scatterFadeOutStartRatio, 0.0f, 0.99f);
    transition.scatterFadeOutDurationRatio = ReadNumber(data, "ScatterFadeOutDurationRatio", transition.scatterFadeOutDurationRatio, kMinPositiveSettingValue);
    transition.scatterFlutterRotationAmplitude = ReadNumber(data, "ScatterFlutterRotationAmplitude", transition.scatterFlutterRotationAmplitude, 0.0f);
    transition.scatterScalePulseBase = ReadNumber(data, "ScatterScalePulseBase", transition.scatterScalePulseBase, 0.05f);
    transition.scatterScalePulseAmplitude = ReadNumber(data, "ScatterScalePulseAmplitude", transition.scatterScalePulseAmplitude, 0.0f);
    transition.scatterScalePulseFrequencyRatio = ReadNumber(data, "ScatterScalePulseFrequencyRatio", transition.scatterScalePulseFrequencyRatio, 0.0f);
    transition.wingWaveSpeed = ReadNumber(data, "WingWaveSpeed", transition.wingWaveSpeed, 0.0f);
    transition.rootDriftAmplitudePixels = ReadNumber(data, "RootDriftAmplitudePixels", transition.rootDriftAmplitudePixels, 0.0f);
    transition.rootBreathAmplitudePixels = ReadNumber(data, "RootBreathAmplitudePixels", transition.rootBreathAmplitudePixels, 0.0f);
    transition.wingBreathScaleXAmplitude = ReadNumber(data, "WingBreathScaleXAmplitude", transition.wingBreathScaleXAmplitude, 0.0f);
    transition.wingBreathScaleXPhaseLag = ReadNumber(data, "WingBreathScaleXPhaseLag", transition.wingBreathScaleXPhaseLag, kMinSettingNumber);
    transition.wingBreathScaleYAmplitude = ReadNumber(data, "WingBreathScaleYAmplitude", transition.wingBreathScaleYAmplitude, 0.0f);
    transition.rootBreathRotationAmplitude = ReadNumber(data, "RootBreathRotationAmplitude", transition.rootBreathRotationAmplitude, 0.0f);
    transition.innerWaveRotationAmplitude = ReadNumber(data, "InnerWaveRotationAmplitude", transition.innerWaveRotationAmplitude, 0.0f);
    transition.innerWavePhaseLag = ReadNumber(data, "InnerWavePhaseLag", transition.innerWavePhaseLag, kMinSettingNumber);
    transition.midWaveRotationAmplitude = ReadNumber(data, "MidWaveRotationAmplitude", transition.midWaveRotationAmplitude, 0.0f);
    transition.midWavePhaseLag = ReadNumber(data, "MidWavePhaseLag", transition.midWavePhaseLag, kMinSettingNumber);
    transition.midEntryWhipAmplitude = ReadNumber(data, "MidEntryWhipAmplitude", transition.midEntryWhipAmplitude, 0.0f);
    transition.outerWaveRotationAmplitude = ReadNumber(data, "OuterWaveRotationAmplitude", transition.outerWaveRotationAmplitude, 0.0f);
    transition.outerWavePhaseLag = ReadNumber(data, "OuterWavePhaseLag", transition.outerWavePhaseLag, kMinSettingNumber);
    transition.outerEntryWhipAmplitude = ReadNumber(data, "OuterEntryWhipAmplitude", transition.outerEntryWhipAmplitude, 0.0f);
    const float coverProgress = transition.coverSeconds / transition.durationSeconds;
    const float revealProgress = coverProgress + transition.revealDelayProgress;
    if (coverProgress >= revealProgress || revealProgress >= transition.flashEndProgress ||
        transition.flashEndProgress > transition.controlsProgress) {
        const PauseMenuTransitionSettings defaults;
        transition.durationSeconds = defaults.durationSeconds;
        transition.coverSeconds = defaults.coverSeconds;
        transition.revealDelayProgress = defaults.revealDelayProgress;
        transition.flashEndProgress = defaults.flashEndProgress;
        transition.controlsProgress = defaults.controlsProgress;
    }
    ReadFeathers(data, "ScatterFeathers", transition.scatterFeathers);
}
}

PauseMenuSettings LoadPauseMenuSettings(const char* path)
{
    PauseMenuSettings settings;
    std::ifstream file(path);
    if (!file) {
        return settings;
    }
    const Json data = Json::parse(file, nullptr, false);
    if (!data.is_object()) {
        return settings;
    }

    const auto style = data.find("Style");
    if (style != data.end() && style->is_object()) {
        ReadStyle(*style, settings.style);
    }

    const auto layout = data.find("Layout");
    if (layout != data.end() && layout->is_object()) {
        auto& values = settings.layout;
        values.headingFontSizePixels = ReadNumber(*layout, "HeadingFontSizePixels", values.headingFontSizePixels, 1.0f);
        values.rowLabelFontSizePixels = ReadNumber(*layout, "RowLabelFontSizePixels", values.rowLabelFontSizePixels, 1.0f);
        values.hintFontSizePixels = ReadNumber(*layout, "HintFontSizePixels", values.hintFontSizePixels, 1.0f);
        values.detailFontSizePixels = ReadNumber(*layout, "DetailFontSizePixels", values.detailFontSizePixels, 1.0f);
        values.adjustmentLabelFontSizePixels = ReadNumber(
            *layout, "AdjustmentLabelFontSizePixels", values.adjustmentLabelFontSizePixels, 1.0f);
        values.rowLabelInsetPixels = ReadNumber(*layout, "RowLabelInsetPixels", values.rowLabelInsetPixels, 0.0f);
        values.dividerGapPixels = ReadNumber(*layout, "DividerGapPixels", values.dividerGapPixels, 0.0f);
        values.hintGapPixels = ReadNumber(*layout, "HintGapPixels", values.hintGapPixels, 0.0f);
        values.wingPanelCenterPixels = ReadVector2(
            *layout, "WingPanelCenterPixels", values.wingPanelCenterPixels, kMinSettingNumber);
        values.wingPanelSizePixels = ReadVector2(*layout, "WingPanelSizePixels", values.wingPanelSizePixels, 1.0f);
        values.wingPanelRotationRadians = ReadNumber(
            *layout, "WingPanelRotationRadians", values.wingPanelRotationRadians, kMinSettingNumber);
        values.diagonalAccentSizePixels = ReadVector2(
            *layout, "DiagonalAccentSizePixels", values.diagonalAccentSizePixels, 1.0f);
        values.headingYPixels = ReadNumber(*layout, "HeadingYPixels", values.headingYPixels, 0.0f);
        values.headingUnderlineGapPixels = ReadNumber(
            *layout, "HeadingUnderlineGapPixels", values.headingUnderlineGapPixels, 0.0f);
        values.headingUnderlineSizePixels = ReadVector2(
            *layout, "HeadingUnderlineSizePixels", values.headingUnderlineSizePixels, 1.0f);
        values.dividerThicknessPixels = ReadNumber(
            *layout, "DividerThicknessPixels", values.dividerThicknessPixels, 1.0f);
        values.rows = ReadRowLayout(*layout);
    }
    const auto gauge = data.find("Gauge");
    if (gauge != data.end() && gauge->is_object()) {
        ReadGauge(*gauge, settings.gauge);
    }
    const auto selection = data.find("Selection");
    if (selection != data.end() && selection->is_object()) {
        ReadSelection(*selection, settings.selection);
    }
    const auto transition = data.find("Transition");
    if (transition != data.end() && transition->is_object()) {
        ReadTransition(*transition, settings.transition);
    }
    const auto titleSettings = data.find("TitleSettings");
    if (titleSettings != data.end() && titleSettings->is_object()) {
        auto& ts = settings.titleSettings;
        ts.shortcutTextPosition = ReadVector2(*titleSettings, "ShortcutTextPosition", ts.shortcutTextPosition, kMinSettingNumber);
        ts.shortcutTextColor = ReadColor(*titleSettings, "ShortcutTextColor", ts.shortcutTextColor);
        ts.shortcutFontSize = ReadNumber(*titleSettings, "ShortcutFontSize", ts.shortcutFontSize, 1.0f);
        ts.shortcutExitOffsetScale = ReadNumber(*titleSettings, "ShortcutExitOffsetScale", ts.shortcutExitOffsetScale, 0.0f);
        ts.textShadowAlpha = ReadNumber(*titleSettings, "TextShadowAlpha", ts.textShadowAlpha, 0.0f, 1.0f);
        ts.backdropAlpha = ReadNumber(*titleSettings, "BackdropAlpha", ts.backdropAlpha, 0.0f, 1.0f);
        ts.rightBackdropCenter = ReadVector2(*titleSettings, "RightBackdropCenter", ts.rightBackdropCenter, kMinSettingNumber);
        ts.rightBackdropSize = ReadVector2(*titleSettings, "RightBackdropSize", ts.rightBackdropSize, 1.0f);
        ts.slideTravelX = ReadNumber(*titleSettings, "SlideTravelX", ts.slideTravelX, kMinSettingNumber);
        ts.controlsRevealAmountThreshold = ReadNumber(*titleSettings, "ControlsRevealAmountThreshold", ts.controlsRevealAmountThreshold, 0.0f, 1.0f);
    }
    return settings;
}

namespace {
constexpr const char* kDefaultPauseMenuSettingsPath = "resources/SettingsJson/PauseMenu.json";
PauseMenuSettings gPauseMenuSettings;
bool gIsPauseMenuSettingsLoaded = false;
}

const PauseMenuSettings& GetPauseMenuSettings()
{
    if (!gIsPauseMenuSettingsLoaded) {
        ReloadPauseMenuSettings();
    }
    return gPauseMenuSettings;
}

void ReloadPauseMenuSettings()
{
    gPauseMenuSettings = LoadPauseMenuSettings(kDefaultPauseMenuSettingsPath);
    gIsPauseMenuSettingsLoaded = true;
}
