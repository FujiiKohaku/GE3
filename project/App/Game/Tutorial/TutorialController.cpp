#include "App/Game/Player/Player.h"
// チュートリアルの項目順・達成判定・説明文を管理する。画面表示はTutorialCommPanelへ任せる。
#include "TutorialController.h"
#include "App/Game/Config/TutorialConfigLoader.h"
#include "Engine/Input/Input.h"
#include "Engine/audio/SoundManager.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr int kMoveDirectionCount = 4;
constexpr float kMouseMoveToSecondsDivisor = 150.0f;
constexpr uint32_t kAllMoveDirectionsCompletedMask = (1u << kMoveDirectionCount) - 1u;
}

// 先頭の項目へ戻し、プレイヤーの現在状態を使って訓練を開始する。
void TutorialController::Initialize()
{
    stepIndex_ = 0;
    EnterStep();
}

// 現在手順を返す。
const TutorialController::StepData* TutorialController::GetCurrentStep() const
{
    if (IsComplete()) { return nullptr; }
    return &GetSteps()[stepIndex_];
}

// 撃破数や経過時間をリセットし、新しい項目の開始時点の状態を記録する。
void TutorialController::EnterStep()
{
    defeatedTargets_ = 0;
    stepTimeSeconds_ = 0.0f;
    successTimeSeconds_ = 0.0f;
    ResetStep();
}

// 方向入力・長押し・発熱などの達成記録を消し、前の項目の状態を持ち越さないようにする。
void TutorialController::ResetStep()
{
    hasAchievedStep_ = false;
    directionTimeSeconds_.fill(0.0f);
    completedDirections_ = 0;
    hasHeatRaised_ = false;
    hasPauseOpened_ = false;
}

// 入力とプレイヤーの状態を、項目の達成判定に必要な値へまとめる。
TutorialController::StepInput TutorialController::ReadStepInput(const Input& input, const Player& player) const
{
    StepInput state;
    state.isGamepadConnected = input.IsGamepadConnected();
    state.isUsingGamepad = input.IsUsingGamepad();
    state.isPitchInverted = input.IsGamepadPitchInverted();
    if (state.isUsingGamepad) {
        state.moveX = input.GetGamepadLeftStickX();
        state.moveY = input.GetGamepadLeftStickY();
    } else {
        state.moveX = static_cast<float>(input.GetMouseDeltaX());
        state.moveY = -static_cast<float>(input.GetMouseDeltaY());
    }
    state.heat = player.GetHeatRatio();
    state.isOverheated = player.IsOverheated();
    state.defeatedTargets = defeatedTargets_;
    return state;
}

// 成功表示中や武器が違う場合を除き、この項目で必要な標的数を返す。
int TutorialController::GetTargetCount() const
{
    const StepData* step = GetCurrentStep();
    if (step == nullptr || successTimeSeconds_ > 0.0f) { return 0; }
    return step->requiredKills;
}

// 移動中の対象があるかを返す。
bool TutorialController::HasMovingTargets() const
{
    const StepData* step = GetCurrentStep();
    return step != nullptr && step->hasMovingTargets;
}

// 達成判定と成功表示の待ち時間を進める。成功表示を終えたら次の項目へ移る。
void TutorialController::Update(const Input& input, const Player& player, float deltaTimeSeconds)
{
    if (IsComplete() || player.IsDead()) { return; }
    if (!std::isfinite(deltaTimeSeconds) || deltaTimeSeconds <= 0.0f) { return; }
    stepTimeSeconds_ += deltaTimeSeconds;
    // 成功の表示中は次の項目の判定を始めず、表示時間を確保する。
    if (successTimeSeconds_ > 0.0f) {
        successTimeSeconds_ -= deltaTimeSeconds;
        if (successTimeSeconds_ <= 0.0f) {
            ++stepIndex_;
            EnterStep();
        }
        return;
    }
    UpdateStep(ReadStepInput(input, player), deltaTimeSeconds);
    const auto& flow = TutorialConfigLoader::Get().trainingFlow;
    const StepData* currentStep = GetCurrentStep();
    bool isReadyToConfirm = stepTimeSeconds_ >= flow.minStepDurationSeconds;
    if (currentStep != nullptr && currentStep->type == StepType::Pause) {
        isReadyToConfirm = true;
    }
    // 素早く達成しても、説明を読むための最低時間を過ぎてから成功を表示する（ポーズ課題は戻った直後に即完了）。
    if (hasAchievedStep_ && isReadyToConfirm) {
        successTimeSeconds_ = flow.successDisplaySeconds;
        SoundManager::GetInstance()->Play("TutorialConfirm");
    }
}

// 項目の種類に応じて、移動・射撃・冷却・長押しなどの達成条件を調べる。
void TutorialController::UpdateStep(const StepInput& input, float deltaTimeSeconds)
{
    const StepData* step = GetCurrentStep();
    if (step == nullptr) { return; }
    switch (step->type) {
    case StepType::Move:
        UpdateMoveStep(input, deltaTimeSeconds);
        break;
    case StepType::DefeatTargets:
        hasAchievedStep_ = hasAchievedStep_ || input.defeatedTargets >= step->requiredKills;
        break;
    case StepType::Heat: {
        const auto& flow = TutorialConfigLoader::Get().trainingFlow;
        hasHeatRaised_ = hasHeatRaised_ || input.heat >= flow.heatRaiseThreshold;
        hasAchievedStep_ = hasAchievedStep_ || (hasHeatRaised_ && input.heat <= flow.heatCoolThreshold && !input.isOverheated);
        break;
    }
    case StepType::Pause:
        hasAchievedStep_ = hasAchievedStep_ || hasPauseOpened_;
        break;
    }
}

// 左右・上下の各方向を十分に入力したかを記録し、四方向が揃ったら達成にする。
void TutorialController::UpdateMoveStep(const StepInput& input, float deltaTimeSeconds)
{
    const auto& flow = TutorialConfigLoader::Get().trainingFlow;
    const float values[] = { -input.moveX, input.moveX, input.moveY, -input.moveY };
    float threshold = 0.0f;
    if (input.isUsingGamepad) { threshold = flow.gamepadMoveThreshold; }
    for (int directionIndex = 0; directionIndex < kMoveDirectionCount; ++directionIndex) {
        if (values[directionIndex] > threshold) {
            float directionTimeSeconds = values[directionIndex] / kMouseMoveToSecondsDivisor;
            if (input.isUsingGamepad) { directionTimeSeconds = deltaTimeSeconds; }
            directionTimeSeconds_[directionIndex] += directionTimeSeconds;
            if (directionTimeSeconds_[directionIndex] >= flow.moveDirectionHoldSeconds) {
                completedDirections_ |= 1u << directionIndex;
            }
        }
    }
    hasAchievedStep_ = hasAchievedStep_ || completedDirections_ == kAllMoveDirectionsCompletedMask;
}

// ポーズの練習中だけ、手動でポーズを開いた事実を記録する。
void TutorialController::NotifyManualPauseOpened()
{
    const StepData* step = GetCurrentStep();
    if (step != nullptr && step->type == StepType::Pause && successTimeSeconds_ <= 0.0f) {
        hasPauseOpened_ = true;
    }
}

// 成功表示中の項目も完了数に含め、全項目数を超えない値を返す。
int TutorialController::GetCompletedCount() const
{
    int completedCount = stepIndex_;
    if (successTimeSeconds_ > 0.0f) { ++completedCount; }
    return (std::min)(kStepCount, completedCount);
}

// 標的練習中はレール進行を止め、それ以外でも次のチェックポイントを越えないようにする。
float TutorialController::LimitRailDistance(float distance) const
{
    const StepData* step = GetCurrentStep();
    if (step == nullptr) { return distance; }
    if (GetTargetCount() > 0 || step->shouldHoldRail) { return 0.0f; }
    return (std::min)(distance, step->checkpointDistance);
}

// タイトルを返す。
std::string TutorialController::GetTitle() const
{
    const StepData* step = GetCurrentStep();
    if (step == nullptr) { return TutorialConfigLoader::Get().trainingFlow.completeTitle; }
    return "トレーニング " + std::to_string(stepIndex_ + 1) + " / " + std::to_string(kStepCount) + "　" + step->title;
}

// 操作説明テキストを返す。
std::string TutorialController::GetInstructionText(const Input& input) const
{
    const StepData* step = GetCurrentStep();
    if (step == nullptr) { return TutorialConfigLoader::Get().trainingFlow.completeInstruction; }
    if (successTimeSeconds_ > 0.0f) { return {}; }
    if (input.IsGamepadConnected()) { return step->gamepadInstruction; }
    return step->keyboardInstruction;
}

// 操作を返す。
std::string TutorialController::GetOperation(const Input& input, const Player& player) const
{
    const auto& flow = TutorialConfigLoader::Get().trainingFlow;
    if (IsComplete()) { return flow.completeOperation; }
    if (successTimeSeconds_ > 0.0f) { return flow.practiceClearLabel; }
    return GetStepOperation(ReadStepInput(input, player));
}

// 進捗や入力機器に合わせて、現在行う操作を説明する文章を作る。
std::string TutorialController::GetStepOperation(const StepInput& input) const
{
    const auto& flow = TutorialConfigLoader::Get().trainingFlow;
    const StepData* step = GetCurrentStep();
    if (step == nullptr) { return flow.completeOperation; }
    switch (step->type) {
    case StepType::Move: {
        int count = 0;
        for (int directionIndex = 0; directionIndex < kMoveDirectionCount; ++directionIndex) {
            if (completedDirections_ & (1u << directionIndex)) { ++count; }
        }
        std::string operation = flow.moveOperationKeyboard;
        if (input.isGamepadConnected) { operation = flow.moveOperationGamepad; }
        operation += std::to_string(count) + "/" + std::to_string(kMoveDirectionCount);
        if (input.isGamepadConnected && input.isPitchInverted) { operation += flow.pitchInvertedSuffix; }
        return operation;
    }
    case StepType::DefeatTargets: {
        std::string operation = flow.defeatOperationKeyboard;
        if (input.isGamepadConnected) { operation = flow.defeatOperationGamepad; }
        return operation + std::to_string(input.defeatedTargets) + "/" + std::to_string(step->requiredKills);
    }
    case StepType::Heat:
        if (hasHeatRaised_) { return flow.heatCoolOperation; }
        if (input.isGamepadConnected) { return flow.heatRaiseGamepad; }
        return flow.heatRaiseKeyboard;
    default:
        if (input.isGamepadConnected) { return step->gamepadOperation; }
        return step->keyboardOperation;
    }
}

// ボタンヒントを返す。
std::vector<std::string> TutorialController::GetButtonHints(const Input& input) const
{
    if (!input.IsGamepadConnected() || IsComplete() || successTimeSeconds_ > 0.0f) { return {}; }
    return GetStepButtonHints();
}

// 発熱後の案内変更を含め、現在の項目に表示するボタン一覧を返す。
std::vector<std::string> TutorialController::GetStepButtonHints() const
{
    const StepData* step = GetCurrentStep();
    if (step == nullptr) { return {}; }
    if (step->type == StepType::Heat && hasHeatRaised_) { return { "A", "RT" }; }
    return step->buttonHints;
}

// 進捗で変わる文章も先に集め、プレイ中の文字アトラス生成による停止を避ける。
std::string TutorialController::GetGlyphText()
{
    std::string glyphText =
        "トレーニング準備中 トレーニング開始 トレーニング完了 // ゲート開放 "
        "ステージ1へ出撃 TRAINING AI ONLINE "
        "SKIP → STAGE 1 [BACK / VIEW] [ENTER] 0123456789 /　"
        "完了 練習中 練習クリア 前方のゲートへ進もう。 前方のゲートへ進む "
        "X 長押しで防御 左SHIFT / 右クリック 防御成功 離すとシールドが回復";
    TutorialController tutorial;
    for (int stepIndex = 0; stepIndex < kStepCount; ++stepIndex) {
        tutorial.stepIndex_ = stepIndex;
        const StepData& data = GetSteps()[stepIndex];
        glyphText += data.title + data.keyboardInstruction + data.gamepadInstruction +
            data.keyboardOperation + data.gamepadOperation;
        for (const std::string& button : data.buttonHints) { glyphText += button; }
        for (int deviceIndex = 0; deviceIndex < 2; ++deviceIndex) {
            StepInput input;
            input.isGamepadConnected = deviceIndex == 1;
            input.isUsingGamepad = input.isGamepadConnected;
            input.isPitchInverted = true;
            tutorial.ResetStep();
            glyphText += tutorial.GetStepOperation(input);
            input.heat = 0.5f;
            tutorial.UpdateStep(input, 0.0f);
            glyphText += tutorial.GetStepOperation(input);
            for (const std::string& button : tutorial.GetStepButtonHints()) { glyphText += button; }
        }
    }
    return glyphText;
}

// 全項目の設定を TrainingFlow.json から反映して返す。
const std::array<TutorialController::StepData, TutorialController::kStepCount>& TutorialController::GetSteps()
{
    static std::array<StepData, kStepCount> steps {};
    const auto& flowSteps = TutorialConfigLoader::Get().trainingFlow.steps;
    constexpr std::array<StepType, kStepCount> kTypes = {
        StepType::Move, StepType::DefeatTargets, StepType::Heat, StepType::Pause
    };
    for (size_t i = 0; i < kStepCount; ++i) {
        const auto& src = flowSteps[i];
        steps[i] = StepData {
            kTypes[i],
            src.title,
            src.keyboardInstruction,
            src.gamepadInstruction,
            src.keyboardOperation,
            src.gamepadOperation,
            src.buttonHints,
            src.requiredKills,
            src.hasMovingTargets,
            src.checkpointDistance,
            src.shouldHoldRail
        };
    }
    return steps;
}
