// チュートリアルのメッセージ・操作ボタン・達成状況をパネルとして描画する。
#include <numbers>
#include "TutorialCommPanel.h"
#include "App/Game/Config/TutorialSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr Vector4 kCyan { 0.24f, 0.90f, 1.0f, 1.0f };
constexpr const char* kFont = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";

// パネル基本・スケール・進捗定数
constexpr int kButtonLabelSlotCount = 3;
constexpr int kMaxProgressSteps = 14;
constexpr float kMinPanelScale = 0.1f;
constexpr float kReferenceScreenWidth = 1280.0f;
constexpr float kReferenceScreenHeight = 720.0f;
constexpr float kHiddenSlideOffsetY = 10.0f;
constexpr float kMinVisibleAlpha = 0.001f;

// 波形インジケーター定数
constexpr std::array<float, 11> kWaveBarHeights { 6.0f, 12.0f, 22.0f, 16.0f, 34.0f, 44.0f, 28.0f, 38.0f, 20.0f, 12.0f, 6.0f };
constexpr float kWavePulseBase = 0.78f;
constexpr float kWavePulseAmp = 0.22f;
constexpr float kWavePulseFreq = 5.6f;
constexpr float kWavePhaseStep = 0.65f;
constexpr float kWaveStartX = 96.0f;
constexpr float kWaveStepX = 5.8f;
constexpr float kWaveCenterY = 76.0f;
constexpr float kWaveBarWidth = 2.6f;

// 下部サブトレイの通常／コンパクト配置定数
constexpr float kNormalOperationY = 141.6f;
constexpr float kNormalTrayLeft = 89.0f;
constexpr float kNormalTrayWidth = 482.0f;
constexpr float kNormalTrayHeight = 36.0f;
constexpr float kNormalButtonBaseX = 112.0f;
constexpr float kNormalPipRightX = 556.0f;
constexpr float kCompactOperationY = 43.0f;
constexpr float kCompactTrayLeft = 80.0f;
constexpr float kCompactTrayWidth = 468.0f;
constexpr float kCompactTrayHeight = 40.0f;
constexpr float kCompactButtonBaseX = 104.0f;
constexpr float kCompactPipRightX = 540.0f;
constexpr float kTrayAccentBarWidth = 3.5f;

// 完了チェックマーク定数
constexpr float kCheckShortOffsetX = -6.0f;
constexpr float kCheckShortOffsetY = 3.0f;
constexpr float kCheckShortLength = 10.0f;
constexpr float kCheckLongOffsetX = 5.0f;
constexpr float kCheckLongOffsetY = -1.5f;
constexpr float kCheckLongLength = 20.0f;
constexpr float kCheckStrokeThickness = 3.0f;
constexpr float kCheckShortAngleRadians = -(std::numbers::pi_v<float> / 4.0f);
constexpr float kCheckLongAngleRadians = 0.812f;

// コントローラーボタンアイコンの配色・サイズ定数
constexpr float kButtonSpacingX = 40.0f;
constexpr Vector4 kButtonRimColor { 0.72f, 0.84f, 0.94f, 1.0f };
constexpr Vector4 kButtonDefaultFillColor { 0.06f, 0.11f, 0.18f, 1.0f };
constexpr Vector4 kButtonAFillColor { 0.08f, 0.54f, 0.28f, 1.0f };
constexpr Vector4 kButtonBFillColor { 0.76f, 0.15f, 0.18f, 1.0f };
constexpr Vector4 kButtonXFillColor { 0.08f, 0.36f, 0.84f, 1.0f };
constexpr Vector4 kButtonYFillColor { 0.88f, 0.68f, 0.12f, 1.0f };
constexpr float kDpadOuterThickness = 9.0f;
constexpr float kDpadOuterLength = 26.0f;
constexpr float kDpadInnerThickness = 6.5f;
constexpr float kDpadInnerLength = 23.0f;
constexpr float kDpadAccentOffsetX = 8.5f;
constexpr float kDpadAccentSize = 4.5f;
constexpr float kRoundButtonSize = 26.0f;
constexpr float kRoundButtonRadius = 13.0f;
constexpr float kShoulderButtonWidth = 36.0f;
constexpr float kShoulderButtonHeight = 22.0f;
constexpr float kTriggerButtonWidth = 24.0f;
constexpr float kTriggerButtonHeight = 30.0f;
constexpr float kRectButtonRadius = 6.0f;
constexpr float kButtonInnerInset = 3.5f;
constexpr float kButtonInnerRadiusInset = 1.5f;
constexpr float kStickInnerSize = 12.0f;
constexpr float kStickInnerRadius = 6.0f;
constexpr float kMenuBarStepY = 4.2f;
constexpr float kMenuBarWidth = 12.0f;
constexpr float kMenuBarHeight = 1.8f;

// 羽ステップインジケーター・テキスト配置定数
constexpr Vector4 kPendingPipColor { 0.24f, 0.34f, 0.46f, 0.55f };
constexpr Vector4 kCompletedPipColor { 0.95f, 0.99f, 1.0f, 1.0f };
constexpr Vector3 kActivePipRgb { 0.32f, 0.88f, 1.0f };
constexpr float kActivePipGlowBase = 0.72f;
constexpr float kActivePipGlowAmp = 0.28f;
constexpr float kActivePipGlowFreq = 4.2f;
constexpr float kOperationTrayInsetX = 14.0f;
constexpr float kOperationCompleteOffsetX = 26.0f;
constexpr float kOperationWithButtonOffsetX = 22.0f;
constexpr float kPipLeftMargin = 10.0f;
constexpr float kMinOperationMaxWidth = 80.0f;
constexpr float kButtonMultiCharFontSize = 12.5f;
constexpr float kButtonSingleCharFontSize = 17.0f;
constexpr Vector4 kButtonYLabelColor { 0.07f, 0.06f, 0.02f, 1.0f };
constexpr float kRoundedRectRowOverlap = 0.2f;
}

// パネルの文字と図形を準備し、表示を開始できる状態にする。
void TutorialCommPanel::Initialize()
{
    parts_.clear();
    constexpr size_t kInitialPartCount = 120;
    parts_.reserve(kInitialPartCount);
    for (size_t index = 0; index < kInitialPartCount; ++index) {
        auto part = std::make_unique<Sprite>();
        part->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
        part->SetAnchorPoint({ 0.5f, 0.5f });
        parts_.push_back(std::move(part));
    }

    frameSprite_ = std::make_unique<Sprite>();
    frameSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/HudTutorialFrame.png");
    frameSprite_->SetAnchorPoint({ 0.0f, 0.0f });

    compactFrameSprite_ = std::make_unique<Sprite>();
    compactFrameSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/HudTutorialCompactFrame.png");
    compactFrameSprite_->SetAnchorPoint({ 0.0f, 0.0f });

    for (auto& feather : progressFeatherSprites_) {
        feather = std::make_unique<Sprite>();
        feather->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/HudFeatherPip.png");
        feather->SetAnchorPoint({ 0.5f, 0.5f });
    }

    header_ = CreateText();
    status_ = CreateText();
    message_ = CreateText();
    operation_ = CreateText();
    buttonLabels_.clear();
    for (int i = 0; i < kButtonLabelSlotCount; ++i) {
        buttonLabels_.push_back(CreateText());
        buttonLabels_.back()->SetAnchorPoint({ 0.5f, 0.5f });
    }
    const auto& cfg = GetTutorialSettingsConfig().commPanel;
    header_->SetAnchorPoint({ 0.5f, 0.5f });
    header_->SetText(cfg.headerLabel);
    header_->SetShadowColor({ 0.0f, 0.0f, 0.0f, 0.0f });
    status_->SetAnchorPoint({ 0.5f, 0.5f });
    status_->SetText(cfg.statusInProgress);
    holdProgress_.reset();
    isVisible_ = false;
    isCompact_ = false;
    alpha_ = elapsed_ = 0.0f;
    Update(0.0f);
}

// 説明文・操作文・ボタン一覧を受け取り、現在の案内表示を更新する。
void TutorialCommPanel::ShowMessage(const std::string& message, const std::string& operation,
    const std::vector<std::string>& buttons, std::optional<float> holdProgress)
{
    const auto& cfg = GetTutorialSettingsConfig().commPanel;
    message_->SetText(message);
    operation_->SetText(operation);
    isPracticeComplete_ = operation == cfg.practiceClearTrigger;
    buttons_ = buttons;
    holdProgress_ = holdProgress;
    if (buttons_.size() > buttonLabels_.size()) buttons_.resize(buttonLabels_.size());
    if (isPracticeComplete_) {
        status_->SetText(cfg.statusComplete);
    } else {
        status_->SetText(cfg.statusInProgress);
    }
    isVisible_ = true;
}

// 進行度を設定する。
void TutorialCommPanel::SetProgress(int completed, int total)
{
    total_ = std::clamp(total, 1, kMaxProgressSteps);
    completed_ = std::clamp(completed, 0, total_);
}

// 表示の透明度や経過時間を進め、パネルの位置と文字・図形の配置を更新する。
void TutorialCommPanel::Update(float deltaTime)
{
    if (!header_) return;
    const auto& cfg = GetTutorialSettingsConfig().commPanel;
    float dt = 0.0f;
    if (std::isfinite(deltaTime)) dt = (std::max)(0.0f, deltaTime);
    elapsed_ += dt;
    float targetAlpha = 0.0f;
    if (isVisible_) targetAlpha = 1.0f;
    alpha_ = MathUtility::ApproachExp(alpha_, targetAlpha, cfg.fadeSpeed, dt);

    const float screenWidth = static_cast<float>(WinApp::kClientWidth);
    const float screenHeight = static_cast<float>(WinApp::kClientHeight);
    const float scale = (std::max)(kMinPanelScale, (std::min)(screenWidth / kReferenceScreenWidth, screenHeight / kReferenceScreenHeight));
    float frameWidth = cfg.normalWidth;
    float frameHeight = cfg.normalHeight;
    if (isCompact_) {
        frameWidth = cfg.compactWidth;
        frameHeight = cfg.compactHeight;
    }
    panelPosition_ = { (screenWidth - frameWidth * scale) * 0.5f,
        screenHeight - (cfg.bottomMargin + frameHeight - kHiddenSlideOffsetY * (1.0f - alpha_)) * scale };
    panelScale_ = scale;
    activePartCount_ = 0;

    // 1. SCORE / WEAPON と完全統一された一体型フレームスプライト
    if (isCompact_) {
        compactFrameSprite_->SetPosition(panelPosition_);
        compactFrameSprite_->SetSize({ frameWidth * scale, frameHeight * scale });
        compactFrameSprite_->SetColor({ 1.0f, 1.0f, 1.0f, alpha_ });
        compactFrameSprite_->Update();
    } else {
        frameSprite_->SetPosition(panelPosition_);
        frameSprite_->SetSize({ frameWidth * scale, frameHeight * scale });
        frameSprite_->SetColor({ 1.0f, 1.0f, 1.0f, alpha_ });
        frameSprite_->Update();
    }

    // 2. 波形インジケーター（通常表示時のみ左内側へ）
    if (!isCompact_) {
        for (size_t i = 0; i < kWaveBarHeights.size(); ++i) {
            const float pulse = kWavePulseBase + kWavePulseAmp * std::sin(elapsed_ * kWavePulseFreq + static_cast<float>(i) * kWavePhaseStep);
            AddRectangle(kWaveStartX + static_cast<float>(i) * kWaveStepX, kWaveCenterY, kWaveBarWidth, kWaveBarHeights[i] * pulse, cfg.cyan);
        }
    }

    // 3. ホールドゲージ（必要な課題のみ）
    const float messageLeft = cfg.messageLeft;
    float messageY = cfg.messageY;
    if (!isCompact_ && holdProgress_) {
        const float gaugeHeight = cfg.gaugeHeight;
        const float gaugeWidth = cfg.gaugeWidth;
        const float gaugeY = cfg.gaugeY;
        const float fillWidth = gaugeWidth * (*holdProgress_);
        AddRectangle(messageLeft + gaugeWidth * 0.5f, gaugeY, gaugeWidth, gaugeHeight,
            cfg.gaugeBackground);
        if (fillWidth > 0.0f) {
            Vector4 fillColor = cfg.cyan;
            if (*holdProgress_ >= 1.0f) fillColor = cfg.successAccent;
            AddRectangle(messageLeft + fillWidth * 0.5f, gaugeY, fillWidth, gaugeHeight, fillColor);
        }
        messageY = cfg.messageWithGaugeY;
    }

    // 4. 下部サブトレイ内のアクセント・ボタン・羽ステップ
    float operationY = kNormalOperationY;
    float trayLeft = kNormalTrayLeft;
    float trayWidth = kNormalTrayWidth;
    float trayHeight = kNormalTrayHeight;
    float buttonBaseX = kNormalButtonBaseX;
    float pipRightX = kNormalPipRightX;
    if (isCompact_) {
        operationY = kCompactOperationY;
        trayLeft = kCompactTrayLeft;
        trayWidth = kCompactTrayWidth;
        trayHeight = kCompactTrayHeight;
        buttonBaseX = kCompactButtonBaseX;
        pipRightX = kCompactPipRightX;
    }

    Vector4 accent = cfg.cyan;
    if (isPracticeComplete_) {
        accent = cfg.successAccent;
        AddRectangle(trayLeft + trayWidth * 0.5f, operationY, trayWidth, trayHeight - 2.0f, cfg.successTint);
    }
    AddRectangle(trayLeft, operationY, kTrayAccentBarWidth, trayHeight, accent);

    // 完了チェックマーク（Spriteの反時計回り回転に合わせて正しい「✓」形状にする）
    if (isPracticeComplete_) {
        AddRectangle(buttonBaseX + kCheckShortOffsetX, operationY + kCheckShortOffsetY,
            kCheckShortLength, kCheckStrokeThickness, accent, kCheckShortAngleRadians);
        AddRectangle(buttonBaseX + kCheckLongOffsetX, operationY + kCheckLongOffsetY,
            kCheckLongLength, kCheckStrokeThickness, accent, kCheckLongAngleRadians);
    }

    for (size_t i = 0; i < buttons_.size(); ++i) {
        const std::string& button = buttons_[i];
        const float cx = buttonBaseX + static_cast<float>(i) * kButtonSpacingX;
        const Vector4 rim = kButtonRimColor;
        Vector4 fill = kButtonDefaultFillColor;
        if (button == "A") fill = kButtonAFillColor;
        if (button == "B") fill = kButtonBFillColor;
        if (button == "X") fill = kButtonXFillColor;
        if (button == "Y") fill = kButtonYFillColor;
        if (button == "DPAD") {
            AddRectangle(cx, operationY, kDpadOuterThickness, kDpadOuterLength, rim);
            AddRectangle(cx, operationY, kDpadOuterLength, kDpadOuterThickness, rim);
            AddRectangle(cx, operationY, kDpadInnerThickness, kDpadInnerLength, fill);
            AddRectangle(cx, operationY, kDpadInnerLength, kDpadInnerThickness, fill);
            AddRectangle(cx - kDpadAccentOffsetX, operationY, kDpadAccentSize, kDpadAccentSize, kCyan);
            AddRectangle(cx + kDpadAccentOffsetX, operationY, kDpadAccentSize, kDpadAccentSize, kCyan);
        } else {
            const bool isShoulder = button == "LB" || button == "RB";
            const bool isTrigger = button == "RT";
            float buttonWidth = kRoundButtonSize;
            float buttonHeight = kRoundButtonSize;
            float radius = kRoundButtonRadius;
            if (isShoulder) {
                buttonWidth = kShoulderButtonWidth;
                buttonHeight = kShoulderButtonHeight;
                radius = kRectButtonRadius;
            } else if (isTrigger) {
                buttonWidth = kTriggerButtonWidth;
                buttonHeight = kTriggerButtonHeight;
                radius = kRectButtonRadius;
            }
            AddRoundedRectangle(cx, operationY, buttonWidth, buttonHeight, radius, rim);
            AddRoundedRectangle(cx, operationY, buttonWidth - kButtonInnerInset, buttonHeight - kButtonInnerInset,
                radius - kButtonInnerRadiusInset, fill);
            if (button == "LS") AddRoundedRectangle(cx, operationY - 2.0f, kStickInnerSize, kStickInnerSize, kStickInnerRadius, rim);
            if (button == "MENU") {
                for (int bar = -1; bar <= 1; ++bar) {
                    AddRectangle(cx, operationY + static_cast<float>(bar) * kMenuBarStepY, kMenuBarWidth, kMenuBarHeight, rim);
                }
            }
        }
    }

    // 5. 右下の羽型ステップインジケーター
    const float pipStepX = cfg.pipStepX;
    for (int i = 0; i < static_cast<int>(progressFeatherSprites_.size()); ++i) {
        auto& feather = *progressFeatherSprites_[i];
        if (i >= total_) {
            feather.SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
            feather.Update();
            continue;
        }
        const float px = pipRightX - static_cast<float>(total_ - 1 - i) * pipStepX;
        Vector4 color { kPendingPipColor.x, kPendingPipColor.y, kPendingPipColor.z, kPendingPipColor.w * alpha_ };
        if (i < completed_) {
            color = { kCompletedPipColor.x, kCompletedPipColor.y, kCompletedPipColor.z, kCompletedPipColor.w * alpha_ };
        } else if (i == completed_) {
            const float glow = kActivePipGlowBase + kActivePipGlowAmp * std::sin(elapsed_ * kActivePipGlowFreq);
            color = { kActivePipRgb.x, kActivePipRgb.y, kActivePipRgb.z, glow * alpha_ };
        }
        feather.SetPosition({ panelPosition_.x + px * scale, panelPosition_.y + operationY * scale });
        feather.SetSize({ cfg.pipWidth * scale, cfg.pipHeight * scale });
        feather.SetColor(color);
        feather.Update();
    }

    // 6. テキスト配置
    if (!isCompact_) {
        UpdateText(*header_, cfg.headerX, cfg.headerY, cfg.headerFontSize, cfg.headerBadgeText);
        Vector4 statusColor = cfg.statusNormal;
        if (isPracticeComplete_) statusColor = cfg.successAccent;
        UpdateText(*status_, cfg.statusX, cfg.statusY, cfg.statusFontSize, statusColor);
    }

    message_->SetMaxWidth(cfg.messageMaxWidth * scale);
    message_->SetLineSpacing(cfg.messageLineSpacing * scale);
    Vector4 messageColor = cfg.messageText;
    if (isCompact_) messageColor.w = 0.0f;
    UpdateText(*message_, messageLeft, messageY, cfg.messageFontSize, messageColor);

    float operationX = trayLeft + kOperationTrayInsetX;
    float operationFontSize = cfg.operationFontSize;
    Vector4 operationColor = cfg.operationText;
    if (isPracticeComplete_) {
        operationX = buttonBaseX + kOperationCompleteOffsetX;
        operationFontSize = cfg.operationCompleteFontSize;
        operationColor = accent;
    } else if (!buttons_.empty()) {
        operationX = buttonBaseX + kOperationWithButtonOffsetX + static_cast<float>(buttons_.size() - 1) * kButtonSpacingX;
    }
    const float pipLeftEdge = pipRightX - static_cast<float>(total_) * pipStepX - kPipLeftMargin;
    operation_->SetMaxWidth((std::max)(kMinOperationMaxWidth, pipLeftEdge - operationX) * scale);
    operation_->SetLineSpacing(2.0f * scale);
    UpdateText(*operation_, operationX, operationY, operationFontSize, operationColor);

    for (size_t i = 0; i < buttonLabels_.size(); ++i) {
        const bool shouldShowLabel = i < buttons_.size() && buttons_[i] != "DPAD" && buttons_[i] != "MENU" && buttons_[i] != "LS";
        std::string label;
        float labelFontSize = kButtonMultiCharFontSize;
        Vector4 labelColor { 1.0f, 1.0f, 1.0f, 1.0f };
        if (shouldShowLabel) {
            label = buttons_[i];
            if (label.size() == 1) labelFontSize = kButtonSingleCharFontSize;
            if (label == "Y") labelColor = kButtonYLabelColor;
        }
        buttonLabels_[i]->SetText(label);
        UpdateText(*buttonLabels_[i], buttonBaseX + static_cast<float>(i) * kButtonSpacingX, operationY,
            labelFontSize, labelColor);
    }
}

// 現在使用しているパネル部品と文字を描画する。
void TutorialCommPanel::Draw()
{
    if (alpha_ < kMinVisibleAlpha) return;
    SpriteManager::GetInstance()->PreDraw();
    if (isCompact_) {
        if (compactFrameSprite_) compactFrameSprite_->Draw();
    } else {
        if (frameSprite_) frameSprite_->Draw();
    }
    for (size_t index = 0; index < activePartCount_; ++index) {
        parts_[index]->Draw();
    }
    for (int i = 0; i < total_; ++i) {
        progressFeatherSprites_[i]->Draw();
    }
    TextRenderer::GetInstance()->PreDraw();
    if (!isCompact_) {
        header_->Draw();
        status_->Draw();
        message_->Draw();
    }
    operation_->Draw();
    for (auto& label : buttonLabels_) label->Draw();
}

// パネル内で共通して使う設定のテキストを生成する。
std::unique_ptr<Text> TutorialCommPanel::CreateText() const
{
    auto text = std::make_unique<Text>();
    text->Initialize(kFont);
    text->SetAnchorPoint({ 0.0f, 0.5f });
    return text;
}

// 描画用の矩形を用意し、位置・大きさ・色を設定する。
void TutorialCommPanel::AddRectangle(float centerX, float centerY, float width, float height,
    Vector4 color, float rotation)
{
    // 未使用のSpriteは保持するだけにし、更新・描画対象に含めない。
    if (activePartCount_ == parts_.size()) {
        auto part = std::make_unique<Sprite>();
        part->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
        part->SetAnchorPoint({ 0.5f, 0.5f });
        parts_.push_back(std::move(part));
    }
    Sprite& sprite = *parts_[activePartCount_++];
    sprite.SetPosition({ panelPosition_.x + centerX * panelScale_, panelPosition_.y + centerY * panelScale_ });
    sprite.SetSize({ width * panelScale_, height * panelScale_ });
    sprite.SetRotation(rotation);
    color.w *= alpha_;
    sprite.SetColor(color);
    sprite.Update();
}

// 矩形と角の部品を組み合わせ、角を丸めたパネル形状を作る。
void TutorialCommPanel::AddRoundedRectangle(float centerX, float centerY, float width, float height,
    float radius, Vector4 color)
{
    constexpr int kRowCount = 20;
    const float rowHeight = height / kRowCount;
    for (int row = 0; row < kRowCount; ++row) {
        const float offset = -height * 0.5f + (row + 0.5f) * rowHeight;
        const float corner = (std::max)(0.0f, std::abs(offset) - (height * 0.5f - radius));
        const float inset = radius - std::sqrt((std::max)(0.0f, radius * radius - corner * corner));
        AddRectangle(centerX, centerY + offset, width - inset * 2.0f, rowHeight + kRoundedRectRowOverlap, color);
    }
}

// 文字の表示位置・サイズ・色を現在のパネル配置に揃える。
void TutorialCommPanel::UpdateText(Text& text, float x, float y, float fontSize, Vector4 color)
{
    text.SetPosition({ panelPosition_.x + x * panelScale_, panelPosition_.y + y * panelScale_ });
    text.SetFontSize(fontSize * panelScale_);
    color.w *= alpha_;
    text.SetColor(color);
    text.Update();
}
