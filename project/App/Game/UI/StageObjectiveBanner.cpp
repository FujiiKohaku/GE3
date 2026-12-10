#include "App/Game/UI/StageObjectiveBanner.h"
#include "App/Game/UI/HudFrame.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr const char* kFontPath = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr const char* kPanelTexturePath = "resources/Textures/UI/HudTutorialCompactFrame.png";
constexpr const char* kWhiteTexturePath = "resources/Textures/white.png";
constexpr float kPanelWidth = 740.0f;
constexpr float kPanelHeight = 116.0f;
constexpr float kTextMaxWidth = 540.0f;
constexpr float kHiddenPanelY = -132.0f;
constexpr float kPanelTravel = 152.0f;
constexpr float kDelaySeconds = 0.4f;
constexpr float kSlideInSeconds = 0.35f;
constexpr float kHoldSeconds = 4.0f;
constexpr float kSlideOutSeconds = 0.3f;
constexpr float kTotalSeconds = kDelaySeconds + kSlideInSeconds + kHoldSeconds + kSlideOutSeconds;
}

// ステージ目標バナーを初期化する。
void StageObjectiveBanner::Initialize(const std::string& stageName, const std::string& objective)
{
    elapsedSeconds_ = 0.0f;
    isVisible_ = false;

    panelSprite_ = std::make_unique<Sprite>();
    panelSprite_->Initialize(SpriteManager::GetInstance(), kPanelTexturePath);
    panelSprite_->SetSize({ kPanelWidth, kPanelHeight });
    panelSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 0.96f });
    panelSprite_->SetPosition({ 0.0f, kHiddenPanelY });
    panelSprite_->Update();

    accentSprite_ = std::make_unique<Sprite>();
    accentSprite_->Initialize(SpriteManager::GetInstance(), kWhiteTexturePath);
    accentSprite_->SetSize({ 3.5f, 44.0f });
    accentSprite_->SetColor(HudFrame::kPlayerActionCyan);
    accentSprite_->SetPosition({ 0.0f, kHiddenPanelY });
    accentSprite_->Update();

    labelText_ = std::make_unique<Text>();
    labelText_->Initialize(kFontPath);
    labelText_->SetText("作戦目標  /  " + stageName);
    labelText_->SetFontSize(14.0f);
    labelText_->SetMaxWidth(kTextMaxWidth);
    labelText_->SetColor(HudFrame::kPlayerActionCyan);
    labelText_->Update();

    objectiveText_ = std::make_unique<Text>();
    objectiveText_->Initialize(kFontPath);
    objectiveText_->SetText(objective);
    objectiveText_->SetFontSize(22.0f);
    objectiveText_->SetMaxWidth(kTextMaxWidth);
    objectiveText_->SetColor({ 0.95f, 0.97f, 1.0f, 1.0f });
    objectiveText_->SetOutlineWidth(1.0f);
    objectiveText_->Update();
}

// ステージ目標バナーを更新する。
void StageObjectiveBanner::Update(float deltaTimeSeconds)
{
    isVisible_ = false;
    if (!panelSprite_ || !accentSprite_ || !labelText_ || !objectiveText_ ||
        elapsedSeconds_ >= kTotalSeconds) {
        return;
    }

    elapsedSeconds_ += deltaTimeSeconds;
    if (elapsedSeconds_ < kDelaySeconds || elapsedSeconds_ >= kTotalSeconds) {
        return;
    }

    float visibility = 1.0f;
    const float animationSeconds = elapsedSeconds_ - kDelaySeconds;
    if (animationSeconds < kSlideInSeconds) {
        const float progress = std::clamp(animationSeconds / kSlideInSeconds, 0.0f, 1.0f);
        visibility = 1.0f - std::pow(1.0f - progress, 3.0f);
    } else if (animationSeconds > kSlideInSeconds + kHoldSeconds) {
        const float progress = std::clamp(
            (animationSeconds - kSlideInSeconds - kHoldSeconds) / kSlideOutSeconds, 0.0f, 1.0f);
        visibility = 1.0f - progress * progress * (3.0f - 2.0f * progress);
    }

    const float panelX = (static_cast<float>(WinApp::kClientWidth) - kPanelWidth) * 0.5f;
    const float panelY = kHiddenPanelY + kPanelTravel * visibility;
    panelSprite_->SetPosition({ panelX, panelY });
    panelSprite_->Update();
    accentSprite_->SetPosition({ panelX + 106.0f, panelY + 34.0f });
    accentSprite_->Update();
    labelText_->SetPosition({ panelX + 120.0f, panelY + 33.0f });
    labelText_->Update();
    objectiveText_->SetPosition({ panelX + 120.0f, panelY + 55.0f });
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
