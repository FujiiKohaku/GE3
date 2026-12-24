#pragma once

#include "Engine/Math/MathStruct.h"
#include <array>
#include <cstddef>

// 項目の描画とマウス判定で共用する論理ピクセル単位の配置。
struct PauseMenuRowLayout {
    static constexpr std::size_t kRowCount = 5;
    static constexpr std::size_t kAdjustmentButtonsPerRow = 2;
    static constexpr std::size_t kAdjustmentButtonCount = kRowCount * kAdjustmentButtonsPerRow;
    std::array<float, kRowCount> rowCentersYPixels { 258.0f, 320.0f, 382.0f, 444.0f, 506.0f };
    float rowOffsetFromSlashPixels = 162.0f;
    float rowWidthPixels = 464.0f;
    float rowHeightPixels = 48.0f;
    float detailWidthPixels = 228.0f;
    float detailHeightPixels = 28.0f;
    float detailRightInsetPixels = 12.0f;
    float adjustmentButtonWidthPixels = 25.0f;
};

inline constexpr PauseMenuRowLayout kDefaultPauseMenuRowLayout {};

struct PauseMenuFeatherSettings {
    Vector2 startPositionPixels;
    Vector2 velocityPixelsPerSecond;
    float sizePixels;
    float baseRotationRadians;
    float spinRadiansPerSecond;
    float durationSeconds;
};

struct PauseMenuScatterFeatherSettings {
    PauseMenuFeatherSettings motion;
    float flutterAmplitudePixels;
    float flutterRadiansPerSecond;
    float flutterPhaseRadians;
    float maximumAlpha;
};

struct PauseMenuGaugeSettings {
    static constexpr int kMaximumSegmentCount = 32;
    static constexpr std::size_t kDefaultSegmentCount = 10;
    int segmentCount = static_cast<int>(kDefaultSegmentCount);
    Vector2 segmentSizePixels { 8.0f, 14.0f };
    float segmentSpacingPixels = 11.2f;
    float leftInsetPixels = 36.0f;
    float labelRightInsetPixels = 52.0f;
    float segmentRotationRadians = 0.24f;
};

struct PauseMenuSelectionSettings {
    static constexpr std::size_t kBurstFeatherCount = 6;
    float featherExtraWidthPixels = 156.0f;
    float featherHeightPixels = 100.0f;
    float featherCenterOffsetXPixels = -24.0f;
    float slideStartOffsetXPixels = -24.0f;
    float strongReactionScale = 1.25f;
    float flashDurationSeconds = 0.22f;
    Vector4 flashColor { 0.22f, 0.88f, 1.0f, 0.85f };
    Vector4 burstColor { 0.94f, 0.98f, 1.0f, 0.9f };
    float burstAirDragRate = 3.4f;
    float burstStrongSpeedScale = 1.25f;
    float burstStrongSizeScale = 1.15f;
    float burstGravityAcceleration = 42.0f;
    float burstFadeInSeconds = 0.05f;
    float burstFadeOutStartRatio = 0.35f;
    float burstFadeOutDurationRatio = 0.65f;
    float burstWidthBaseRatio = 0.72f;
    float burstWidthPopRatio = 0.28f;
    float dampingRate = 13.5f;
    float scaleXAmplitude = 0.24f;
    float scaleXFrequency = 19.0f;
    float scaleYAmplitude = 0.22f;
    float scaleYFrequency = 21.0f;
    float slideDecayRate = 15.0f;
    float tiltAmplitude = -0.045f;
    float tiltFrequency = 17.0f;
    float idleFloatAmplitude = 1.4f;
    float idleFloatFrequency = 2.4f;
    float idleTiltAmplitude = 0.006f;
    float idleTiltFrequency = 1.9f;
    float flashBaseScale = 1.02f;
    float flashExpandScale = 0.14f;
    float rowSlideFollowRatio = 0.42f;
    std::array<PauseMenuFeatherSettings, kBurstFeatherCount> burstFeathers {{
        { { 240.0f, -12.0f }, { 420.0f, -155.0f }, 86.0f, -0.26f, 2.2f, 0.62f },
        { { 255.0f, 10.0f }, { 480.0f, 95.0f }, 74.0f, 0.18f, -2.5f, 0.56f },
        { { 60.0f, -34.0f }, { 240.0f, -195.0f }, 68.0f, -0.45f, 2.8f, 0.52f },
        { { -40.0f, 34.0f }, { 180.0f, 170.0f }, 78.0f, 0.34f, -2.1f, 0.6f },
        { { -210.0f, -18.0f }, { -220.0f, -135.0f }, 64.0f, 0.42f, -2.9f, 0.5f },
        { { 150.0f, 32.0f }, { 340.0f, 150.0f }, 92.0f, 0.12f, 1.8f, 0.68f }
    }};
};

struct PauseMenuTransitionSettings {
    static constexpr std::size_t kScatterFeatherCount = 16;
    float durationSeconds = 0.76f;
    float coverSeconds = 0.375f;
    float revealDelayProgress = 0.035f;
    float flashEndProgress = 0.79f;
    float controlsProgress = 0.86f;
    Vector4 fadeColor { 0.94f, 0.97f, 1.0f, 0.48f };
    Vector4 scatterColor { 0.92f, 0.97f, 1.0f, 1.0f };
    float scatterAirDragRate = 2.3f;
    float scatterGravityAcceleration = 22.0f;
    float scatterFadeInSeconds = 0.10f;
    float scatterFadeOutStartRatio = 0.55f;
    float scatterFadeOutDurationRatio = 0.45f;
    float scatterFlutterRotationAmplitude = 0.22f;
    float scatterScalePulseBase = 0.85f;
    float scatterScalePulseAmplitude = 0.15f;
    float scatterScalePulseFrequencyRatio = 0.7f;
    float wingWaveSpeed = 1.95f;
    float rootDriftAmplitudePixels = 2.5f;
    float rootBreathAmplitudePixels = 6.5f;
    float wingBreathScaleXAmplitude = 0.007f;
    float wingBreathScaleXPhaseLag = 0.35f;
    float wingBreathScaleYAmplitude = 0.011f;
    float rootBreathRotationAmplitude = 0.016f;
    float innerWaveRotationAmplitude = 0.024f;
    float innerWavePhaseLag = 0.60f;
    float midWaveRotationAmplitude = 0.032f;
    float midWavePhaseLag = 1.15f;
    float midEntryWhipAmplitude = 0.055f;
    float outerWaveRotationAmplitude = 0.030f;
    float outerWavePhaseLag = 1.75f;
    float outerEntryWhipAmplitude = 0.045f;
    std::array<PauseMenuScatterFeatherSettings, kScatterFeatherCount> scatterFeathers {{
        { { { 470.0f, 110.0f }, { 860.0f, -150.0f }, 156.0f, -0.32f, 1.05f, 1.75f }, 22.0f, 3.2f, 0.2f, 0.68f },
        { { { 520.0f, 185.0f }, { 1120.0f, -85.0f }, 178.0f, -0.18f, -0.82f, 1.95f }, 26.0f, 2.8f, 1.1f, 0.52f },
        { { { 430.0f, 250.0f }, { 720.0f, 50.0f }, 142.0f, 0.14f, 1.25f, 1.65f }, 20.0f, 3.7f, 2.3f, 0.7f },
        { { { 560.0f, 290.0f }, { 1260.0f, 15.0f }, 192.0f, -0.24f, -0.9f, 2.15f }, 28.0f, 2.5f, 0.8f, 0.42f },
        { { { 490.0f, 365.0f }, { 940.0f, 120.0f }, 152.0f, 0.26f, 1.1f, 1.85f }, 24.0f, 3.4f, 3.4f, 0.64f },
        { { { 600.0f, 210.0f }, { 1180.0f, -125.0f }, 134.0f, -0.4f, -1.3f, 1.55f }, 18.0f, 4.0f, 1.9f, 0.58f },
        { { { 420.0f, 450.0f }, { 880.0f, 175.0f }, 170.0f, 0.34f, 0.78f, 2.05f }, 26.0f, 2.7f, 4.2f, 0.5f },
        { { { 540.0f, 520.0f }, { 1080.0f, 110.0f }, 146.0f, 0.1f, -1.15f, 1.8f }, 21.0f, 3.5f, 5.1f, 0.62f },
        { { { 380.0f, 175.0f }, { 680.0f, -95.0f }, 184.0f, -0.15f, 0.68f, 2.2f }, 28.0f, 2.4f, 2.7f, 0.36f },
        { { { 620.0f, 410.0f }, { 1040.0f, 55.0f }, 130.0f, -0.08f, 1.4f, 1.5f }, 17.0f, 4.1f, 0.5f, 0.66f },
        { { { 450.0f, 575.0f }, { 840.0f, 160.0f }, 164.0f, 0.38f, -0.92f, 1.95f }, 24.0f, 3.0f, 3.9f, 0.48f },
        { { { 580.0f, 120.0f }, { 980.0f, -75.0f }, 172.0f, -0.28f, 0.8f, 1.9f }, 23.0f, 2.9f, 1.5f, 0.44f },
        { { { 350.0f, 330.0f }, { 760.0f, 35.0f }, 196.0f, -0.1f, -0.62f, 2.3f }, 30.0f, 2.2f, 4.8f, 0.3f },
        { { { 630.0f, 540.0f }, { 1160.0f, 115.0f }, 138.0f, 0.22f, 1.28f, 1.65f }, 19.0f, 3.6f, 2.1f, 0.56f },
        { { { 500.0f, 75.0f }, { 920.0f, -40.0f }, 128.0f, -0.26f, -1.2f, 1.6f }, 17.0f, 3.9f, 5.6f, 0.6f },
        { { { 530.0f, 625.0f }, { 1020.0f, 85.0f }, 160.0f, 0.18f, 1.0f, 1.9f }, 22.0f, 3.2f, 0.9f, 0.46f }
    }};
};

// ポーズ画面の色とレイアウト。JSONに値がない場合はここで定義した値を使う。
struct PauseMenuSettings {
    struct Style {
        Vector4 backdropColor { 0.0028f, 0.0035f, 0.0065f, 1.0f };
        Vector4 selectedRowColor { 0.94f, 0.96f, 0.99f, 1.0f };
        Vector4 wingPanelColor { 0.011f, 0.013f, 0.02f, 1.0f };
        Vector4 diagonalAccentColor { 0.045f, 0.44f, 0.68f, 1.0f };
        Vector4 unselectedRowColor { 0.015f, 0.018f, 0.026f, 0.96f };
        Vector4 selectedLabelColor { 0.008f, 0.01f, 0.016f, 1.0f };
        Vector4 unselectedLabelColor { 0.88f, 0.91f, 0.95f, 1.0f };
        Vector4 selectedDetailColor { 0.008f, 0.01f, 0.016f, 1.0f };
        Vector4 detailColor { 0.005f, 0.006f, 0.011f, 1.0f };
        Vector4 selectedDetailTextColor { 0.325f, 0.847f, 0.91f, 1.0f };
        Vector4 detailTextColor { 0.68f, 0.75f, 0.82f, 1.0f };
        Vector4 hintColor { 0.56f, 0.62f, 0.7f, 1.0f };
        Vector4 labelColor { 0.96f, 0.98f, 1.0f, 1.0f };
        Vector4 dividerColor { 0.24f, 0.3f, 0.36f, 0.7f };
        Vector4 adjustmentColor { 0.022f, 0.24f, 0.38f, 1.0f };
        Vector4 gaugeInactiveColor { 0.042f, 0.052f, 0.072f, 1.0f };
        Vector4 accentColor { 0.325f, 0.847f, 0.91f, 1.0f };
    };

    struct Layout {
        float headingFontSizePixels = 52.0f;
        float rowLabelFontSizePixels = 22.0f;
        float hintFontSizePixels = 14.0f;
        float detailFontSizePixels = 14.0f;
        float adjustmentLabelFontSizePixels = 24.0f;
        float rowLabelInsetPixels = 22.0f;
        float dividerGapPixels = 31.0f;
        float hintGapPixels = 22.0f;
        Vector2 wingPanelCenterPixels { 203.0f, 311.0f };
        Vector2 wingPanelSizePixels { 785.0f, 1130.0f };
        float wingPanelRotationRadians = 0.28f;
        Vector2 diagonalAccentSizePixels { 14.0f, 1020.0f };
        float headingYPixels = 166.0f;
        float headingUnderlineGapPixels = 52.0f;
        Vector2 headingUnderlineSizePixels { 148.0f, 4.0f };
        float dividerThicknessPixels = 1.0f;
        PauseMenuRowLayout rows = kDefaultPauseMenuRowLayout;
    };

    struct TitleSettings {
        Vector2 shortcutTextPosition { 90.0f, 602.0f };
        Vector4 shortcutTextColor { 0.72f, 0.86f, 0.94f, 1.0f };
        float shortcutFontSize = 20.0f;
        float shortcutExitOffsetScale = 1.34f;
        float textShadowAlpha = 0.6f;
        float backdropAlpha = 0.96f;
        Vector2 rightBackdropCenter { 1119.26f, 208.00f };
        Vector2 rightBackdropSize { 1100.0f, 1560.0f };
        float slideTravelX = 760.0f;
        float controlsRevealAmountThreshold = 0.85f;
    };

    Style style;
    Layout layout;
    PauseMenuGaugeSettings gauge;
    PauseMenuSelectionSettings selection;
    PauseMenuTransitionSettings transition;
    TitleSettings titleSettings;
};

// ファイルや個々の項目が無効な場合は、対応する既定値を使う。
PauseMenuSettings LoadPauseMenuSettings(const char* path);

// 読み込み済みのポーズ・設定画面設定を返す（初回は自動読み込み）。
const PauseMenuSettings& GetPauseMenuSettings();

// resources/SettingsJson/PauseMenu.json を再読み込みする。
void ReloadPauseMenuSettings();

// ポーズ・設定画面JSONの読み込み・保持・再読み込みを担当するローダークラス。
class PauseMenuConfigLoader final {
public:
    static const PauseMenuSettings& Get() { return GetPauseMenuSettings(); }
    static void Reload() { ReloadPauseMenuSettings(); }
};
