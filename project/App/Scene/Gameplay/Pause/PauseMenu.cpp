#include "App/Scene/Gameplay/Pause/PauseMenu.h"

#include "App/Game/Camera/CameraPreferences.h"
#include "App/Game/UI/HudFrame.h"
#include "App/Scene/Common/SceneManager.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/audio/SoundManager.h"
#include "Engine/Capture/GifRecordingManager.h"
#include "Engine/Input/Input.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <utility>

namespace {
constexpr Vector2 kPanelPosition { WinApp::kClientWidth * 0.5f, 391.0f };
constexpr Vector2 kPanelSize { 484.0f, 534.0f };
constexpr Vector2 kHeadingPosition { 444.0f, 184.0f };
constexpr Vector2 kMenuHintPosition { 444.0f, 550.0f };
constexpr Vector2 kCenterAnchor { 0.5f, 0.5f };
constexpr Vector2 kLeftAnchor { 0.0f, 0.5f };
constexpr Vector2 kTopLeftAnchor { 0.0f, 0.0f };
constexpr Vector4 kBackdropColor { 0.014f, 0.034f, 0.076f, 0.66f };
constexpr Vector4 kSelectedPauseRowColor { 0.075f, 0.23f, 0.33f, 1.0f };
constexpr Vector4 kUnselectedPauseRowColor { 0.037f, 0.096f, 0.16f, 0.88f };
constexpr Vector4 kDetailColor { 0.020f, 0.063f, 0.106f, 1.0f };
constexpr Vector4 kHintColor { 0.72f, 0.86f, 0.93f, 1.0f };
constexpr Vector4 kLabelColor { 0.94f, 0.98f, 1.0f, 1.0f };
constexpr Vector4 kDividerColor { 0.23f, 0.49f, 0.62f, 0.65f };
constexpr Vector4 kAdjustmentColor { 0.08f, 0.23f, 0.34f, 1.0f };
constexpr float kRowLabelInset = 20.0f;
constexpr float kSelectionWidth = 4.0f;
constexpr float kSettingsDividerGap = 31.0f;
constexpr float kSettingsHintGap = 22.0f;
constexpr float kSettingsTransitionSeconds = 0.42f;
constexpr float kSettingsRevealProgress = 0.42f;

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

// ゲームパッド感度を調整する。
void AdjustGamepadSensitivity(float amount)
{
    auto* input = Input::GetInstance();
    input->SetGamepadAimSensitivity(input->GetGamepadAimSensitivity() + amount);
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
    const int nextQuality = (static_cast<int>(currentQuality) + step) % 3;
    renderer->SetRenderQualityPreset(static_cast<RenderQualityPreset>(nextQuality));
}
}

// ポーズメニューを初期化する。
void PauseMenu::Initialize(const char* fontPath, PauseMenuSettingsActions settingsActions)
{
    context_.changeState = std::bind_front(&PauseMenu::ChangeState, this);
    context_.menuActions = {
        std::bind_front(&PauseMenu::ChooseAction, this, PauseMenuAction::Resume),
        std::bind_front(&PauseMenu::ChooseAction, this, PauseMenuAction::Retry),
        std::bind_front(&PauseMenu::ChangeState, this, PauseViewState::Settings, 0),
        std::bind_front(&PauseMenu::ChooseAction, this, PauseMenuAction::ReturnToTitle)
    };
    context_.adjustPad = AdjustGamepadSensitivity;
    context_.adjustMouse = std::move(settingsActions.adjustMouseSensitivity);
    context_.togglePitch = ToggleGamepadPitch;
    context_.toggleControl = std::move(settingsActions.toggleControlMode);
    context_.cycleCameraPreset = std::move(settingsActions.cycleCameraPreset);
    context_.adjustCameraDistance = std::move(settingsActions.adjustCameraDistance);
    context_.adjustCameraFov = std::move(settingsActions.adjustCameraFov);
    context_.cycleAntiAliasing = CycleAntiAliasing;
    context_.cycleRenderQuality = CycleRenderQuality;

    backdropSprite_ = CreatePauseSprite({}, { WinApp::kClientWidth, WinApp::kClientHeight }, kBackdropColor);
    settingsSweepSprite_ = CreatePauseSprite({}, { 360.0f, WinApp::kClientHeight * 1.7f },
        { 0.04f, 0.23f, 0.64f, 1.0f });
    settingsSweepEdgeSprite_ = CreatePauseSprite({}, { 22.0f, WinApp::kClientHeight * 1.7f },
        { 0.24f, 0.82f, 1.0f, 1.0f });
    for (auto* stripe : { settingsSweepSprite_.get(), settingsSweepEdgeSprite_.get() }) {
        stripe->SetAnchorPoint(kCenterAnchor);
        stripe->SetRotation(0.34f);
    }
    HudFrame::Initialize(panelSprites_, kPanelPosition, kPanelSize, kCenterAnchor, HudFrame::kPlayerActionCyan);
    headingText_ = CreatePauseText(fontPath, kLeftAnchor, kHeadingPosition, 32.0f, HudFrame::kPlayerActionCyan);
    hintText_ = CreatePauseText(fontPath, kLeftAnchor, kMenuHintPosition, 15.0f, kHintColor);
    const PauseDisplay initialDisplay = GetPauseState(PauseViewState::Menu).GetDisplay({});
    headingText_->SetText(initialDisplay.title);
    headingText_->Update();
    hintText_->SetText(initialDisplay.hint);
    hintText_->Update();

    const auto firstRow = GetPauseRowRect(PauseViewState::Menu, 0);
    hintText_->SetMaxWidth(firstRow.width);
    const auto settingsRow = GetPauseRowRect(PauseViewState::Menu, 2);
    const auto titleRow = GetPauseRowRect(PauseViewState::Menu, 3);
    const float dividerY = (settingsRow.y + settingsRow.height + titleRow.y) * 0.5f;
    dividerSprite_ = CreatePauseSprite({ firstRow.x, dividerY }, { firstRow.width, 1.0f }, kDividerColor);
    selectionSprite_ = CreatePauseSprite({ firstRow.x, firstRow.y },
        { kSelectionWidth, firstRow.height }, HudFrame::kPlayerActionCyan);

    for (int row = 0; row < static_cast<int>(rowSprites_.size()); ++row) {
        const auto rect = GetPauseRowRect(PauseViewState::Menu, row);
        const auto detail = GetPauseDetailRect(PauseViewState::Menu, row);
        const float centerY = rect.y + rect.height * 0.5f;
        rowSprites_[row] = CreatePauseSprite({ rect.x, rect.y }, { rect.width, rect.height }, kUnselectedPauseRowColor);
        rowTexts_[row] = CreatePauseText(fontPath, kLeftAnchor, { rect.x + kRowLabelInset, centerY }, 22.0f, kLabelColor);
        detailSprites_[row] = CreatePauseSprite({ detail.x, detail.y }, { detail.width, detail.height }, kDetailColor);
        detailTexts_[row] = CreatePauseText(fontPath, kCenterAnchor,
            { detail.x + detail.width * 0.5f, centerY }, 14.0f, kHintColor);
        rowTexts_[row]->SetText(initialDisplay.rows[row]);
        rowTexts_[row]->Update();
        detailTexts_[row]->SetText(initialDisplay.rowDetails[row]);
        detailTexts_[row]->Update();
    }
    rowSprites_.front()->SetColor(kSelectedPauseRowColor);

    for (int index = 0; index < static_cast<int>(adjustmentSprites_.size()); ++index) {
        int direction = 1;
        const char* buttonLabel = "+";
        if (index % 2 == 0) {
            direction = -1;
            buttonLabel = "−";
        }
        const auto rect = GetPauseAdjustmentRect(index / 2, direction);
        adjustmentSprites_[index] = CreatePauseSprite({ rect.x, rect.y }, { rect.width, rect.height }, kAdjustmentColor);
        auto& text = adjustmentTexts_[index];
        text = CreatePauseText(fontPath, kCenterAnchor,
            { rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f }, 24.0f, kLabelColor);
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
    if (input->IsKeyTrigger(DIK_TAB) || input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_START)) {
        return PauseRequest::Toggle;
    }
    return PauseRequest::None;
}

// ポーズメニューを初期状態に戻す。
void PauseMenu::Reset()
{
    pendingAction_ = PauseMenuAction::None;
    ChangeState(PauseViewState::Menu, 0);
}

// 状態を切り替える。
void PauseMenu::ChangeState(PauseViewState state, int selection)
{
    const bool isOpeningSettings = state_->GetType() == PauseViewState::Menu &&
        state == PauseViewState::Settings;
    settingsTransitionProgress_ = isOpeningSettings ? 0.0f : 1.0f;
    if (isOpeningSettings) {
        SoundManager::GetInstance()->Play("SettingsOpen");
    }
    state_->Exit(context_);
    state_ = &GetPauseState(state);
    state_->Enter(context_);
    selection_ = selection;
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
    if (settingsTransitionProgress_ < 1.0f) {
        return pendingAction_;
    }
    if (!HandleMouseInput(input)) {
        PauseStateInput pauseInput;
        pauseInput.up = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_UP) || input.IsKeyTrigger(DIK_UP);
        pauseInput.down = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN) || input.IsKeyTrigger(DIK_DOWN);
        pauseInput.left = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_LEFT) ||
            input.IsKeyTrigger(DIK_LEFT) || input.IsKeyTrigger(DIK_LBRACKET);
        pauseInput.right = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_DPAD_RIGHT) ||
            input.IsKeyTrigger(DIK_RIGHT) || input.IsKeyTrigger(DIK_RBRACKET);
        pauseInput.back = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_B) ||
            input.IsKeyTrigger(DIK_ESCAPE) || input.IsKeyTrigger(DIK_BACK);
        pauseInput.confirm = input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_A) || input.IsKeyTrigger(DIK_RETURN);
        pauseInput.settings = input.IsKeyTrigger(DIK_S);
        pauseInput.retry = input.IsKeyTrigger(DIK_R);
        pauseInput.title = input.IsKeyTrigger(DIK_T);
        state_->HandleInput(context_, pauseInput);
        state_->HandleControlToggle(context_, input.IsKeyTrigger(DIK_C));
    }
    return pendingAction_;
}

void PauseMenu::UpdateSettingsTransition(float deltaTimeSeconds)
{
    if (settingsTransitionProgress_ >= 1.0f) { return; }
    settingsTransitionProgress_ = std::clamp(
        settingsTransitionProgress_ + deltaTimeSeconds / kSettingsTransitionSeconds, 0.0f, 1.0f);
    const float progress = settingsTransitionProgress_;
    const float eased = progress * progress * (3.0f - 2.0f * progress);
    const float x = std::lerp(-420.0f, WinApp::kClientWidth + 420.0f, eased);
    const float y = WinApp::kClientHeight * 0.5f;
    settingsSweepSprite_->SetPosition({ x, y });
    settingsSweepEdgeSprite_->SetPosition({ x + 176.0f, y });
    settingsSweepSprite_->Update();
    settingsSweepEdgeSprite_->Update();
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
    const auto hit = HitTestPauseButtons(*state_, mouseX, mouseY);
    const bool hasClicked = input.IsMouseTrigger(MouseButton::Left);
    if (hit.row < 0) { return false; }
    if (hasClicked || input.GetMouseDeltaX() != 0 || input.GetMouseDeltaY() != 0) {
        selection_ = hit.row;
    }
    if (!hasClicked) { return false; }

    if (hit.adjustment != 0 || state_->HasSensitivityControls(hit.row)) {
        float amount = 0.1f;
        if (hit.adjustment < 0) {
            amount = -0.1f;
        }
        state_->AdjustSensitivity(context_, amount);
    } else {
        state_->Activate(context_);
    }
    return true;
}

// 表示を更新する。
void PauseMenu::UpdateDisplay(const Input* input, float mouseSensitivity,
    const CameraPreferences& cameraPreferences, bool cameraSaveSucceeded)
{
    if (!headingText_) { return; }
    PauseDisplayInput displayInput {};
    displayInput.padSensitivity = 1.0f;
    if (input) {
        displayInput.gamepad = input->IsUsingGamepad();
        displayInput.invertedPitch = input->IsGamepadPitchInverted();
        displayInput.padSensitivity = input->GetGamepadAimSensitivity();
    }
    displayInput.mouseSensitivity = mouseSensitivity;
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
    const bool isMainMenu = page == PauseViewState::Menu;
    const auto settingsRow = GetPauseRowRect(page, 2);
    const auto lastRow = GetPauseRowRect(page, rowCount - 1);
    float dividerY = lastRow.y + lastRow.height + kSettingsDividerGap;
    if (isMainMenu) {
        dividerY = (settingsRow.y + settingsRow.height + lastRow.y) * 0.5f;
    }
    dividerSprite_->SetPosition({ settingsRow.x, dividerY });
    dividerSprite_->Update();

    for (int row = 0; row < rowCount; ++row) {
        const auto rect = GetPauseRowRect(page, row);
        const auto detail = GetPauseDetailRect(page, row);
        auto& sprite = *rowSprites_[row];
        sprite.SetPosition({ rect.x, rect.y });
        sprite.SetSize({ rect.width, rect.height });
        sprite.SetColor(kUnselectedPauseRowColor);
        if (row == selection_) {
            sprite.SetColor(kSelectedPauseRowColor);
            selectionSprite_->SetPosition({ rect.x, rect.y });
            selectionSprite_->SetSize({ kSelectionWidth, rect.height });
            selectionSprite_->Update();
        }
        sprite.Update();

        auto& text = *rowTexts_[row];
        const float centerY = rect.y + rect.height * 0.5f;
        text.SetPosition({ rect.x + kRowLabelInset, centerY });
        text.SetText(display.rows[row]);
        text.Update();

        detailSprites_[row]->SetPosition({ detail.x, detail.y });
        detailSprites_[row]->SetSize({ detail.width, detail.height });
        detailSprites_[row]->Update();
        detailTexts_[row]->SetPosition({ detail.x + detail.width * 0.5f, centerY });
        detailTexts_[row]->SetText(display.rowDetails[row]);
        detailTexts_[row]->Update();
    }

    headingText_->SetText(display.title);
    headingText_->Update();
    hintText_->SetText(display.hint);
    if (isMainMenu) {
        hintText_->SetAnchorPoint(kLeftAnchor);
        hintText_->SetPosition(kMenuHintPosition);
    } else {
        hintText_->SetAnchorPoint(kTopLeftAnchor);
        hintText_->SetPosition({ lastRow.x, dividerY + kSettingsHintGap });
    }
    hintText_->Update();
}

// スプライトを描画する。
void PauseMenu::DrawSprites() const
{
    if (!backdropSprite_) { return; }
    backdropSprite_->Draw();
    if (settingsTransitionProgress_ < kSettingsRevealProgress) {
        settingsSweepSprite_->Draw();
        settingsSweepEdgeSprite_->Draw();
        return;
    }
    HudFrame::Draw(panelSprites_);
    const int rowCount = state_->GetRowCount();
    for (int row = 0; row < rowCount; ++row) { rowSprites_[row]->Draw(); }
    selectionSprite_->Draw();
    dividerSprite_->Draw();
    for (int row = 0; row < rowCount; ++row) { detailSprites_[row]->Draw(); }

    for (int index = 0; index < static_cast<int>(adjustmentSprites_.size()); ++index) {
        if (state_->HasSensitivityControls(index / 2)) { adjustmentSprites_[index]->Draw(); }
    }
    if (settingsTransitionProgress_ < 1.0f) {
        settingsSweepSprite_->Draw();
        settingsSweepEdgeSprite_->Draw();
    }
}

// テキストを描画する。
void PauseMenu::DrawText() const
{
    if (!headingText_ || settingsTransitionProgress_ < 0.70f) { return; }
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
