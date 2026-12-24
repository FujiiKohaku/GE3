#include "SettingsUi.h"
#include "Engine/Math/MathUtility.h"
#include "App/Game/Player/Aim/PlayerAim.h"
#include "App/Game/UI/HudFrame.h"
#include "App/Scene/Gameplay/Pause/PauseMenu.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Input/Input.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/audio/SoundManager.h"
#include "Engine/math/Easing.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>

namespace {
constexpr Vector2 kCenterAnchor { 0.5f, 0.5f };
constexpr Vector2 kLeftAnchor { 0.0f, 0.5f };
constexpr Vector2 kTopLeftAnchor { 0.0f, 0.0f };
constexpr float kCenterSlashX = 574.0f;
constexpr float kCenterSlashY = 302.0f;
constexpr float kCenterSlashSlope = 0.287554f;
constexpr float kSensitivityStep = 0.1f;
constexpr float kMaxSensitivityScale = 2.0f;
constexpr float kUiTimeWrapSeconds = 24.0f;
constexpr float kIdleSelectionReactTimeSeconds = 10.0f;

float CalculateSlashAlignedX(float y)
{
    return kCenterSlashX + (y - kCenterSlashY) * kCenterSlashSlope +
        PauseMenuConfigLoader::Get().layout.rows.rowOffsetFromSlashPixels;
}

std::unique_ptr<Sprite> CreateSolidSprite(const char* texturePath, const Vector2& position,
    const Vector2& size, const Vector4& color)
{
    auto sprite = std::make_unique<Sprite>();
    sprite->Initialize(SpriteManager::GetInstance(), texturePath);
    sprite->SetPosition(position);
    sprite->SetSize(size);
    sprite->SetColor(color);
    sprite->Update();
    return sprite;
}

std::unique_ptr<Text> CreateUiText(const char* fontPath, const Vector2& anchor,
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

void AdjustTitleMouseSensitivity(float amount)
{
    PauseMenu::AdjustSharedMouseSensitivity(amount);
}

void AdjustTitleBgmVolume(float amount)
{
    auto* sound = SoundManager::GetInstance();
    sound->SetBgmVolume(sound->GetBgmVolume() + amount);
}

void AdjustTitleSeVolume(float amount)
{
    auto* sound = SoundManager::GetInstance();
    sound->SetSeVolume(sound->GetSeVolume() + amount);
}

void ToggleTitleGamepadPitch()
{
    Input::GetInstance()->ToggleGamepadPitchInverted();
}

void RequestTitleExitGame()
{
    if (WinApp* window = WinApp::GetInstance()) {
        if (HWND hwnd = window->GetHwnd()) {
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
        }
    }
}
}

// 設定UIを初期化する。
void SettingsUi::Initialize(const char* fontPath, const char* texturePath)
{
    context_.changeState = std::bind_front(&SettingsUi::ChangeState, this);
    context_.menuActions[0] = std::bind_front(&SettingsUi::RequestClose, this);
    context_.adjustPad = PlayerAim::AdjustGamepadAimSensitivity;
    context_.adjustMouse = AdjustTitleMouseSensitivity;
    context_.adjustBgm = AdjustTitleBgmVolume;
    context_.adjustSe = AdjustTitleSeVolume;
    context_.togglePitch = ToggleTitleGamepadPitch;
    context_.toggleControl = []() {};
    context_.exitGame = RequestTitleExitGame;

    const auto& cfg = PauseMenuConfigLoader::Get();
    const auto& style = cfg.style;
    const auto& layout = cfg.layout;
    const auto& gauge = cfg.gauge;
    const auto& selection = cfg.selection;
    const auto& ts = cfg.titleSettings;
    const float headingUnderlineY = layout.headingYPixels + layout.headingUnderlineGapPixels;

    settingsShortcutText_ = std::make_unique<Text>();
    settingsShortcutText_->Initialize(fontPath);
    settingsShortcutText_->SetText("TAB  設定");
    settingsShortcutText_->SetPosition(ts.shortcutTextPosition);
    settingsShortcutText_->SetFontSize(ts.shortcutFontSize);
    settingsShortcutText_->SetColor(ts.shortcutTextColor);
    settingsShortcutText_->SetOutlineWidth(1.0f);

    settingsBackdrop_ = CreateSolidSprite(texturePath, ts.rightBackdropCenter, ts.rightBackdropSize,
        { style.backdropColor.x, style.backdropColor.y, style.backdropColor.z, 0.0f });
    settingsBackdrop_->SetAnchorPoint(kCenterAnchor);
    settingsBackdrop_->SetRotation(layout.wingPanelRotationRadians);
    settingsBackdrop_->Update();

    settingsAccent_ = CreateSolidSprite(texturePath, { kCenterSlashX, kCenterSlashY }, layout.diagonalAccentSizePixels,
        { style.diagonalAccentColor.x, style.diagonalAccentColor.y, style.diagonalAccentColor.z, 0.0f });
    settingsAccent_->SetAnchorPoint(kCenterAnchor);
    settingsAccent_->SetRotation(layout.wingPanelRotationRadians);
    settingsAccent_->Update();

    headingUnderlineSprite_ = CreateSolidSprite(texturePath, { CalculateSlashAlignedX(headingUnderlineY), headingUnderlineY },
        layout.headingUnderlineSizePixels, { style.accentColor.x, style.accentColor.y,
        style.accentColor.z, 0.0f });

    const auto& initialState = GetPauseState(PauseViewState::Settings);
    const PauseDisplay initialDisplay = initialState.GetDisplay({});
    const auto firstRow = GetPauseRowRect(PauseViewState::Settings, 0, layout.rows);
    const auto lastRow = GetPauseRowRect(PauseViewState::Settings, initialState.GetRowCount() - 1, layout.rows);
    const float dividerY = lastRow.y + lastRow.height + layout.dividerGapPixels;

    headingText_ = CreateUiText(fontPath, kLeftAnchor, { CalculateSlashAlignedX(layout.headingYPixels), layout.headingYPixels },
        layout.headingFontSizePixels, { style.labelColor.x, style.labelColor.y, style.labelColor.z, 0.0f });
    headingText_->SetText(initialDisplay.title);
    headingText_->Update();

    hintText_ = CreateUiText(fontPath, kTopLeftAnchor,
        { CalculateSlashAlignedX(dividerY + layout.hintGapPixels), dividerY + layout.hintGapPixels },
        layout.hintFontSizePixels, { style.hintColor.x, style.hintColor.y, style.hintColor.z, 0.0f });
    hintText_->SetMaxWidth(firstRow.width);
    hintText_->Update();

    dividerSprite_ = CreateSolidSprite(texturePath, { CalculateSlashAlignedX(dividerY), dividerY },
        { firstRow.width, layout.dividerThicknessPixels }, { style.dividerColor.x, style.dividerColor.y, style.dividerColor.z, 0.0f });

    selectedRowFlashSprite_ = std::make_unique<Sprite>();
    selectedRowFlashSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsSelectedFeather.png");
    selectedRowFlashSprite_->SetAnchorPoint(kCenterAnchor);
    selectedRowFlashSprite_->SetSize({ firstRow.width + selection.featherExtraWidthPixels, selection.featherHeightPixels });
    selectedRowFlashSprite_->SetColor({ selection.flashColor.x, selection.flashColor.y, selection.flashColor.z, 0.0f });
    selectedRowFlashSprite_->Update();

    selectedRowFeatherSprite_ = std::make_unique<Sprite>();
    selectedRowFeatherSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsSelectedFeather.png");
    selectedRowFeatherSprite_->SetAnchorPoint(kCenterAnchor);
    selectedRowFeatherSprite_->SetSize({ firstRow.width + selection.featherExtraWidthPixels, selection.featherHeightPixels });
    selectedRowFeatherSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
    selectedRowFeatherSprite_->Update();

    for (auto& burst : selectionBurstSprites_) {
        burst = std::make_unique<Sprite>();
        burst->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/SettingsFeather.png");
        burst->SetAnchorPoint(kCenterAnchor);
        burst->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
        burst->Update();
    }

    for (auto& rowGauge : sensitivityGaugeSprites_) {
        for (auto& segment : rowGauge) {
            segment = CreateSolidSprite(texturePath, {}, gauge.segmentSizePixels,
                { style.gaugeInactiveColor.x, style.gaugeInactiveColor.y, style.gaugeInactiveColor.z, 0.0f });
            segment->SetAnchorPoint(kCenterAnchor);
            segment->SetRotation(gauge.segmentRotationRadians);
            segment->Update();
        }
    }

    for (int row = 0; row < static_cast<int>(rowSprites_.size()); ++row) {
        const auto rect = GetPauseRowRect(PauseViewState::Settings, row, layout.rows);
        const auto detail = GetPauseDetailRect(PauseViewState::Settings, row, layout.rows);
        const float centerY = rect.y + rect.height * 0.5f;
        rowSprites_[row] = CreateSolidSprite(texturePath, { rect.x, rect.y }, { rect.width, rect.height },
            { style.unselectedRowColor.x, style.unselectedRowColor.y, style.unselectedRowColor.z, 0.0f });
        rowTexts_[row] = CreateUiText(fontPath, kLeftAnchor, { rect.x + layout.rowLabelInsetPixels, centerY },
            layout.rowLabelFontSizePixels, { style.labelColor.x, style.labelColor.y, style.labelColor.z, 0.0f });
        detailSprites_[row] = CreateSolidSprite(texturePath, { detail.x, detail.y }, { detail.width, detail.height },
            { style.detailColor.x, style.detailColor.y, style.detailColor.z, 0.0f });
        detailTexts_[row] = CreateUiText(fontPath, kCenterAnchor, { detail.x + detail.width * 0.5f, centerY },
            layout.detailFontSizePixels, { style.detailTextColor.x, style.detailTextColor.y, style.detailTextColor.z, 0.0f });
        rowTexts_[row]->SetText(initialDisplay.rows[row]);
        rowTexts_[row]->Update();
        detailTexts_[row]->SetText(initialDisplay.rowDetails[row]);
        detailTexts_[row]->Update();
    }

    for (int index = 0; index < static_cast<int>(adjustmentSprites_.size()); ++index) {
        int direction = 1;
        const char* buttonLabel = "+";
        if (index % 2 == 0) {
            direction = -1;
            buttonLabel = "−";
        }
        const auto rect = GetPauseAdjustmentRect(index / 2, direction, layout.rows);
        adjustmentSprites_[index] = CreateSolidSprite(texturePath, { rect.x, rect.y }, { rect.width, rect.height },
            { style.adjustmentColor.x, style.adjustmentColor.y, style.adjustmentColor.z, 0.0f });
        adjustmentTexts_[index] = CreateUiText(fontPath, kCenterAnchor,
            { rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f },
            layout.adjustmentLabelFontSizePixels, { style.labelColor.x, style.labelColor.y, style.labelColor.z, 0.0f });
        adjustmentTexts_[index]->SetText(buttonLabel);
        adjustmentTexts_[index]->Update();
    }
}

void SettingsUi::Reset()
{
    wantsClose_ = false;
    controlsRevealed_ = false;
    selectionReactTime_ = kIdleSelectionReactTimeSeconds;
    selectionReactStrong_ = false;
    state_->Exit(context_);
    state_ = &GetPauseState(PauseViewState::Settings);
    state_->Enter(context_);
    selection_ = 0;
}

void SettingsUi::ChangeState(PauseViewState state, int selection)
{
    state_->Exit(context_);
    state_ = &GetPauseState(state);
    state_->Enter(context_);
    selection_ = selection;
    if (controlsRevealed_) {
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), true);
    }
}

void SettingsUi::RequestClose()
{
    wantsClose_ = true;
}

void SettingsUi::TriggerSelectionReaction(const PauseButtonRect& rowRect, bool strong)
{
    selectionReactTime_ = 0.0f;
    selectionReactStrong_ = strong;
    selectionReactOrigin_ = { rowRect.x + rowRect.width * 0.5f + PauseMenuConfigLoader::Get().selection.featherCenterOffsetXPixels,
        rowRect.y + rowRect.height * 0.5f };
}

bool SettingsUi::HandleMouseInput(const Input& input)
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
    const int previousSelection = selection_;
    if (hasClicked || input.GetMouseDeltaX() != 0 || input.GetMouseDeltaY() != 0) {
        selection_ = hit.row;
        if (selection_ != previousSelection) {
            SoundManager::GetInstance()->Play("UiSelect");
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), false);
        }
    }
    if (!hasClicked) { return false; }

    if (hit.adjustment != 0 || state_->HasSensitivityControls(hit.row)) {
        float amount = kSensitivityStep;
        if (hit.adjustment < 0) {
            amount = -kSensitivityStep;
        }
        state_->AdjustSensitivity(context_, amount);
        SoundManager::GetInstance()->Play("UiSelect");
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), true);
    } else {
        SoundManager::GetInstance()->Play("UiConfirm");
        state_->Activate(context_);
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), true);
    }
    return true;
}

bool SettingsUi::HandleInput(const Input& input)
{
    wantsClose_ = false;
    // タイトル設定ではどのサブ画面にいても TAB で設定自体を閉じる。
    if (input.IsKeyTrigger(DIK_TAB)) {
        return true;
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
        state_->HandleInput(context_, pauseInput);
        if (selection_ != previousSelection || state_ != previousState) {
            if (state_ != previousState) {
                SoundManager::GetInstance()->Play("UiConfirm");
            } else {
                SoundManager::GetInstance()->Play("UiSelect");
            }
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), false);
        } else if (pauseInput.confirm || pauseInput.left || pauseInput.right) {
            if (pauseInput.confirm) {
                SoundManager::GetInstance()->Play("UiConfirm");
            } else {
                SoundManager::GetInstance()->Play("UiSelect");
            }
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), true);
        }
    }
    return wantsClose_;
}

void SettingsUi::UpdateSelectionBurst(float slideOffsetX, float alpha)
{
    if (!selectionBurstSprites_[0]) { return; }
    constexpr float kVisibleAlphaEpsilon = 0.001f;
    const auto& selection = PauseMenuConfigLoader::Get().selection;
    for (size_t i = 0; i < selectionBurstSprites_.size(); ++i) {
        const auto& spec = selection.burstFeathers[i];
        auto& sprite = *selectionBurstSprites_[i];
        if (selectionReactTime_ >= spec.durationSeconds || alpha <= kVisibleAlphaEpsilon) {
            sprite.SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
            continue;
        }
        const float t = selectionReactTime_;
        const float ratio = t / spec.durationSeconds;
        const float dragTravel = MathUtility::AirDragIntegral(selection.burstAirDragRate, t);
        float speedScale = 1.0f;
        float sizeScale = 1.0f;
        if (selectionReactStrong_) {
            speedScale = selection.burstStrongSpeedScale;
            sizeScale = selection.burstStrongSizeScale;
        }
        const float x = selectionReactOrigin_.x + slideOffsetX + spec.startPositionPixels.x +
            spec.velocityPixelsPerSecond.x * speedScale * dragTravel;
        const float y = selectionReactOrigin_.y + spec.startPositionPixels.y +
            spec.velocityPixelsPerSecond.y * speedScale * dragTravel + selection.burstGravityAcceleration * t * t;
        const float fadeIn = Easing::SmoothStep(t / selection.burstFadeInSeconds);
        const float fadeOut = 1.0f - Easing::SmoothStep((ratio - selection.burstFadeOutStartRatio) / selection.burstFadeOutDurationRatio);
        const float rot = spec.baseRotationRadians + spec.spinRadiansPerSecond * dragTravel;
        const float width = spec.sizePixels * sizeScale * (selection.burstWidthBaseRatio + selection.burstWidthPopRatio * fadeIn);
        sprite.SetPosition({ x, y });
        sprite.SetSize({ width, width * 0.5f });
        sprite.SetRotation(rot);
        sprite.SetColor({ selection.burstColor.x, selection.burstColor.y, selection.burstColor.z,
            selection.burstColor.w * fadeIn * fadeOut * alpha });
    }
}

// 設定UIを更新する。
void SettingsUi::Update(const Input* input, float settingsAmount, float titleOffset,
    float titleAlpha, float deltaTimeSeconds)
{
    const auto& cfg = PauseMenuConfigLoader::Get();
    const auto& style = cfg.style;
    const auto& layout = cfg.layout;
    const auto& gauge = cfg.gauge;
    const auto& selection = cfg.selection;
    const auto& ts = cfg.titleSettings;
    const float headingUnderlineY = layout.headingYPixels + layout.headingUnderlineGapPixels;

    uiTime_ = std::fmod(uiTime_ + deltaTimeSeconds, kUiTimeWrapSeconds);
    selectionReactTime_ = (std::min)(selectionReactTime_ + deltaTimeSeconds, kIdleSelectionReactTimeSeconds);

    bool isGamepad = false;
    if (input) {
        isGamepad = input->IsUsingGamepad();
    }
    if (isGamepad) {
        settingsShortcutText_->SetText("Y  設定");
    } else {
        settingsShortcutText_->SetText("TAB  設定");
    }
    settingsShortcutText_->SetPosition(
        { ts.shortcutTextPosition.x + titleOffset * ts.shortcutExitOffsetScale, ts.shortcutTextPosition.y });
    settingsShortcutText_->SetColor(
        { ts.shortcutTextColor.x, ts.shortcutTextColor.y, ts.shortcutTextColor.z, titleAlpha });
    settingsShortcutText_->SetOutlineColor({ 0.0f, 0.0f, 0.0f, titleAlpha });
    settingsShortcutText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, ts.textShadowAlpha * titleAlpha });

    const float alpha = Easing::Clamp01(settingsAmount);
    const float slideOffsetX = (1.0f - settingsAmount) * ts.slideTravelX;
    if (!controlsRevealed_ && settingsAmount >= ts.controlsRevealAmountThreshold) {
        controlsRevealed_ = true;
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_, layout.rows), false);
    }

    settingsBackdrop_->SetPosition({ ts.rightBackdropCenter.x + slideOffsetX, ts.rightBackdropCenter.y });
    settingsBackdrop_->SetColor(
        { style.backdropColor.x, style.backdropColor.y, style.backdropColor.z,
          ts.backdropAlpha * alpha });
    settingsAccent_->SetPosition({ kCenterSlashX + slideOffsetX, kCenterSlashY });
    settingsAccent_->SetColor(
        { style.diagonalAccentColor.x, style.diagonalAccentColor.y, style.diagonalAccentColor.z, alpha });
    headingUnderlineSprite_->SetPosition({ CalculateSlashAlignedX(headingUnderlineY) + slideOffsetX, headingUnderlineY });
    headingUnderlineSprite_->SetColor(
        { style.accentColor.x, style.accentColor.y, style.accentColor.z, alpha });

    PauseDisplayInput displayInput {};
    displayInput.gamepad = isGamepad;
    displayInput.padSensitivity = PlayerAim::GetGamepadAimSensitivity();
    if (input) {
        displayInput.invertedPitch = input->IsGamepadPitchInverted();
    }
    displayInput.mouseSensitivity = PauseMenu::GetSharedMouseSensitivity();
    if (auto* sound = SoundManager::GetInstance()) {
        displayInput.bgmVolume = sound->GetBgmVolume();
        displayInput.seVolume = sound->GetSeVolume();
    }

    const PauseDisplay display = state_->GetDisplay(displayInput);
    const PauseViewState page = state_->GetType();
    const int rowCount = state_->GetRowCount();
    const auto lastRow = GetPauseRowRect(page, rowCount - 1, layout.rows);
    const float dividerY = lastRow.y + lastRow.height + layout.dividerGapPixels;
    dividerSprite_->SetPosition({ CalculateSlashAlignedX(dividerY) + slideOffsetX, dividerY });
    dividerSprite_->SetSize({ lastRow.width, layout.dividerThicknessPixels });
    dividerSprite_->SetColor({ style.dividerColor.x, style.dividerColor.y, style.dividerColor.z, style.dividerColor.w * alpha });

    rowHasGauge_.fill(false);
    float selectedSlideOffset = 0.0f;
    for (int row = 0; row < rowCount; ++row) {
        const auto rect = GetPauseRowRect(page, row, layout.rows);
        const auto detail = GetPauseDetailRect(page, row, layout.rows);
        const bool isSelected = row == selection_;
        const bool hasGauge = state_->HasSensitivityControls(row) &&
            (page == PauseViewState::Settings || page == PauseViewState::Controller || page == PauseViewState::Audio);
        auto& sprite = *rowSprites_[row];
        sprite.SetPosition({ rect.x + slideOffsetX, rect.y });
        sprite.SetSize({ rect.width, rect.height });
        float rowSlideX = 0.0f;
        if (isSelected) {
            const float rt = selectionReactTime_;
            float reactStrength = 1.0f;
            if (selectionReactStrong_) {
                reactStrength = selection.strongReactionScale;
            }
            const float damp = std::exp(-selection.dampingRate * rt);
            const float scaleX = 1.0f - selection.scaleXAmplitude * reactStrength * damp * std::cos(selection.scaleXFrequency * rt);
            const float scaleY = 1.0f + selection.scaleYAmplitude * reactStrength * damp * std::cos(selection.scaleYFrequency * rt);
            const float slideIn = selection.slideStartOffsetXPixels * reactStrength * std::exp(-selection.slideDecayRate * rt);
            const float reactTilt = selection.tiltAmplitude * reactStrength * damp * std::cos(selection.tiltFrequency * rt);
            const float idleFloatY = selection.idleFloatAmplitude * std::sin(uiTime_ * selection.idleFloatFrequency);
            const float idleTilt = selection.idleTiltAmplitude * std::cos(uiTime_ * selection.idleTiltFrequency);
            const float baseWidth = rect.width + selection.featherExtraWidthPixels;
            const Vector2 featherCenter{
                rect.x + rect.width * 0.5f + selection.featherCenterOffsetXPixels + slideOffsetX + slideIn,
                rect.y + rect.height * 0.5f + idleFloatY };

            selectedRowFeatherSprite_->SetPosition(featherCenter);
            selectedRowFeatherSprite_->SetSize({ baseWidth * scaleX, selection.featherHeightPixels * scaleY });
            selectedRowFeatherSprite_->SetRotation(reactTilt + idleTilt);
            selectedRowFeatherSprite_->SetColor({ 1.0f, 1.0f, 1.0f, alpha });

            const float flashRatio = Easing::Clamp01(rt / selection.flashDurationSeconds);
            const float flashAlpha = (1.0f - Easing::SmoothStep(flashRatio)) * selection.flashColor.w * alpha;
            const float flashScale = selection.flashBaseScale + selection.flashExpandScale * Easing::EaseOutCubic(flashRatio);
            selectedRowFlashSprite_->SetPosition(featherCenter);
            selectedRowFlashSprite_->SetSize({ baseWidth * flashScale, selection.featherHeightPixels * flashScale });
            selectedRowFlashSprite_->SetRotation(reactTilt + idleTilt);
            selectedRowFlashSprite_->SetColor(
                { selection.flashColor.x, selection.flashColor.y, selection.flashColor.z, flashAlpha });

            rowSlideX = slideIn * selection.rowSlideFollowRatio;
            selectedSlideOffset = rowSlideX;
        }
        sprite.SetColor({ style.unselectedRowColor.x, style.unselectedRowColor.y, style.unselectedRowColor.z,
            style.unselectedRowColor.w * alpha });

        auto& text = *rowTexts_[row];
        const float centerY = rect.y + rect.height * 0.5f;
        text.SetPosition({ rect.x + layout.rowLabelInsetPixels + slideOffsetX + rowSlideX, centerY });
        if (isSelected) {
            text.SetColor({ style.selectedLabelColor.x, style.selectedLabelColor.y, style.selectedLabelColor.z, alpha });
        } else {
            text.SetColor({ style.unselectedLabelColor.x, style.unselectedLabelColor.y, style.unselectedLabelColor.z, alpha });
        }
        text.SetText(display.rows[row]);

        const bool hasDetailBox = hasGauge || !display.rowDetails[row].empty();
        detailSprites_[row]->SetPosition({ detail.x + slideOffsetX + rowSlideX, detail.y });
        detailSprites_[row]->SetSize({ detail.width, detail.height });
        if (!hasDetailBox) {
            detailSprites_[row]->SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });
            detailTexts_[row]->SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });
        } else if (isSelected) {
            detailSprites_[row]->SetColor({ style.selectedDetailColor.x, style.selectedDetailColor.y, style.selectedDetailColor.z, alpha });
            detailTexts_[row]->SetColor(
                { style.selectedDetailTextColor.x, style.selectedDetailTextColor.y, style.selectedDetailTextColor.z, alpha });
        } else {
            detailSprites_[row]->SetColor({ style.detailColor.x, style.detailColor.y, style.detailColor.z, alpha });
            detailTexts_[row]->SetColor({ style.detailTextColor.x, style.detailTextColor.y, style.detailTextColor.z, alpha });
        }

        if (hasGauge) {
            rowHasGauge_[row] = true;
            float normalized = Easing::Clamp01(displayInput.mouseSensitivity / kMaxSensitivityScale);
            int minLit = 1;
            if (page == PauseViewState::Controller) {
                normalized = Easing::Clamp01(displayInput.padSensitivity / kMaxSensitivityScale);
            } else if (page == PauseViewState::Audio) {
                minLit = 0;
                if (row == 0) {
                    normalized = Easing::Clamp01(displayInput.bgmVolume);
                } else {
                    normalized = Easing::Clamp01(displayInput.seVolume);
                }
            }
            const int segCount = static_cast<int>(sensitivityGaugeSprites_[row].size());
            const int litSegments = std::clamp(
                static_cast<int>(std::lround(normalized * static_cast<float>(segCount))),
                minLit, segCount);
            const float gaugeLeft = detail.x + slideOffsetX + rowSlideX + gauge.leftInsetPixels;
            for (int seg = 0; seg < segCount; ++seg) {
                auto& bar = *sensitivityGaugeSprites_[row][seg];
                bar.SetPosition({ gaugeLeft + static_cast<float>(seg) * gauge.segmentSpacingPixels, centerY });
                if (seg < litSegments) {
                    bar.SetColor({ style.accentColor.x, style.accentColor.y,
                        style.accentColor.z, alpha });
                } else {
                    bar.SetColor({ style.gaugeInactiveColor.x, style.gaugeInactiveColor.y, style.gaugeInactiveColor.z, alpha });
                }
            }
            detailTexts_[row]->SetPosition({ detail.x + slideOffsetX + rowSlideX + detail.width - gauge.labelRightInsetPixels, centerY });
        } else {
            detailTexts_[row]->SetPosition({ detail.x + slideOffsetX + rowSlideX + detail.width * 0.5f, centerY });
        }
        detailTexts_[row]->SetText(display.rowDetails[row]);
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
        adjustmentSprites_[index]->SetPosition({ rect.x + slideOffsetX + buttonSlideX, rect.y });
        adjustmentSprites_[index]->SetSize({ rect.width, rect.height });
        adjustmentSprites_[index]->SetColor(
            { style.adjustmentColor.x, style.adjustmentColor.y, style.adjustmentColor.z, alpha });
        adjustmentTexts_[index]->SetPosition(
            { rect.x + slideOffsetX + buttonSlideX + rect.width * 0.5f, rect.y + rect.height * 0.5f });
        adjustmentTexts_[index]->SetColor({ style.labelColor.x, style.labelColor.y, style.labelColor.z, alpha });
    }

    headingText_->SetText(display.title);
    headingText_->SetPosition({ CalculateSlashAlignedX(layout.headingYPixels) + slideOffsetX, layout.headingYPixels });
    headingText_->SetColor({ style.labelColor.x, style.labelColor.y, style.labelColor.z, alpha });

    std::string hint = display.hint;
    if (page == PauseViewState::Settings) {
        if (isGamepad) {
            hint = "十字キー 選択・調整 / A 決定 / B 戻る";
        } else {
            hint = "↑↓ 選択 / ←→ 調整 / ENTER 決定\nTAB 設定を閉じる";
        }
    }
    const float hintY = dividerY + layout.hintGapPixels;
    hintText_->SetText(hint);
    hintText_->SetMaxWidth(lastRow.width);
    hintText_->SetPosition({ CalculateSlashAlignedX(hintY) + slideOffsetX, hintY });
    hintText_->SetColor({ style.hintColor.x, style.hintColor.y, style.hintColor.z, alpha });

    UpdateSelectionBurst(slideOffsetX, alpha);
}

// オブジェクトを更新する。
void SettingsUi::UpdateObjects()
{
    settingsBackdrop_->Update();
    settingsAccent_->Update();
    headingUnderlineSprite_->Update();
    selectedRowFlashSprite_->Update();
    selectedRowFeatherSprite_->Update();
    for (auto& burst : selectionBurstSprites_) { burst->Update(); }
    dividerSprite_->Update();
    for (auto& row : rowSprites_) { row->Update(); }
    for (auto& detail : detailSprites_) { detail->Update(); }
    for (auto& rowGauge : sensitivityGaugeSprites_) {
        for (auto& bar : rowGauge) { bar->Update(); }
    }
    for (auto& button : adjustmentSprites_) { button->Update(); }

    settingsShortcutText_->Update();
    headingText_->Update();
    hintText_->Update();
    for (auto& text : rowTexts_) { text->Update(); }
    for (auto& text : detailTexts_) { text->Update(); }
    for (auto& text : adjustmentTexts_) { text->Update(); }
}

// 背景と設定UIスプライトを描画する。
void SettingsUi::DrawBackground()
{
    settingsBackdrop_->Draw();
    settingsAccent_->Draw();
    headingUnderlineSprite_->Draw();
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

// ショートカットを描画する。
void SettingsUi::DrawShortcut()
{
    settingsShortcutText_->Draw();
}

// 設定テキストを描画する。
void SettingsUi::DrawSettingsText()
{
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
