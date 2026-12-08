#include "App/Game/UI/ScoreHud.h"

#include "App/Game/UI/HudFrame.h"
#include "Engine/2D/SpriteManager.h"
#include <string>

namespace {
constexpr Vector2 kBackgroundPosition = { 22.0f, 22.0f };
constexpr Vector2 kLabelPosition = { 36.0f, 28.0f };
constexpr Vector2 kValuePosition = { 36.0f, 50.0f };
}

// スコアHUDを初期化する。
void ScoreHud::Initialize(const char* fontPath)
{
    score_ = 0;
    HudFrame::Initialize(
        frameSprites_, { 20.0f, 20.0f }, { 244.0f, 76.0f }, { 0.0f, 0.0f }, HudFrame::kPlayerActionCyan);
    backgroundSprite_ = std::make_unique<Sprite>();
    backgroundSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    backgroundSprite_->SetSize({ 240.0f, 72.0f });
    backgroundSprite_->SetPosition(kBackgroundPosition);
    backgroundSprite_->SetColor(HudFrame::kHudPanel);
    backgroundSprite_->Update();

    labelText_ = std::make_unique<Text>();
    labelText_->Initialize(fontPath);
    labelText_->SetText("SCORE");
    labelText_->SetPosition(kLabelPosition);
    labelText_->SetFontSize(16.0f);
    labelText_->SetColor(HudFrame::kPlayerActionCyan);
    labelText_->Update();

    valueText_ = std::make_unique<Text>();
    valueText_->Initialize(fontPath);
    valueText_->SetText("0");
    valueText_->SetPosition(kValuePosition);
    valueText_->SetFontSize(28.0f);
    valueText_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    valueText_->SetOutlineWidth(1.0f);
    valueText_->Update();
}

// スコアを追加する。
void ScoreHud::AddScore(std::uint32_t awardedScore)
{
    if (awardedScore == 0) { return; }
    score_ += awardedScore;
    if (valueText_) {
        valueText_->SetText(std::to_string(score_));
        valueText_->Update();
    }
}

// スプライトを描画する。
void ScoreHud::DrawSprites() const
{
    HudFrame::Draw(frameSprites_);
    if (backgroundSprite_) {
        backgroundSprite_->Draw();
    }
}

// テキストを描画する。
void ScoreHud::DrawText() const
{
    if (labelText_) {
        labelText_->Draw();
    }
    if (valueText_) {
        valueText_->Draw();
    }
}
