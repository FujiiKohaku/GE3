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
constexpr float kTextShadowAlpha = 0.6f;
constexpr Vector2 kShortcutTextPosition { 90.0f, 602.0f };
constexpr Vector4 kShortcutTextColor { 0.72f, 0.86f, 0.94f, 1.0f };
constexpr float kShortcutExitOffsetScale = 1.34f;

constexpr Vector4 kSettingsBackdropColor { 0.0028f, 0.0035f, 0.0065f, 0.96f };
constexpr Vector4 kSettingsDiagonalAccentColor { 0.045f, 0.44f, 0.68f, 1.0f };
constexpr Vector4 kUnselectedRowColor { 0.015f, 0.018f, 0.026f, 0.96f };
constexpr Vector4 kSelectedLabelColor { 0.008f, 0.010f, 0.016f, 1.0f };
constexpr Vector4 kUnselectedLabelColor { 0.88f, 0.91f, 0.95f, 1.0f };
constexpr Vector4 kSelectedDetailColor { 0.008f, 0.010f, 0.016f, 1.0f };
constexpr Vector4 kDetailColor { 0.005f, 0.006f, 0.011f, 1.0f };
constexpr Vector4 kSelectedDetailTextColor { 0.325f, 0.847f, 0.910f, 1.0f };
constexpr Vector4 kDetailTextColor { 0.68f, 0.75f, 0.82f, 1.0f };
constexpr Vector4 kHintColor { 0.56f, 0.62f, 0.70f, 1.0f };
constexpr Vector4 kLabelColor { 0.96f, 0.98f, 1.0f, 1.0f };
constexpr Vector4 kDividerColor { 0.24f, 0.30f, 0.36f, 0.70f };
constexpr Vector4 kAdjustmentColor { 0.022f, 0.24f, 0.38f, 1.0f };
constexpr Vector4 kGaugeInactiveColor { 0.042f, 0.052f, 0.072f, 1.0f };
constexpr Vector4 kSelectionFlashColor { 0.22f, 0.88f, 1.0f, 1.0f };

constexpr float kRowLabelInset = 22.0f;
constexpr float kSelectedFeatherExtraWidth = 156.0f;
constexpr float kSelectedFeatherHeight = 100.0f;
constexpr float kSelectedFeatherCenterBiasX = -24.0f;
constexpr float kCenterSlashX = 574.0f;
constexpr float kCenterSlashY = 302.0f;
constexpr float kCenterSlashRotation = 0.28f;
constexpr float kCenterSlashSlope = 0.287554f;
constexpr float kLayoutOffsetFromSlash = 162.0f;
constexpr float kSettingsDividerGap = 31.0f;
constexpr float kSettingsHintGap = 22.0f;
constexpr float kSlideTravelX = 760.0f;
constexpr int kSensitivityGaugeSegments = 10;

// 右側の黒パネルは、中央のシアン斜線の右側だけぴったり覆う位置に配置する。
constexpr Vector2 kRightBackdropCenter { 1119.26f, 208.00f };
constexpr Vector2 kRightBackdropSize { 1100.0f, 1560.0f };

// フォント・レイアウト・ゲージ配置定数
constexpr float kShortcutFontSize = 20.0f;
constexpr Vector2 kDiagonalAccentSize { 14.0f, 1020.0f };
constexpr float kHeadingUnderlineY = 218.0f;
constexpr Vector2 kHeadingUnderlineSize { 148.0f, 4.0f };
constexpr float kHeadingY = 166.0f;
constexpr float kHeadingFontSize = 52.0f;
constexpr float kHintFontSize = 14.0f;
constexpr Vector2 kGaugeSegmentSize { 8.0f, 14.0f };
constexpr float kGaugeSegmentRotationRadians = 0.24f;
constexpr float kRowLabelFontSize = 22.0f;
constexpr float kDetailFontSize = 14.0f;
constexpr float kAdjustmentLabelFontSize = 24.0f;
constexpr float kSensitivityStep = 0.1f;
constexpr float kMaxSensitivityScale = 2.0f;
constexpr float kGaugeLeftInset = 36.0f;
constexpr float kGaugeSegmentStep = 11.2f;
constexpr float kGaugeValueRightInset = 52.0f;
constexpr float kUiTimeWrapSeconds = 24.0f;
constexpr float kIdleSelectionReactTimeSeconds = 10.0f;
constexpr float kControlsRevealAmountThreshold = 0.85f;

// 選択バースト羽・選択中プレートリアクション定数
constexpr float kBurstAirDragRate = 3.4f;
constexpr float kBurstStrongSpeedScale = 1.25f;
constexpr float kBurstStrongSizeScale = 1.15f;
constexpr float kBurstGravityAcceleration = 42.0f;
constexpr float kBurstFadeInSeconds = 0.05f;
constexpr float kBurstFadeOutStartRatio = 0.35f;
constexpr float kBurstFadeOutDurationRatio = 0.65f;
constexpr float kBurstWidthBaseRatio = 0.72f;
constexpr float kBurstWidthPopRatio = 0.28f;
constexpr Vector4 kBurstFeatherColor { 0.94f, 0.98f, 1.0f, 0.90f };
constexpr float kSelectionStrongReactionScale = 1.25f;
constexpr float kSelectionDampingRate = 13.5f;
constexpr float kSelectionScaleXAmplitude = 0.24f;
constexpr float kSelectionScaleXFrequency = 19.0f;
constexpr float kSelectionScaleYAmplitude = 0.22f;
constexpr float kSelectionScaleYFrequency = 21.0f;
constexpr float kSelectionSlideStartOffsetX = -24.0f;
constexpr float kSelectionSlideDecayRate = 15.0f;
constexpr float kSelectionTiltAmplitude = -0.045f;
constexpr float kSelectionTiltFrequency = 17.0f;
constexpr float kSelectionIdleFloatAmplitude = 1.4f;
constexpr float kSelectionIdleFloatFrequency = 2.4f;
constexpr float kSelectionIdleTiltAmplitude = 0.006f;
constexpr float kSelectionIdleTiltFrequency = 1.9f;
constexpr float kSelectionFlashDurationSeconds = 0.22f;
constexpr float kSelectionFlashMaxAlpha = 0.85f;
constexpr float kSelectionFlashBaseScale = 1.02f;
constexpr float kSelectionFlashExpandScale = 0.14f;
constexpr float kSelectionRowSlideFollowRatio = 0.42f;

struct TitleSelectionBurstSpec {
    Vector2 startOffset;
    Vector2 velocity;
    float size;
    float baseRotation;
    float spinRate;
    float duration;
};

constexpr std::array<TitleSelectionBurstSpec, 6> kSelectionBurstFeathers{{
    { {  240.0f, -12.0f }, {  420.0f, -155.0f }, 86.0f, -0.26f,  2.2f, 0.62f },
    { {  255.0f,  10.0f }, {  480.0f,   95.0f }, 74.0f,  0.18f, -2.5f, 0.56f },
    { {   60.0f, -34.0f }, {  240.0f, -195.0f }, 68.0f, -0.45f,  2.8f, 0.52f },
    { {  -40.0f,  34.0f }, {  180.0f,  170.0f }, 78.0f,  0.34f, -2.1f, 0.60f },
    { { -210.0f, -18.0f }, { -220.0f, -135.0f }, 64.0f,  0.42f, -2.9f, 0.50f },
    { {  150.0f,  32.0f }, {  340.0f,  150.0f }, 92.0f,  0.12f,  1.8f, 0.68f },
}};

float CalculateSlashAlignedX(float y)
{
    return kCenterSlashX + (y - kCenterSlashY) * kCenterSlashSlope + kLayoutOffsetFromSlash;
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

    settingsShortcutText_ = std::make_unique<Text>();
    settingsShortcutText_->Initialize(fontPath);
    settingsShortcutText_->SetText("TAB  設定");
    settingsShortcutText_->SetPosition(kShortcutTextPosition);
    settingsShortcutText_->SetFontSize(kShortcutFontSize);
    settingsShortcutText_->SetColor(kShortcutTextColor);
    settingsShortcutText_->SetOutlineWidth(1.0f);

    settingsBackdrop_ = CreateSolidSprite(texturePath, kRightBackdropCenter, kRightBackdropSize,
        { kSettingsBackdropColor.x, kSettingsBackdropColor.y, kSettingsBackdropColor.z, 0.0f });
    settingsBackdrop_->SetAnchorPoint(kCenterAnchor);
    settingsBackdrop_->SetRotation(kCenterSlashRotation);
    settingsBackdrop_->Update();

    settingsAccent_ = CreateSolidSprite(texturePath, { kCenterSlashX, kCenterSlashY }, kDiagonalAccentSize,
        { kSettingsDiagonalAccentColor.x, kSettingsDiagonalAccentColor.y, kSettingsDiagonalAccentColor.z, 0.0f });
    settingsAccent_->SetAnchorPoint(kCenterAnchor);
    settingsAccent_->SetRotation(kCenterSlashRotation);
    settingsAccent_->Update();

    headingUnderlineSprite_ = CreateSolidSprite(texturePath, { CalculateSlashAlignedX(kHeadingUnderlineY), kHeadingUnderlineY },
        kHeadingUnderlineSize, { HudFrame::kPlayerActionCyan.x, HudFrame::kPlayerActionCyan.y,
        HudFrame::kPlayerActionCyan.z, 0.0f });

    const auto& initialState = GetPauseState(PauseViewState::Settings);
    const PauseDisplay initialDisplay = initialState.GetDisplay({});
    const auto firstRow = GetPauseRowRect(PauseViewState::Settings, 0);
    const auto lastRow = GetPauseRowRect(PauseViewState::Settings, initialState.GetRowCount() - 1);
    const float dividerY = lastRow.y + lastRow.height + kSettingsDividerGap;

    headingText_ = CreateUiText(fontPath, kLeftAnchor, { CalculateSlashAlignedX(kHeadingY), kHeadingY },
        kHeadingFontSize, { kLabelColor.x, kLabelColor.y, kLabelColor.z, 0.0f });
    headingText_->SetText(initialDisplay.title);
    headingText_->Update();

    hintText_ = CreateUiText(fontPath, kTopLeftAnchor,
        { CalculateSlashAlignedX(dividerY + kSettingsHintGap), dividerY + kSettingsHintGap },
        kHintFontSize, { kHintColor.x, kHintColor.y, kHintColor.z, 0.0f });
    hintText_->SetMaxWidth(firstRow.width);
    hintText_->Update();

    dividerSprite_ = CreateSolidSprite(texturePath, { CalculateSlashAlignedX(dividerY), dividerY },
        { firstRow.width, 1.0f }, { kDividerColor.x, kDividerColor.y, kDividerColor.z, 0.0f });

    selectedRowFlashSprite_ = std::make_unique<Sprite>();
    selectedRowFlashSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsSelectedFeather.png");
    selectedRowFlashSprite_->SetAnchorPoint(kCenterAnchor);
    selectedRowFlashSprite_->SetSize({ firstRow.width + kSelectedFeatherExtraWidth, kSelectedFeatherHeight });
    selectedRowFlashSprite_->SetColor({ kSelectionFlashColor.x, kSelectionFlashColor.y, kSelectionFlashColor.z, 0.0f });
    selectedRowFlashSprite_->Update();

    selectedRowFeatherSprite_ = std::make_unique<Sprite>();
    selectedRowFeatherSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsSelectedFeather.png");
    selectedRowFeatherSprite_->SetAnchorPoint(kCenterAnchor);
    selectedRowFeatherSprite_->SetSize({ firstRow.width + kSelectedFeatherExtraWidth, kSelectedFeatherHeight });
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
            segment = CreateSolidSprite(texturePath, {}, kGaugeSegmentSize,
                { kGaugeInactiveColor.x, kGaugeInactiveColor.y, kGaugeInactiveColor.z, 0.0f });
            segment->SetAnchorPoint(kCenterAnchor);
            segment->SetRotation(kGaugeSegmentRotationRadians);
            segment->Update();
        }
    }

    for (int row = 0; row < static_cast<int>(rowSprites_.size()); ++row) {
        const auto rect = GetPauseRowRect(PauseViewState::Settings, row);
        const auto detail = GetPauseDetailRect(PauseViewState::Settings, row);
        const float centerY = rect.y + rect.height * 0.5f;
        rowSprites_[row] = CreateSolidSprite(texturePath, { rect.x, rect.y }, { rect.width, rect.height },
            { kUnselectedRowColor.x, kUnselectedRowColor.y, kUnselectedRowColor.z, 0.0f });
        rowTexts_[row] = CreateUiText(fontPath, kLeftAnchor, { rect.x + kRowLabelInset, centerY },
            kRowLabelFontSize, { kLabelColor.x, kLabelColor.y, kLabelColor.z, 0.0f });
        detailSprites_[row] = CreateSolidSprite(texturePath, { detail.x, detail.y }, { detail.width, detail.height },
            { kDetailColor.x, kDetailColor.y, kDetailColor.z, 0.0f });
        detailTexts_[row] = CreateUiText(fontPath, kCenterAnchor, { detail.x + detail.width * 0.5f, centerY },
            kDetailFontSize, { kDetailTextColor.x, kDetailTextColor.y, kDetailTextColor.z, 0.0f });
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
        const auto rect = GetPauseAdjustmentRect(index / 2, direction);
        adjustmentSprites_[index] = CreateSolidSprite(texturePath, { rect.x, rect.y }, { rect.width, rect.height },
            { kAdjustmentColor.x, kAdjustmentColor.y, kAdjustmentColor.z, 0.0f });
        adjustmentTexts_[index] = CreateUiText(fontPath, kCenterAnchor,
            { rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f },
            kAdjustmentLabelFontSize, { kLabelColor.x, kLabelColor.y, kLabelColor.z, 0.0f });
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
    selectionReactOrigin_ = { rowRect.x + rowRect.width * 0.5f + kSelectedFeatherCenterBiasX,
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
    for (size_t i = 0; i < selectionBurstSprites_.size(); ++i) {
        const auto& spec = kSelectionBurstFeathers[i];
        auto& sprite = *selectionBurstSprites_[i];
        if (selectionReactTime_ >= spec.duration || alpha <= 0.001f) {
            sprite.SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
            continue;
        }
        const float t = selectionReactTime_;
        const float ratio = t / spec.duration;
        const float dragTravel = MathUtility::AirDragIntegral(kBurstAirDragRate, t);
        float speedScale = 1.0f;
        float sizeScale = 1.0f;
        if (selectionReactStrong_) {
            speedScale = kBurstStrongSpeedScale;
            sizeScale = kBurstStrongSizeScale;
        }
        const float x = selectionReactOrigin_.x + slideOffsetX + spec.startOffset.x +
            spec.velocity.x * speedScale * dragTravel;
        const float y = selectionReactOrigin_.y + spec.startOffset.y +
            spec.velocity.y * speedScale * dragTravel + kBurstGravityAcceleration * t * t;
        const float fadeIn = Easing::SmoothStep(t / kBurstFadeInSeconds);
        const float fadeOut = 1.0f - Easing::SmoothStep((ratio - kBurstFadeOutStartRatio) / kBurstFadeOutDurationRatio);
        const float rot = spec.baseRotation + spec.spinRate * dragTravel;
        const float width = spec.size * sizeScale * (kBurstWidthBaseRatio + kBurstWidthPopRatio * fadeIn);
        sprite.SetPosition({ x, y });
        sprite.SetSize({ width, width * 0.5f });
        sprite.SetRotation(rot);
        sprite.SetColor({ kBurstFeatherColor.x, kBurstFeatherColor.y, kBurstFeatherColor.z,
            kBurstFeatherColor.w * fadeIn * fadeOut * alpha });
    }
}

// 設定UIを更新する。
void SettingsUi::Update(const Input* input, float settingsAmount, float titleOffset,
    float titleAlpha, float deltaTimeSeconds)
{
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
        { kShortcutTextPosition.x + titleOffset * kShortcutExitOffsetScale, kShortcutTextPosition.y });
    settingsShortcutText_->SetColor(
        { kShortcutTextColor.x, kShortcutTextColor.y, kShortcutTextColor.z, titleAlpha });
    settingsShortcutText_->SetOutlineColor({ 0.0f, 0.0f, 0.0f, titleAlpha });
    settingsShortcutText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, kTextShadowAlpha * titleAlpha });

    const float alpha = Easing::Clamp01(settingsAmount);
    const float slideOffsetX = (1.0f - settingsAmount) * kSlideTravelX;
    if (!controlsRevealed_ && settingsAmount >= kControlsRevealAmountThreshold) {
        controlsRevealed_ = true;
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), false);
    }

    settingsBackdrop_->SetPosition({ kRightBackdropCenter.x + slideOffsetX, kRightBackdropCenter.y });
    settingsBackdrop_->SetColor(
        { kSettingsBackdropColor.x, kSettingsBackdropColor.y, kSettingsBackdropColor.z,
          kSettingsBackdropColor.w * alpha });
    settingsAccent_->SetPosition({ kCenterSlashX + slideOffsetX, kCenterSlashY });
    settingsAccent_->SetColor(
        { kSettingsDiagonalAccentColor.x, kSettingsDiagonalAccentColor.y, kSettingsDiagonalAccentColor.z, alpha });
    headingUnderlineSprite_->SetPosition({ CalculateSlashAlignedX(kHeadingUnderlineY) + slideOffsetX, kHeadingUnderlineY });
    headingUnderlineSprite_->SetColor(
        { HudFrame::kPlayerActionCyan.x, HudFrame::kPlayerActionCyan.y, HudFrame::kPlayerActionCyan.z, alpha });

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
    const auto lastRow = GetPauseRowRect(page, rowCount - 1);
    const float dividerY = lastRow.y + lastRow.height + kSettingsDividerGap;
    dividerSprite_->SetPosition({ CalculateSlashAlignedX(dividerY) + slideOffsetX, dividerY });
    dividerSprite_->SetSize({ lastRow.width, 1.0f });
    dividerSprite_->SetColor({ kDividerColor.x, kDividerColor.y, kDividerColor.z, kDividerColor.w * alpha });

    rowHasGauge_.fill(false);
    float selectedSlideOffset = 0.0f;
    for (int row = 0; row < rowCount; ++row) {
        const auto rect = GetPauseRowRect(page, row);
        const auto detail = GetPauseDetailRect(page, row);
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
                reactStrength = kSelectionStrongReactionScale;
            }
            const float damp = std::exp(-kSelectionDampingRate * rt);
            const float scaleX = 1.0f - kSelectionScaleXAmplitude * reactStrength * damp * std::cos(kSelectionScaleXFrequency * rt);
            const float scaleY = 1.0f + kSelectionScaleYAmplitude * reactStrength * damp * std::cos(kSelectionScaleYFrequency * rt);
            const float slideIn = kSelectionSlideStartOffsetX * reactStrength * std::exp(-kSelectionSlideDecayRate * rt);
            const float reactTilt = kSelectionTiltAmplitude * reactStrength * damp * std::cos(kSelectionTiltFrequency * rt);
            const float idleFloatY = kSelectionIdleFloatAmplitude * std::sin(uiTime_ * kSelectionIdleFloatFrequency);
            const float idleTilt = kSelectionIdleTiltAmplitude * std::cos(uiTime_ * kSelectionIdleTiltFrequency);
            const float baseWidth = rect.width + kSelectedFeatherExtraWidth;
            const Vector2 featherCenter{
                rect.x + rect.width * 0.5f + kSelectedFeatherCenterBiasX + slideOffsetX + slideIn,
                rect.y + rect.height * 0.5f + idleFloatY };

            selectedRowFeatherSprite_->SetPosition(featherCenter);
            selectedRowFeatherSprite_->SetSize({ baseWidth * scaleX, kSelectedFeatherHeight * scaleY });
            selectedRowFeatherSprite_->SetRotation(reactTilt + idleTilt);
            selectedRowFeatherSprite_->SetColor({ 1.0f, 1.0f, 1.0f, alpha });

            const float flashRatio = Easing::Clamp01(rt / kSelectionFlashDurationSeconds);
            const float flashAlpha = (1.0f - Easing::SmoothStep(flashRatio)) * kSelectionFlashMaxAlpha * alpha;
            const float flashScale = kSelectionFlashBaseScale + kSelectionFlashExpandScale * Easing::EaseOutCubic(flashRatio);
            selectedRowFlashSprite_->SetPosition(featherCenter);
            selectedRowFlashSprite_->SetSize({ baseWidth * flashScale, kSelectedFeatherHeight * flashScale });
            selectedRowFlashSprite_->SetRotation(reactTilt + idleTilt);
            selectedRowFlashSprite_->SetColor(
                { kSelectionFlashColor.x, kSelectionFlashColor.y, kSelectionFlashColor.z, flashAlpha });

            rowSlideX = slideIn * kSelectionRowSlideFollowRatio;
            selectedSlideOffset = rowSlideX;
        }
        sprite.SetColor({ kUnselectedRowColor.x, kUnselectedRowColor.y, kUnselectedRowColor.z,
            kUnselectedRowColor.w * alpha });

        auto& text = *rowTexts_[row];
        const float centerY = rect.y + rect.height * 0.5f;
        text.SetPosition({ rect.x + kRowLabelInset + slideOffsetX + rowSlideX, centerY });
        if (isSelected) {
            text.SetColor({ kSelectedLabelColor.x, kSelectedLabelColor.y, kSelectedLabelColor.z, alpha });
        } else {
            text.SetColor({ kUnselectedLabelColor.x, kUnselectedLabelColor.y, kUnselectedLabelColor.z, alpha });
        }
        text.SetText(display.rows[row]);

        const bool hasDetailBox = hasGauge || !display.rowDetails[row].empty();
        detailSprites_[row]->SetPosition({ detail.x + slideOffsetX + rowSlideX, detail.y });
        detailSprites_[row]->SetSize({ detail.width, detail.height });
        if (!hasDetailBox) {
            detailSprites_[row]->SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });
            detailTexts_[row]->SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });
        } else if (isSelected) {
            detailSprites_[row]->SetColor({ kSelectedDetailColor.x, kSelectedDetailColor.y, kSelectedDetailColor.z, alpha });
            detailTexts_[row]->SetColor(
                { kSelectedDetailTextColor.x, kSelectedDetailTextColor.y, kSelectedDetailTextColor.z, alpha });
        } else {
            detailSprites_[row]->SetColor({ kDetailColor.x, kDetailColor.y, kDetailColor.z, alpha });
            detailTexts_[row]->SetColor({ kDetailTextColor.x, kDetailTextColor.y, kDetailTextColor.z, alpha });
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
            const int litSegments = std::clamp(
                static_cast<int>(std::lround(normalized * static_cast<float>(kSensitivityGaugeSegments))),
                minLit, kSensitivityGaugeSegments);
            const float gaugeLeft = detail.x + slideOffsetX + rowSlideX + kGaugeLeftInset;
            const float segmentStep = kGaugeSegmentStep;
            for (int seg = 0; seg < kSensitivityGaugeSegments; ++seg) {
                auto& bar = *sensitivityGaugeSprites_[row][seg];
                bar.SetPosition({ gaugeLeft + static_cast<float>(seg) * segmentStep, centerY });
                if (seg < litSegments) {
                    bar.SetColor({ HudFrame::kPlayerActionCyan.x, HudFrame::kPlayerActionCyan.y,
                        HudFrame::kPlayerActionCyan.z, alpha });
                } else {
                    bar.SetColor({ kGaugeInactiveColor.x, kGaugeInactiveColor.y, kGaugeInactiveColor.z, alpha });
                }
            }
            detailTexts_[row]->SetPosition({ detail.x + slideOffsetX + rowSlideX + detail.width - kGaugeValueRightInset, centerY });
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
        const auto rect = GetPauseAdjustmentRect(buttonRow, direction);
        adjustmentSprites_[index]->SetPosition({ rect.x + slideOffsetX + buttonSlideX, rect.y });
        adjustmentSprites_[index]->SetSize({ rect.width, rect.height });
        adjustmentSprites_[index]->SetColor(
            { kAdjustmentColor.x, kAdjustmentColor.y, kAdjustmentColor.z, alpha });
        adjustmentTexts_[index]->SetPosition(
            { rect.x + slideOffsetX + buttonSlideX + rect.width * 0.5f, rect.y + rect.height * 0.5f });
        adjustmentTexts_[index]->SetColor({ kLabelColor.x, kLabelColor.y, kLabelColor.z, alpha });
    }

    headingText_->SetText(display.title);
    headingText_->SetPosition({ CalculateSlashAlignedX(kHeadingY) + slideOffsetX, kHeadingY });
    headingText_->SetColor({ kLabelColor.x, kLabelColor.y, kLabelColor.z, alpha });

    std::string hint = display.hint;
    if (page == PauseViewState::Settings) {
        if (isGamepad) {
            hint = "十字キー 選択・調整 / A 決定 / B 戻る";
        } else {
            hint = "↑↓ 選択 / ←→ 調整 / ENTER 決定\nTAB 設定を閉じる";
        }
    }
    const float hintY = dividerY + kSettingsHintGap;
    hintText_->SetText(hint);
    hintText_->SetMaxWidth(lastRow.width);
    hintText_->SetPosition({ CalculateSlashAlignedX(hintY) + slideOffsetX, hintY });
    hintText_->SetColor({ kHintColor.x, kHintColor.y, kHintColor.z, alpha });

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
