#include "App/Game/UI/BossHpHud.h"

#include "App/Game/Boss/Common/BaseBoss.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/math/MatrixMath.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr const char* kWhiteTexturePath = "resources/Textures/white.png";
constexpr const char* kGearTexturePath = "resources/Textures/UI/HudBossGearIcon.png";

// 3D歯車リング（FearWormEnemy.cpp）の発光色に合わせた同期カラー。
constexpr Vector4 kShieldCyan { 0.08f, 0.85f, 1.00f, 1.0f };
constexpr Vector4 kCoreOrange { 1.00f, 0.56f, 0.08f, 1.0f };
constexpr Vector4 kCoreLockedOrange { 0.42f, 0.24f, 0.09f, 1.0f };
constexpr Vector4 kPanelDark { 0.018f, 0.036f, 0.068f, 0.88f };
constexpr Vector4 kTrackDark { 0.055f, 0.075f, 0.105f, 0.96f };
constexpr Vector4 kTickDark { 0.015f, 0.028f, 0.050f, 0.90f };
constexpr Vector4 kBorderWhite { 0.92f, 0.96f, 1.00f, 0.65f };
constexpr Vector4 kNameWhite { 0.96f, 0.98f, 1.00f, 1.0f };
constexpr Vector4 kTrailWhite { 0.98f, 0.99f, 1.00f, 0.92f };

constexpr float kPanelWidth = 236.0f;
constexpr float kPanelHeight = 42.0f;
constexpr float kBarWidth = 194.0f;
constexpr float kBarHeight = 10.0f;
constexpr float kBarOffsetX = 32.0f;
constexpr float kBarOffsetY = 23.0f;
constexpr float kGearSize = 38.0f;
constexpr float kGearBackdropSize = 34.0f;
constexpr float kDamageFlashDurationSeconds = 0.22f;
constexpr float kClampMarginX = 165.0f;
constexpr float kClampTopY = 54.0f;
constexpr float kClampBottomMargin = 110.0f;
constexpr float kScreenOffsetY = -36.0f;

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
    bossNameText_->SetColor({ kNameWhite.x, kNameWhite.y, kNameWhite.z, 0.0f });
    bossNameText_->SetText("FEAR WORM");
    bossNameText_->Update();

    phaseStatusText_ = std::make_unique<Text>();
    phaseStatusText_->Initialize(fontPath);
    phaseStatusText_->SetAnchorPoint({ 1.0f, 0.5f });
    phaseStatusText_->SetFontSize(11.5f);
    phaseStatusText_->SetLetterSpacing(0.6f);
    phaseStatusText_->SetOutlineWidth(0.8f);
    phaseStatusText_->SetColor({ kShieldCyan.x, kShieldCyan.y, kShieldCyan.z, 0.0f });
    phaseStatusText_->SetText("SHIELD");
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
    cachedPhaseStatus_ = "SHIELD";
}

void BossHpHud::Update(const BaseBoss* boss, const Camera& camera, float deltaTimeSeconds)
{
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
        damageFlashSeconds_ = kDamageFlashDurationSeconds;
    }
    previousHeadFraction_ = headFraction;
    previousShieldFraction_ = shieldFraction;
    damageFlashSeconds_ = (std::max)(0.0f, damageFlashSeconds_ - dt);

    // 胴体全壊→頭部露出の瞬間に歯車を強く回転させる。
    if (isHeadVulnerable && !wasHeadVulnerable_) {
        phaseBreakSpinBoost_ = 1.0f;
        damageFlashSeconds_ = kDamageFlashDurationSeconds;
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
    Vector2 targetPosition { screenWidth * 0.5f, kClampTopY };
    if (std::isfinite(viewPosition.z) && viewPosition.z > camera.GetNearClip()) {
        const Vector2 projected = WinApp::GetInstance()->ClientToUi(camera.WorldToScreen(anchorWorld));
        if (std::isfinite(projected.x) && std::isfinite(projected.y)) {
            targetPosition.x = std::clamp(projected.x, kClampMarginX, screenWidth - kClampMarginX);
            targetPosition.y = std::clamp(projected.y + kScreenOffsetY, kClampTopY, screenHeight - kClampBottomMargin);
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

    const float flashRatio = damageFlashSeconds_ / kDamageFlashDurationSeconds;
    const Vector4 activeAccent = hasShield ? kShieldCyan : kCoreOrange;
    const Vector4 gearColor = BlendFlash(activeAccent, flashRatio * 0.9f, alpha_);

    const float panelLeft = smoothedPosition_.x - kPanelWidth * 0.5f;
    const float panelTop = smoothedPosition_.y - kPanelHeight * 0.5f;
    const Vector2 gearCenter { panelLeft + 10.0f, panelTop + kPanelHeight * 0.5f };

    panelBgSprite_->SetPosition({ panelLeft, panelTop });
    panelBgSprite_->SetSize({ kPanelWidth, kPanelHeight });
    panelBgSprite_->SetColor({ kPanelDark.x, kPanelDark.y, kPanelDark.z, kPanelDark.w * alpha_ });
    panelBgSprite_->Update();

    topBorderSprite_->SetPosition({ panelLeft, panelTop });
    topBorderSprite_->SetSize({ kPanelWidth, 1.5f });
    topBorderSprite_->SetColor({ kBorderWhite.x, kBorderWhite.y, kBorderWhite.z, kBorderWhite.w * alpha_ });
    topBorderSprite_->Update();

    bottomBorderSprite_->SetPosition({ panelLeft, panelTop + kPanelHeight - 1.5f });
    bottomBorderSprite_->SetSize({ kPanelWidth, 1.5f });
    bottomBorderSprite_->SetColor({ activeAccent.x, activeAccent.y, activeAccent.z, 0.80f * alpha_ });
    bottomBorderSprite_->Update();

    accentBarSprite_->SetPosition({ panelLeft + kPanelWidth - 34.0f, panelTop });
    accentBarSprite_->SetSize({ 34.0f, 3.0f });
    accentBarSprite_->SetColor(BlendFlash(activeAccent, flashRatio * 0.6f, alpha_));
    accentBarSprite_->Update();

    gearBackdropSprite_->SetPosition(gearCenter);
    gearBackdropSprite_->SetSize({ kGearBackdropSize, kGearBackdropSize });
    gearBackdropSprite_->SetRotation(0.785398f);
    gearBackdropSprite_->SetColor({ kPanelDark.x, kPanelDark.y, kPanelDark.z, 0.96f * alpha_ });
    gearBackdropSprite_->Update();

    const float gearScaleBoost = 1.0f + 0.14f * flashRatio + 0.18f * phaseBreakSpinBoost_;
    gearIconSprite_->SetPosition(gearCenter);
    gearIconSprite_->SetSize({ kGearSize * gearScaleBoost, kGearSize * gearScaleBoost });
    gearIconSprite_->SetRotation(boss->GetHpGearSpinRadians() + extraSpinRadians_);
    gearIconSprite_->SetColor(gearColor);
    gearIconSprite_->Update();

    const Vector2 barOrigin { panelLeft + kBarOffsetX, panelTop + kBarOffsetY };
    trackSprite_->SetPosition(barOrigin);
    trackSprite_->SetSize({ kBarWidth, kBarHeight });
    trackSprite_->SetColor({ kTrackDark.x, kTrackDark.y, kTrackDark.z, kTrackDark.w * alpha_ });
    trackSprite_->Update();

    // 下層：頭部コアHP（シールド残存中は暗めの待機オレンジ、露出で鮮やかに発光）。
    const Vector4 coreColor = hasShield ? kCoreLockedOrange : BlendFlash(kCoreOrange, flashRatio * 0.85f, 1.0f);
    headTrailSprite_->SetPosition(barOrigin);
    headTrailSprite_->SetSize({ kBarWidth * displayedHeadTrail_, kBarHeight });
    headTrailSprite_->SetColor({ kTrailWhite.x, kTrailWhite.y, kTrailWhite.z, kTrailWhite.w * alpha_ });
    headTrailSprite_->Update();

    headFillSprite_->SetPosition(barOrigin);
    headFillSprite_->SetSize({ kBarWidth * headFraction, kBarHeight });
    headFillSprite_->SetColor({ coreColor.x, coreColor.y, coreColor.z, alpha_ });
    headFillSprite_->Update();

    // 上層：胴体シールドHP（シアンで覆い、削れると下のオレンジが覗く）。
    shieldTrailSprite_->SetPosition(barOrigin);
    shieldTrailSprite_->SetSize({ kBarWidth * displayedShieldTrail_, kBarHeight });
    shieldTrailSprite_->SetColor({ kTrailWhite.x, kTrailWhite.y, kTrailWhite.z, 0.90f * alpha_ });
    shieldTrailSprite_->Update();

    shieldFillSprite_->SetPosition(barOrigin);
    shieldFillSprite_->SetSize({ kBarWidth * shieldFraction, kBarHeight });
    shieldFillSprite_->SetColor(BlendFlash(kShieldCyan, flashRatio * 0.85f, alpha_));
    shieldFillSprite_->Update();

    for (size_t i = 0; i < tickSprites_.size(); ++i) {
        const float ratio = static_cast<float>(i + 1) / static_cast<float>(kTickCount + 1);
        tickSprites_[i]->SetPosition({ barOrigin.x + kBarWidth * ratio, barOrigin.y });
        tickSprites_[i]->SetSize({ 1.5f, kBarHeight });
        tickSprites_[i]->SetColor({ kTickDark.x, kTickDark.y, kTickDark.z, kTickDark.w * alpha_ });
        tickSprites_[i]->Update();
    }

    const char* name = boss->GetBossDisplayName();
    if (name != nullptr && cachedBossName_ != name) {
        cachedBossName_ = name;
        bossNameText_->SetText(cachedBossName_);
    }
    bossNameText_->SetPosition({ barOrigin.x, panelTop + 11.5f });
    bossNameText_->SetColor({ kNameWhite.x, kNameWhite.y, kNameWhite.z, alpha_ });
    bossNameText_->Update();

    const char* status = hasShield ? "SHIELD" : "CORE";
    if (cachedPhaseStatus_ != status) {
        cachedPhaseStatus_ = status;
        phaseStatusText_->SetText(cachedPhaseStatus_);
    }
    phaseStatusText_->SetPosition({ barOrigin.x + kBarWidth, panelTop + 11.5f });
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
