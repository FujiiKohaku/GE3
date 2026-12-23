#include "App/Game/UI/BossHpHud.h"

#include "App/Game/Boss/Common/BaseBoss.h"
#include "App/Game/Config/UiSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/math/Easing.h"
#include "Engine/math/MathUtility.h"
#include "Engine/math/MatrixMath.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr const char* kWhiteTexturePath = "resources/Textures/white.png";
constexpr const char* kGearTexturePath = "resources/Textures/UI/HudBossGearIcon.png";

// テキストスタイル定数
constexpr float kBossNameFontSize = 12.5f;
constexpr float kBossNameLetterSpacing = 0.8f;
constexpr float kPhaseStatusFontSize = 11.5f;
constexpr float kPhaseStatusLetterSpacing = 0.6f;
constexpr float kHudTextOutlineWidth = 0.8f;
constexpr float kHeaderTextOffsetY = 11.5f;

// 追従・フェード・歯車回転定数
constexpr float kFadeFollowRate = 12.0f;
constexpr float kMinVisibleAlpha = 0.01f;
constexpr float kShieldVisibleThreshold = 0.001f;
constexpr float kFillCompleteDamageThreshold = 0.99f;
constexpr float kDamageDeltaThreshold = 0.001f;
constexpr float kPhaseBreakSpinDecayPerSec = 1.8f;
constexpr float kGearBaseSpinRadPerSec = 0.55f;
constexpr float kGearBreakSpinBoostRadPerSec = 5.5f;
constexpr float kTrailFollowRate = 5.5f;
constexpr float kPositionFollowRate = 18.0f;

// パネル装飾・フラッシュ定数
constexpr float kGearFlashWeight = 0.9f;
constexpr float kGearCenterOffsetX = 10.0f;
constexpr float kBorderThickness = 1.5f;
constexpr float kBottomBorderAlpha = 0.80f;
constexpr float kAccentBarWidth = 34.0f;
constexpr float kAccentBarHeight = 3.0f;
constexpr float kAccentFlashWeight = 0.6f;
constexpr float kGearBackdropRotationRadians = std::numbers::pi_v<float> * 0.25f;
constexpr float kGearBackdropAlpha = 0.96f;
constexpr float kGearFlashScaleBoost = 0.14f;
constexpr float kGearBreakScaleBoost = 0.18f;
constexpr float kGaugeFillFlashWeight = 0.85f;
constexpr float kShieldTrailAlpha = 0.90f;
constexpr float kTickWidth = 1.5f;

std::unique_ptr<Sprite> CreatePartSprite(const char* texturePath, const Vector2& anchor)
{
    auto sprite = std::make_unique<Sprite>();
    sprite->Initialize(SpriteManager::GetInstance(), texturePath);
    sprite->SetAnchorPoint(anchor);
    sprite->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
    sprite->Update();
    return sprite;
}

Vector4 BlendFlash(const Vector4& baseColor, float flashAmount, float alpha)
{
    const float f = Easing::Clamp01(flashAmount);
    return {
        baseColor.x + (1.0f - baseColor.x) * f,
        baseColor.y + (1.0f - baseColor.y) * f,
        baseColor.z + (1.0f - baseColor.z) * f,
        baseColor.w * alpha
    };
}
}

void BossHpHud::Initialize(const char* fontPath)
{
    const auto& cfg = GetUiSettingsConfig().bossHpHud;
    panelBgSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.0f, 0.0f });
    topBorderSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.0f, 0.0f });
    bottomBorderSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.0f, 0.0f });
    accentBarSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.0f, 0.0f });
    gearBackdropSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    gearIconSprite_ = CreatePartSprite(kGearTexturePath, { 0.5f, 0.5f });
    trackSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.0f, 0.0f });
    headTrailSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.0f, 0.0f });
    headFillSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.0f, 0.0f });
    shieldTrailSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.0f, 0.0f });
    shieldFillSprite_ = CreatePartSprite(kWhiteTexturePath, { 0.0f, 0.0f });
    for (auto& tick : tickSprites_) {
        tick = CreatePartSprite(kWhiteTexturePath, { 0.5f, 0.0f });
    }

    bossNameText_ = std::make_unique<Text>();
    bossNameText_->Initialize(fontPath);
    bossNameText_->SetAnchorPoint({ 0.0f, 0.5f });
    bossNameText_->SetFontSize(kBossNameFontSize);
    bossNameText_->SetLetterSpacing(kBossNameLetterSpacing);
    bossNameText_->SetOutlineWidth(kHudTextOutlineWidth);
    bossNameText_->SetColor({ cfg.nameWhite.x, cfg.nameWhite.y, cfg.nameWhite.z, 0.0f });
    bossNameText_->SetText("FEAR WORM");
    bossNameText_->Update();

    phaseStatusText_ = std::make_unique<Text>();
    phaseStatusText_->Initialize(fontPath);
    phaseStatusText_->SetAnchorPoint({ 1.0f, 0.5f });
    phaseStatusText_->SetFontSize(kPhaseStatusFontSize);
    phaseStatusText_->SetLetterSpacing(kPhaseStatusLetterSpacing);
    phaseStatusText_->SetOutlineWidth(kHudTextOutlineWidth);
    phaseStatusText_->SetColor({ cfg.shieldCyan.x, cfg.shieldCyan.y, cfg.shieldCyan.z, 0.0f });
    phaseStatusText_->SetText(cfg.shieldStatusLabel);
    phaseStatusText_->Update();

    hasSmoothedPosition_ = false;
    alpha_ = 0.0f;
    displayedHeadTrail_ = 1.0f;
    displayedShieldTrail_ = 1.0f;
    previousHeadFraction_ = 1.0f;
    previousShieldFraction_ = 1.0f;
    damageFlashSeconds_ = 0.0f;
    phaseBreakSpinBoost_ = 0.0f;
    extraSpinRadians_ = 0.0f;
    wasHeadVulnerable_ = false;
    cachedBossName_ = "FEAR WORM";
    cachedPhaseStatus_ = cfg.shieldStatusLabel;
}

void BossHpHud::Update(const BaseBoss* boss, const Camera& camera, float deltaTimeSeconds)
{
    const auto& cfg = GetUiSettingsConfig().bossHpHud;
    const float dt = (std::max)(0.0f, deltaTimeSeconds);
    const bool shouldShow = boss != nullptr && boss->ShouldShowHpGauge();
    alpha_ = MathUtility::ApproachExp(alpha_, shouldShow ? 1.0f : 0.0f, kFadeFollowRate, dt);
    if (!shouldShow) {
        if (alpha_ < kMinVisibleAlpha) {
            alpha_ = 0.0f;
            hasSmoothedPosition_ = false;
        }
        return;
    }

    const float fillProgress = Easing::Clamp01(boss->GetHpGaugeFillProgress());
    const float headFraction = Easing::Clamp01(boss->GetHeadHpFraction()) * fillProgress;
    const float shieldFraction = Easing::Clamp01(boss->GetBodyHpFraction()) * fillProgress;
    const bool isHeadVulnerable = boss->IsHeadHpVulnerable();
    const bool hasShield = shieldFraction > kShieldVisibleThreshold;

    // ダメージ検知で歯車・ゲージを同時に白フラッシュさせる。
    if (fillProgress >= kFillCompleteDamageThreshold &&
        (headFraction < previousHeadFraction_ - kDamageDeltaThreshold || shieldFraction < previousShieldFraction_ - kDamageDeltaThreshold)) {
        damageFlashSeconds_ = cfg.damageFlashDurationSeconds;
    }
    previousHeadFraction_ = headFraction;
    previousShieldFraction_ = shieldFraction;
    damageFlashSeconds_ = (std::max)(0.0f, damageFlashSeconds_ - dt);

    // 胴体全壊→頭部露出の瞬間に歯車を強く回転させる。
    if (isHeadVulnerable && !wasHeadVulnerable_) {
        phaseBreakSpinBoost_ = 1.0f;
        damageFlashSeconds_ = cfg.damageFlashDurationSeconds;
    }
    wasHeadVulnerable_ = isHeadVulnerable;
    phaseBreakSpinBoost_ = (std::max)(0.0f, phaseBreakSpinBoost_ - dt * kPhaseBreakSpinDecayPerSec);
    extraSpinRadians_ += (kGearBaseSpinRadPerSec + kGearBreakSpinBoostRadPerSec * phaseBreakSpinBoost_) * dt;

    // 残像バーの追従。
    if (headFraction >= displayedHeadTrail_) {
        displayedHeadTrail_ = headFraction;
    } else {
        displayedHeadTrail_ = MathUtility::ApproachExp(displayedHeadTrail_, headFraction, kTrailFollowRate, dt);
    }
    if (shieldFraction >= displayedShieldTrail_) {
        displayedShieldTrail_ = shieldFraction;
    } else {
        displayedShieldTrail_ = MathUtility::ApproachExp(displayedShieldTrail_, shieldFraction, kTrailFollowRate, dt);
    }

    // ワールド座標からスクリーン座標へ投影し、画面端へクランプ。
    const float screenWidth = static_cast<float>(WinApp::kClientWidth);
    const float screenHeight = static_cast<float>(WinApp::kClientHeight);
    const Vector3 anchorWorld = boss->GetHpGaugeAnchorPosition();
    const Vector3 viewPosition = MatrixMath::Transform(anchorWorld, camera.GetViewMatrix());
    Vector2 targetPosition { screenWidth * 0.5f, cfg.clampTopY };
    if (std::isfinite(viewPosition.z) && viewPosition.z > camera.GetNearClip()) {
        const Vector2 projected = WinApp::GetInstance()->ClientToUi(camera.WorldToScreen(anchorWorld));
        if (std::isfinite(projected.x) && std::isfinite(projected.y)) {
            targetPosition.x = std::clamp(projected.x, cfg.clampMarginX, screenWidth - cfg.clampMarginX);
            targetPosition.y = std::clamp(projected.y + cfg.screenOffsetY, cfg.clampTopY, screenHeight - cfg.clampBottomMargin);
        }
    }

    if (!hasSmoothedPosition_) {
        smoothedPosition_ = targetPosition;
        hasSmoothedPosition_ = true;
    } else {
        smoothedPosition_.x = MathUtility::ApproachExp(smoothedPosition_.x, targetPosition.x, kPositionFollowRate, dt);
        smoothedPosition_.y = MathUtility::ApproachExp(smoothedPosition_.y, targetPosition.y, kPositionFollowRate, dt);
    }

    const float flashRatio = damageFlashSeconds_ / cfg.damageFlashDurationSeconds;
    const Vector4 activeAccent = hasShield ? cfg.shieldCyan : cfg.coreOrange;
    const Vector4 gearColor = BlendFlash(activeAccent, flashRatio * kGearFlashWeight, alpha_);

    const float panelLeft = smoothedPosition_.x - cfg.panelWidth * 0.5f;
    const float panelTop = smoothedPosition_.y - cfg.panelHeight * 0.5f;
    const Vector2 gearCenter { panelLeft + kGearCenterOffsetX, panelTop + cfg.panelHeight * 0.5f };

    panelBgSprite_->SetPosition({ panelLeft, panelTop });
    panelBgSprite_->SetSize({ cfg.panelWidth, cfg.panelHeight });
    panelBgSprite_->SetColor({ cfg.panelDark.x, cfg.panelDark.y, cfg.panelDark.z, cfg.panelDark.w * alpha_ });
    panelBgSprite_->Update();

    topBorderSprite_->SetPosition({ panelLeft, panelTop });
    topBorderSprite_->SetSize({ cfg.panelWidth, kBorderThickness });
    topBorderSprite_->SetColor({ cfg.borderWhite.x, cfg.borderWhite.y, cfg.borderWhite.z, cfg.borderWhite.w * alpha_ });
    topBorderSprite_->Update();

    bottomBorderSprite_->SetPosition({ panelLeft, panelTop + cfg.panelHeight - kBorderThickness });
    bottomBorderSprite_->SetSize({ cfg.panelWidth, kBorderThickness });
    bottomBorderSprite_->SetColor({ activeAccent.x, activeAccent.y, activeAccent.z, kBottomBorderAlpha * alpha_ });
    bottomBorderSprite_->Update();

    accentBarSprite_->SetPosition({ panelLeft + cfg.panelWidth - kAccentBarWidth, panelTop });
    accentBarSprite_->SetSize({ kAccentBarWidth, kAccentBarHeight });
    accentBarSprite_->SetColor(BlendFlash(activeAccent, flashRatio * kAccentFlashWeight, alpha_));
    accentBarSprite_->Update();

    gearBackdropSprite_->SetPosition(gearCenter);
    gearBackdropSprite_->SetSize({ cfg.gearBackdropSize, cfg.gearBackdropSize });
    gearBackdropSprite_->SetRotation(kGearBackdropRotationRadians);
    gearBackdropSprite_->SetColor({ cfg.panelDark.x, cfg.panelDark.y, cfg.panelDark.z, kGearBackdropAlpha * alpha_ });
    gearBackdropSprite_->Update();

    const float gearScaleBoost = 1.0f + kGearFlashScaleBoost * flashRatio + kGearBreakScaleBoost * phaseBreakSpinBoost_;
    gearIconSprite_->SetPosition(gearCenter);
    gearIconSprite_->SetSize({ cfg.gearSize * gearScaleBoost, cfg.gearSize * gearScaleBoost });
    gearIconSprite_->SetRotation(boss->GetHpGearSpinRadians() + extraSpinRadians_);
    gearIconSprite_->SetColor(gearColor);
    gearIconSprite_->Update();

    const Vector2 barOrigin { panelLeft + cfg.barOffsetX, panelTop + cfg.barOffsetY };
    trackSprite_->SetPosition(barOrigin);
    trackSprite_->SetSize({ cfg.barWidth, cfg.barHeight });
    trackSprite_->SetColor({ cfg.trackDark.x, cfg.trackDark.y, cfg.trackDark.z, cfg.trackDark.w * alpha_ });
    trackSprite_->Update();

    // 下層：頭部コアHP（シールド残存中は暗めの待機オレンジ、露出で鮮やかに発光）。
    const Vector4 coreColor = hasShield ? cfg.coreLockedOrange : BlendFlash(cfg.coreOrange, flashRatio * kGaugeFillFlashWeight, 1.0f);
    headTrailSprite_->SetPosition(barOrigin);
    headTrailSprite_->SetSize({ cfg.barWidth * displayedHeadTrail_, cfg.barHeight });
    headTrailSprite_->SetColor({ cfg.trailWhite.x, cfg.trailWhite.y, cfg.trailWhite.z, cfg.trailWhite.w * alpha_ });
    headTrailSprite_->Update();

    headFillSprite_->SetPosition(barOrigin);
    headFillSprite_->SetSize({ cfg.barWidth * headFraction, cfg.barHeight });
    headFillSprite_->SetColor({ coreColor.x, coreColor.y, coreColor.z, alpha_ });
    headFillSprite_->Update();

    // 上層：胴体シールドHP（シアンで覆い、削れると下のオレンジが覗く）。
    shieldTrailSprite_->SetPosition(barOrigin);
    shieldTrailSprite_->SetSize({ cfg.barWidth * displayedShieldTrail_, cfg.barHeight });
    shieldTrailSprite_->SetColor({ cfg.trailWhite.x, cfg.trailWhite.y, cfg.trailWhite.z, kShieldTrailAlpha * alpha_ });
    shieldTrailSprite_->Update();

    shieldFillSprite_->SetPosition(barOrigin);
    shieldFillSprite_->SetSize({ cfg.barWidth * shieldFraction, cfg.barHeight });
    shieldFillSprite_->SetColor(BlendFlash(cfg.shieldCyan, flashRatio * kGaugeFillFlashWeight, alpha_));
    shieldFillSprite_->Update();

    for (size_t i = 0; i < tickSprites_.size(); ++i) {
        const float ratio = static_cast<float>(i + 1) / static_cast<float>(kTickCount + 1);
        tickSprites_[i]->SetPosition({ barOrigin.x + cfg.barWidth * ratio, barOrigin.y });
        tickSprites_[i]->SetSize({ kTickWidth, cfg.barHeight });
        tickSprites_[i]->SetColor({ cfg.tickDark.x, cfg.tickDark.y, cfg.tickDark.z, cfg.tickDark.w * alpha_ });
        tickSprites_[i]->Update();
    }

    const char* name = boss->GetBossDisplayName();
    if (name != nullptr && cachedBossName_ != name) {
        cachedBossName_ = name;
        bossNameText_->SetText(cachedBossName_);
    }
    bossNameText_->SetPosition({ barOrigin.x, panelTop + kHeaderTextOffsetY });
    bossNameText_->SetColor({ cfg.nameWhite.x, cfg.nameWhite.y, cfg.nameWhite.z, alpha_ });
    bossNameText_->Update();

    const std::string& status = hasShield ? cfg.shieldStatusLabel : cfg.coreStatusLabel;
    if (cachedPhaseStatus_ != status) {
        cachedPhaseStatus_ = status;
        phaseStatusText_->SetText(cachedPhaseStatus_);
    }
    phaseStatusText_->SetPosition({ barOrigin.x + cfg.barWidth, panelTop + kHeaderTextOffsetY });
    phaseStatusText_->SetColor(BlendFlash(activeAccent, flashRatio * kAccentFlashWeight, alpha_));
    phaseStatusText_->Update();
}

void BossHpHud::DrawSprites() const
{
    if (alpha_ < kMinVisibleAlpha) { return; }
    panelBgSprite_->Draw();
    topBorderSprite_->Draw();
    bottomBorderSprite_->Draw();
    accentBarSprite_->Draw();
    trackSprite_->Draw();
    headTrailSprite_->Draw();
    headFillSprite_->Draw();
    shieldTrailSprite_->Draw();
    shieldFillSprite_->Draw();
    for (const auto& tick : tickSprites_) {
        tick->Draw();
    }
    gearBackdropSprite_->Draw();
    gearIconSprite_->Draw();
}

void BossHpHud::DrawText() const
{
    if (alpha_ < kMinVisibleAlpha) { return; }
    bossNameText_->Draw();
    phaseStatusText_->Draw();
}
