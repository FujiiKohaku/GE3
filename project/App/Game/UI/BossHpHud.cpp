#include "App/Game/UI/BossHpHud.h"

#include "App/Game/Boss/Common/BaseBoss.h"
#include "App/Game/Config/UiSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/math/MatrixMath.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr const char* kWhiteTexturePath = "resources/Textures/white.png";
constexpr const char* kGearTexturePath = "resources/Textures/UI/HudBossGearIcon.png";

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
    const float f = std::clamp(flashAmount, 0.0f, 1.0f);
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
    bossNameText_->SetFontSize(12.5f);
    bossNameText_->SetLetterSpacing(0.8f);
    bossNameText_->SetOutlineWidth(0.8f);
    bossNameText_->SetColor({ cfg.nameWhite.x, cfg.nameWhite.y, cfg.nameWhite.z, 0.0f });
    bossNameText_->SetText("FEAR WORM");
    bossNameText_->Update();

    phaseStatusText_ = std::make_unique<Text>();
    phaseStatusText_->Initialize(fontPath);
    phaseStatusText_->SetAnchorPoint({ 1.0f, 0.5f });
    phaseStatusText_->SetFontSize(11.5f);
    phaseStatusText_->SetLetterSpacing(0.6f);
    phaseStatusText_->SetOutlineWidth(0.8f);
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
    const float fadeFollow = 1.0f - std::exp(-12.0f * dt);
    alpha_ += ((shouldShow ? 1.0f : 0.0f) - alpha_) * fadeFollow;
    if (!shouldShow) {
        if (alpha_ < 0.01f) {
            alpha_ = 0.0f;
            hasSmoothedPosition_ = false;
        }
        return;
    }

    const float fillProgress = std::clamp(boss->GetHpGaugeFillProgress(), 0.0f, 1.0f);
    const float headFraction = std::clamp(boss->GetHeadHpFraction(), 0.0f, 1.0f) * fillProgress;
    const float shieldFraction = std::clamp(boss->GetBodyHpFraction(), 0.0f, 1.0f) * fillProgress;
    const bool isHeadVulnerable = boss->IsHeadHpVulnerable();
    const bool hasShield = shieldFraction > 0.001f;

    // ダメージ検知で歯車・ゲージを同時に白フラッシュさせる。
    if (fillProgress >= 0.99f &&
        (headFraction < previousHeadFraction_ - 0.001f || shieldFraction < previousShieldFraction_ - 0.001f)) {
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
    phaseBreakSpinBoost_ = (std::max)(0.0f, phaseBreakSpinBoost_ - dt * 1.8f);
    extraSpinRadians_ += (0.55f + 5.5f * phaseBreakSpinBoost_) * dt;

    // 残像バーの追従。
    const float trailFollow = 1.0f - std::exp(-5.5f * dt);
    if (headFraction >= displayedHeadTrail_) {
        displayedHeadTrail_ = headFraction;
    } else {
        displayedHeadTrail_ += (headFraction - displayedHeadTrail_) * trailFollow;
    }
    if (shieldFraction >= displayedShieldTrail_) {
        displayedShieldTrail_ = shieldFraction;
    } else {
        displayedShieldTrail_ += (shieldFraction - displayedShieldTrail_) * trailFollow;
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
        const float posFollow = 1.0f - std::exp(-18.0f * dt);
        smoothedPosition_.x += (targetPosition.x - smoothedPosition_.x) * posFollow;
        smoothedPosition_.y += (targetPosition.y - smoothedPosition_.y) * posFollow;
    }

    const float flashRatio = damageFlashSeconds_ / cfg.damageFlashDurationSeconds;
    const Vector4 activeAccent = hasShield ? cfg.shieldCyan : cfg.coreOrange;
    const Vector4 gearColor = BlendFlash(activeAccent, flashRatio * 0.9f, alpha_);

    const float panelLeft = smoothedPosition_.x - cfg.panelWidth * 0.5f;
    const float panelTop = smoothedPosition_.y - cfg.panelHeight * 0.5f;
    const Vector2 gearCenter { panelLeft + 10.0f, panelTop + cfg.panelHeight * 0.5f };

    panelBgSprite_->SetPosition({ panelLeft, panelTop });
    panelBgSprite_->SetSize({ cfg.panelWidth, cfg.panelHeight });
    panelBgSprite_->SetColor({ cfg.panelDark.x, cfg.panelDark.y, cfg.panelDark.z, cfg.panelDark.w * alpha_ });
    panelBgSprite_->Update();

    topBorderSprite_->SetPosition({ panelLeft, panelTop });
    topBorderSprite_->SetSize({ cfg.panelWidth, 1.5f });
    topBorderSprite_->SetColor({ cfg.borderWhite.x, cfg.borderWhite.y, cfg.borderWhite.z, cfg.borderWhite.w * alpha_ });
    topBorderSprite_->Update();

    bottomBorderSprite_->SetPosition({ panelLeft, panelTop + cfg.panelHeight - 1.5f });
    bottomBorderSprite_->SetSize({ cfg.panelWidth, 1.5f });
    bottomBorderSprite_->SetColor({ activeAccent.x, activeAccent.y, activeAccent.z, 0.80f * alpha_ });
    bottomBorderSprite_->Update();

    accentBarSprite_->SetPosition({ panelLeft + cfg.panelWidth - 34.0f, panelTop });
    accentBarSprite_->SetSize({ 34.0f, 3.0f });
    accentBarSprite_->SetColor(BlendFlash(activeAccent, flashRatio * 0.6f, alpha_));
    accentBarSprite_->Update();

    gearBackdropSprite_->SetPosition(gearCenter);
    gearBackdropSprite_->SetSize({ cfg.gearBackdropSize, cfg.gearBackdropSize });
    gearBackdropSprite_->SetRotation(0.785398f);
    gearBackdropSprite_->SetColor({ cfg.panelDark.x, cfg.panelDark.y, cfg.panelDark.z, 0.96f * alpha_ });
    gearBackdropSprite_->Update();

    const float gearScaleBoost = 1.0f + 0.14f * flashRatio + 0.18f * phaseBreakSpinBoost_;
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
    const Vector4 coreColor = hasShield ? cfg.coreLockedOrange : BlendFlash(cfg.coreOrange, flashRatio * 0.85f, 1.0f);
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
    shieldTrailSprite_->SetColor({ cfg.trailWhite.x, cfg.trailWhite.y, cfg.trailWhite.z, 0.90f * alpha_ });
    shieldTrailSprite_->Update();

    shieldFillSprite_->SetPosition(barOrigin);
    shieldFillSprite_->SetSize({ cfg.barWidth * shieldFraction, cfg.barHeight });
    shieldFillSprite_->SetColor(BlendFlash(cfg.shieldCyan, flashRatio * 0.85f, alpha_));
    shieldFillSprite_->Update();

    for (size_t i = 0; i < tickSprites_.size(); ++i) {
        const float ratio = static_cast<float>(i + 1) / static_cast<float>(kTickCount + 1);
        tickSprites_[i]->SetPosition({ barOrigin.x + cfg.barWidth * ratio, barOrigin.y });
        tickSprites_[i]->SetSize({ 1.5f, cfg.barHeight });
        tickSprites_[i]->SetColor({ cfg.tickDark.x, cfg.tickDark.y, cfg.tickDark.z, cfg.tickDark.w * alpha_ });
        tickSprites_[i]->Update();
    }

    const char* name = boss->GetBossDisplayName();
    if (name != nullptr && cachedBossName_ != name) {
        cachedBossName_ = name;
        bossNameText_->SetText(cachedBossName_);
    }
    bossNameText_->SetPosition({ barOrigin.x, panelTop + 11.5f });
    bossNameText_->SetColor({ cfg.nameWhite.x, cfg.nameWhite.y, cfg.nameWhite.z, alpha_ });
    bossNameText_->Update();

    const std::string& status = hasShield ? cfg.shieldStatusLabel : cfg.coreStatusLabel;
    if (cachedPhaseStatus_ != status) {
        cachedPhaseStatus_ = status;
        phaseStatusText_->SetText(cachedPhaseStatus_);
    }
    phaseStatusText_->SetPosition({ barOrigin.x + cfg.barWidth, panelTop + 11.5f });
    phaseStatusText_->SetColor(BlendFlash(activeAccent, flashRatio * 0.6f, alpha_));
    phaseStatusText_->Update();
}

void BossHpHud::DrawSprites() const
{
    if (alpha_ < 0.01f) { return; }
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
    if (alpha_ < 0.01f) { return; }
    bossNameText_->Draw();
    phaseStatusText_->Draw();
}
