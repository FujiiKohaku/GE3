#include "App/Game/UI/ScoreHud.h"

#include "Engine/2D/SpriteManager.h"
#include <string>

namespace {
constexpr Vector2 kFramePosition { 6.0f, 10.0f };
constexpr Vector2 kFrameSize { 274.0f, 96.0f };
constexpr Vector2 kLabelPosition { 125.0f, 34.5f };
constexpr Vector2 kValueRightPosition { 251.0f, 61.5f };
constexpr Vector4 kLabelColor { 0.008f, 0.015f, 0.030f, 1.0f };
constexpr Vector4 kLeadingZeroColor { 0.34f, 0.43f, 0.54f, 0.92f };
constexpr Vector4 kActiveValueColor { 0.97f, 0.99f, 1.0f, 1.0f };
constexpr size_t kDisplayDigits = 7;
}

// スコアHUDを初期化する。
void ScoreHud::Initialize(const char* fontPath)
{
    score_ = 0;
    frameSprite_ = std::make_unique<Sprite>();
    frameSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/HudScoreFrame.png");
    frameSprite_->SetAnchorPoint({ 0.0f, 0.0f });
    frameSprite_->SetPosition(kFramePosition);
    frameSprite_->SetSize(kFrameSize);
    frameSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    frameSprite_->Update();

    labelText_ = std::make_unique<Text>();
    labelText_->Initialize(fontPath);
    labelText_->SetAnchorPoint({ 0.5f, 0.5f });
    labelText_->SetText("SCORE");
    labelText_->SetPosition(kLabelPosition);
    labelText_->SetFontSize(13.0f);
    labelText_->SetLetterSpacing(1.2f);
    labelText_->SetColor(kLabelColor);
    labelText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, 0.0f });
    labelText_->Update();

    leadingZerosText_ = std::make_unique<Text>();
    leadingZerosText_->Initialize(fontPath);
    leadingZerosText_->SetAnchorPoint({ 1.0f, 0.5f });
    leadingZerosText_->SetFontSize(24.5f);
    leadingZerosText_->SetLetterSpacing(0.8f);
    leadingZerosText_->SetColor(kLeadingZeroColor);

    valueText_ = std::make_unique<Text>();
    valueText_->Initialize(fontPath);
    valueText_->SetAnchorPoint({ 1.0f, 0.5f });
    valueText_->SetPosition(kValueRightPosition);
    valueText_->SetFontSize(24.5f);
    valueText_->SetLetterSpacing(0.8f);
    valueText_->SetColor(kActiveValueColor);
    valueText_->SetOutlineWidth(0.8f);

    RefreshScoreTexts();
}

void ScoreHud::RefreshScoreTexts()
{
    if (!valueText_ || !leadingZerosText_) { return; }
    const std::string activeDigits = std::to_string(score_);
    valueText_->SetText(activeDigits);
    valueText_->SetPosition(kValueRightPosition);
    valueText_->Update();

    std::string leadingZeros;
    if (activeDigits.size() < kDisplayDigits) {
        leadingZeros.assign(kDisplayDigits - activeDigits.size(), '0');
    }
    const float activeWidth = valueText_->Measure().x;
    leadingZerosText_->SetText(leadingZeros);
    leadingZerosText_->SetPosition({ kValueRightPosition.x - activeWidth - 1.5f, kValueRightPosition.y });
    leadingZerosText_->Update();
}

// スコアを追加する。
void ScoreHud::AddScore(std::uint32_t awardedScore)
{
    if (awardedScore == 0) { return; }
    score_ += awardedScore;
    RefreshScoreTexts();
}

// スプライトを描画する。
void ScoreHud::DrawSprites() const
{
    if (frameSprite_) {
        frameSprite_->Draw();
    }
}

// テキストを描画する。
void ScoreHud::DrawText() const
{
    if (labelText_) {
        labelText_->Draw();
    }
    if (leadingZerosText_) {
        leadingZerosText_->Draw();
    }
    if (valueText_) {
        valueText_->Draw();
    }
}
