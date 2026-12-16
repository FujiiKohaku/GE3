// チュートリアルのメッセージ・操作ボタン・達成状況をパネルとして描画する。
#include <numbers>
#include "TutorialCommPanel.h"
#include "App/Game/Config/TutorialSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr Vector4 kCyan { 0.24f, 0.90f, 1.0f, 1.0f };
constexpr const char* kFont = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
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
    for (int i = 0; i < 3; ++i) {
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
    total_ = std::clamp(total, 1, 14);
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
    const float follow = 1.0f - std::exp(-cfg.fadeSpeed * dt);
    float targetAlpha = 0.0f;
    if (isVisible_) targetAlpha = 1.0f;
    alpha_ += (targetAlpha - alpha_) * follow;

    const float screenWidth = static_cast<float>(WinApp::kClientWidth);
    const float screenHeight = static_cast<float>(WinApp::kClientHeight);
    const float scale = (std::max)(0.1f, (std::min)(screenWidth / 1280.0f, screenHeight / 720.0f));
    float frameWidth = cfg.normalWidth;
    float frameHeight = cfg.normalHeight;
    if (isCompact_) {
        frameWidth = cfg.compactWidth;
        frameHeight = cfg.compactHeight;
    }
    panelPosition_ = { (screenWidth - frameWidth * scale) * 0.5f,
        screenHeight - (cfg.bottomMargin + frameHeight - 10.0f * (1.0f - alpha_)) * scale };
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
        const float waveHeights[] = { 6.0f, 12.0f, 22.0f, 16.0f, 34.0f, 44.0f, 28.0f, 38.0f, 20.0f, 12.0f, 6.0f };
        for (int i = 0; i < 11; ++i) {
            const float pulse = 0.78f + 0.22f * std::sin(elapsed_ * 5.6f + static_cast<float>(i) * 0.65f);
            AddRectangle(96.0f + static_cast<float>(i) * 5.8f, 76.0f, 2.6f, waveHeights[i] * pulse, cfg.cyan);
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
    float operationY = 141.6f;
    float trayLeft = 89.0f;
    float trayWidth = 482.0f;
    float trayHeight = 36.0f;
    float buttonBaseX = 112.0f;
    float pipRightX = 556.0f;
    if (isCompact_) {
        operationY = 43.0f;
        trayLeft = 80.0f;
        trayWidth = 468.0f;
        trayHeight = 40.0f;
        buttonBaseX = 104.0f;
        pipRightX = 540.0f;
    }

    Vector4 accent = cfg.cyan;
    if (isPracticeComplete_) {
        accent = cfg.successAccent;
        AddRectangle(trayLeft + trayWidth * 0.5f, operationY, trayWidth, trayHeight - 2.0f, cfg.successTint);
    }
    AddRectangle(trayLeft, operationY, 3.5f, trayHeight, accent);

    // 完了チェックマーク（Spriteの反時計回り回転に合わせて正しい「✓」形状にする）
    if (isPracticeComplete_) {
        AddRectangle(buttonBaseX - 6.0f, operationY + 3.0f, 10.0f, 3.0f, accent, -(std::numbers::pi_v<float> / 4.0f));
        AddRectangle(buttonBaseX + 5.0f, operationY - 1.5f, 20.0f, 3.0f, accent, 0.812f);
    }

    for (size_t i = 0; i < buttons_.size(); ++i) {
        const std::string& button = buttons_[i];
        const float cx = buttonBaseX + static_cast<float>(i) * 40.0f;
        const Vector4 rim { 0.72f, 0.84f, 0.94f, 1.0f };
        Vector4 fill { 0.06f, 0.11f, 0.18f, 1.0f };
        if (button == "A") fill = { 0.08f, 0.54f, 0.28f, 1.0f };
        if (button == "B") fill = { 0.76f, 0.15f, 0.18f, 1.0f };
        if (button == "X") fill = { 0.08f, 0.36f, 0.84f, 1.0f };
        if (button == "Y") fill = { 0.88f, 0.68f, 0.12f, 1.0f };
        if (button == "DPAD") {
            AddRectangle(cx, operationY, 9.0f, 26.0f, rim);
            AddRectangle(cx, operationY, 26.0f, 9.0f, rim);
            AddRectangle(cx, operationY, 6.5f, 23.0f, fill);
            AddRectangle(cx, operationY, 23.0f, 6.5f, fill);
            AddRectangle(cx - 8.5f, operationY, 4.5f, 4.5f, kCyan);
            AddRectangle(cx + 8.5f, operationY, 4.5f, 4.5f, kCyan);
        } else {
            const bool isShoulder = button == "LB" || button == "RB";
            const bool isTrigger = button == "RT";
            float buttonWidth = 26.0f;
            float buttonHeight = 26.0f;
            float radius = 13.0f;
            if (isShoulder) {
                buttonWidth = 36.0f;
                buttonHeight = 22.0f;
                radius = 6.0f;
            } else if (isTrigger) {
                buttonWidth = 24.0f;
                buttonHeight = 30.0f;
                radius = 6.0f;
            }
            AddRoundedRectangle(cx, operationY, buttonWidth, buttonHeight, radius, rim);
            AddRoundedRectangle(cx, operationY, buttonWidth - 3.5f, buttonHeight - 3.5f, radius - 1.5f, fill);
            if (button == "LS") AddRoundedRectangle(cx, operationY - 2.0f, 12.0f, 12.0f, 6.0f, rim);
            if (button == "MENU") {
                for (int bar = -1; bar <= 1; ++bar) {
                    AddRectangle(cx, operationY + static_cast<float>(bar) * 4.2f, 12.0f, 1.8f, rim);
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
        Vector4 color { 0.24f, 0.34f, 0.46f, 0.55f * alpha_ };
        if (i < completed_) {
            color = { 0.95f, 0.99f, 1.0f, alpha_ };
        } else if (i == completed_) {
            const float glow = 0.72f + 0.28f * std::sin(elapsed_ * 4.2f);
            color = { 0.32f, 0.88f, 1.0f, glow * alpha_ };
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

    float operationX = trayLeft + 14.0f;
    float operationFontSize = cfg.operationFontSize;
    Vector4 operationColor = cfg.operationText;
    if (isPracticeComplete_) {
        operationX = buttonBaseX + 26.0f;
        operationFontSize = cfg.operationCompleteFontSize;
        operationColor = accent;
    } else if (!buttons_.empty()) {
        operationX = buttonBaseX + 22.0f + static_cast<float>(buttons_.size() - 1) * 40.0f;
    }
    const float pipLeftEdge = pipRightX - static_cast<float>(total_) * pipStepX - 10.0f;
    operation_->SetMaxWidth((std::max)(80.0f, pipLeftEdge - operationX) * scale);
    operation_->SetLineSpacing(2.0f * scale);
    UpdateText(*operation_, operationX, operationY, operationFontSize, operationColor);

    for (size_t i = 0; i < buttonLabels_.size(); ++i) {
        const bool shouldShowLabel = i < buttons_.size() && buttons_[i] != "DPAD" && buttons_[i] != "MENU" && buttons_[i] != "LS";
        std::string label;
        float labelFontSize = 12.5f;
        Vector4 labelColor { 1.0f, 1.0f, 1.0f, 1.0f };
        if (shouldShowLabel) {
            label = buttons_[i];
            if (label.size() == 1) labelFontSize = 17.0f;
            if (label == "Y") labelColor = { 0.07f, 0.06f, 0.02f, 1.0f };
        }
        buttonLabels_[i]->SetText(label);
        UpdateText(*buttonLabels_[i], buttonBaseX + static_cast<float>(i) * 40.0f, operationY,
            labelFontSize, labelColor);
    }
}

// 現在使用しているパネル部品と文字を描画する。
void TutorialCommPanel::Draw()
{
    if (alpha_ < 0.001f) return;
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
        AddRectangle(centerX, centerY + offset, width - inset * 2.0f, rowHeight + 0.2f, color);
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
