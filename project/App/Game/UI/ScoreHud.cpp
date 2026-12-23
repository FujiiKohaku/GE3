#include "App/Game/UI/ScoreHud.h"

#include "App/Game/Config/UiSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include <string>

namespace {
constexpr float kLabelLetterSpacing = 1.2f;
constexpr float kValueLetterSpacing = 0.8f;
constexpr float kValueOutlineWidth = 0.8f;
constexpr float kLeadingZeroGapPixels = 1.5f;
}

// スコアHUDを初期化する。
void ScoreHud::Initialize(const char* fontPath)
{
    const auto& cfg = GetUiSettingsConfig().scoreHud;
    score_ = 0;
    frameSprite_ = std::make_unique<Sprite>();
    frameSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/HudScoreFrame.png");
    frameSprite_->SetAnchorPoint({ 0.0f, 0.0f });
    frameSprite_->SetPosition(cfg.framePosition);
    frameSprite_->SetSize(cfg.frameSize);
    frameSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    frameSprite_->Update();

    labelText_ = std::make_unique<Text>();
    labelText_->Initialize(fontPath);
    labelText_->SetAnchorPoint({ 0.5f, 0.5f });
    labelText_->SetText(cfg.labelText);
    labelText_->SetPosition(cfg.labelPosition);
    labelText_->SetFontSize(cfg.labelFontSize);
    labelText_->SetLetterSpacing(kLabelLetterSpacing);
    labelText_->SetColor(cfg.labelColor);
    labelText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, 0.0f });
    labelText_->Update();

    leadingZerosText_ = std::make_unique<Text>();
    leadingZerosText_->Initialize(fontPath);
    leadingZerosText_->SetAnchorPoint({ 1.0f, 0.5f });
    leadingZerosText_->SetFontSize(cfg.valueFontSize);
    leadingZerosText_->SetLetterSpacing(kValueLetterSpacing);
    leadingZerosText_->SetColor(cfg.leadingZeroColor);

    valueText_ = std::make_unique<Text>();
    valueText_->Initialize(fontPath);
    valueText_->SetAnchorPoint({ 1.0f, 0.5f });
    valueText_->SetPosition(cfg.valueRightPosition);
    valueText_->SetFontSize(cfg.valueFontSize);
    valueText_->SetLetterSpacing(kValueLetterSpacing);
    valueText_->SetColor(cfg.activeValueColor);
    valueText_->SetOutlineWidth(kValueOutlineWidth);

    RefreshScoreTexts();
}

void ScoreHud::RefreshScoreTexts()
{
    if (!valueText_ || !leadingZerosText_) { return; }
    const auto& cfg = GetUiSettingsConfig().scoreHud;
    const std::string activeDigits = std::to_string(score_);
    valueText_->SetText(activeDigits);
    valueText_->SetPosition(cfg.valueRightPosition);
    valueText_->Update();

    std::string leadingZeros;
    const size_t displayDigits = static_cast<size_t>(cfg.displayDigits);
    if (activeDigits.size() < displayDigits) {
        leadingZeros.assign(displayDigits - activeDigits.size(), '0');
    }
    const float activeWidth = valueText_->Measure().x;
    leadingZerosText_->SetText(leadingZeros);
    leadingZerosText_->SetPosition({ cfg.valueRightPosition.x - activeWidth - kLeadingZeroGapPixels, cfg.valueRightPosition.y });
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
