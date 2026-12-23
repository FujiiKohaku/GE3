#include "App/Game/UI/StageObjectiveBanner.h"
#include "App/Game/UI/HudFrame.h"
#include "App/Game/Config/UiSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Math/Easing.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr const char* kFontPath = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr const char* kPanelTexturePath = "resources/Textures/UI/HudTutorialCompactFrame.png";
constexpr const char* kWhiteTexturePath = "resources/Textures/white.png";
}

// ステージ目標バナーを初期化する。
void StageObjectiveBanner::Initialize(const std::string& stageName, const std::string& objective)
{
    const auto& cfg = GetUiSettingsConfig().objectiveBanner;
    elapsedSeconds_ = 0.0f;
    isVisible_ = false;

    panelSprite_ = std::make_unique<Sprite>();
    panelSprite_->Initialize(SpriteManager::GetInstance(), kPanelTexturePath);
    panelSprite_->SetSize({ cfg.panelWidth, cfg.panelHeight });
    panelSprite_->SetColor(cfg.panelColor);
    panelSprite_->SetPosition({ 0.0f, cfg.hiddenPanelY });
    panelSprite_->Update();

    accentSprite_ = std::make_unique<Sprite>();
    accentSprite_->Initialize(SpriteManager::GetInstance(), kWhiteTexturePath);
    accentSprite_->SetSize(cfg.accentSize);
    accentSprite_->SetColor(HudFrame::kPlayerActionCyan);
    accentSprite_->SetPosition({ 0.0f, cfg.hiddenPanelY });
    accentSprite_->Update();

    labelText_ = std::make_unique<Text>();
    labelText_->Initialize(kFontPath);
    labelText_->SetText(cfg.labelPrefix + stageName);
    labelText_->SetFontSize(cfg.labelFontSize);
    labelText_->SetMaxWidth(cfg.textMaxWidth);
    labelText_->SetColor(HudFrame::kPlayerActionCyan);
    labelText_->Update();

    objectiveText_ = std::make_unique<Text>();
    objectiveText_->Initialize(kFontPath);
    objectiveText_->SetText(objective);
    objectiveText_->SetFontSize(cfg.objectiveFontSize);
    objectiveText_->SetMaxWidth(cfg.textMaxWidth);
    objectiveText_->SetColor(cfg.objectiveColor);
    objectiveText_->SetOutlineWidth(cfg.objectiveOutlineWidth);
    objectiveText_->Update();
}

// ステージ目標バナーを更新する。
void StageObjectiveBanner::Update(float deltaTimeSeconds)
{
    const auto& cfg = GetUiSettingsConfig().objectiveBanner;
    const float totalSeconds = cfg.delaySeconds + cfg.slideInSeconds + cfg.holdSeconds + cfg.slideOutSeconds;
    isVisible_ = false;
    if (!panelSprite_ || !accentSprite_ || !labelText_ || !objectiveText_ ||
        elapsedSeconds_ >= totalSeconds) {
        return;
    }

    elapsedSeconds_ += deltaTimeSeconds;
    if (elapsedSeconds_ < cfg.delaySeconds || elapsedSeconds_ >= totalSeconds) {
        return;
    }

    float visibility = 1.0f;
    const float animationSeconds = elapsedSeconds_ - cfg.delaySeconds;
    if (animationSeconds < cfg.slideInSeconds) {
        const float progress = animationSeconds / cfg.slideInSeconds;
        visibility = Easing::EaseOutCubic(progress);
    } else if (animationSeconds > cfg.slideInSeconds + cfg.holdSeconds) {
        const float progress = (animationSeconds - cfg.slideInSeconds - cfg.holdSeconds) / cfg.slideOutSeconds;
        visibility = 1.0f - Easing::SmoothStep(progress);
    }

    const float panelX = (static_cast<float>(WinApp::kClientWidth) - cfg.panelWidth) * 0.5f;
    const float panelY = cfg.hiddenPanelY + cfg.panelTravel * visibility;
    panelSprite_->SetPosition({ panelX, panelY });
    panelSprite_->Update();
    accentSprite_->SetPosition({ panelX + cfg.accentOffset.x, panelY + cfg.accentOffset.y });
    accentSprite_->Update();
    labelText_->SetPosition({ panelX + cfg.labelTextOffset.x, panelY + cfg.labelTextOffset.y });
    labelText_->Update();
    objectiveText_->SetPosition({ panelX + cfg.objectiveTextOffset.x, panelY + cfg.objectiveTextOffset.y });
    objectiveText_->Update();
    isVisible_ = true;
}

// スプライトを描画する。
void StageObjectiveBanner::DrawSprites()
{
    if (!isVisible_) { return; }
    panelSprite_->Draw();
    accentSprite_->Draw();
}

// テキストを描画する。
void StageObjectiveBanner::DrawText()
{
    if (!isVisible_) { return; }
    labelText_->Draw();
    objectiveText_->Draw();
}
