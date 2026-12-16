// チュートリアル・導入QTE・通信パネルの設定を SettingsJson/Tutorial/ から読み込む設定ローダー。
#include "App/Game/Config/TutorialSettingsConfig.h"
#include "App/Game/Config/JsonReadHelper.h"
#include <algorithm>

namespace {
using namespace JsonReadHelper;
constexpr const char* kOpeningQtePath = "resources/SettingsJson/Tutorial/OpeningQte.json";
constexpr const char* kCommPanelPath = "resources/SettingsJson/Tutorial/CommPanel.json";
constexpr const char* kTrainingFlowPath = "resources/SettingsJson/Tutorial/TrainingFlow.json";

TutorialSettingsConfig gTutorialSettings;
bool gIsTutorialSettingsLoaded = false;

TutorialSettingsConfig MakeDefaultTutorialSettings()
{
    TutorialSettingsConfig cfg;
    cfg.trainingFlow.steps = {{
        { "移動", "マウスを上下左右に動かそう。", "左スティックを上下左右に倒そう。", "", "", { "LS" }, 0, false, 180.0f, false },
        { "射撃", "左クリック長押しで敵を3体倒そう。", "AかRTを長押しして敵を3体倒そう。", "", "", { "A", "RT" }, 3, true, 450.0f, false },
        { "オーバーヒート", "アサルトを連射して熱をためよう。\n射撃を離すと冷める。", "アサルトを連射して熱をためよう。\n射撃を離すと冷める。", "", "", { "A", "RT" }, 0, false, 450.0f, true },
        { "ポーズ", "TABでポーズし、もう一度TABで戻ろう。", "メニューボタンでポーズし、Bで戻ろう。", "TABでポーズ", "ポーズ", { "MENU" }, 0, false, 2400.0f, false },
    }};
    return cfg;
}

void LoadOpeningQte(OpeningQteSettings& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kOpeningQtePath, root, "TutorialSettingsConfig")) {
        return;
    }
    if (const auto it = root.find("ShieldQte"); it != root.end() && it->is_object()) {
        const auto& s = *it;
        ReadFloat(s, "EntrySeconds", dst.shield.entrySeconds, 0.05f);
        ReadFloat(s, "SpawnDistance", dst.shield.spawnDistance, 1.0f);
        ReadFloat(s, "SlowDistance", dst.shield.slowDistance, 1.0f);
        ReadFloat(s, "BulletSpeed", dst.shield.bulletSpeed, 1.0f);
        ReadFloat(s, "SlowTimeScale", dst.shield.slowTimeScale, 0.01f);
        ReadFloat(s, "HoldTimeScale", dst.shield.holdTimeScale, 0.01f);
        ReadFloat(s, "ReleaseSlowTimeScale", dst.shield.releaseSlowTimeScale, 0.01f);
        ReadFloat(s, "ReleaseTimeoutSeconds", dst.shield.releaseTimeoutSeconds, 0.1f);
        ReadFloat(s, "HitstopSeconds", dst.shield.hitstopSeconds, 0.0f);
        ReadFloat(s, "HitstopTimeScale", dst.shield.hitstopTimeScale, 0.005f);
        ReadFloat(s, "SuccessSeconds", dst.shield.successSeconds, 0.05f);
        ReadFloat(s, "VignetteStrength", dst.shield.vignetteStrength, 0.0f);
    }
    if (const auto it = root.find("HomingQte"); it != root.end() && it->is_object()) {
        const auto& h = *it;
        ReadFloat(h, "DelaySeconds", dst.homing.delaySeconds, 0.0f);
        ReadFloat(h, "EntrySeconds", dst.homing.entrySeconds, 0.05f);
        ReadFloat(h, "EntryMaxStaggerSeconds", dst.homing.entryMaxStaggerSeconds, 0.0f);
        ReadFloat(h, "SlowTimeScale", dst.homing.slowTimeScale, 0.01f);
        ReadFloat(h, "VignetteStrength", dst.homing.vignetteStrength, 0.0f);
        ReadFloat(h, "BarrageTimeoutSeconds", dst.homing.barrageTimeoutSeconds, 0.1f);
        ReadFloat(h, "ClearSeconds", dst.homing.clearSeconds, 0.05f);
        ReadFloat(h, "FormationForwardDistance", dst.homing.formationForwardDistance, 10.0f);
        ReadFloat(h, "FormationEnemyHp", dst.homing.formationEnemyHp, 1.0f);
    }
    if (const auto it = root.find("Colors"); it != root.end() && it->is_object()) {
        const auto& c = *it;
        ReadVec4(c, "Danger", dst.colors.danger);
        ReadVec4(c, "Cyan", dst.colors.cyan);
        ReadVec4(c, "Homing", dst.colors.homing);
        ReadVec4(c, "Gold", dst.colors.gold);
        ReadVec4(c, "Text", dst.colors.text);
        ReadVec4(c, "TextOutline", dst.colors.textOutline);
    }
}

void LoadCommPanel(CommPanelSettings& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kCommPanelPath, root, "TutorialSettingsConfig")) {
        return;
    }
    if (const auto it = root.find("Frame"); it != root.end() && it->is_object()) {
        const auto& f = *it;
        ReadFloat(f, "NormalWidth", dst.normalWidth, 100.0f);
        ReadFloat(f, "NormalHeight", dst.normalHeight, 40.0f);
        ReadFloat(f, "CompactWidth", dst.compactWidth, 100.0f);
        ReadFloat(f, "CompactHeight", dst.compactHeight, 40.0f);
        ReadFloat(f, "BottomMargin", dst.bottomMargin, 0.0f);
        ReadFloat(f, "FadeSpeed", dst.fadeSpeed, 0.5f);
    }
    if (const auto it = root.find("Labels"); it != root.end() && it->is_object()) {
        const auto& l = *it;
        ReadString(l, "Header", dst.headerLabel);
        ReadString(l, "StatusInProgress", dst.statusInProgress);
        ReadString(l, "StatusComplete", dst.statusComplete);
        ReadString(l, "PracticeClearTrigger", dst.practiceClearTrigger);
    }
    if (const auto it = root.find("Layout"); it != root.end() && it->is_object()) {
        const auto& l = *it;
        ReadFloat(l, "MessageLeft", dst.messageLeft, 0.0f);
        ReadFloat(l, "MessageY", dst.messageY, 0.0f);
        ReadFloat(l, "MessageWithGaugeY", dst.messageWithGaugeY, 0.0f);
        ReadFloat(l, "MessageFontSize", dst.messageFontSize, 6.0f);
        ReadFloat(l, "MessageMaxWidth", dst.messageMaxWidth, 40.0f);
        ReadFloat(l, "MessageLineSpacing", dst.messageLineSpacing, 0.0f);
        ReadFloat(l, "GaugeWidth", dst.gaugeWidth, 20.0f);
        ReadFloat(l, "GaugeHeight", dst.gaugeHeight, 1.0f);
        ReadFloat(l, "GaugeY", dst.gaugeY, 0.0f);
        ReadFloat(l, "HeaderX", dst.headerX, 0.0f);
        ReadFloat(l, "HeaderY", dst.headerY, 0.0f);
        ReadFloat(l, "HeaderFontSize", dst.headerFontSize, 6.0f);
        ReadFloat(l, "StatusX", dst.statusX, 0.0f);
        ReadFloat(l, "StatusY", dst.statusY, 0.0f);
        ReadFloat(l, "StatusFontSize", dst.statusFontSize, 6.0f);
        ReadFloat(l, "OperationFontSize", dst.operationFontSize, 6.0f);
        ReadFloat(l, "OperationCompleteFontSize", dst.operationCompleteFontSize, 6.0f);
        ReadFloat(l, "PipStepX", dst.pipStepX, 2.0f);
        ReadFloat(l, "PipWidth", dst.pipWidth, 2.0f);
        ReadFloat(l, "PipHeight", dst.pipHeight, 2.0f);
    }
    if (const auto it = root.find("Colors"); it != root.end() && it->is_object()) {
        const auto& c = *it;
        ReadVec4(c, "Cyan", dst.cyan);
        ReadVec4(c, "HeaderBadgeText", dst.headerBadgeText);
        ReadVec4(c, "SuccessTint", dst.successTint);
        ReadVec4(c, "SuccessAccent", dst.successAccent);
        ReadVec4(c, "GaugeBackground", dst.gaugeBackground);
        ReadVec4(c, "StatusNormal", dst.statusNormal);
        ReadVec4(c, "MessageText", dst.messageText);
        ReadVec4(c, "OperationText", dst.operationText);
    }
}

void LoadTrainingFlow(TrainingFlowSettings& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kTrainingFlowPath, root, "TutorialSettingsConfig")) {
        return;
    }
    if (const auto it = root.find("Space"); it != root.end() && it->is_object()) {
        const auto& s = *it;
        ReadFloat(s, "TrainingRailLength", dst.trainingRailLength, 100.0f);
        ReadFloat(s, "TrainingRoomRise", dst.trainingRoomRise, 0.0f);
        ReadFloat(s, "TrainingDescentHorizontalLength", dst.trainingDescentHorizontalLength, 100.0f);
        ReadFloat(s, "TrainingCruiseSpeed", dst.trainingCruiseSpeed, 0.05f);
        ReadFloat(s, "GateApproachSpeed", dst.gateApproachSpeed, 0.1f);
        ReadFloat(s, "GateApproachEaseDistance", dst.gateApproachEaseDistance, 1.0f);
        ReadFloat(s, "GateViewingDistance", dst.gateViewingDistance, 10.0f);
        ReadFloat(s, "GateOpeningDurationSeconds", dst.gateOpeningDurationSeconds, 0.1f);
        ReadFloat(s, "GateOpenHoldSeconds", dst.gateOpenHoldSeconds, 0.0f);
        ReadFloat(s, "GateFlyThroughSpeed", dst.gateFlyThroughSpeed, 0.1f);
        ReadFloat(s, "RetireGeometryDistance", dst.retireGeometryDistance, 1.0f);
    }
    if (const auto it = root.find("Timing"); it != root.end() && it->is_object()) {
        const auto& t = *it;
        ReadFloat(t, "MinStepDurationSeconds", dst.minStepDurationSeconds, 0.0f);
        ReadFloat(t, "SuccessDisplaySeconds", dst.successDisplaySeconds, 0.1f);
        ReadFloat(t, "MoveDirectionHoldSeconds", dst.moveDirectionHoldSeconds, 0.01f);
        ReadFloat(t, "GamepadMoveThreshold", dst.gamepadMoveThreshold, 0.01f);
        ReadFloat(t, "HeatRaiseThreshold", dst.heatRaiseThreshold, 0.01f);
        ReadFloat(t, "HeatCoolThreshold", dst.heatCoolThreshold, 0.0f);
    }
    if (const auto it = root.find("Messages"); it != root.end() && it->is_object()) {
        const auto& m = *it;
        ReadString(m, "CompleteTitle", dst.completeTitle);
        ReadString(m, "CompleteInstruction", dst.completeInstruction);
        ReadString(m, "CompleteOperation", dst.completeOperation);
        ReadString(m, "PracticeClearLabel", dst.practiceClearLabel);
        ReadString(m, "SkipTextKeyboard", dst.skipTextKeyboard);
        ReadString(m, "SkipTextGamepad", dst.skipTextGamepad);
        ReadString(m, "MoveOperationKeyboard", dst.moveOperationKeyboard);
        ReadString(m, "MoveOperationGamepad", dst.moveOperationGamepad);
        ReadString(m, "PitchInvertedSuffix", dst.pitchInvertedSuffix);
        ReadString(m, "DefeatOperationKeyboard", dst.defeatOperationKeyboard);
        ReadString(m, "DefeatOperationGamepad", dst.defeatOperationGamepad);
        ReadString(m, "HeatCoolOperation", dst.heatCoolOperation);
        ReadString(m, "HeatRaiseKeyboard", dst.heatRaiseKeyboard);
        ReadString(m, "HeatRaiseGamepad", dst.heatRaiseGamepad);
    }
    if (const auto it = root.find("Steps"); it != root.end() && it->is_array()) {
        const size_t count = (std::min)(dst.steps.size(), it->size());
        for (size_t i = 0; i < count; ++i) {
            const auto& entry = (*it)[i];
            if (!entry.is_object()) {
                continue;
            }
            auto& step = dst.steps[i];
            ReadString(entry, "Title", step.title);
            ReadString(entry, "KeyboardInstruction", step.keyboardInstruction);
            ReadString(entry, "GamepadInstruction", step.gamepadInstruction);
            ReadString(entry, "KeyboardOperation", step.keyboardOperation);
            ReadString(entry, "GamepadOperation", step.gamepadOperation);
            ReadIntMin(entry, "RequiredKills", step.requiredKills, 0);
            ReadBool(entry, "HasMovingTargets", step.hasMovingTargets);
            ReadFloat(entry, "CheckpointDistance", step.checkpointDistance, 0.0f);
            ReadBool(entry, "ShouldHoldRail", step.shouldHoldRail);
            if (const auto hIt = entry.find("ButtonHints"); hIt != entry.end() && hIt->is_array()) {
                step.buttonHints.clear();
                for (const auto& h : *hIt) {
                    if (h.is_string()) {
                        step.buttonHints.push_back(h.get<std::string>());
                    }
                }
            }
        }
    }
}
} // namespace

const TutorialSettingsConfig& GetTutorialSettingsConfig()
{
    if (!gIsTutorialSettingsLoaded) {
        ReloadTutorialSettingsConfig();
    }
    return gTutorialSettings;
}

void ReloadTutorialSettingsConfig()
{
    TutorialSettingsConfig loaded = MakeDefaultTutorialSettings();
    LoadOpeningQte(loaded.openingQte);
    LoadCommPanel(loaded.commPanel);
    LoadTrainingFlow(loaded.trainingFlow);
    gTutorialSettings = std::move(loaded);
    gIsTutorialSettingsLoaded = true;
}
