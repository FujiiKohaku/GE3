#include "App/Game/UI/BossHpHud.h"

#include "App/Game/Boss/Common/BaseBoss.h"
#include "App/Game/Config/UiConfigLoader.h"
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

// 内部閾値・装飾比率定数
constexpr float kMinVisibleAlpha = 0.01f;
constexpr float kShieldVisibleThreshold = 0.001f;
constexpr float kFillCompleteDamageThreshold = 0.99f;
constexpr float kDamageDeltaThreshold = 0.001f;
constexpr float kGearBackdropRotationRadians = std::numbers::pi_v<float> * 0.25f;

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
    const auto& cfg = UiConfigLoader::Get().bossHpHud;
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
    bossNameText_->SetFontSize(cfg.bossNameFontSize);
    bossNameText_->SetLetterSpacing(cfg.bossNameLetterSpacing);
    bossNameText_->SetOutlineWidth(cfg.hudTextOutlineWidth);
    bossNameText_->SetColor({ cfg.nameWhite.x, cfg.nameWhite.y, cfg.nameWhite.z, 0.0f });
    bossNameText_->SetText("FEAR WORM");
    bossNameText_->Update();

    phaseStatusText_ = std::make_unique<Text>();
    phaseStatusText_->Initialize(fontPath);
    phaseStatusText_->SetAnchorPoint({ 1.0f, 0.5f });
    phaseStatusText_->SetFontSize(cfg.phaseStatusFontSize);
    phaseStatusText_->SetLetterSpacing(cfg.phaseStatusLetterSpacing);
    phaseStatusText_->SetOutlineWidth(cfg.hudTextOutlineWidth);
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
    lastGearSpinRadians_ = 0.0f;
    wasHeadVulnerable_ = false;
    cachedBossName_ = "FEAR WORM";
    cachedPhaseStatus_ = cfg.shieldStatusLabel;
}

void BossHpHud::Update(const BaseBoss* boss, const Camera& camera, float deltaTimeSeconds)
{
    const auto& cfg = UiConfigLoader::Get().bossHpHud;
    const float dt = (std::max)(0.0f, deltaTimeSeconds);
    const bool shouldShow = boss != nullptr && boss->ShouldShowHpGauge();
    alpha_ = MathUtility::ApproachExp(alpha_, shouldShow ? 1.0f : 0.0f, cfg.fadeFollowRate, dt);
    if (!shouldShow && (alpha_ < kMinVisibleAlpha || !hasSmoothedPosition_)) {
        alpha_ = 0.0f;
        hasSmoothedPosition_ = false;
        return;
    }

    float headFraction = previousHeadFraction_;
    float shieldFraction = previousShieldFraction_;
    if (shouldShow) {
        const float fillProgress = Easing::Clamp01(boss->GetHpGaugeFillProgress());
        headFraction = Easing::Clamp01(boss->GetHeadHpFraction()) * fillProgress;
        shieldFraction = Easing::Clamp01(boss->GetBodyHpFraction()) * fillProgress;
        const bool isHeadVulnerable = boss->IsHeadHpVulnerable();

        // ダメージ検知で歯車・ゲージを同時に白フラッシュさせる。
        if (fillProgress >= kFillCompleteDamageThreshold &&
            (headFraction < previousHeadFraction_ - kDamageDeltaThreshold || shieldFraction < previousShieldFraction_ - kDamageDeltaThreshold)) {
            damageFlashSeconds_ = cfg.damageFlashDurationSeconds;
        }
        previousHeadFraction_ = headFraction;
        previousShieldFraction_ = shieldFraction;

        // 胴体全壊→頭部露出の瞬間に歯車を強く回転させる。
        if (isHeadVulnerable && !wasHeadVulnerable_) {
            phaseBreakSpinBoost_ = 1.0f;
            damageFlashSeconds_ = cfg.damageFlashDurationSeconds;
        }
        wasHeadVulnerable_ = isHeadVulnerable;
        lastGearSpinRadians_ = boss->GetHpGearSpinRadians();
    }

    const bool hasShield = shieldFraction > kShieldVisibleThreshold;
    damageFlashSeconds_ = (std::max)(0.0f, damageFlashSeconds_ - dt);
    phaseBreakSpinBoost_ = (std::max)(0.0f, phaseBreakSpinBoost_ - dt * cfg.phaseBreakSpinDecayPerSec);
    extraSpinRadians_ += (cfg.gearBaseSpinRadPerSec + cfg.gearBreakSpinBoostRadPerSec * phaseBreakSpinBoost_) * dt;

    // 残像バーの追従。
    if (headFraction >= displayedHeadTrail_) {
        displayedHeadTrail_ = headFraction;
    } else {
        displayedHeadTrail_ = MathUtility::ApproachExp(displayedHeadTrail_, headFraction, cfg.trailFollowRate, dt);
    }
    if (shieldFraction >= displayedShieldTrail_) {
        displayedShieldTrail_ = shieldFraction;
    } else {
        displayedShieldTrail_ = MathUtility::ApproachExp(displayedShieldTrail_, shieldFraction, cfg.trailFollowRate, dt);
    }

    if (shouldShow) {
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
            smoothedPosition_.x = MathUtility::ApproachExp(smoothedPosition_.x, targetPosition.x, cfg.positionFollowRate, dt);
            smoothedPosition_.y = MathUtility::ApproachExp(smoothedPosition_.y, targetPosition.y, cfg.positionFollowRate, dt);
        }
    }

    const float flashRatio = cfg.damageFlashDurationSeconds > 0.0f
        ? (damageFlashSeconds_ / cfg.damageFlashDurationSeconds)
        : 0.0f;
    const Vector4 activeAccent = hasShield ? cfg.shieldCyan : cfg.coreOrange;
    const Vector4 gearColor = BlendFlash(activeAccent, flashRatio * cfg.gearFlashWeight, alpha_);

    const float panelLeft = smoothedPosition_.x - cfg.panelWidth * 0.5f;
    const float panelTop = smoothedPosition_.y - cfg.panelHeight * 0.5f;
    const Vector2 gearCenter { panelLeft + cfg.gearCenterOffsetX, panelTop + cfg.panelHeight * 0.5f };

    panelBgSprite_->SetPosition({ panelLeft, panelTop });
    panelBgSprite_->SetSize({ cfg.panelWidth, cfg.panelHeight });
    panelBgSprite_->SetColor({ cfg.panelDark.x, cfg.panelDark.y, cfg.panelDark.z, cfg.panelDark.w * alpha_ });
    panelBgSprite_->Update();

    topBorderSprite_->SetPosition({ panelLeft, panelTop });
    topBorderSprite_->SetSize({ cfg.panelWidth, cfg.borderThickness });
    topBorderSprite_->SetColor({ cfg.borderWhite.x, cfg.borderWhite.y, cfg.borderWhite.z, cfg.borderWhite.w * alpha_ });
    topBorderSprite_->Update();

    bottomBorderSprite_->SetPosition({ panelLeft, panelTop + cfg.panelHeight - cfg.borderThickness });
    bottomBorderSprite_->SetSize({ cfg.panelWidth, cfg.borderThickness });
    bottomBorderSprite_->SetColor({ activeAccent.x, activeAccent.y, activeAccent.z, cfg.bottomBorderAlpha * alpha_ });
    bottomBorderSprite_->Update();

    accentBarSprite_->SetPosition({ panelLeft + cfg.panelWidth - cfg.accentBarWidth, panelTop });
    accentBarSprite_->SetSize({ cfg.accentBarWidth, cfg.accentBarHeight });
    accentBarSprite_->SetColor(BlendFlash(activeAccent, flashRatio * cfg.accentFlashWeight, alpha_));
    accentBarSprite_->Update();

    gearBackdropSprite_->SetPosition(gearCenter);
    gearBackdropSprite_->SetSize({ cfg.gearBackdropSize, cfg.gearBackdropSize });
    gearBackdropSprite_->SetRotation(kGearBackdropRotationRadians);
    gearBackdropSprite_->SetColor({ cfg.panelDark.x, cfg.panelDark.y, cfg.panelDark.z, cfg.gearBackdropAlpha * alpha_ });
    gearBackdropSprite_->Update();

    const float gearScaleBoost = 1.0f + cfg.gearFlashScaleBoost * flashRatio + cfg.gearBreakScaleBoost * phaseBreakSpinBoost_;
    gearIconSprite_->SetPosition(gearCenter);
    gearIconSprite_->SetSize({ cfg.gearSize * gearScaleBoost, cfg.gearSize * gearScaleBoost });
    gearIconSprite_->SetRotation(lastGearSpinRadians_ + extraSpinRadians_);
    gearIconSprite_->SetColor(gearColor);
    gearIconSprite_->Update();

    const Vector2 barOrigin { panelLeft + cfg.barOffsetX, panelTop + cfg.barOffsetY };
    trackSprite_->SetPosition(barOrigin);
    trackSprite_->SetSize({ cfg.barWidth, cfg.barHeight });
    trackSprite_->SetColor({ cfg.trackDark.x, cfg.trackDark.y, cfg.trackDark.z, cfg.trackDark.w * alpha_ });
    trackSprite_->Update();

    // 下層：頭部コアHP（シールド残存中は暗めの待機オレンジ、露出で鮮やかに発光）。
    const Vector4 coreColor = hasShield ? cfg.coreLockedOrange : BlendFlash(cfg.coreOrange, flashRatio * cfg.gaugeFillFlashWeight, 1.0f);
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
    shieldTrailSprite_->SetColor({ cfg.trailWhite.x, cfg.trailWhite.y, cfg.trailWhite.z, cfg.shieldTrailAlpha * alpha_ });
    shieldTrailSprite_->Update();

    shieldFillSprite_->SetPosition(barOrigin);
    shieldFillSprite_->SetSize({ cfg.barWidth * shieldFraction, cfg.barHeight });
    shieldFillSprite_->SetColor(BlendFlash(cfg.shieldCyan, flashRatio * cfg.gaugeFillFlashWeight, alpha_));
    shieldFillSprite_->Update();

    for (size_t i = 0; i < tickSprites_.size(); ++i) {
        const float ratio = static_cast<float>(i + 1) / static_cast<float>(kTickCount + 1);
        tickSprites_[i]->SetPosition({ barOrigin.x + cfg.barWidth * ratio, barOrigin.y });
        tickSprites_[i]->SetSize({ cfg.tickWidth, cfg.barHeight });
        tickSprites_[i]->SetColor({ cfg.tickDark.x, cfg.tickDark.y, cfg.tickDark.z, cfg.tickDark.w * alpha_ });
        tickSprites_[i]->Update();
    }

    if (shouldShow) {
        const char* name = boss->GetBossDisplayName();
        if (name != nullptr && cachedBossName_ != name) {
            cachedBossName_ = name;
            bossNameText_->SetText(cachedBossName_);
        }
    }
    bossNameText_->SetPosition({ barOrigin.x, panelTop + cfg.headerTextOffsetY });
    bossNameText_->SetColor({ cfg.nameWhite.x, cfg.nameWhite.y, cfg.nameWhite.z, alpha_ });
    bossNameText_->Update();

    const std::string& status = hasShield ? cfg.shieldStatusLabel : cfg.coreStatusLabel;
    if (cachedPhaseStatus_ != status) {
        cachedPhaseStatus_ = status;
        phaseStatusText_->SetText(cachedPhaseStatus_);
    }
    phaseStatusText_->SetPosition({ barOrigin.x + cfg.barWidth, panelTop + cfg.headerTextOffsetY });
    phaseStatusText_->SetColor(BlendFlash(activeAccent, flashRatio * cfg.accentFlashWeight, alpha_));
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
