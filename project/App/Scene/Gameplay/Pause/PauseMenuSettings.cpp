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
    const auto centers = settings.find("row_centers_y_pixels");
    if (centers != settings.end() && centers->is_array() && centers->size() == rows.rowCentersYPixels.size()) {
        for (size_t index = 0; index < rows.rowCentersYPixels.size(); ++index) {
            rows.rowCentersYPixels[index] = ReadNumber((*centers)[index], rows.rowCentersYPixels[index], 0.0f);
        }
    }

    constexpr float kMinimumRowOffsetPixels = std::numeric_limits<float>::lowest();
    rows.rowOffsetFromSlashPixels = ReadNumber(
        settings, "row_offset_from_slash_pixels", rows.rowOffsetFromSlashPixels, kMinimumRowOffsetPixels);
    rows.rowWidthPixels = ReadNumber(settings, "row_width_pixels", rows.rowWidthPixels, 1.0f);
    rows.rowHeightPixels = ReadNumber(settings, "row_height_pixels", rows.rowHeightPixels, 1.0f);
    rows.detailWidthPixels = ReadNumber(settings, "detail_width_pixels", rows.detailWidthPixels, 1.0f);
    rows.detailHeightPixels = ReadNumber(settings, "detail_height_pixels", rows.detailHeightPixels, 1.0f);
    rows.detailRightInsetPixels = ReadNumber(
        settings, "detail_right_inset_pixels", rows.detailRightInsetPixels, 0.0f);
    rows.adjustmentButtonWidthPixels = ReadNumber(
        settings, "adjustment_button_width_pixels", rows.adjustmentButtonWidthPixels, 1.0f);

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
    const auto value = settings.find("segment_count");
    if (value == settings.end() || !value->is_number_integer()) {
        return fallback;
    }
    const float count = ReadNumber(*value, static_cast<float>(fallback), 1.0f,
        static_cast<float>(PauseMenuGaugeSettings::kMaximumSegmentCount));
    return static_cast<int>(count);
}

void ReadFeather(const Json& settings, PauseMenuFeatherSettings& feather)
{
    feather.startPositionPixels = ReadVector2(settings, "start_position_pixels", feather.startPositionPixels, kMinSettingNumber);
    feather.velocityPixelsPerSecond = ReadVector2(
        settings, "velocity_pixels_per_second", feather.velocityPixelsPerSecond, kMinSettingNumber);
    feather.sizePixels = ReadNumber(settings, "size_pixels", feather.sizePixels, 1.0f);
    feather.baseRotationRadians = ReadNumber(settings, "base_rotation_radians", feather.baseRotationRadians, kMinSettingNumber);
    feather.spinRadiansPerSecond = ReadNumber(settings, "spin_radians_per_second", feather.spinRadiansPerSecond, kMinSettingNumber);
    feather.durationSeconds = ReadNumber(settings, "duration_seconds", feather.durationSeconds, 0.001f);
}

void ReadFeather(const Json& settings, PauseMenuScatterFeatherSettings& feather)
{
    ReadFeather(settings, feather.motion);
    feather.flutterAmplitudePixels = ReadNumber(settings, "flutter_amplitude_pixels", feather.flutterAmplitudePixels, 0.0f);
    feather.flutterRadiansPerSecond = ReadNumber(settings, "flutter_radians_per_second", feather.flutterRadiansPerSecond, 0.0f);
    feather.flutterPhaseRadians = ReadNumber(settings, "flutter_phase_radians", feather.flutterPhaseRadians, kMinSettingNumber);
    feather.maximumAlpha = ReadNumber(settings, "maximum_alpha", feather.maximumAlpha, 0.0f, 1.0f);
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
    style.backdropColor = ReadColor(data, "backdrop_color", style.backdropColor);
    style.selectedRowColor = ReadColor(data, "selected_row_color", style.selectedRowColor);
    style.wingPanelColor = ReadColor(data, "wing_panel_color", style.wingPanelColor);
    style.diagonalAccentColor = ReadColor(data, "diagonal_accent_color", style.diagonalAccentColor);
    style.unselectedRowColor = ReadColor(data, "unselected_row_color", style.unselectedRowColor);
    style.selectedLabelColor = ReadColor(data, "selected_label_color", style.selectedLabelColor);
    style.unselectedLabelColor = ReadColor(data, "unselected_label_color", style.unselectedLabelColor);
    style.selectedDetailColor = ReadColor(data, "selected_detail_color", style.selectedDetailColor);
    style.detailColor = ReadColor(data, "detail_color", style.detailColor);
    style.selectedDetailTextColor = ReadColor(data, "selected_detail_text_color", style.selectedDetailTextColor);
    style.detailTextColor = ReadColor(data, "detail_text_color", style.detailTextColor);
    style.hintColor = ReadColor(data, "hint_color", style.hintColor);
    style.labelColor = ReadColor(data, "label_color", style.labelColor);
    style.dividerColor = ReadColor(data, "divider_color", style.dividerColor);
    style.adjustmentColor = ReadColor(data, "adjustment_color", style.adjustmentColor);
    style.gaugeInactiveColor = ReadColor(data, "gauge_inactive_color", style.gaugeInactiveColor);
    style.accentColor = ReadColor(data, "accent_color", style.accentColor);
}

void ReadGauge(const Json& data, PauseMenuGaugeSettings& gauge)
{
    gauge.segmentCount = ReadSegmentCount(data, gauge.segmentCount);
    gauge.segmentSizePixels = ReadVector2(data, "segment_size_pixels", gauge.segmentSizePixels, 1.0f);
    gauge.segmentSpacingPixels = ReadNumber(data, "segment_spacing_pixels", gauge.segmentSpacingPixels, 0.0f);
    gauge.leftInsetPixels = ReadNumber(data, "left_inset_pixels", gauge.leftInsetPixels, 0.0f);
    gauge.labelRightInsetPixels = ReadNumber(data, "label_right_inset_pixels", gauge.labelRightInsetPixels, 0.0f);
    gauge.segmentRotationRadians = ReadNumber(data, "segment_rotation_radians", gauge.segmentRotationRadians, kMinSettingNumber);
}

void ReadSelection(const Json& data, PauseMenuSelectionSettings& selection)
{
    selection.featherExtraWidthPixels = ReadNumber(data, "feather_extra_width_pixels", selection.featherExtraWidthPixels, 0.0f);
    selection.featherHeightPixels = ReadNumber(data, "feather_height_pixels", selection.featherHeightPixels, 1.0f);
    selection.featherCenterOffsetXPixels = ReadNumber(data, "feather_center_offset_x_pixels", selection.featherCenterOffsetXPixels, kMinSettingNumber);
    selection.slideStartOffsetXPixels = ReadNumber(data, "slide_start_offset_x_pixels", selection.slideStartOffsetXPixels, kMinSettingNumber);
    selection.strongReactionScale = ReadNumber(data, "strong_reaction_scale", selection.strongReactionScale, 0.0f);
    selection.flashDurationSeconds = ReadNumber(data, "flash_duration_seconds", selection.flashDurationSeconds, 0.001f);
    selection.flashColor = ReadColor(data, "flash_color", selection.flashColor);
    selection.burstColor = ReadColor(data, "burst_color", selection.burstColor);
    ReadFeathers(data, "burst_feathers", selection.burstFeathers);
}

void ReadTransition(const Json& data, PauseMenuTransitionSettings& transition)
{
    transition.durationSeconds = ReadNumber(data, "duration_seconds", transition.durationSeconds, 0.001f);
    transition.coverSeconds = ReadNumber(data, "cover_seconds", transition.coverSeconds, 0.001f);
    transition.revealDelayProgress = ReadNumber(data, "reveal_delay_progress", transition.revealDelayProgress, 0.001f, 1.0f);
    transition.flashEndProgress = ReadNumber(data, "flash_end_progress", transition.flashEndProgress, 0.0f, 1.0f);
    transition.controlsProgress = ReadNumber(data, "controls_progress", transition.controlsProgress, 0.0f, 1.0f);
    transition.fadeColor = ReadColor(data, "fade_color", transition.fadeColor);
    transition.scatterColor = ReadColor(data, "scatter_color", transition.scatterColor);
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
    ReadFeathers(data, "scatter_feathers", transition.scatterFeathers);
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

    const auto style = data.find("style");
    if (style != data.end() && style->is_object()) {
        ReadStyle(*style, settings.style);
    }

    const auto layout = data.find("layout");
    if (layout != data.end() && layout->is_object()) {
        auto& values = settings.layout;
        values.headingFontSizePixels = ReadNumber(*layout, "heading_font_size_pixels", values.headingFontSizePixels, 1.0f);
        values.rowLabelFontSizePixels = ReadNumber(*layout, "row_label_font_size_pixels", values.rowLabelFontSizePixels, 1.0f);
        values.hintFontSizePixels = ReadNumber(*layout, "hint_font_size_pixels", values.hintFontSizePixels, 1.0f);
        values.detailFontSizePixels = ReadNumber(*layout, "detail_font_size_pixels", values.detailFontSizePixels, 1.0f);
        values.adjustmentLabelFontSizePixels = ReadNumber(
            *layout, "adjustment_label_font_size_pixels", values.adjustmentLabelFontSizePixels, 1.0f);
        values.rowLabelInsetPixels = ReadNumber(*layout, "row_label_inset_pixels", values.rowLabelInsetPixels, 0.0f);
        values.dividerGapPixels = ReadNumber(*layout, "divider_gap_pixels", values.dividerGapPixels, 0.0f);
        values.hintGapPixels = ReadNumber(*layout, "hint_gap_pixels", values.hintGapPixels, 0.0f);
        values.wingPanelCenterPixels = ReadVector2(
            *layout, "wing_panel_center_pixels", values.wingPanelCenterPixels, kMinSettingNumber);
        values.wingPanelSizePixels = ReadVector2(*layout, "wing_panel_size_pixels", values.wingPanelSizePixels, 1.0f);
        values.wingPanelRotationRadians = ReadNumber(
            *layout, "wing_panel_rotation_radians", values.wingPanelRotationRadians, kMinSettingNumber);
        values.diagonalAccentSizePixels = ReadVector2(
            *layout, "diagonal_accent_size_pixels", values.diagonalAccentSizePixels, 1.0f);
        values.headingYPixels = ReadNumber(*layout, "heading_y_pixels", values.headingYPixels, 0.0f);
        values.headingUnderlineGapPixels = ReadNumber(
            *layout, "heading_underline_gap_pixels", values.headingUnderlineGapPixels, 0.0f);
        values.headingUnderlineSizePixels = ReadVector2(
            *layout, "heading_underline_size_pixels", values.headingUnderlineSizePixels, 1.0f);
        values.dividerThicknessPixels = ReadNumber(
            *layout, "divider_thickness_pixels", values.dividerThicknessPixels, 1.0f);
        values.rows = ReadRowLayout(*layout);
    }
    const auto gauge = data.find("gauge");
    if (gauge != data.end() && gauge->is_object()) {
        ReadGauge(*gauge, settings.gauge);
    }
    const auto selection = data.find("selection");
    if (selection != data.end() && selection->is_object()) {
        ReadSelection(*selection, settings.selection);
    }
    const auto transition = data.find("transition");
    if (transition != data.end() && transition->is_object()) {
        ReadTransition(*transition, settings.transition);
    }
    return settings;
}
