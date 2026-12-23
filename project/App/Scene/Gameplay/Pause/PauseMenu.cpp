#include "App/Scene/Gameplay/Pause/PauseMenu.h"

#include "App/Game/Camera/CameraPreferences.h"
#include "App/Game/Player/Aim/PlayerAim.h"
#include "App/Scene/Common/SceneManager.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/audio/SoundManager.h"
#include "Engine/Capture/GifRecordingManager.h"
#include "Engine/Input/Input.h"
#include "Engine/Math/Easing.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
float gSharedMouseSensitivity = 1.0f;
constexpr char kPauseMenuSettingsPath[] = "resources/SettingsJson/PauseMenu.json";
constexpr Vector2 kCenterAnchor { 0.5f, 0.5f };
constexpr Vector2 kLeftAnchor { 0.0f, 0.5f };
constexpr Vector2 kTopLeftAnchor { 0.0f, 0.0f };
constexpr float kCenterSlashRotation = 0.28f;
constexpr float kMinSharedMouseSensitivity = 0.5f;
constexpr float kMaxSharedMouseSensitivity = 2.0f;
constexpr float kSensitivityButtonStep = 0.1f;
constexpr int kRenderQualityCycleCount = 3;

// 選択時バースト羽パーティクル定数
constexpr float kBurstAirDragRate = 3.4f;
constexpr float kBurstStrongSpeedScale = 1.25f;
constexpr float kBurstStrongSizeScale = 1.15f;
constexpr float kBurstGravityAcceleration = 42.0f;
constexpr float kBurstFadeInSeconds = 0.05f;
constexpr float kBurstFadeOutStartRatio = 0.35f;
constexpr float kBurstFadeOutDurationRatio = 0.65f;
constexpr float kBurstWidthBaseRatio = 0.72f;
constexpr float kBurstWidthPopRatio = 0.28f;

// 選択中プレートのリアクション・待機揺れ定数
constexpr float kSelectionDampingRate = 13.5f;
constexpr float kSelectionScaleXAmplitude = 0.24f;
constexpr float kSelectionScaleXFrequency = 19.0f;
constexpr float kSelectionScaleYAmplitude = 0.22f;
constexpr float kSelectionScaleYFrequency = 21.0f;
constexpr float kSelectionSlideDecayRate = 15.0f;
constexpr float kSelectionTiltAmplitude = -0.045f;
constexpr float kSelectionTiltFrequency = 17.0f;
constexpr float kSelectionIdleFloatAmplitude = 1.4f;
constexpr float kSelectionIdleFloatFrequency = 2.4f;
constexpr float kSelectionIdleTiltAmplitude = 0.006f;
constexpr float kSelectionIdleTiltFrequency = 1.9f;
constexpr float kSelectionFlashBaseScale = 1.02f;
constexpr float kSelectionFlashExpandScale = 0.14f;
constexpr float kSelectionRowSlideFollowRatio = 0.42f;

// ポーズスプライトを作成する。
std::unique_ptr<Sprite> CreatePauseSprite(const Vector2& position, const Vector2& size, const Vector4& color)
{
    auto sprite = std::make_unique<Sprite>();
    sprite->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    sprite->SetPosition(position);
    sprite->SetSize(size);
    sprite->SetColor(color);
    sprite->Update();
    return sprite;
}

// ポーズテキストを作成する。
std::unique_ptr<Text> CreatePauseText(const char* fontPath, const Vector2& anchor,
    const Vector2& position, float size, const Vector4& color)
{
    auto text = std::make_unique<Text>();
    text->Initialize(fontPath);
    text->SetAnchorPoint(anchor);
    text->SetPosition(position);
    text->SetFontSize(size);
    text->SetColor(color);
    return text;
}

constexpr const char* kAntiAliasingNames[] = { "OFF", "DLAA", "FXAA", "DLAA + FXAA", "TAA", "TAA + FXAA" };
constexpr const char* kRenderQualityNames[] = { "高品質", "標準", "軽量", "カスタム" };

// BGM音量を調整する。
void AdjustBgmVolume(float amount)
{
    auto* sound = SoundManager::GetInstance();
    sound->SetBgmVolume(sound->GetBgmVolume() + amount);
}

// SE音量を調整し、確認音を鳴らす。
void AdjustSeVolume(float amount)
{
    auto* sound = SoundManager::GetInstance();
    sound->SetSeVolume(sound->GetSeVolume() + amount);
    sound->Play("PauseToggle");
}

// ゲームパッドピッチのオンとオフを切り替える。
void ToggleGamepadPitch()
{
    Input::GetInstance()->ToggleGamepadPitchInverted();
}

// アンチエイリアシングを順に切り替える。
void CycleAntiAliasing(int direction)
{
    if (auto* renderer = SceneManager::GetInstance()->GetRenderer()) {
        renderer->CycleAntiAliasing(direction);
    }
}

// 描画品質を順に切り替える。
void CycleRenderQuality(int direction)
{
    auto* renderer = SceneManager::GetInstance()->GetRenderer();
    if (!renderer) { return; }

    const auto currentQuality = renderer->GetRenderQualityPreset();
    if (currentQuality == RenderQualityPreset::Custom) {
        auto nextQuality = RenderQualityPreset::Quality;
        if (direction < 0) {
            nextQuality = RenderQualityPreset::Performance;
        }
        renderer->SetRenderQualityPreset(nextQuality);
        return;
    }

    int step = 1;
    if (direction < 0) {
        step = 2;
    }
    const int nextQuality = (static_cast<int>(currentQuality) + step) % kRenderQualityCycleCount;
    renderer->SetRenderQualityPreset(static_cast<RenderQualityPreset>(nextQuality));
}

// ウィンドウへ終了メッセージを送り、安全にゲームを終了する。
void RequestExitGame()
{
    if (WinApp* window = WinApp::GetInstance()) {
        if (HWND hwnd = window->GetHwnd()) {
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
        }
    }
}
}

// ポーズメニューを初期化する。
void PauseMenu::Initialize(const char* fontPath, PauseMenuSettingsActions settingsActions)
{
    settings_ = LoadPauseMenuSettings(kPauseMenuSettingsPath);
    selectionIdleTimeSeconds_ = (std::max)(kMinimumSelectionIdleTimeSeconds, settings_.selection.flashDurationSeconds);
    for (const auto& feather : settings_.selection.burstFeathers) {
        selectionIdleTimeSeconds_ = (std::max)(selectionIdleTimeSeconds_, feather.durationSeconds);
    }
    selectionReactTimeSeconds_ = selectionIdleTimeSeconds_;
    const auto& layout = settings_.layout;
    const auto& style = settings_.style;
    const auto& gauge = settings_.gauge;
    const auto& selection = settings_.selection;

    context_.changeState = std::bind_front(&PauseMenu::ChangeState, this);
    context_.menuActions = {
        std::bind_front(&PauseMenu::ChooseAction, this, PauseMenuAction::Resume),
        std::bind_front(&PauseMenu::ChooseAction, this, PauseMenuAction::Retry),
        std::bind_front(&PauseMenu::ChangeState, this, PauseViewState::Settings, 0),
        std::bind_front(&PauseMenu::ChooseAction, this, PauseMenuAction::ReturnToTitle)
    };
    context_.adjustPad = PlayerAim::AdjustGamepadAimSensitivity;
    context_.adjustMouse = std::move(settingsActions.adjustMouseSensitivity);
    context_.adjustBgm = AdjustBgmVolume;
    context_.adjustSe = AdjustSeVolume;
    context_.togglePitch = ToggleGamepadPitch;
    context_.toggleControl = std::move(settingsActions.toggleControlMode);
    context_.cycleCameraPreset = std::move(settingsActions.cycleCameraPreset);
    context_.adjustCameraDistance = std::move(settingsActions.adjustCameraDistance);
    context_.adjustCameraFov = std::move(settingsActions.adjustCameraFov);
    context_.cycleAntiAliasing = CycleAntiAliasing;
    context_.cycleRenderQuality = CycleRenderQuality;
    context_.exitGame = RequestExitGame;

    transition_.Initialize(settings_.transition);
    settingsBackdropSprite_ = CreatePauseSprite({}, { WinApp::kClientWidth, WinApp::kClientHeight },
        settings_.style.backdropColor);
    settingsAccentSprites_[0] = CreatePauseSprite(layout.wingPanelCenterPixels, layout.wingPanelSizePixels,
        style.wingPanelColor);
    settingsAccentSprites_[1] = CreatePauseSprite(kPauseSlashCenterPixels, layout.diagonalAccentSizePixels,
        style.diagonalAccentColor);
    const float headingY = layout.headingYPixels;
    const float headingX = CalculatePauseAlignedX(headingY, layout.rows);
    const float underlineY = headingY + layout.headingUnderlineGapPixels;
    settingsAccentSprites_[2] = CreatePauseSprite({ CalculatePauseAlignedX(underlineY, layout.rows), underlineY },
        layout.headingUnderlineSizePixels, style.accentColor);
    settingsAccentSprites_[0]->SetRotation(layout.wingPanelRotationRadians);
    settingsAccentSprites_[1]->SetRotation(kCenterSlashRotation);
    for (size_t i = 0; i < 2; ++i) {
        settingsAccentSprites_[i]->SetAnchorPoint(kCenterAnchor);
        settingsAccentSprites_[i]->Update();
    }
    const auto& initialState = GetPauseState(PauseViewState::Menu);
    const PauseDisplay initialDisplay = initialState.GetDisplay({});
    const auto firstRow = GetPauseRowRect(PauseViewState::Menu, 0, layout.rows);
    const auto lastRow = GetPauseRowRect(PauseViewState::Menu, initialState.GetRowCount() - 1, layout.rows);
    const float dividerY = lastRow.y + lastRow.height + layout.dividerGapPixels;
    const float dividerX = CalculatePauseAlignedX(dividerY, layout.rows);
    const float hintY = dividerY + layout.hintGapPixels;
    headingText_ = CreatePauseText(fontPath, kLeftAnchor, { headingX, headingY }, layout.headingFontSizePixels, style.labelColor);
    hintText_ = CreatePauseText(fontPath, kTopLeftAnchor,
        { CalculatePauseAlignedX(hintY, layout.rows), hintY }, layout.hintFontSizePixels, style.hintColor);
    headingText_->SetText(initialDisplay.title);
    headingText_->Update();
    hintText_->SetText(initialDisplay.hint);
    hintText_->SetMaxWidth(firstRow.width);
    hintText_->Update();

    dividerSprite_ = CreatePauseSprite({ dividerX, dividerY }, { firstRow.width, layout.dividerThicknessPixels },
        style.dividerColor);
    selectedRowFlashSprite_ = std::make_unique<Sprite>();
    selectedRowFlashSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsSelectedFeather.png");
    selectedRowFlashSprite_->SetAnchorPoint(kCenterAnchor);
    selectedRowFlashSprite_->SetSize({ firstRow.width + selection.featherExtraWidthPixels, selection.featherHeightPixels });
    selectedRowFlashSprite_->SetPosition({ firstRow.x + firstRow.width * 0.5f + selection.featherCenterOffsetXPixels,
        firstRow.y + firstRow.height * 0.5f });
    selectedRowFlashSprite_->SetColor({ selection.flashColor.x, selection.flashColor.y, selection.flashColor.z, 0.0f });
    selectedRowFlashSprite_->Update();

    selectedRowFeatherSprite_ = std::make_unique<Sprite>();
    selectedRowFeatherSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsSelectedFeather.png");
    selectedRowFeatherSprite_->SetAnchorPoint(kCenterAnchor);
    selectedRowFeatherSprite_->SetSize({ firstRow.width + selection.featherExtraWidthPixels, selection.featherHeightPixels });
    selectedRowFeatherSprite_->SetPosition({ firstRow.x + firstRow.width * 0.5f + selection.featherCenterOffsetXPixels,
        firstRow.y + firstRow.height * 0.5f });
    selectedRowFeatherSprite_->Update();

    for (auto& burst : selectionBurstSprites_) {
        burst = std::make_unique<Sprite>();
        burst->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/SettingsFeather.png");
        burst->SetAnchorPoint(kCenterAnchor);
        burst->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
        burst->Update();
    }

    for (auto& rowGauge : sensitivityGaugeSprites_) {
        rowGauge.resize(static_cast<size_t>(gauge.segmentCount));
        for (auto& segment : rowGauge) {
            segment = CreatePauseSprite({}, gauge.segmentSizePixels, style.gaugeInactiveColor);
            segment->SetAnchorPoint(kCenterAnchor);
            segment->SetRotation(gauge.segmentRotationRadians);
            segment->Update();
        }
    }

    for (int row = 0; row < static_cast<int>(rowSprites_.size()); ++row) {
        const auto rect = GetPauseRowRect(PauseViewState::Menu, row, layout.rows);
        const auto detail = GetPauseDetailRect(PauseViewState::Menu, row, layout.rows);
        const float centerY = rect.y + rect.height * 0.5f;
        rowSprites_[row] = CreatePauseSprite({ rect.x, rect.y }, { rect.width, rect.height }, style.unselectedRowColor);
        rowTexts_[row] = CreatePauseText(fontPath, kLeftAnchor, { rect.x + layout.rowLabelInsetPixels, centerY },
            layout.rowLabelFontSizePixels, style.labelColor);
        detailSprites_[row] = CreatePauseSprite({ detail.x, detail.y }, { detail.width, detail.height }, style.detailColor);
        detailTexts_[row] = CreatePauseText(fontPath, kCenterAnchor,
            { detail.x + detail.width * 0.5f, centerY }, layout.detailFontSizePixels, style.hintColor);
        rowTexts_[row]->SetText(initialDisplay.rows[row]);
        rowTexts_[row]->Update();
        detailTexts_[row]->SetText(initialDisplay.rowDetails[row]);
        detailTexts_[row]->Update();
    }
    rowSprites_.front()->SetColor(settings_.style.selectedRowColor);

    for (int index = 0; index < static_cast<int>(adjustmentSprites_.size()); ++index) {
        int direction = 1;
        const char* buttonLabel = "+";
        if (index % 2 == 0) {
            direction = -1;
            buttonLabel = "−";
        }
        const auto rect = GetPauseAdjustmentRect(index / 2, direction, layout.rows);
        adjustmentSprites_[index] = CreatePauseSprite({ rect.x, rect.y }, { rect.width, rect.height }, style.adjustmentColor);
        auto& text = adjustmentTexts_[index];
        text = CreatePauseText(fontPath, kCenterAnchor,
            { rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f }, layout.adjustmentLabelFontSizePixels,
            style.labelColor);
        text->SetText(buttonLabel);
        text->Update();
    }
}

// ポーズ要求を返す。
PauseRequest PauseMenu::GetPauseRequest(const Input* input)
{
    if (!input) { return PauseRequest::None; }
    if (input->WasActiveGamepadDisconnected()) {
        return PauseRequest::ControllerDisconnected;
    }
    if (input->IsKeyTrigger(DIK_TAB) || input->IsKeyTrigger(DIK_ESCAPE) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_START)) {
        return PauseRequest::Toggle;
    }
    return PauseRequest::None;
}

float PauseMenu::GetSharedMouseSensitivity()
{
    return gSharedMouseSensitivity;
}

void PauseMenu::SetSharedMouseSensitivity(float sensitivity)
{
    gSharedMouseSensitivity = std::clamp(sensitivity, kMinSharedMouseSensitivity, kMaxSharedMouseSensitivity);
}

float PauseMenu::AdjustSharedMouseSensitivity(float amount)
{
    gSharedMouseSensitivity = std::clamp(gSharedMouseSensitivity + amount, kMinSharedMouseSensitivity, kMaxSharedMouseSensitivity);
    return gSharedMouseSensitivity;
}

// ポーズメニューを初期状態に戻す。
void PauseMenu::Reset(bool animateOpening)
{
    pendingAction_ = PauseMenuAction::None;
    ChangeState(PauseViewState::Menu, 0);
    transition_.Reset(animateOpening);
    if (animateOpening) {
        controlsRevealed_ = false;
        selectionReactTimeSeconds_ = selectionIdleTimeSeconds_;
    } else {
        controlsRevealed_ = true;
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_, settings_.layout.rows), false);
    }
}

// 状態を切り替える。
void PauseMenu::ChangeState(PauseViewState state, int selection)
{
    transition_.FinishOpening();
    state_->Exit(context_);
    state_ = &GetPauseState(state);
    state_->Enter(context_);
    selection_ = selection;
    if (controlsRevealed_) {
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_, settings_.layout.rows), false);
    }
}

void PauseMenu::TriggerSelectionReaction(const PauseButtonRect& rowRect, bool strong)
{
    selectionReactTimeSeconds_ = 0.0f;
    selectionReactStrong_ = strong;
    selectionReactOrigin_ = { rowRect.x + rowRect.width * 0.5f + settings_.selection.featherCenterOffsetXPixels,
        rowRect.y + rowRect.height * 0.5f };
}

void PauseMenu::UpdateSelectionBurst()
{
    if (!selectionBurstSprites_[0]) { return; }
    const auto& selection = settings_.selection;
    for (size_t i = 0; i < selectionBurstSprites_.size(); ++i) {
        const auto& spec = selection.burstFeathers[i];
        auto& sprite = *selectionBurstSprites_[i];
        if (selectionReactTimeSeconds_ >= spec.durationSeconds) {
            sprite.SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
            sprite.Update();
            continue;
        }
        const float t = selectionReactTimeSeconds_;
        const float ratio = t / spec.durationSeconds;
        const float dragTravel = MathUtility::AirDragIntegral(kBurstAirDragRate, t);
        float speedScale = 1.0f;
        float sizeScale = 1.0f;
        if (selectionReactStrong_) {
            speedScale = kBurstStrongSpeedScale;
            sizeScale = kBurstStrongSizeScale;
        }
        const float x = selectionReactOrigin_.x + spec.startPositionPixels.x + spec.velocityPixelsPerSecond.x * speedScale * dragTravel;
        const float y = selectionReactOrigin_.y + spec.startPositionPixels.y +
            spec.velocityPixelsPerSecond.y * speedScale * dragTravel + kBurstGravityAcceleration * t * t;
        const float fadeIn = Easing::SmoothStep(t / kBurstFadeInSeconds);
        const float fadeOut = 1.0f - Easing::SmoothStep((ratio - kBurstFadeOutStartRatio) / kBurstFadeOutDurationRatio);
        const float rot = spec.baseRotationRadians + spec.spinRadiansPerSecond * dragTravel;
        const float width = spec.sizePixels * sizeScale * (kBurstWidthBaseRatio + kBurstWidthPopRatio * fadeIn);
        sprite.SetPosition({ x, y });
        sprite.SetSize({ width, width * 0.5f });
        sprite.SetRotation(rot);
        sprite.SetColor({ selection.burstColor.x, selection.burstColor.y, selection.burstColor.z,
            selection.burstColor.w * fadeIn * fadeOut });
        sprite.Update();
    }
}

// 行動を選ぶ。
void PauseMenu::ChooseAction(PauseMenuAction action)
{
    pendingAction_ = action;
}

// 入力を処理する。
PauseMenuAction PauseMenu::HandleInput(const Input& input)
{
    pendingAction_ = PauseMenuAction::None;
    if (transition_.GetProgress() < 1.0f) {
        return pendingAction_;
    }
    const int previousSelection = selection_;
    const BasePauseState* previousState = state_;
    if (!HandleMouseInput(input)) {
        PauseStateInput pauseInput;
        pauseInput.up = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_UP) || input.IsKeyTrigger(DIK_UP);
        pauseInput.down = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN) || input.IsKeyTrigger(DIK_DOWN);
        pauseInput.left = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_LEFT) ||
            input.IsKeyTrigger(DIK_LEFT) || input.IsKeyTrigger(DIK_LBRACKET);
        pauseInput.right = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_RIGHT) ||
            input.IsKeyTrigger(DIK_RIGHT) || input.IsKeyTrigger(DIK_RBRACKET);
        pauseInput.back = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_B) || input.IsKeyTrigger(DIK_BACK);
        pauseInput.confirm = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_A) || input.IsKeyTrigger(DIK_RETURN);
        pauseInput.settings = input.IsKeyTrigger(DIK_S);
        pauseInput.retry = input.IsKeyTrigger(DIK_R);
        pauseInput.title = input.IsKeyTrigger(DIK_T);
        state_->HandleInput(context_, pauseInput);
        state_->HandleControlToggle(context_, input.IsKeyTrigger(DIK_C));
        if (selection_ != previousSelection || state_ != previousState) {
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_, settings_.layout.rows), false);
        } else if (pauseInput.confirm || pauseInput.left || pauseInput.right) {
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_, settings_.layout.rows), true);
        }
    }
    return pendingAction_;
}

void PauseMenu::UpdateSettingsTransition(float deltaTimeSeconds, float verticalFov)
{
    selectionReactTimeSeconds_ = (std::min)(selectionReactTimeSeconds_ + deltaTimeSeconds, selectionIdleTimeSeconds_);
    transition_.Update(deltaTimeSeconds, verticalFov);
    if (!controlsRevealed_ && transition_.AreControlsVisible()) {
        controlsRevealed_ = true;
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_, settings_.layout.rows), false);
    }
    UpdateSelectionBurst();
}

float PauseMenu::GetSettingsAnimationProgress() const
{
    return transition_.GetAnimationProgress();
}

bool PauseMenu::IsSettingsAnimationActive() const
{
    return transition_.IsAnimationActive();
}

// 実際のカーソル位置を描画と同じ論理座標へ変換する。
bool PauseMenu::HandleMouseInput(const Input& input)
{
    const HWND window = WinApp::GetInstance()->GetHwnd();
    if (GetForegroundWindow() != window) { return false; }
    POINT cursor {};
    RECT client {};
    if (!GetCursorPos(&cursor) || !ScreenToClient(window, &cursor) || !GetClientRect(window, &client)
        || client.right <= 0 || client.bottom <= 0) {
        return false;
    }
    const float mouseX = static_cast<float>(cursor.x) * WinApp::kClientWidth / client.right;
    const float mouseY = static_cast<float>(cursor.y) * WinApp::kClientHeight / client.bottom;
    const auto hit = HitTestPauseButtons(*state_, mouseX, mouseY, settings_.layout.rows);
    const bool hasClicked = input.IsMouseTrigger(MouseButton::Left);
    if (hit.row < 0) { return false; }
    const int previousSelection = selection_;
    if (hasClicked || input.GetMouseDeltaX() != 0 || input.GetMouseDeltaY() != 0) {
        selection_ = hit.row;
        if (selection_ != previousSelection) {
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_, settings_.layout.rows), false);
        }
    }
    if (!hasClicked) { return false; }

    if (hit.adjustment != 0 || state_->HasSensitivityControls(hit.row)) {
        float amount = kSensitivityButtonStep;
        if (hit.adjustment < 0) {
            amount = -kSensitivityButtonStep;
        }
        state_->AdjustSensitivity(context_, amount);
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_, settings_.layout.rows), true);
    } else {
        state_->Activate(context_);
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_, settings_.layout.rows), true);
    }
    return true;
}

// 表示を更新する。
void PauseMenu::UpdateDisplay(const Input* input, float mouseSensitivity,
    const CameraPreferences& cameraPreferences, bool cameraSaveSucceeded)
{
    if (!headingText_) { return; }
    const auto& layout = settings_.layout;
    const auto& style = settings_.style;
    const auto& gauge = settings_.gauge;
    const auto& selection = settings_.selection;
    PauseDisplayInput displayInput {};
    displayInput.padSensitivity = PlayerAim::GetGamepadAimSensitivity();
    if (input) {
        displayInput.gamepad = input->IsUsingGamepad();
        displayInput.invertedPitch = input->IsGamepadPitchInverted();
    }
    displayInput.mouseSensitivity = mouseSensitivity;
    if (auto* sound = SoundManager::GetInstance()) {
        displayInput.bgmVolume = sound->GetBgmVolume();
        displayInput.seVolume = sound->GetSeVolume();
    }
    displayInput.gifRecordingSeconds = GifRecordingManager::GetInstance()->GetRecordingSeconds();
    displayInput.cameraPreset = cameraPreferences.PresetName();
    displayInput.cameraDistance = cameraPreferences.distance;
    displayInput.cameraFovDegrees = cameraPreferences.verticalFovDegrees;
    displayInput.cameraSaveSucceeded = cameraSaveSucceeded;
    displayInput.dlaaStatus = "DLAA非対応環境では選択をスキップ";
    if (auto* renderer = SceneManager::GetInstance()->GetRenderer()) {
        displayInput.antiAliasing = kAntiAliasingNames[renderer->GetAntiAliasingMode()];
        displayInput.renderQuality = kRenderQualityNames[static_cast<int>(renderer->GetRenderQualityPreset())];
        if (renderer->IsDlaaAvailable()) {
            displayInput.dlaaStatus = "DLAA: 利用可能（現在は未動作）";
            if (renderer->IsDlaaActive()) {
                displayInput.dlaaStatus = "DLAA: 動作中";
            }
        }
    } else {
        displayInput.antiAliasing = "利用不可";
        displayInput.renderQuality = "利用不可";
    }

    const PauseDisplay display = state_->GetDisplay(displayInput);
    const PauseViewState page = state_->GetType();
    const int rowCount = state_->GetRowCount();
    const auto lastRow = GetPauseRowRect(page, rowCount - 1, layout.rows);
    const float dividerY = lastRow.y + lastRow.height + layout.dividerGapPixels;
    const float dividerX = CalculatePauseAlignedX(dividerY, layout.rows);
    dividerSprite_->SetPosition({ dividerX, dividerY });
    dividerSprite_->SetSize({ lastRow.width, layout.dividerThicknessPixels });
    dividerSprite_->Update();

    rowHasGauge_.fill(false);
    float selectedSlideOffset = 0.0f;
    for (int row = 0; row < rowCount; ++row) {
        const auto rect = GetPauseRowRect(page, row, layout.rows);
        const auto detail = GetPauseDetailRect(page, row, layout.rows);
        const bool isSelected = row == selection_;
        const bool hasGauge = state_->HasSensitivityControls(row) &&
            (page == PauseViewState::Settings || page == PauseViewState::Controller || page == PauseViewState::Audio);
        auto& sprite = *rowSprites_[row];
        sprite.SetPosition({ rect.x, rect.y });
        sprite.SetSize({ rect.width, rect.height });
        float rowSlideX = 0.0f;
        if (isSelected) {
            sprite.SetColor(settings_.style.selectedRowColor);
            // 選んだ瞬間に羽プレートが左からしなって広がり、シアンフラッシュが抜けるリアクション。
            const float rt = selectionReactTimeSeconds_;
            float reactStrength = 1.0f;
            if (selectionReactStrong_) {
                reactStrength = selection.strongReactionScale;
            }
            const float damp = std::exp(-kSelectionDampingRate * rt);
            const float scaleX = 1.0f - kSelectionScaleXAmplitude * reactStrength * damp * std::cos(kSelectionScaleXFrequency * rt);
            const float scaleY = 1.0f + kSelectionScaleYAmplitude * reactStrength * damp * std::cos(kSelectionScaleYFrequency * rt);
            const float slideIn = selection.slideStartOffsetXPixels * reactStrength * std::exp(-kSelectionSlideDecayRate * rt);
            const float reactTilt = kSelectionTiltAmplitude * reactStrength * damp * std::cos(kSelectionTiltFrequency * rt);
            const float wingTimeSeconds = transition_.GetWingTimeSeconds();
            const float idleFloatY = kSelectionIdleFloatAmplitude * std::sin(wingTimeSeconds * kSelectionIdleFloatFrequency);
            const float idleTilt = kSelectionIdleTiltAmplitude * std::cos(wingTimeSeconds * kSelectionIdleTiltFrequency);
            const float baseWidth = rect.width + selection.featherExtraWidthPixels;
            const Vector2 featherCenter{ rect.x + rect.width * 0.5f + selection.featherCenterOffsetXPixels + slideIn,
                rect.y + rect.height * 0.5f + idleFloatY };

            selectedRowFeatherSprite_->SetPosition(featherCenter);
            selectedRowFeatherSprite_->SetSize({ baseWidth * scaleX, selection.featherHeightPixels * scaleY });
            selectedRowFeatherSprite_->SetRotation(reactTilt + idleTilt);
            selectedRowFeatherSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
            selectedRowFeatherSprite_->Update();

            const float flashRatio = Easing::Clamp01(rt / selection.flashDurationSeconds);
            const float flashAlpha = (1.0f - Easing::SmoothStep(flashRatio)) * selection.flashColor.w;
            const float flashScale = kSelectionFlashBaseScale + kSelectionFlashExpandScale * (1.0f - Easing::EaseInCubic(1.0f - flashRatio));
            selectedRowFlashSprite_->SetPosition(featherCenter);
            selectedRowFlashSprite_->SetSize({ baseWidth * flashScale, selection.featherHeightPixels * flashScale });
            selectedRowFlashSprite_->SetRotation(reactTilt + idleTilt);
            selectedRowFlashSprite_->SetColor({ selection.flashColor.x, selection.flashColor.y,
                selection.flashColor.z, flashAlpha });
            selectedRowFlashSprite_->Update();

            rowSlideX = slideIn * kSelectionRowSlideFollowRatio;
            selectedSlideOffset = rowSlideX;
        } else {
            sprite.SetColor(style.unselectedRowColor);
        }
        sprite.Update();

        auto& text = *rowTexts_[row];
        const float centerY = rect.y + rect.height * 0.5f;
        text.SetPosition({ rect.x + layout.rowLabelInsetPixels + rowSlideX, centerY });
        if (isSelected) {
            text.SetColor(style.selectedLabelColor);
        } else {
            text.SetColor(style.unselectedLabelColor);
        }
        text.SetText(display.rows[row]);
        text.Update();

        const bool hasDetailBox = hasGauge || !display.rowDetails[row].empty();
        detailSprites_[row]->SetPosition({ detail.x + rowSlideX, detail.y });
        detailSprites_[row]->SetSize({ detail.width, detail.height });
        if (!hasDetailBox) {
            detailSprites_[row]->SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });
            detailTexts_[row]->SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });
        } else if (isSelected) {
            detailSprites_[row]->SetColor(style.selectedDetailColor);
            detailTexts_[row]->SetColor(style.selectedDetailTextColor);
        } else {
            detailSprites_[row]->SetColor(style.detailColor);
            detailTexts_[row]->SetColor(style.detailTextColor);
        }
        detailSprites_[row]->Update();

        if (hasGauge) {
            rowHasGauge_[row] = true;
            float normalized = Easing::Clamp01(displayInput.mouseSensitivity / kMaxSharedMouseSensitivity);
            int minLit = 1;
            if (page == PauseViewState::Controller) {
                normalized = Easing::Clamp01(displayInput.padSensitivity / kMaxSharedMouseSensitivity);
            } else if (page == PauseViewState::Audio) {
                minLit = 0;
                if (row == 0) {
                    normalized = Easing::Clamp01(displayInput.bgmVolume);
                } else {
                    normalized = Easing::Clamp01(displayInput.seVolume);
                }
            }
            const int litSegments = std::clamp(
                static_cast<int>(std::lround(normalized * static_cast<float>(gauge.segmentCount))),
                minLit, gauge.segmentCount);
            const float gaugeLeft = detail.x + rowSlideX + gauge.leftInsetPixels;
            for (int seg = 0; seg < gauge.segmentCount; ++seg) {
                auto& bar = *sensitivityGaugeSprites_[row][seg];
                bar.SetPosition({ gaugeLeft + static_cast<float>(seg) * gauge.segmentSpacingPixels, centerY });
                if (seg < litSegments) {
                    bar.SetColor(style.accentColor);
                } else {
                    bar.SetColor(style.gaugeInactiveColor);
                }
                bar.Update();
            }
            detailTexts_[row]->SetPosition({ detail.x + rowSlideX + detail.width - gauge.labelRightInsetPixels, centerY });
        } else {
            detailTexts_[row]->SetPosition({ detail.x + rowSlideX + detail.width * 0.5f, centerY });
        }
        detailTexts_[row]->SetText(display.rowDetails[row]);
        detailTexts_[row]->Update();
    }

    for (int index = 0; index < static_cast<int>(adjustmentSprites_.size()); ++index) {
        int direction = 1;
        if (index % 2 == 0) {
            direction = -1;
        }
        const int buttonRow = index / 2;
        float buttonSlideX = 0.0f;
        if (buttonRow == selection_) {
            buttonSlideX = selectedSlideOffset;
        }
        const auto rect = GetPauseAdjustmentRect(buttonRow, direction, layout.rows);
        adjustmentSprites_[index]->SetPosition({ rect.x + buttonSlideX, rect.y });
        adjustmentSprites_[index]->SetSize({ rect.width, rect.height });
        adjustmentSprites_[index]->Update();
        adjustmentTexts_[index]->SetPosition({ rect.x + buttonSlideX + rect.width * 0.5f,
            rect.y + rect.height * 0.5f });
        adjustmentTexts_[index]->Update();
    }

    const float headingY = layout.headingYPixels;
    headingText_->SetText(display.title);
    headingText_->SetPosition({ CalculatePauseAlignedX(headingY, layout.rows), headingY });
    headingText_->SetFontSize(layout.headingFontSizePixels);
    headingText_->SetColor(style.labelColor);
    headingText_->Update();
    const float hintY = dividerY + layout.hintGapPixels;
    hintText_->SetText(display.hint);
    hintText_->SetMaxWidth(lastRow.width);
    hintText_->SetAnchorPoint(kTopLeftAnchor);
    hintText_->SetPosition({ CalculatePauseAlignedX(hintY, layout.rows), hintY });
    hintText_->Update();
}

// スプライトを描画する。
void PauseMenu::DrawSprites() const
{
    if (!settingsBackdropSprite_) { return; }
    if (transition_.IsAnimationActive()) {
        return;
    }
    settingsBackdropSprite_->Draw();
    settingsAccentSprites_[0]->Draw();
    settingsAccentSprites_[1]->Draw();
    transition_.DrawWing();
    if (!transition_.AreControlsVisible()) { return; }
    settingsAccentSprites_[2]->Draw();
    for (const auto& burst : selectionBurstSprites_) { burst->Draw(); }
    const int rowCount = state_->GetRowCount();
    for (int row = 0; row < rowCount; ++row) {
        if (row != selection_) {
            rowSprites_[row]->Draw();
        }
    }
    selectedRowFlashSprite_->Draw();
    selectedRowFeatherSprite_->Draw();
    dividerSprite_->Draw();
    for (int row = 0; row < rowCount; ++row) {
        detailSprites_[row]->Draw();
        if (rowHasGauge_[row]) {
            for (const auto& bar : sensitivityGaugeSprites_[row]) { bar->Draw(); }
        }
    }

    for (int index = 0; index < static_cast<int>(adjustmentSprites_.size()); ++index) {
        if (state_->HasSensitivityControls(index / 2)) { adjustmentSprites_[index]->Draw(); }
    }
}

// テキストを描画する。
void PauseMenu::DrawText() const
{
    if (!headingText_ || !transition_.AreControlsVisible()) { return; }
    headingText_->Draw();
    const int rowCount = state_->GetRowCount();
    for (int row = 0; row < rowCount; ++row) {
        rowTexts_[row]->Draw();
        detailTexts_[row]->Draw();
    }
    hintText_->Draw();
    for (int index = 0; index < static_cast<int>(adjustmentTexts_.size()); ++index) {
        if (state_->HasSensitivityControls(index / 2)) { adjustmentTexts_[index]->Draw(); }
    }
}

void PauseMenu::DrawSettingsTransition() const
{
    transition_.DrawFade();
}
