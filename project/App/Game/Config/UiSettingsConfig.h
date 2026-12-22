// ゲーム中HUD・クリア演出UIのレイアウト／配色／文言設定を SettingsJson/Ui/ から読み込む。
#pragma once

#include "Engine/math/MathStruct.h"
#include <string>
#include <vector>

struct ScoreHudSettingsConfig {
    Vector2 framePosition { 6.0f, 10.0f };
    Vector2 frameSize { 274.0f, 96.0f };
    Vector2 labelPosition { 125.0f, 34.5f };
    Vector2 valueRightPosition { 251.0f, 61.5f };
    std::string labelText = "SCORE";
    float labelFontSize = 13.0f;
    float valueFontSize = 24.5f;
    int displayDigits = 7;
    Vector4 labelColor { 0.008f, 0.015f, 0.030f, 1.0f };
    Vector4 leadingZeroColor { 0.34f, 0.43f, 0.54f, 0.92f };
    Vector4 activeValueColor { 0.97f, 0.99f, 1.0f, 1.0f };
};

struct StageObjectiveBannerSettingsConfig {
    float panelWidth = 740.0f;
    float panelHeight = 116.0f;
    float textMaxWidth = 540.0f;
    float hiddenPanelY = -132.0f;
    float panelTravel = 152.0f;
    float delaySeconds = 0.40f;
    float slideInSeconds = 0.35f;
    float holdSeconds = 4.00f;
    float slideOutSeconds = 0.30f;
    std::string labelPrefix = "作戦目標  /  ";
    float labelFontSize = 14.0f;
    float objectiveFontSize = 22.0f;
    Vector4 objectiveColor { 0.95f, 0.97f, 1.0f, 1.0f };
};

struct BossNamePresentationSettingsConfig {
    float centerYRatio = 0.75f;
    float backdropWidth = 780.0f;
    float backdropHeight = 142.0f;
    float wingExtraWidth = 96.0f;
    float gearSize = 58.0f;
    float subGearSize = 32.0f;
    float crestGearSize = 156.0f;
    float gearGlowSize = 96.0f;
    float gearOffsetFromLine = 30.0f;
    float lineMaxHalfWidth = 236.0f;
    float lineThickness = 3.2f;
    float subLineThickness = 1.6f;
    float diamondSize = 9.0f;
    float titleOffsetY = -44.0f;
    float subtitleOffsetY = 42.0f;
    float titleFontSize = 18.5f;
    float mainFontSize = 48.0f;
    float subtitleFontSize = 17.5f;
    float mainSlamStartScale = 1.75f;
    float titleLetterSpacing = 3.2f;
    float mainLetterSpacing = 5.5f;
    float subtitleLetterSpacing = 4.2f;
    float gearInEndSeconds = 0.22f;
    float lineExpandEndSeconds = 0.42f;
    float nameSlamEndSeconds = 0.62f;
    float subFadeEndSeconds = 0.84f;
    float sweepStartSeconds = 0.84f;
    float sweepEndSeconds = 1.32f;
    float holdEndSeconds = 2.15f;
    float totalDurationSeconds = 2.60f;
    float gearFastSpinRadPerSec = 12.5f;
    float gearSlowSpinRadPerSec = 0.90f;
    Vector4 mainTextColor { 0.941f, 0.957f, 1.000f, 1.0f };
    Vector4 gearColor { 0.831f, 0.678f, 0.384f, 1.0f };
    Vector4 subGearColor { 0.660f, 0.760f, 0.880f, 0.95f };
    Vector4 glowCyan { 0.259f, 0.910f, 1.000f, 1.0f };
    Vector4 outlineColor { 0.078f, 0.145f, 0.220f, 1.0f };
    Vector4 shadowColor { 0.031f, 0.055f, 0.086f, 0.92f };
    Vector4 backdropColor { 0.014f, 0.032f, 0.068f, 0.88f };
    Vector4 backdropOuterColor { 0.008f, 0.020f, 0.045f, 0.76f };
    Vector4 lineMetalColor { 0.82f, 0.90f, 0.98f, 0.98f };
};

struct BossHpHudSettingsConfig {
    float panelWidth = 236.0f;
    float panelHeight = 42.0f;
    float barWidth = 194.0f;
    float barHeight = 10.0f;
    float barOffsetX = 32.0f;
    float barOffsetY = 23.0f;
    float gearSize = 38.0f;
    float gearBackdropSize = 34.0f;
    float damageFlashDurationSeconds = 0.22f;
    float clampMarginX = 165.0f;
    float clampTopY = 54.0f;
    float clampBottomMargin = 110.0f;
    float screenOffsetY = -36.0f;
    std::string shieldStatusLabel = "SHIELD";
    std::string coreStatusLabel = "CORE";
    Vector4 shieldCyan { 0.08f, 0.85f, 1.00f, 1.0f };
    Vector4 coreOrange { 1.00f, 0.56f, 0.08f, 1.0f };
    Vector4 coreLockedOrange { 0.42f, 0.24f, 0.09f, 1.0f };
    Vector4 panelDark { 0.018f, 0.036f, 0.068f, 0.88f };
    Vector4 trackDark { 0.055f, 0.075f, 0.105f, 0.96f };
    Vector4 tickDark { 0.015f, 0.028f, 0.050f, 0.90f };
    Vector4 borderWhite { 0.92f, 0.96f, 1.00f, 0.65f };
    Vector4 nameWhite { 0.96f, 0.98f, 1.00f, 1.0f };
    Vector4 trailWhite { 0.98f, 0.99f, 1.00f, 0.92f };
};

struct RailBranchHudSettingsConfig {
    std::string upperRouteLabel = "海上ルート";
    std::string lowerRouteLabel = "海底ルート";
    std::string selectionStatusText = "機体を上下に動かしてルートを選択";
    std::string underwaterStatusText = "海底ルート ― この先で海上ルートに合流";
    std::string mergeStatusText = "海上ルートに合流しました";
    std::string surfaceConfirmedText = "海上ルートに決定";
    std::string seafloorConfirmedText = "海底ルートに決定";
    Vector2 routeFrameSize { 246.0f, 52.0f };
    float upperLabelYRatio = 0.24f;
    float lowerLabelYRatio = 0.79f;
    float dividerThickness = 5.0f;
    float dividerSegmentWidthRatio = 0.43f;
    float selectionBorderThickness = 4.0f;
    float confirmationDurationSeconds = 0.86f;
    float arrowCycleSeconds = 0.92f;
    float selectedArrowSize = 84.0f;
    float idleArrowSize = 64.0f;
    float arrowGap = 10.0f;
    float pulseExtraWidth = 84.0f;
    Vector4 surfaceTint { 0.29f, 0.65f, 0.91f, 0.11f };
    Vector4 seafloorTint { 0.02f, 0.33f, 0.44f, 0.13f };
    Vector4 surfaceHighlight { 0.88f, 0.96f, 1.0f, 1.0f };
    Vector4 seafloorHighlight { 0.39f, 0.98f, 1.0f, 1.0f };
    Vector4 inactiveLabelColor { 0.72f, 0.83f, 0.89f, 1.0f };
    Vector4 dividerColor { 0.78f, 0.95f, 1.0f, 0.95f };
    Vector4 selectionBorderColor { 0.63f, 0.91f, 1.0f, 0.76f };
};

struct CircuitVisorHudSettingsConfig {
    float textureWidth = 256.0f;
    float wingDrawWidth = 216.0f;
    float wingEdgeInset = -12.0f;
    float nodeBaseSize = 36.0f;
    float damageFlashDurationSeconds = 0.28f;
    Vector3 normalCyan { 0.34f, 0.88f, 1.00f };
    Vector3 shieldWhiteCyan { 0.72f, 0.96f, 1.00f };
    Vector3 overheatOrange { 1.00f, 0.44f, 0.12f };
    Vector3 damageRed { 1.00f, 0.20f, 0.18f };
    Vector3 homingLockColor { 0.82f, 0.56f, 1.00f };
};

struct ClearResultSettingsConfig {
    float cameraMoveSeconds = 47.0f / 30.0f;
    float presentationFov = 0.60f;
    float minimumFlightSpeedUnitsPerSecond = 7.0f;
    float titleRevealSeconds = 0.18f;
    float scoreRevealSeconds = 0.38f;
    float defeatedRevealSeconds = 0.55f;
    float continueRevealSeconds = 0.90f;
    float exitFadeSeconds = 0.45f;
    Vector2 resultPosition { 48.0f, 158.0f };
    Vector2 resultSize { 408.0f, 354.0f };
    Vector4 resultWhite { 0.92f, 0.97f, 1.0f, 1.0f };
    Vector4 fadeColor { 0.0f, 0.0f, 0.0f, 1.0f };
    std::string titleText = "STAGE CLEAR";
    std::string scoreLabel = "SCORE";
    std::string defeatedLabel = "撃破数";
    std::string returnPromptKeyboard = "タイトルへ戻る [→ / ENTER / SPACE]";
    std::string returnPromptGamepad = "タイトルへ戻る [A / B]";
};

struct LoadingSceneUiSettingsConfig {
    Vector2 ringCenter { 640.0f, 325.0f };
    float ringBaseRadius = 144.0f;
    float ringLitExpand = 14.0f;
    float featherBaseWidth = 36.0f;
    float featherBaseHeight = 72.0f;
    float progressPerSecond = 1.20f;
    float maxPresentationDeltaSeconds = 0.05f;
    float assetProgressEnd = 0.90f;
    float dlaaProgressEnd = 0.93f;
    float entryProgressEnd = 0.96f;
    std::string loadingText = "読み込み中…";
    std::string trainingBootText = "トレーニング準備中…";
    std::string deployReadyText = "出撃準備中…";
    std::vector<std::string> tips {
        "TIP: アサルトは熱量が高いほど威力が上昇する（最大2倍）",
        "TIP: オーバーヒート中でも射撃可能。射撃を止めると即座に冷却する",
        "TIP: フィアワームは胴体をすべて破壊すると頭が弱点になる",
        "TIP: ホーミングミサイルは長押しで最大6体まで同時ロックオンできる",
        "TIP: 分岐ポイントでは機体の上下移動で海上・海底ルートを選べる",
    };
};

struct GameOverSceneUiSettingsConfig {
    Vector4 backdropColor { 0.012f, 0.022f, 0.042f, 1.0f };
    Vector4 slashAccentColor { 0.045f, 0.145f, 0.215f, 0.55f };
    Vector4 cleanWhite { 0.95f, 0.98f, 1.0f, 1.0f };
    Vector4 dimWhite { 0.72f, 0.80f, 0.88f, 0.90f };
    Vector4 selectedDark { 0.015f, 0.035f, 0.065f, 1.0f };
    float retryOptionY = 492.0f;
    float titleOptionY = 558.0f;
    std::string titleText = "GAME OVER";
    std::string scoreLabel = "SCORE";
    std::string progressLabel = "到達率";
    std::string retryOptionText = "リトライ";
    std::string titleOptionText = "タイトルに戻る";
    std::string guideKeyboard = "↑↓ 選択  /  ENTER・SPACE 決定  /  R リトライ  /  T タイトル";
    std::string guideGamepad = "十字キー上下 選択  /  A 決定  /  B タイトルに戻る";
};

struct UiSettingsConfig {
    ScoreHudSettingsConfig scoreHud;
    StageObjectiveBannerSettingsConfig objectiveBanner;
    BossHpHudSettingsConfig bossHpHud;
    BossNamePresentationSettingsConfig bossNamePresentation;
    RailBranchHudSettingsConfig railBranchHud;
    CircuitVisorHudSettingsConfig circuitVisorHud;
    ClearResultSettingsConfig clearResult;
    LoadingSceneUiSettingsConfig loadingScene;
    GameOverSceneUiSettingsConfig gameOverScene;
};

const UiSettingsConfig& GetUiSettingsConfig();
void ReloadUiSettingsConfig();
