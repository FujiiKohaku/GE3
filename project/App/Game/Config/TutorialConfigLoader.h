// チュートリアル・導入QTE・通信パネルの設定を SettingsJson/Tutorial/ から読み込む設定ローダー。
#pragma once

#include "Engine/math/MathStruct.h"
#include <array>
#include <string>
#include <vector>

struct OpeningQteShieldConfig {
    float entrySeconds = 1.65f;
    float spawnDistance = 108.0f;
    float slowDistance = 46.0f;
    float bulletSpeed = 76.0f;
    float slowTimeScale = 0.18f;
    float holdTimeScale = 0.58f;
    float releaseSlowTimeScale = 0.35f;
    float releaseTimeoutSeconds = 6.0f;
    float hitstopSeconds = 0.085f;
    float hitstopTimeScale = 0.03f;
    float successSeconds = 0.55f;
    float vignetteStrength = 0.34f;
};

struct OpeningQteHomingConfig {
    float delaySeconds = 0.35f;
    float entrySeconds = 1.75f;
    float entryMaxStaggerSeconds = 0.28f;
    float slowTimeScale = 0.22f;
    float vignetteStrength = 0.28f;
    float barrageTimeoutSeconds = 3.2f;
    float clearSeconds = 0.75f;
    float formationForwardDistance = 90.0f;
    float formationEnemyHp = 10.0f;
};

struct OpeningQteColorsConfig {
    Vector4 danger { 1.00f, 0.35f, 0.24f, 1.0f };
    Vector4 cyan { 0.325f, 0.90f, 0.96f, 1.0f };
    Vector4 homing { 0.52f, 0.72f, 1.00f, 1.0f };
    Vector4 gold { 1.00f, 0.88f, 0.36f, 1.0f };
    Vector4 text { 0.95f, 0.99f, 1.00f, 1.0f };
    Vector4 textOutline { 0.02f, 0.05f, 0.10f, 1.0f };
};

struct OpeningQteSettings {
    OpeningQteShieldConfig shield;
    OpeningQteHomingConfig homing;
    OpeningQteColorsConfig colors;
};

struct CommPanelSettings {
    float normalWidth = 660.0f;
    float normalHeight = 192.0f;
    float compactWidth = 620.0f;
    float compactHeight = 84.0f;
    float bottomMargin = 20.0f;
    float fadeSpeed = 10.0f;
    float hiddenSlideOffsetY = 10.0f;

    std::string headerLabel = "TRAINING AI";
    std::string statusInProgress = "練習中";
    std::string statusComplete = "完了";
    std::string practiceClearTrigger = "練習クリア";

    float messageLeft = 172.0f;
    float messageY = 76.0f;
    float messageWithGaugeY = 66.0f;
    float messageFontSize = 19.0f;
    float messageMaxWidth = 398.0f;
    float messageLineSpacing = 4.0f;
    float gaugeWidth = 394.0f;
    float gaugeHeight = 7.0f;
    float gaugeY = 104.0f;
    float headerX = 170.0f;
    float headerY = 23.0f;
    float headerFontSize = 12.5f;
    float statusX = 319.0f;
    float statusY = 23.0f;
    float statusFontSize = 13.5f;
    float operationFontSize = 16.0f;
    float operationCompleteFontSize = 19.0f;
    float pipStepX = 14.5f;
    float pipWidth = 13.0f;
    float pipHeight = 19.5f;

    Vector4 cyan { 0.24f, 0.90f, 1.0f, 1.0f };
    Vector4 headerBadgeText { 0.008f, 0.015f, 0.030f, 1.0f };
    Vector4 successTint { 0.07f, 0.30f, 0.42f, 0.52f };
    Vector4 successAccent { 0.46f, 0.96f, 1.0f, 1.0f };
    Vector4 gaugeBackground { 0.08f, 0.20f, 0.30f, 1.0f };
    Vector4 statusNormal { 0.96f, 0.99f, 1.0f, 1.0f };
    Vector4 messageText { 0.95f, 0.98f, 1.0f, 1.0f };
    Vector4 operationText { 0.94f, 0.98f, 1.0f, 1.0f };

    // 波形インジケーター
    std::vector<float> waveBarHeights { 6.0f, 12.0f, 22.0f, 16.0f, 34.0f, 44.0f, 28.0f, 38.0f, 20.0f, 12.0f, 6.0f };
    float wavePulseBase = 0.78f;
    float wavePulseAmp = 0.22f;
    float wavePulseFreq = 5.6f;
    float wavePhaseStep = 0.65f;
    float waveStartX = 96.0f;
    float waveStepX = 5.8f;
    float waveCenterY = 76.0f;
    float waveBarWidth = 2.6f;

    // 下部サブトレイの通常／コンパクト配置 & 操作テキスト配置
    float normalOperationY = 141.6f;
    float normalTrayLeft = 89.0f;
    float normalTrayWidth = 482.0f;
    float normalTrayHeight = 36.0f;
    float normalButtonBaseX = 112.0f;
    float normalPipRightX = 556.0f;
    float compactOperationY = 43.0f;
    float compactTrayLeft = 80.0f;
    float compactTrayWidth = 468.0f;
    float compactTrayHeight = 40.0f;
    float compactButtonBaseX = 104.0f;
    float compactPipRightX = 540.0f;
    float trayAccentBarWidth = 3.5f;
    float operationTrayInsetX = 14.0f;
    float operationCompleteOffsetX = 26.0f;
    float operationWithButtonOffsetX = 22.0f;
    float pipLeftMargin = 10.0f;
    float minOperationMaxWidth = 80.0f;
    float operationLineSpacing = 2.0f;

    // 完了チェックマーク
    float checkShortOffsetX = -6.0f;
    float checkShortOffsetY = 3.0f;
    float checkShortLength = 10.0f;
    float checkLongOffsetX = 5.0f;
    float checkLongOffsetY = -1.5f;
    float checkLongLength = 20.0f;
    float checkStrokeThickness = 3.0f;
    float checkShortAngleRadians = -0.78539816f;
    float checkLongAngleRadians = 0.812f;

    // コントローラーボタンアイコン
    float buttonSpacingX = 40.0f;
    Vector4 buttonRimColor { 0.72f, 0.84f, 0.94f, 1.0f };
    Vector4 buttonDefaultFillColor { 0.06f, 0.11f, 0.18f, 1.0f };
    Vector4 buttonAFillColor { 0.08f, 0.54f, 0.28f, 1.0f };
    Vector4 buttonBFillColor { 0.76f, 0.15f, 0.18f, 1.0f };
    Vector4 buttonXFillColor { 0.08f, 0.36f, 0.84f, 1.0f };
    Vector4 buttonYFillColor { 0.88f, 0.68f, 0.12f, 1.0f };
    Vector4 buttonYLabelColor { 0.07f, 0.06f, 0.02f, 1.0f };
    float dpadOuterThickness = 9.0f;
    float dpadOuterLength = 26.0f;
    float dpadInnerThickness = 6.5f;
    float dpadInnerLength = 23.0f;
    float dpadAccentOffsetX = 8.5f;
    float dpadAccentSize = 4.5f;
    float roundButtonSize = 26.0f;
    float roundButtonRadius = 13.0f;
    float shoulderButtonWidth = 36.0f;
    float shoulderButtonHeight = 22.0f;
    float triggerButtonWidth = 24.0f;
    float triggerButtonHeight = 30.0f;
    float rectButtonRadius = 6.0f;
    float buttonInnerInset = 3.5f;
    float buttonInnerRadiusInset = 1.5f;
    float stickInnerSize = 12.0f;
    float stickInnerRadius = 6.0f;
    float menuBarStepY = 4.2f;
    float menuBarWidth = 12.0f;
    float menuBarHeight = 1.8f;
    float buttonMultiCharFontSize = 12.5f;
    float buttonSingleCharFontSize = 17.0f;

    // 羽ステップインジケーター
    Vector4 pendingPipColor { 0.24f, 0.34f, 0.46f, 0.55f };
    Vector4 completedPipColor { 0.95f, 0.99f, 1.0f, 1.0f };
    Vector3 activePipRgb { 0.32f, 0.88f, 1.0f };
    float activePipGlowBase = 0.72f;
    float activePipGlowAmp = 0.28f;
    float activePipGlowFreq = 4.2f;
};

struct TrainingStepOverrideConfig {
    std::string title;
    std::string keyboardInstruction;
    std::string gamepadInstruction;
    std::string keyboardOperation;
    std::string gamepadOperation;
    std::vector<std::string> buttonHints;
    int requiredKills = 0;
    bool hasMovingTargets = false;
    float checkpointDistance = 0.0f;
    bool shouldHoldRail = false;
};

struct TrainingFlowSettings {
    float trainingRailLength = 940.0f;
    float trainingRoomRise = 112.0f;
    float trainingDescentHorizontalLength = 1050.0f;
    float trainingCruiseSpeed = 0.5f;
    float gateApproachSpeed = 5.0f;
    float gateApproachEaseDistance = 140.0f;
    float gateViewingDistance = 215.0f;
    float gateOpeningDurationSeconds = 3.25f;
    float gateOpenHoldSeconds = 0.35f;
    float gateFlyThroughSpeed = 1.35f;
    float retireGeometryDistance = 130.0f;

    float minStepDurationSeconds = 6.0f;
    float successDisplaySeconds = 3.0f;
    float moveDirectionHoldSeconds = 0.15f;
    float gamepadMoveThreshold = 0.35f;
    float heatRaiseThreshold = 0.30f;
    float heatCoolThreshold = 0.05f;

    std::string completeTitle = "トレーニング完了 // ゲート開放";
    std::string completeInstruction = "前方のゲートへ進もう。";
    std::string completeOperation = "前方のゲートへ進む";
    std::string practiceClearLabel = "練習クリア";
    std::string skipTextKeyboard = "SKIP → STAGE 1 [ENTER]";
    std::string skipTextGamepad = "SKIP → STAGE 1 [BACK / VIEW]";
    std::string moveOperationKeyboard = "マウス 4方向 ";
    std::string moveOperationGamepad = "スティックを4方向 ";
    std::string pitchInvertedSuffix = " [上下反転ON]";
    std::string defeatOperationKeyboard = "左クリック 射撃・撃破 ";
    std::string defeatOperationGamepad = "どちらかで射撃・撃破 ";
    std::string heatCoolOperation = "射撃を離して冷ます";
    std::string heatRaiseKeyboard = "1でアサルト → 左クリックを長押し";
    std::string heatRaiseGamepad = "LB / RBでアサルト → 射撃長押し";

    std::array<TrainingStepOverrideConfig, 4> steps;
};

struct TutorialSettingsConfig {
    OpeningQteSettings openingQte;
    CommPanelSettings commPanel;
    TrainingFlowSettings trainingFlow;
};

// 読み込み済みのチュートリアル設定を返す（初回は自動読み込み）。
const TutorialSettingsConfig& GetTutorialSettingsConfig();

// SettingsJson/Tutorial/ の各JSONファイルを再読み込みする。
void ReloadTutorialSettingsConfig();

// チュートリアル設定JSONの読み込み・保持・再読み込みを担当するローダークラス。
class TutorialConfigLoader final {
public:
    static const TutorialSettingsConfig& Get() { return GetTutorialSettingsConfig(); }
    static void Reload() { ReloadTutorialSettingsConfig(); }
};
