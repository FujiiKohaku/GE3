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
#include <cmath>
#include <utility>

namespace {
float gSharedMouseSensitivity = 1.0f;
constexpr Vector2 kCenterAnchor { 0.5f, 0.5f };
constexpr Vector2 kLeftAnchor { 0.0f, 0.5f };
constexpr Vector2 kTopLeftAnchor { 0.0f, 0.0f };
constexpr Vector4 kSettingsBackdropColor { 0.0028f, 0.0035f, 0.0065f, 1.0f };
constexpr Vector4 kSettingsWingPanelColor { 0.011f, 0.013f, 0.020f, 1.0f };
constexpr Vector4 kSettingsDiagonalAccentColor { 0.045f, 0.44f, 0.68f, 1.0f };
constexpr Vector4 kSelectedPauseRowColor { 0.94f, 0.96f, 0.99f, 1.0f };
constexpr Vector4 kUnselectedPauseRowColor { 0.015f, 0.018f, 0.026f, 0.96f };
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
constexpr int kSensitivityGaugeSegments = 10;

struct SelectionBurstSpec {
    Vector2 startOffset;
    Vector2 velocity;
    float size;
    float baseRotation;
    float spinRate;
    float duration;
};

constexpr std::array<SelectionBurstSpec, 6> kSelectionBurstFeathers{{
    { {  240.0f, -12.0f }, {  420.0f, -155.0f }, 86.0f, -0.26f,  2.2f, 0.62f },
    { {  255.0f,  10.0f }, {  480.0f,   95.0f }, 74.0f,  0.18f, -2.5f, 0.56f },
    { {   60.0f, -34.0f }, {  240.0f, -195.0f }, 68.0f, -0.45f,  2.8f, 0.52f },
    { {  -40.0f,  34.0f }, {  180.0f,  170.0f }, 78.0f,  0.34f, -2.1f, 0.60f },
    { { -210.0f, -18.0f }, { -220.0f, -135.0f }, 64.0f,  0.42f, -2.9f, 0.50f },
    { {  150.0f,  32.0f }, {  340.0f,  150.0f }, 92.0f,  0.12f,  1.8f, 0.68f },
}};

struct ScatterFeatherSpec {
    Vector2 start;
    Vector2 velocity;
    float size;
    float baseRotation;
    float spinRate;
    float flutterAmp;
    float flutterFreq;
    float phase;
    float duration;
    float maxAlpha;
};

constexpr std::array<ScatterFeatherSpec, 16> kScatterFeathers{{
    { { 470.0f, 110.0f }, {  860.0f, -150.0f }, 156.0f, -0.32f,  1.05f, 22.0f, 3.2f, 0.2f, 1.75f, 0.68f },
    { { 520.0f, 185.0f }, { 1120.0f,  -85.0f }, 178.0f, -0.18f, -0.82f, 26.0f, 2.8f, 1.1f, 1.95f, 0.52f },
    { { 430.0f, 250.0f }, {  720.0f,   50.0f }, 142.0f,  0.14f,  1.25f, 20.0f, 3.7f, 2.3f, 1.65f, 0.70f },
    { { 560.0f, 290.0f }, { 1260.0f,   15.0f }, 192.0f, -0.24f, -0.90f, 28.0f, 2.5f, 0.8f, 2.15f, 0.42f },
    { { 490.0f, 365.0f }, {  940.0f,  120.0f }, 152.0f,  0.26f,  1.10f, 24.0f, 3.4f, 3.4f, 1.85f, 0.64f },
    { { 600.0f, 210.0f }, { 1180.0f, -125.0f }, 134.0f, -0.40f, -1.30f, 18.0f, 4.0f, 1.9f, 1.55f, 0.58f },
    { { 420.0f, 450.0f }, {  880.0f,  175.0f }, 170.0f,  0.34f,  0.78f, 26.0f, 2.7f, 4.2f, 2.05f, 0.50f },
    { { 540.0f, 520.0f }, { 1080.0f,  110.0f }, 146.0f,  0.10f, -1.15f, 21.0f, 3.5f, 5.1f, 1.80f, 0.62f },
    { { 380.0f, 175.0f }, {  680.0f,  -95.0f }, 184.0f, -0.15f,  0.68f, 28.0f, 2.4f, 2.7f, 2.20f, 0.36f },
    { { 620.0f, 410.0f }, { 1040.0f,   55.0f }, 130.0f, -0.08f,  1.40f, 17.0f, 4.1f, 0.5f, 1.50f, 0.66f },
    { { 450.0f, 575.0f }, {  840.0f,  160.0f }, 164.0f,  0.38f, -0.92f, 24.0f, 3.0f, 3.9f, 1.95f, 0.48f },
    { { 580.0f, 120.0f }, {  980.0f,  -75.0f }, 172.0f, -0.28f,  0.80f, 23.0f, 2.9f, 1.5f, 1.90f, 0.44f },
    { { 350.0f, 330.0f }, {  760.0f,   35.0f }, 196.0f, -0.10f, -0.62f, 30.0f, 2.2f, 4.8f, 2.30f, 0.30f },
    { { 630.0f, 540.0f }, { 1160.0f,  115.0f }, 138.0f,  0.22f,  1.28f, 19.0f, 3.6f, 2.1f, 1.65f, 0.56f },
    { { 500.0f,  75.0f }, {  920.0f,  -40.0f }, 128.0f, -0.26f, -1.20f, 17.0f, 3.9f, 5.6f, 1.60f, 0.60f },
    { { 530.0f, 625.0f }, { 1020.0f,   85.0f }, 160.0f,  0.18f,  1.00f, 22.0f, 3.2f, 0.9f, 1.90f, 0.46f },
}};

float CalculateSlashAlignedX(float y)
{
    return kCenterSlashX + (y - kCenterSlashY) * kCenterSlashSlope + kLayoutOffsetFromSlash;
}
constexpr float kSettingsAnimationSeconds = 9.0f / 24.0f;
constexpr float kSettingsTransitionSeconds = 0.76f;
constexpr float kSettingsCoverProgress = kSettingsAnimationSeconds / kSettingsTransitionSeconds;
constexpr float kSettingsRevealProgress = kSettingsCoverProgress + 0.035f;
constexpr float kSettingsFlashEndProgress = 0.79f;
constexpr float kSettingsControlsProgress = 0.86f;
constexpr Vector2 kWingTileSize { 1152.0f, 864.0f };
constexpr int kWingAtlasColumns = 2;
constexpr float kHandoffOverscan = 1.42f;
constexpr float kHandoffVerticalFov = 0.45f;
// 同じ外翼の頂点を、切り替え用画像と待機画像のそれぞれで測ったUV。
constexpr Vector2 kHandoffAnchor { 0.501938f, 0.492028f };
constexpr Vector2 kHandoffReference { 0.4048f, 0.5421f };
constexpr Vector2 kIdleAnchor { 0.50f, 0.36f };
constexpr Vector2 kIdleReference { 0.478f, 0.376f };
constexpr float kIdleWingWidth = 1440.0f;
constexpr float kIdleWingRotation = -0.05f;
constexpr Vector2 kIdleWingAnchorPosition { 52.0f, 268.0f };
// Live2D 用の4層パーツ（外側の長羽・中段の風切羽・内側の次列羽・肩と雨覆）の関節ピボットUV。
constexpr std::array<Vector2, 4> kWingLayerPivots{{
    { 0.54f, 0.33f },
    { 0.42f, 0.39f },
    { 0.24f, 0.47f },
    { 0.14f, 0.48f },
}};

Vector2 OffsetRotated(const Vector2& origin, const Vector2& offset, float rotation)
{
    const float c = std::cos(rotation);
    const float s = std::sin(rotation);
    return { origin.x + offset.x * c + offset.y * s, origin.y - offset.x * s + offset.y * c };
}

float EaseSettings(float t)
{
    return t * t * (3.0f - 2.0f * t);
}

float EaseOutSettings(float t)
{
    const float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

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
    const int nextQuality = (static_cast<int>(currentQuality) + step) % 3;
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
    context_.changeState = std::bind_front(&PauseMenu::ChangeState, this);
    context_.menuActions = {
        std::bind_front(&PauseMenu::ChooseAction, this, PauseMenuAction::Resume),
        std::bind_front(&PauseMenu::ChooseAction, this, PauseMenuAction::Retry),
        std::bind_front(&PauseMenu::ChangeState, this, PauseViewState::Settings, 0),
        std::bind_front(&PauseMenu::ChooseAction, this, PauseMenuAction::ReturnToTitle)
    };
    context_.adjustPad = AdjustGamepadSensitivity;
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

    settingsFadeSprite_ = CreatePauseSprite({}, { WinApp::kClientWidth, WinApp::kClientHeight },
        { 0.94f, 0.97f, 1.0f, 0.0f });
    settingsBackdropSprite_ = CreatePauseSprite({}, { WinApp::kClientWidth, WinApp::kClientHeight },
        kSettingsBackdropColor);
    settingsWingHandoffSprite_ = std::make_unique<Sprite>();
    settingsWingHandoffSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsWingHandoff.png");
    settingsWingHandoffSprite_->SetAnchorPoint(kHandoffAnchor);
    settingsAccentSprites_[0] = CreatePauseSprite({ 203.0f, 311.0f }, { 785.0f, 1130.0f },
        kSettingsWingPanelColor);
    settingsAccentSprites_[1] = CreatePauseSprite({ kCenterSlashX, kCenterSlashY }, { 14.0f, 1020.0f },
        kSettingsDiagonalAccentColor);
    const float headingY = 166.0f;
    const float headingX = CalculateSlashAlignedX(headingY);
    settingsAccentSprites_[2] = CreatePauseSprite({ CalculateSlashAlignedX(218.0f), 218.0f }, { 148.0f, 4.0f },
        HudFrame::kPlayerActionCyan);
    for (size_t i = 0; i < 2; ++i) {
        settingsAccentSprites_[i]->SetAnchorPoint(kCenterAnchor);
        settingsAccentSprites_[i]->SetRotation(kCenterSlashRotation);
        settingsAccentSprites_[i]->Update();
    }
    for (size_t i = 0; i < settingsWingSprites_.size(); ++i) {
        auto& wing = settingsWingSprites_[i];
        wing = std::make_unique<Sprite>();
        wing->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/SettingsRightWing.png");
        wing->SetTextureLeftTop({ (static_cast<int>(i) % kWingAtlasColumns) * kWingTileSize.x + 1.0f,
            (static_cast<int>(i) / kWingAtlasColumns) * kWingTileSize.y + 1.0f });
        wing->SetTextureSize({ kWingTileSize.x - 2.0f, kWingTileSize.y - 2.0f });
        wing->SetAnchorPoint(kWingLayerPivots[i]);
    }
    for (auto& feather : scatterFeatherSprites_) {
        feather = std::make_unique<Sprite>();
        feather->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/SettingsFeather.png");
        feather->SetAnchorPoint(kCenterAnchor);
        feather->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
        feather->Update();
    }
    const auto& initialState = GetPauseState(PauseViewState::Menu);
    const PauseDisplay initialDisplay = initialState.GetDisplay({});
    const auto firstRow = GetPauseRowRect(PauseViewState::Menu, 0);
    const auto lastRow = GetPauseRowRect(PauseViewState::Menu, initialState.GetRowCount() - 1);
    const float dividerY = lastRow.y + lastRow.height + kSettingsDividerGap;
    const float dividerX = CalculateSlashAlignedX(dividerY);
    headingText_ = CreatePauseText(fontPath, kLeftAnchor, { headingX, headingY }, 52.0f, kLabelColor);
    hintText_ = CreatePauseText(fontPath, kTopLeftAnchor,
        { CalculateSlashAlignedX(dividerY + kSettingsHintGap), dividerY + kSettingsHintGap }, 14.0f, kHintColor);
    headingText_->SetText(initialDisplay.title);
    headingText_->Update();
    hintText_->SetText(initialDisplay.hint);
    hintText_->SetMaxWidth(firstRow.width);
    hintText_->Update();

    dividerSprite_ = CreatePauseSprite({ dividerX, dividerY }, { firstRow.width, 1.0f }, kDividerColor);
    selectedRowFlashSprite_ = std::make_unique<Sprite>();
    selectedRowFlashSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsSelectedFeather.png");
    selectedRowFlashSprite_->SetAnchorPoint(kCenterAnchor);
    selectedRowFlashSprite_->SetSize({ firstRow.width + kSelectedFeatherExtraWidth, kSelectedFeatherHeight });
    selectedRowFlashSprite_->SetPosition({ firstRow.x + firstRow.width * 0.5f + kSelectedFeatherCenterBiasX,
        firstRow.y + firstRow.height * 0.5f });
    selectedRowFlashSprite_->SetColor({ kSelectionFlashColor.x, kSelectionFlashColor.y, kSelectionFlashColor.z, 0.0f });
    selectedRowFlashSprite_->Update();

    selectedRowFeatherSprite_ = std::make_unique<Sprite>();
    selectedRowFeatherSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsSelectedFeather.png");
    selectedRowFeatherSprite_->SetAnchorPoint(kCenterAnchor);
    selectedRowFeatherSprite_->SetSize({ firstRow.width + kSelectedFeatherExtraWidth, kSelectedFeatherHeight });
    selectedRowFeatherSprite_->SetPosition({ firstRow.x + firstRow.width * 0.5f + kSelectedFeatherCenterBiasX,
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
        for (auto& segment : rowGauge) {
            segment = CreatePauseSprite({}, { 8.0f, 14.0f }, kGaugeInactiveColor);
            segment->SetAnchorPoint(kCenterAnchor);
            segment->SetRotation(0.24f);
            segment->Update();
        }
    }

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
    gSharedMouseSensitivity = std::clamp(sensitivity, 0.5f, 2.0f);
}

float PauseMenu::AdjustSharedMouseSensitivity(float amount)
{
    gSharedMouseSensitivity = std::clamp(gSharedMouseSensitivity + amount, 0.5f, 2.0f);
    return gSharedMouseSensitivity;
}

// ポーズメニューを初期状態に戻す。
void PauseMenu::Reset(bool animateOpening)
{
    pendingAction_ = PauseMenuAction::None;
    settingsWingScreenMatch_.reset();
    ChangeState(PauseViewState::Menu, 0);
    settingsWingTime_ = 0.0f;
    if (animateOpening) {
        settingsTransitionProgress_ = 0.0f;
        featherScatterTime_ = 0.0f;
        controlsRevealed_ = false;
        selectionReactTime_ = 10.0f;
    } else {
        settingsTransitionProgress_ = 1.0f;
        featherScatterTime_ = 10.0f;
        controlsRevealed_ = true;
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), false);
    }
}

// 状態を切り替える。
void PauseMenu::ChangeState(PauseViewState state, int selection)
{
    settingsTransitionProgress_ = 1.0f;
    state_->Exit(context_);
    state_ = &GetPauseState(state);
    state_->Enter(context_);
    selection_ = selection;
    if (controlsRevealed_) {
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), false);
    }
}

void PauseMenu::TriggerSelectionReaction(const PauseButtonRect& rowRect, bool strong)
{
    selectionReactTime_ = 0.0f;
    selectionReactStrong_ = strong;
    selectionReactOrigin_ = { rowRect.x + rowRect.width * 0.5f + kSelectedFeatherCenterBiasX,
        rowRect.y + rowRect.height * 0.5f };
}

void PauseMenu::UpdateSelectionBurst()
{
    if (!selectionBurstSprites_[0]) { return; }
    for (size_t i = 0; i < selectionBurstSprites_.size(); ++i) {
        const auto& spec = kSelectionBurstFeathers[i];
        auto& sprite = *selectionBurstSprites_[i];
        if (selectionReactTime_ >= spec.duration) {
            sprite.SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
            sprite.Update();
            continue;
        }
        const float t = selectionReactTime_;
        const float ratio = t / spec.duration;
        const float dragTravel = (1.0f - std::exp(-3.4f * t)) / 3.4f;
        float speedScale = 1.0f;
        float sizeScale = 1.0f;
        if (selectionReactStrong_) {
            speedScale = 1.25f;
            sizeScale = 1.15f;
        }
        const float x = selectionReactOrigin_.x + spec.startOffset.x + spec.velocity.x * speedScale * dragTravel;
        const float y = selectionReactOrigin_.y + spec.startOffset.y +
            spec.velocity.y * speedScale * dragTravel + 42.0f * t * t;
        const float fadeIn = EaseSettings(std::clamp(t / 0.05f, 0.0f, 1.0f));
        const float fadeOut = 1.0f - EaseSettings(std::clamp((ratio - 0.35f) / 0.65f, 0.0f, 1.0f));
        const float rot = spec.baseRotation + spec.spinRate * dragTravel;
        const float width = spec.size * sizeScale * (0.72f + 0.28f * fadeIn);
        sprite.SetPosition({ x, y });
        sprite.SetSize({ width, width * 0.5f });
        sprite.SetRotation(rot);
        sprite.SetColor({ 0.94f, 0.98f, 1.0f, 0.90f * fadeIn * fadeOut });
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
    if (settingsTransitionProgress_ < 1.0f) {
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
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), false);
        } else if (pauseInput.confirm || pauseInput.left || pauseInput.right) {
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), true);
        }
    }
    return pendingAction_;
}

void PauseMenu::UpdateSettingsTransition(float deltaTimeSeconds, float verticalFov)
{
    selectionReactTime_ = (std::min)(selectionReactTime_ + deltaTimeSeconds, 10.0f);
    if (settingsTransitionProgress_ >= 1.0f) {
        if (!controlsRevealed_) {
            controlsRevealed_ = true;
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), false);
        }
        UpdateSettingsWing(deltaTimeSeconds, verticalFov);
        UpdateScatterFeathers(deltaTimeSeconds);
        UpdateSelectionBurst();
        return;
    }
    const float nextProgress = std::clamp(
        settingsTransitionProgress_ + deltaTimeSeconds / kSettingsTransitionSeconds, 0.0f, 1.0f);
    // 翼で覆ったポーズを最低1フレーム描いてから、設定画面を表示する。
    if (settingsTransitionProgress_ < kSettingsCoverProgress && nextProgress >= kSettingsCoverProgress) {
        settingsTransitionProgress_ = kSettingsCoverProgress;
    } else {
        settingsTransitionProgress_ = nextProgress;
    }
    if (!controlsRevealed_ && settingsTransitionProgress_ >= kSettingsControlsProgress) {
        controlsRevealed_ = true;
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), false);
    }
    const float reveal = std::clamp((settingsTransitionProgress_ - kSettingsRevealProgress) /
        (kSettingsFlashEndProgress - kSettingsRevealProgress), 0.0f, 1.0f);
    const float cover = std::clamp((settingsTransitionProgress_ - kSettingsCoverProgress) /
        (kSettingsRevealProgress - kSettingsCoverProgress), 0.0f, 1.0f);
    const float alpha = 0.48f * cover * (1.0f - EaseSettings(reveal));
    settingsFadeSprite_->SetColor({ 0.94f, 0.97f, 1.0f, alpha });
    settingsFadeSprite_->Update();
    UpdateSettingsWing(deltaTimeSeconds, verticalFov);
    UpdateScatterFeathers(deltaTimeSeconds);
    UpdateSelectionBurst();
}

void PauseMenu::UpdateScatterFeathers(float deltaTimeSeconds)
{
    if (!scatterFeatherSprites_[0]) { return; }
    if (settingsTransitionProgress_ < kSettingsRevealProgress) {
        for (auto& feather : scatterFeatherSprites_) {
            feather->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
            feather->Update();
        }
        return;
    }
    featherScatterTime_ = (std::min)(featherScatterTime_ + deltaTimeSeconds, 10.0f);
    for (size_t i = 0; i < scatterFeatherSprites_.size(); ++i) {
        const auto& spec = kScatterFeathers[i];
        auto& sprite = *scatterFeatherSprites_[i];
        if (featherScatterTime_ >= spec.duration) {
            sprite.SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
            sprite.Update();
            continue;
        }
        const float t = featherScatterTime_;
        const float ratio = t / spec.duration;
        // 勢いよく散ってから空気抵抗でふわりと減速する。
        const float dragTravel = (1.0f - std::exp(-2.3f * t)) / 2.3f;
        const float flutter = std::sin(t * spec.flutterFreq + spec.phase) * spec.flutterAmp * ratio;
        const float x = spec.start.x + spec.velocity.x * dragTravel;
        const float y = spec.start.y + spec.velocity.y * dragTravel + 22.0f * t * t + flutter;
        const float fadeIn = EaseSettings(std::clamp(t / 0.10f, 0.0f, 1.0f));
        const float fadeOut = 1.0f - EaseSettings(std::clamp((ratio - 0.55f) / 0.45f, 0.0f, 1.0f));
        const float rot = spec.baseRotation + spec.spinRate * dragTravel +
            0.22f * std::cos(t * spec.flutterFreq + spec.phase);
        const float scalePulse = 0.85f + 0.15f * std::cos(t * spec.flutterFreq * 0.7f + spec.phase);
        sprite.SetPosition({ x, y });
        sprite.SetSize({ spec.size, spec.size * 0.5f * scalePulse });
        sprite.SetRotation(rot);
        sprite.SetColor({ 0.92f, 0.97f, 1.0f, spec.maxAlpha * fadeIn * fadeOut });
        sprite.Update();
    }
}

void PauseMenu::UpdateSettingsWing(float deltaTimeSeconds, float verticalFov)
{
    if (!settingsWingSprites_[0]) { return; }
    if (settingsTransitionProgress_ >= kSettingsRevealProgress) {
        settingsWingTime_ = std::fmod(settingsWingTime_ + deltaTimeSeconds, 24.0f);
    }
    const float phase = std::clamp((settingsTransitionProgress_ - kSettingsRevealProgress) /
        (1.0f - kSettingsRevealProgress), 0.0f, 1.0f);
    const float settle = EaseOutSettings(phase);
    const float idleAlpha = EaseSettings(std::clamp(phase / 0.18f, 0.0f, 1.0f));
    const float handoffFade = std::clamp(phase / 0.24f, 0.0f, 1.0f);
    const float handoffAlpha = 1.0f - EaseSettings(handoffFade);
    constexpr Vector2 handoffSpan{ kHandoffReference.x - kHandoffAnchor.x,
        (kHandoffReference.y - kHandoffAnchor.y) * 9.0f / 16.0f };
    constexpr Vector2 idleSpan{ kIdleReference.x - kIdleAnchor.x,
        (kIdleReference.y - kIdleAnchor.y) * 0.75f };
    const float handoffSpanLength = std::hypot(handoffSpan.x, handoffSpan.y);
    const float idleSpanLength = std::hypot(idleSpan.x, idleSpan.y);
    const float imageAngleDifference = std::atan2(handoffSpan.y, handoffSpan.x) -
        std::atan2(idleSpan.y, idleSpan.x);
    const float endWidth = kIdleWingWidth * idleSpanLength / handoffSpanLength;
    const float overscan = kHandoffOverscan * std::tan(kHandoffVerticalFov * 0.5f) /
        std::tan(verticalFov * 0.5f);
    float startWidth = WinApp::kClientWidth * overscan;
    float startRotation = 0.0f;
    Vector2 start{ WinApp::kClientWidth * 0.5f + (kHandoffAnchor.x - 0.5f) * startWidth,
        WinApp::kClientHeight * 0.5f + (kHandoffAnchor.y - 0.5f) * startWidth * 9.0f / 16.0f };
    if (settingsWingScreenMatch_) {
        const auto& [first, second] = *settingsWingScreenMatch_;
        const Vector2 difference{ (second.x - first.x) * WinApp::kClientWidth,
            (second.y - first.y) * WinApp::kClientHeight };
        const float width = std::hypot(difference.x, difference.y) / handoffSpanLength;
        if (width > startWidth * 0.65f && width < startWidth * 1.5f) {
            start = { first.x * WinApp::kClientWidth, first.y * WinApp::kClientHeight };
            startWidth = width;
            startRotation = std::atan2(handoffSpan.y, handoffSpan.x) -
                std::atan2(difference.y, difference.x);
        }
    }
    const float width = std::exp(std::lerp(std::log(startWidth), std::log(endWidth), settle));
    const float handoffWidth = std::lerp(startWidth, startWidth * 0.90f, handoffFade);
    const float endRotation = kIdleWingRotation + imageAngleDifference;
    const float rotation = startRotation + std::remainder(endRotation - startRotation, 6.283185307f) * settle;
    const Vector2 end = kIdleWingAnchorPosition;
    const float liveWeight = idleAlpha * settle;
    const float waveTime = settingsWingTime_ * 1.95f;
    const float rootBreath = std::sin(waveTime);
    const float rootDrift = std::cos(waveTime * 0.5f);
    const Vector2 position{ std::lerp(start.x, end.x, settle) + 2.5f * rootDrift * liveWeight,
        std::lerp(start.y, end.y, settle) + 6.5f * rootBreath * liveWeight };
    if (settingsTransitionProgress_ < 1.0f) {
        const Vector2 handoffPosition{ std::lerp(start.x, end.x, handoffFade * 0.35f),
            std::lerp(start.y, end.y, handoffFade * 0.35f) };
        settingsWingHandoffSprite_->SetSize({ handoffWidth, handoffWidth * 9.0f / 16.0f });
        settingsWingHandoffSprite_->SetPosition(handoffPosition);
        settingsWingHandoffSprite_->SetRotation(rotation);
        settingsWingHandoffSprite_->SetColor({ 1.0f, 1.0f, 1.0f, handoffAlpha });
        settingsWingHandoffSprite_->Update();
    }

    // 4層パーツを肩→肘/中手首→外手首の階層で連結し、Live2D風の時間差しなりを作る。
    const float idleBaseWidth = kIdleWingWidth * width / endWidth;
    const float scaleX = 1.0f + 0.007f * std::sin(waveTime - 0.35f) * liveWeight;
    const float scaleY = 1.0f + 0.011f * rootBreath * liveWeight;
    const Vector2 layerSize{ idleBaseWidth * scaleX, idleBaseWidth * 0.75f * scaleY };
    const float baseRotation = rotation - imageAngleDifference;
    // 遷移直後の減速時に羽先がわずかにしなって戻る慣性フォロー。
    const float entryWhip = std::sin(phase * 3.14159265f) * (1.0f - settle) * idleAlpha;

    const float rootRotation = baseRotation + 0.016f * rootBreath * liveWeight;
    const Vector2 rootLocalFromAnchor{ (kWingLayerPivots[3].x - kIdleAnchor.x) * layerSize.x,
        (kWingLayerPivots[3].y - kIdleAnchor.y) * layerSize.y };
    const Vector2 rootPosition = OffsetRotated(position, rootLocalFromAnchor, rootRotation);

    const Vector2 innerLocalFromRoot{ (kWingLayerPivots[2].x - kWingLayerPivots[3].x) * layerSize.x,
        (kWingLayerPivots[2].y - kWingLayerPivots[3].y) * layerSize.y };
    const Vector2 innerPosition = OffsetRotated(rootPosition, innerLocalFromRoot, rootRotation);
    const float innerRotation = rootRotation + 0.024f * std::sin(waveTime - 0.60f) * liveWeight;

    const Vector2 midLocalFromRoot{ (kWingLayerPivots[1].x - kWingLayerPivots[3].x) * layerSize.x,
        (kWingLayerPivots[1].y - kWingLayerPivots[3].y) * layerSize.y };
    const Vector2 midPosition = OffsetRotated(rootPosition, midLocalFromRoot, rootRotation);
    const float midRotation = rootRotation + 0.032f * std::sin(waveTime - 1.15f) * liveWeight -
        0.055f * entryWhip;

    const Vector2 outerLocalFromMid{ (kWingLayerPivots[0].x - kWingLayerPivots[1].x) * layerSize.x,
        (kWingLayerPivots[0].y - kWingLayerPivots[1].y) * layerSize.y };
    const Vector2 outerPosition = OffsetRotated(midPosition, outerLocalFromMid, midRotation);
    const float outerRotation = midRotation + 0.030f * std::sin(waveTime - 1.75f) * liveWeight -
        0.045f * entryWhip;

    const std::array<Vector2, 4> layerPositions{ outerPosition, midPosition, innerPosition, rootPosition };
    const std::array<float, 4> layerRotations{ outerRotation, midRotation, innerRotation, rootRotation };
    for (size_t i = 0; i < settingsWingSprites_.size(); ++i) {
        auto& sprite = *settingsWingSprites_[i];
        sprite.SetColor({ 1.0f, 1.0f, 1.0f, idleAlpha });
        sprite.SetPosition(layerPositions[i]);
        sprite.SetSize(layerSize);
        sprite.SetRotation(layerRotations[i]);
        sprite.Update();
    }
}

float PauseMenu::GetSettingsAnimationProgress() const
{
    return (std::min)(settingsTransitionProgress_ / kSettingsCoverProgress, 1.0f);
}

bool PauseMenu::IsSettingsAnimationActive() const
{
    return settingsTransitionProgress_ < kSettingsRevealProgress;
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
    const int previousSelection = selection_;
    if (hasClicked || input.GetMouseDeltaX() != 0 || input.GetMouseDeltaY() != 0) {
        selection_ = hit.row;
        if (selection_ != previousSelection) {
            TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), false);
        }
    }
    if (!hasClicked) { return false; }

    if (hit.adjustment != 0 || state_->HasSensitivityControls(hit.row)) {
        float amount = 0.1f;
        if (hit.adjustment < 0) {
            amount = -0.1f;
        }
        state_->AdjustSensitivity(context_, amount);
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), true);
    } else {
        state_->Activate(context_);
        TriggerSelectionReaction(GetPauseRowRect(state_->GetType(), selection_), true);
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
    const auto lastRow = GetPauseRowRect(page, rowCount - 1);
    const float dividerY = lastRow.y + lastRow.height + kSettingsDividerGap;
    const float dividerX = CalculateSlashAlignedX(dividerY);
    dividerSprite_->SetPosition({ dividerX, dividerY });
    dividerSprite_->SetSize({ lastRow.width, 1.0f });
    dividerSprite_->Update();

    rowHasGauge_.fill(false);
    float selectedSlideOffset = 0.0f;
    for (int row = 0; row < rowCount; ++row) {
        const auto rect = GetPauseRowRect(page, row);
        const auto detail = GetPauseDetailRect(page, row);
        const bool isSelected = row == selection_;
        const bool hasGauge = state_->HasSensitivityControls(row) &&
            (page == PauseViewState::Settings || page == PauseViewState::Controller || page == PauseViewState::Audio);
        auto& sprite = *rowSprites_[row];
        sprite.SetPosition({ rect.x, rect.y });
        sprite.SetSize({ rect.width, rect.height });
        float rowSlideX = 0.0f;
        if (isSelected) {
            sprite.SetColor(kSelectedPauseRowColor);
            // 選んだ瞬間に羽プレートが左からしなって広がり、シアンフラッシュが抜けるリアクション。
            const float rt = selectionReactTime_;
            float reactStrength = 1.0f;
            if (selectionReactStrong_) {
                reactStrength = 1.25f;
            }
            const float damp = std::exp(-13.5f * rt);
            const float scaleX = 1.0f - 0.24f * reactStrength * damp * std::cos(19.0f * rt);
            const float scaleY = 1.0f + 0.22f * reactStrength * damp * std::cos(21.0f * rt);
            const float slideIn = -24.0f * reactStrength * std::exp(-15.0f * rt);
            const float reactTilt = -0.045f * reactStrength * damp * std::cos(17.0f * rt);
            const float idleFloatY = 1.4f * std::sin(settingsWingTime_ * 2.4f);
            const float idleTilt = 0.006f * std::cos(settingsWingTime_ * 1.9f);
            const float baseWidth = rect.width + kSelectedFeatherExtraWidth;
            const Vector2 featherCenter{ rect.x + rect.width * 0.5f + kSelectedFeatherCenterBiasX + slideIn,
                rect.y + rect.height * 0.5f + idleFloatY };

            selectedRowFeatherSprite_->SetPosition(featherCenter);
            selectedRowFeatherSprite_->SetSize({ baseWidth * scaleX, kSelectedFeatherHeight * scaleY });
            selectedRowFeatherSprite_->SetRotation(reactTilt + idleTilt);
            selectedRowFeatherSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
            selectedRowFeatherSprite_->Update();

            const float flashRatio = std::clamp(rt / 0.22f, 0.0f, 1.0f);
            const float flashAlpha = (1.0f - EaseSettings(flashRatio)) * 0.85f;
            const float flashScale = 1.02f + 0.14f * EaseOutSettings(flashRatio);
            selectedRowFlashSprite_->SetPosition(featherCenter);
            selectedRowFlashSprite_->SetSize({ baseWidth * flashScale, kSelectedFeatherHeight * flashScale });
            selectedRowFlashSprite_->SetRotation(reactTilt + idleTilt);
            selectedRowFlashSprite_->SetColor({ kSelectionFlashColor.x, kSelectionFlashColor.y,
                kSelectionFlashColor.z, flashAlpha });
            selectedRowFlashSprite_->Update();

            rowSlideX = slideIn * 0.42f;
            selectedSlideOffset = rowSlideX;
        } else {
            sprite.SetColor(kUnselectedPauseRowColor);
        }
        sprite.Update();

        auto& text = *rowTexts_[row];
        const float centerY = rect.y + rect.height * 0.5f;
        text.SetPosition({ rect.x + kRowLabelInset + rowSlideX, centerY });
        if (isSelected) {
            text.SetColor(kSelectedLabelColor);
        } else {
            text.SetColor(kUnselectedLabelColor);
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
            detailSprites_[row]->SetColor(kSelectedDetailColor);
            detailTexts_[row]->SetColor(kSelectedDetailTextColor);
        } else {
            detailSprites_[row]->SetColor(kDetailColor);
            detailTexts_[row]->SetColor(kDetailTextColor);
        }
        detailSprites_[row]->Update();

        if (hasGauge) {
            rowHasGauge_[row] = true;
            float normalized = std::clamp(displayInput.mouseSensitivity / 2.0f, 0.0f, 1.0f);
            int minLit = 1;
            if (page == PauseViewState::Controller) {
                normalized = std::clamp(displayInput.padSensitivity / 2.0f, 0.0f, 1.0f);
            } else if (page == PauseViewState::Audio) {
                minLit = 0;
                if (row == 0) {
                    normalized = std::clamp(displayInput.bgmVolume, 0.0f, 1.0f);
                } else {
                    normalized = std::clamp(displayInput.seVolume, 0.0f, 1.0f);
                }
            }
            const int litSegments = std::clamp(
                static_cast<int>(std::lround(normalized * static_cast<float>(kSensitivityGaugeSegments))),
                minLit, kSensitivityGaugeSegments);
            const float gaugeLeft = detail.x + rowSlideX + 36.0f;
            const float segmentStep = 11.2f;
            for (int seg = 0; seg < kSensitivityGaugeSegments; ++seg) {
                auto& bar = *sensitivityGaugeSprites_[row][seg];
                bar.SetPosition({ gaugeLeft + static_cast<float>(seg) * segmentStep, centerY });
                if (seg < litSegments) {
                    bar.SetColor(HudFrame::kPlayerActionCyan);
                } else {
                    bar.SetColor(kGaugeInactiveColor);
                }
                bar.Update();
            }
            detailTexts_[row]->SetPosition({ detail.x + rowSlideX + detail.width - 52.0f, centerY });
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
        const auto rect = GetPauseAdjustmentRect(buttonRow, direction);
        adjustmentSprites_[index]->SetPosition({ rect.x + buttonSlideX, rect.y });
        adjustmentSprites_[index]->SetSize({ rect.width, rect.height });
        adjustmentSprites_[index]->Update();
        adjustmentTexts_[index]->SetPosition({ rect.x + buttonSlideX + rect.width * 0.5f,
            rect.y + rect.height * 0.5f });
        adjustmentTexts_[index]->Update();
    }

    const float headingY = 166.0f;
    headingText_->SetText(display.title);
    headingText_->SetPosition({ CalculateSlashAlignedX(headingY), headingY });
    headingText_->SetFontSize(52.0f);
    headingText_->SetColor(kLabelColor);
    headingText_->Update();
    const float hintY = dividerY + kSettingsHintGap;
    hintText_->SetText(display.hint);
    hintText_->SetMaxWidth(lastRow.width);
    hintText_->SetAnchorPoint(kTopLeftAnchor);
    hintText_->SetPosition({ CalculateSlashAlignedX(hintY), hintY });
    hintText_->Update();
}

// スプライトを描画する。
void PauseMenu::DrawSprites() const
{
    if (!settingsBackdropSprite_) { return; }
    if (settingsTransitionProgress_ < kSettingsRevealProgress) {
        return;
    }
    settingsBackdropSprite_->Draw();
    settingsAccentSprites_[0]->Draw();
    settingsAccentSprites_[1]->Draw();
    // 開いた瞬間に散る羽は、大翼と設定UIより後ろのレイヤーへ描画する。
    for (const auto& feather : scatterFeatherSprites_) { feather->Draw(); }
    for (const auto& wing : settingsWingSprites_) { wing->Draw(); }
    if (settingsTransitionProgress_ < 1.0f) { settingsWingHandoffSprite_->Draw(); }
    if (settingsTransitionProgress_ < kSettingsControlsProgress) { return; }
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
    if (!headingText_ || settingsTransitionProgress_ < kSettingsControlsProgress) { return; }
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
    if (settingsTransitionProgress_ >= kSettingsCoverProgress && settingsTransitionProgress_ < 1.0f) {
        settingsFadeSprite_->Draw();
    }
}
