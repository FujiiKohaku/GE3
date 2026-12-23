#include "PlayerHud.h"
#include "App/Game/Player/Player.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "App/Game/UI/HudFrame.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/WinApp/WinApp.h"
#include "Engine/math/Easing.h"
#include "Engine/math/MatrixMath.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>

namespace {
constexpr Vector2 kCenteredAnchor { 0.5f, 0.5f };
constexpr float kAssaultReticleMode = 0.0f;
constexpr float kHomingReticleMode = 1.0f;
constexpr float kLockMarkerReticleMode = 2.0f;
constexpr int kAssaultWeaponIconIndex = 0;
constexpr int kHomingWeaponIconIndex = 2;
constexpr float kInitializeAimSpritePositionX = 2.0f;
constexpr float kInitializeAimSpritePositionY = 2.0f;
constexpr float kWeaponLabelLetterSpacing = 1.2f;
constexpr Vector4 kWeaponNameColor { 0.97f, 0.99f, 1.0f, 1.0f };
constexpr float kHalfPi = std::numbers::pi_v<float> * 0.5f;

constexpr float kQteHitPopScaleGain = 0.42f;
constexpr float kQteHitPopExponent = 2.0f;
constexpr float kQteHighlightPopScaleGain = 0.18f;
constexpr float kQteShakeStartRatio = 0.62f;
constexpr float kQteShakeRangeRatio = 0.38f;
constexpr float kQteShakeFrequencyX = 68.0f;
constexpr float kQteShakeAmplitudeX = 8.0f;
constexpr float kQteShakeFrequencyY = 54.0f;
constexpr float kQteShakeAmplitudeY = 4.0f;
constexpr float kShieldHighlightLerpFactor = 0.45f;

struct HitMarkerVisual {
    float startRadius;
    float endRadius;
    float tickLength;
    float tickThickness;
    Vector3 color;
};

constexpr float kMinHitMarkerDurationSeconds = 0.001f;
constexpr float kNormalHitMarkerDurationSeconds = 0.14f;
constexpr float kKillHitMarkerDurationSeconds = 0.24f;
constexpr HitMarkerVisual kNormalHitMarkerVisual { 12.0f, 21.0f, 11.0f, 2.6f, { 1.0f, 1.0f, 1.0f } };
constexpr HitMarkerVisual kKillHitMarkerVisual { 14.0f, 28.0f, 15.0f, 3.2f, { 1.0f, 0.24f, 0.20f } };
constexpr HitMarkerVisual kGuardedHitMarkerVisual { 11.0f, 15.0f, 8.5f, 2.2f, { 0.52f, 0.58f, 0.64f } };
constexpr float kHitMarkerOutlinePadding = 2.4f;
constexpr Vector3 kHitMarkerOutlineColorRgb { 0.02f, 0.03f, 0.05f };
constexpr float kHitMarkerOutlineAlphaScale = 0.85f;

void FitWeaponNameSingleLine(Text& text)
{
    const auto& hud = GetPlayerSettingsConfig().hud;
    text.SetMaxWidth(0.0f);
    text.SetFontSize(hud.weaponNameFontSize);
    text.Update();
    const float measuredWidth = text.Measure().x;
    if (measuredWidth > hud.weaponNameSingleLineMaxWidth && measuredWidth > 1.0f) {
        const float fittedSize = (std::max)(hud.weaponNameMinFontSize,
            hud.weaponNameFontSize * (hud.weaponNameSingleLineMaxWidth / measuredWidth));
        text.SetFontSize(fittedSize);
        text.Update();
    }
}

// プレイヤーへのUIを投影する。
std::optional<Vector2> ProjectPlayerToUi(const Player& player, const Camera& camera)
{
    const Vector3 playerPosition = player.GetTranslate();
    const Vector3 viewPosition = MatrixMath::Transform(playerPosition, camera.GetViewMatrix());
    if (viewPosition.z <= camera.GetNearClip() || viewPosition.z >= camera.GetFarClip()) {
        return std::nullopt;
    }
    return WinApp::GetInstance()->ClientToUi(camera.WorldToScreen(playerPosition));
}

// プレイヤーゲージを作成する。
std::unique_ptr<Sprite> CreatePlayerGauge(float rotation, const Vector4& color, const char* pixelShader)
{
    auto gauge = std::make_unique<Sprite>();
    gauge->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    gauge->SetShaderPaths(
        "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl",
        pixelShader);
    gauge->SetSize(GetPlayerSettingsConfig().hud.playerGaugeSizeUi);
    gauge->SetAnchorPoint(kCenteredAnchor);
    gauge->SetRotation(rotation);
    gauge->SetColor(color);
    gauge->SetEffectThreshold(1.0f);
    gauge->Update();
    return gauge;
}
}

// レティクルを初期化する。
void PlayerHud::InitializeReticles()
{
    aimSprite_ = std::make_unique<Sprite>();
    previousMissileReloadRatio_ = 1.0f;
    wasHomingReloadSelected_ = false;
    missileReadyFlashRemainingSeconds_ = 0.0f;
    aimSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/aim.png");
    aimSprite_->SetShaderPaths(
        "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl",
        "resources/Shaders/2D/Sprite/WeaponReticle/Sprite.PS.hlsl");
    aimSprite_->SetSize(GetPlayerSettingsConfig().aim.reticleSizeUi);
    aimSprite_->SetAnchorPoint(kCenteredAnchor);
    aimSprite_->SetPosition({ WinApp::GetInstance()->kClientWidth / kInitializeAimSpritePositionX, WinApp::GetInstance()->kClientHeight / kInitializeAimSpritePositionY });
    aimSprite_->Update();
    // 遠方の武器照準とは別に、近距離の射線を四隅の枠で表示する。
    nearAimSprite_ = std::make_unique<Sprite>();
    nearAimSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/aim.png");
    nearAimSprite_->SetShaderPaths(
        "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl",
        "resources/Shaders/2D/Sprite/NearReticle/Sprite.PS.hlsl");
    const auto& hud = GetPlayerSettingsConfig().hud;
    nearAimSprite_->SetSize(hud.nearReticleSizeUi);
    nearAimSprite_->SetAnchorPoint(kCenteredAnchor);
    nearAimSprite_->Update();
    isNearAimVisible_ = false;
    overheatGaugeSprite_ = std::make_unique<Sprite>();
    wasReticleOverheated_ = false;
    overheatReadyFlashRemainingSeconds_ = 0.0f;
    overheatGaugeSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/aim.png");
    overheatGaugeSprite_->SetShaderPaths(
        "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl",
        "resources/Shaders/2D/Sprite/Overheat/Sprite.PS.hlsl");
    overheatGaugeSprite_->SetSize(hud.overheatGaugeSizeUi);
    overheatGaugeSprite_->SetAnchorPoint(kCenteredAnchor);
    overheatGaugeSprite_->SetEffectThreshold(0.0f);
    overheatGaugeSprite_->SetEffectStrength(0.0f);
    overheatGaugeSprite_->SetPosition(aimSprite_->GetPosition());
    overheatGaugeSprite_->Update();

    const size_t maxLockCount = GetPlayerSettingsConfig().weapons.homing.maxLockCount;
    homingLockSprites_.clear();
    homingLockSprites_.reserve(maxLockCount);
    for (size_t index = 0; index < maxLockCount; ++index) {
        auto marker = std::make_unique<Sprite>();
        marker->Initialize(SpriteManager::GetInstance(), "resources/Textures/aim.png");
        marker->SetShaderPaths(
            "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl",
            "resources/Shaders/2D/Sprite/WeaponReticle/Sprite.PS.hlsl");
        marker->SetEffectStrength(kLockMarkerReticleMode);
        marker->SetSize(hud.lockMarkerSizeUi);
        marker->SetAnchorPoint(kCenteredAnchor);
        marker->SetColor(hud.lockMarkerColor);
        marker->Update();
        homingLockSprites_.push_back(std::move(marker));
    }

    for (size_t i = 0; i < hitMarkerSprites_.size(); ++i) {
        auto& outline = hitMarkerOutlineSprites_[i];
        outline = std::make_unique<Sprite>();
        outline->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
        outline->SetAnchorPoint(kCenteredAnchor);
        outline->SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });
        outline->Update();

        auto& tick = hitMarkerSprites_[i];
        tick = std::make_unique<Sprite>();
        tick->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
        tick->SetAnchorPoint(kCenteredAnchor);
        tick->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
        tick->Update();
    }
    hitMarkerRemainingSeconds_ = 0.0f;
}

// 武器パネルを初期化する。
void PlayerHud::InitializeWeaponPanel(const char* defaultFont, const char* weaponFont)
{
    const auto& hud = GetPlayerSettingsConfig().hud;
    // 画面左下に表示する現在武器HUD（羽＋六角エンブレム＋斜めシアンタブ）
    weaponHudFrameSprites_.clear();
    weaponHudBgSprite_ = std::make_unique<Sprite>();
    weaponHudBgSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/HudWeaponFrame.png");
    weaponHudBgSprite_->SetSize(hud.weaponHudBackgroundSizeUi);
    weaponHudBgSprite_->SetAnchorPoint({ 0.0f, 1.0f });
    weaponHudBgSprite_->SetPosition({ hud.weaponHudFramePositionUi.x,
        WinApp::GetInstance()->kClientHeight - hud.weaponHudFramePositionUi.y });
    weaponHudBgSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    weaponHudBgSprite_->Update();

    weaponHudLabelText_ = std::make_unique<Text>();
    weaponHudLabelText_->Initialize(defaultFont);
    weaponHudLabelText_->SetAnchorPoint({ 0.0f, 0.5f });
    weaponHudLabelText_->SetText("WEAPON");
    weaponHudLabelText_->SetPosition({ hud.weaponHudLabelTextOffset.x,
        WinApp::GetInstance()->kClientHeight - hud.weaponHudLabelTextOffset.y });
    weaponHudLabelText_->SetFontSize(hud.weaponLabelFontSize);
    weaponHudLabelText_->SetLetterSpacing(kWeaponLabelLetterSpacing);
    weaponHudLabelText_->SetColor(hud.weaponLabelDarkColor);
    weaponHudLabelText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, 0.0f });
    weaponHudLabelText_->Update();

    weaponHudNameText_ = std::make_unique<Text>();
    weaponHudNameText_->Initialize(weaponFont);
    weaponHudNameText_->SetAnchorPoint({ 0.0f, 0.5f });
    weaponHudNameText_->SetText("アサルト");
    weaponHudNameText_->SetPosition({ hud.weaponHudNameTextOffset.x,
        WinApp::GetInstance()->kClientHeight - hud.weaponHudNameTextOffset.y });
    weaponHudNameText_->SetColor(kWeaponNameColor);
    weaponHudNameText_->SetOutlineWidth(hud.weaponNameOutlineWidth);
    FitWeaponNameSingleLine(*weaponHudNameText_);
}

// ゲージを初期化する。
void PlayerHud::InitializeGauges()
{
    const auto& hud = GetPlayerSettingsConfig().hud;
    constexpr float kGaugeRotation = std::numbers::pi_v<float> / 2.0f;
    playerHpArcSprite_ = CreatePlayerGauge(kGaugeRotation, hud.hpGreenColor,
        "resources/Shaders/2D/Sprite/PlayerHpArc/PlayerHpArc.PS.hlsl");
    playerShieldPipsSprite_ = CreatePlayerGauge(0.0f, HudFrame::kPlayerActionCyan,
        "resources/Shaders/2D/Sprite/PlayerShieldPips/PlayerShieldPips.PS.hlsl");
    playerShieldPipsSprite_->SetSize(hud.playerShieldGaugeCanvasSizeUi);
    playerShieldPipsSprite_->Update();
    arePlayerGaugesVisible_ = false;
}

// プレイヤーの状態を初期化する。
void PlayerHud::InitializePlayerState(const Player& player, const char* weaponFont)
{
    const auto& hud = GetPlayerSettingsConfig().hud;
    lastShieldRatio_ = player.GetShieldRatio();
    shieldPipFlashSeconds_ = 0.0f;
    shieldDamageTrailRatio_ = lastShieldRatio_;
    shieldDamageHoldSeconds_ = 0.0f;
    shieldLostFromRatio_ = lastShieldRatio_;
    shieldLostToRatio_ = lastShieldRatio_;
    isShieldQteBurstActive_ = false;
    previousWeaponIconIndex_ = kAssaultWeaponIconIndex;
    weaponSwitchRemainingSeconds_ = 0.0f;
    weaponSwitchHorizontalOffsetPixels_ = 0.0f;
    isWeaponSwitchPlacementPending_ = false;
    isWeaponSwitchVisible_ = false;
    weaponHudIconSprite_ = std::make_unique<Sprite>();
    weaponSwitchIconSprite_ = std::make_unique<Sprite>();
    Sprite* iconSprites[] = { weaponHudIconSprite_.get(), weaponSwitchIconSprite_.get() };
    for (Sprite* iconSprite : iconSprites) {
        iconSprite->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
        iconSprite->SetShaderPaths(
            "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl",
            "resources/Shaders/2D/Sprite/WeaponIcon/Sprite.PS.hlsl");
        iconSprite->SetAnchorPoint(kCenteredAnchor);
        iconSprite->SetSize({ hud.weaponSwitchIconSizeUi, hud.weaponSwitchIconSizeUi });
        iconSprite->SetEffectThreshold(static_cast<float>(kAssaultWeaponIconIndex));
        iconSprite->SetColor({ hud.assaultWeaponColor.x, hud.assaultWeaponColor.y, hud.assaultWeaponColor.z, 1.0f });
        iconSprite->Update();
    }
    weaponHudIconSprite_->SetSize(hud.persistentWeaponIconSizeUi);
    weaponHudIconSprite_->SetPosition({ hud.persistentWeaponIconInsetUi.x,
        WinApp::GetInstance()->kClientHeight - hud.persistentWeaponIconInsetUi.y });
    weaponHudIconSprite_->Update();
    weaponSwitchNameText_ = std::make_unique<Text>();
    weaponSwitchNameText_->Initialize(weaponFont);
    weaponSwitchNameText_->SetText(player.GetCurrentWeaponDisplayName());
    weaponSwitchNameText_->SetFontSize(hud.weaponSwitchNameFontSize);
    weaponSwitchNameText_->SetAnchorPoint({ 0.5f, 0.0f });
    weaponSwitchNameText_->SetOutlineWidth(hud.weaponSwitchNameOutlineWidth);
    weaponSwitchNameText_->Update();
}

// 武器アイコンを更新する。
void PlayerHud::UpdateWeaponIcons(const Player& player, const Camera& camera, bool isBossDefeated)
{
    isWeaponSwitchVisible_ = false;
    if (!weaponHudIconSprite_ || !weaponSwitchIconSprite_ ||
        !weaponSwitchNameText_) { return; }

    const auto& hud = GetPlayerSettingsConfig().hud;
    constexpr float kFadeDurationSeconds = 0.2f;
    constexpr float kPopDurationSeconds = 0.12f;
    const int weaponIconIndex = player.IsHomingMissileSelected() ? kHomingWeaponIconIndex : kAssaultWeaponIconIndex;
    const Vector3& weaponColor = player.IsHomingMissileSelected() ? hud.homingWeaponColor : hud.assaultWeaponColor;
    weaponHudIconSprite_->SetEffectThreshold(static_cast<float>(weaponIconIndex));
    weaponHudIconSprite_->SetColor({ weaponColor.x, weaponColor.y, weaponColor.z, 1.0f });
    weaponHudIconSprite_->Update();
    weaponSwitchRemainingSeconds_ = (std::max)(0.0f,
        weaponSwitchRemainingSeconds_ - TimeManager::GetInstance()->GetDeltaTime());
    if (weaponIconIndex != previousWeaponIconIndex_) {
        previousWeaponIconIndex_ = weaponIconIndex;
        weaponSwitchRemainingSeconds_ = hud.weaponSwitchDisplaySeconds;
        weaponSwitchHorizontalOffsetPixels_ = 0.0f;
        isWeaponSwitchPlacementPending_ = true;
        weaponSwitchNameText_->SetText(player.GetCurrentWeaponDisplayName());
    }
    if (player.IsDead() || isBossDefeated) {
        weaponSwitchRemainingSeconds_ = 0.0f;
        return;
    }
    if (weaponSwitchRemainingSeconds_ <= 0.0f) { return; }

    const auto projectedPosition = ProjectPlayerToUi(player, camera);
    if (!projectedPosition) { return; }
    const Vector2& playerUiPosition = *projectedPosition;
    const float uiWidth = static_cast<float>(WinApp::kClientWidth);
    const float uiHeight = static_cast<float>(WinApp::kClientHeight);
    Vector2 iconPosition{ playerUiPosition.x + weaponSwitchHorizontalOffsetPixels_,
        playerUiPosition.y - hud.weaponSwitchIconHeightAbovePlayer };
    iconPosition.x = std::clamp(iconPosition.x, hud.weaponSwitchHorizontalMargin, uiWidth - hud.weaponSwitchHorizontalMargin);
    iconPosition.y = std::clamp(iconPosition.y, hud.weaponSwitchTopMargin, uiHeight - hud.weaponSwitchBottomMargin);
    if (isWeaponSwitchPlacementPending_) {
        const Vector2 aimPosition = WinApp::GetInstance()->ClientToUi(player.GetAimScreenPosition());
        if (std::abs(iconPosition.x - aimPosition.x) < hud.weaponSwitchAimClearanceX &&
            std::abs(iconPosition.y - aimPosition.y) < hud.weaponSwitchAimClearanceY) {
            if (aimPosition.x < uiWidth * 0.5f) {
                iconPosition.x = aimPosition.x + hud.weaponSwitchAimOffset;
            } else {
                iconPosition.x = aimPosition.x - hud.weaponSwitchAimOffset;
            }
            iconPosition.x = std::clamp(iconPosition.x, hud.weaponSwitchHorizontalMargin, uiWidth - hud.weaponSwitchHorizontalMargin);
        }
        weaponSwitchHorizontalOffsetPixels_ = iconPosition.x - playerUiPosition.x;
        isWeaponSwitchPlacementPending_ = false;
    }
    const float alpha = Easing::Clamp01(weaponSwitchRemainingSeconds_ / kFadeDurationSeconds);
    const float popRatio = std::clamp(
        (hud.weaponSwitchDisplaySeconds - weaponSwitchRemainingSeconds_) / kPopDurationSeconds, 0.0f, 1.0f);
    const float iconSizePixels = hud.weaponSwitchIconSizeUi * (1.0f + hud.weaponSwitchPopScale * (1.0f - popRatio));
    weaponSwitchIconSprite_->SetEffectThreshold(static_cast<float>(weaponIconIndex));
    weaponSwitchIconSprite_->SetPosition(iconPosition);
    weaponSwitchIconSprite_->SetSize({ iconSizePixels, iconSizePixels });
    weaponSwitchIconSprite_->SetColor({ weaponColor.x, weaponColor.y, weaponColor.z, alpha });
    weaponSwitchIconSprite_->Update();
    weaponSwitchNameText_->SetPosition({ iconPosition.x, iconPosition.y + hud.weaponSwitchNameOffsetY });
    weaponSwitchNameText_->SetColor({ hud.weaponSwitchNameColor.x, hud.weaponSwitchNameColor.y, hud.weaponSwitchNameColor.z, alpha });
    weaponSwitchNameText_->SetOutlineColor({ 0.0f, 0.0f, 0.0f, alpha });
    weaponSwitchNameText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, hud.weaponSwitchShadowOpacity * alpha });
    weaponSwitchNameText_->Update();
    isWeaponSwitchVisible_ = true;
}

// ゲージを更新する。
void PlayerHud::UpdateGauges(const Player& player, const Camera& camera, float shieldHighlight)
{
    arePlayerGaugesVisible_ = false;
    if (!playerHpArcSprite_ || !playerShieldPipsSprite_ || player.IsDead()) { return; }

    const auto& hud = GetPlayerSettingsConfig().hud;
    const auto projectedPosition = ProjectPlayerToUi(player, camera);
    if (!projectedPosition) { return; }
    const Vector2& uiPosition = *projectedPosition;
    float hpRatio = 0.0f;
    const int maxHp = player.GetMaxHp();
    if (maxHp > 0) {
        hpRatio = Easing::Clamp01(static_cast<float>(player.GetCurrentHp()) / static_cast<float>(maxHp));
    }

    Vector4 hpColor = hud.hpGreenColor;
    if (player.GetCurrentHp() <= hud.lowHpWarningThreshold) {
        hpColor = hud.hpDangerColor;
    } else if (hpRatio < hud.hpCautionRatioThreshold) {
        hpColor = hud.hpCautionColor;
    }
    playerHpArcSprite_->SetPosition(uiPosition);
    playerHpArcSprite_->SetColor(hpColor);
    playerHpArcSprite_->SetEffectThreshold(hpRatio);
    playerHpArcSprite_->Update();
    // QTE時のみ強化演出（非スケール時間の長め強調・ポップ・シェイク・赤い残像＆ショックリング）を発動する。
    constexpr float kNormalShieldFlashDuration = 0.16f;
    constexpr float kQteShieldFlashDuration = 1.15f;
    constexpr float kQteShieldDamageHoldDuration = 0.34f;
    constexpr float kQteShieldDamageTrailDropSpeed = 1.05f;
    const float clampedHighlight = Easing::Clamp01(shieldHighlight);
    const float unscaledDt = (std::max)(0.0f, TimeManager::GetInstance()->GetUnscaledDeltaTime());
    const float scaledDt = (std::max)(0.0f, TimeManager::GetInstance()->GetDeltaTime());
    const float animTime = static_cast<float>(TimeManager::GetInstance()->GetUnscaledTotalTime());

    shieldPipFlashSeconds_ = (std::max)(0.0f,
        shieldPipFlashSeconds_ - (isShieldQteBurstActive_ ? unscaledDt : scaledDt));
    shieldDamageHoldSeconds_ = (std::max)(0.0f, shieldDamageHoldSeconds_ - unscaledDt);

    const float shieldRatio = player.GetShieldRatio();
    if (shieldRatio < lastShieldRatio_) {
        const bool triggerQteBurst = clampedHighlight > 0.0f;
        isShieldQteBurstActive_ = triggerQteBurst;
        if (triggerQteBurst) {
            if (shieldPipFlashSeconds_ <= 0.0f) {
                shieldLostFromRatio_ = lastShieldRatio_;
            } else {
                shieldLostFromRatio_ = (std::max)(shieldLostFromRatio_, lastShieldRatio_);
            }
            shieldLostToRatio_ = shieldRatio;
            shieldDamageTrailRatio_ = (std::max)(shieldDamageTrailRatio_, lastShieldRatio_);
            shieldDamageHoldSeconds_ = kQteShieldDamageHoldDuration;
            shieldPipFlashSeconds_ = kQteShieldFlashDuration;
        } else {
            shieldLostFromRatio_ = lastShieldRatio_;
            shieldLostToRatio_ = shieldRatio;
            shieldDamageTrailRatio_ = shieldRatio;
            shieldDamageHoldSeconds_ = 0.0f;
            shieldPipFlashSeconds_ = kNormalShieldFlashDuration;
        }
    } else if (shieldPipFlashSeconds_ <= 0.0f) {
        isShieldQteBurstActive_ = false;
        shieldLostFromRatio_ = shieldRatio;
        shieldLostToRatio_ = shieldRatio;
    }
    lastShieldRatio_ = shieldRatio;

    const float displayRatio = player.GetShieldDisplayRatio();
    if (!isShieldQteBurstActive_ || shieldDamageTrailRatio_ < displayRatio) {
        shieldDamageTrailRatio_ = displayRatio;
    } else if (shieldDamageHoldSeconds_ <= 0.0f && shieldDamageTrailRatio_ > displayRatio) {
        shieldDamageTrailRatio_ = (std::max)(displayRatio,
            shieldDamageTrailRatio_ - kQteShieldDamageTrailDropSpeed * unscaledDt);
    }

    const bool isQteEmphasis = isShieldQteBurstActive_ || clampedHighlight > 0.0f;
    const float flashDuration = isShieldQteBurstActive_ ? kQteShieldFlashDuration : kNormalShieldFlashDuration;
    const float burstT = Easing::Clamp01(shieldPipFlashSeconds_ / flashDuration);

    float shieldGaugeScale = 1.0f;
    Vector2 shakeOffset { 0.0f, 0.0f };
    if (isQteEmphasis) {
        const float hitPopScale = isShieldQteBurstActive_
            ? (1.0f + kQteHitPopScaleGain * std::pow(burstT, kQteHitPopExponent))
            : 1.0f;
        const float highlightPopScale = 1.0f + kQteHighlightPopScaleGain * clampedHighlight;
        shieldGaugeScale = (std::max)(hitPopScale, highlightPopScale);

        if (isShieldQteBurstActive_) {
            const float shakeAmp = Easing::Clamp01((burstT - kQteShakeStartRatio) / kQteShakeRangeRatio);
            shakeOffset = {
                std::sin(animTime * kQteShakeFrequencyX) * kQteShakeAmplitudeX * shakeAmp,
                std::cos(animTime * kQteShakeFrequencyY) * kQteShakeAmplitudeY * shakeAmp
            };
        }
    }

    playerShieldPipsSprite_->SetSize({
        hud.playerShieldGaugeCanvasSizeUi.x * shieldGaugeScale,
        hud.playerShieldGaugeCanvasSizeUi.y * shieldGaugeScale
    });
    playerShieldPipsSprite_->SetPosition({ uiPosition.x + shakeOffset.x, uiPosition.y + shakeOffset.y });
    constexpr Vector4 kActiveShieldPipColor{ 1.0f, 0.72f, 0.27f, 1.0f };
    constexpr Vector4 kShieldHighlightColor{ 0.94f, 1.0f, 1.0f, 1.0f };
    const Vector4 shieldColor = player.IsShieldActive() ? kActiveShieldPipColor : HudFrame::kPlayerActionCyan;
    const float highlightLerp = clampedHighlight * kShieldHighlightLerpFactor;
    playerShieldPipsSprite_->SetColor({
        std::lerp(shieldColor.x, kShieldHighlightColor.x, highlightLerp),
        std::lerp(shieldColor.y, kShieldHighlightColor.y, highlightLerp),
        std::lerp(shieldColor.z, kShieldHighlightColor.z, highlightLerp), shieldColor.w });
    playerShieldPipsSprite_->SetEffectDirection({ shieldLostToRatio_, shieldLostFromRatio_ });
    playerShieldPipsSprite_->SetEffectThreshold(displayRatio);
    playerShieldPipsSprite_->SetEffectStrength(burstT);
    playerShieldPipsSprite_->SetEffectAmplitude(shieldDamageTrailRatio_);
    playerShieldPipsSprite_->SetEffectPhase(clampedHighlight);
    playerShieldPipsSprite_->SetEffectSpeed(isQteEmphasis ? 1.0f : 0.0f);
    playerShieldPipsSprite_->Update();
    arePlayerGaugesVisible_ = true;
}

// レティクルを更新する。
void PlayerHud::UpdateReticles(const Player& player, const Camera& camera)
{
    // レティクル（AimSprite）のスクリーン位置更新
    const Vector2 aimUiPosition = WinApp::GetInstance()->ClientToUi(player.GetAimScreenPosition());
    isNearAimVisible_ = false;
    if (!player.IsDead()) {
        const Vector3 nearAimPoint = player.GetNearAimPoint();
        const Vector3 nearViewPosition = MatrixMath::Transform(nearAimPoint, camera.GetViewMatrix());
        if (std::isfinite(nearViewPosition.z) && nearViewPosition.z > camera.GetNearClip()) {
            const Vector2 nearScreenPosition = camera.WorldToScreen(nearAimPoint);
            if (std::isfinite(nearScreenPosition.x) && std::isfinite(nearScreenPosition.y) &&
                nearScreenPosition.x >= 0.0f && nearScreenPosition.y >= 0.0f &&
                nearScreenPosition.x <= static_cast<float>(WinApp::GetInstance()->GetClientWidth()) &&
                nearScreenPosition.y <= static_cast<float>(WinApp::GetInstance()->GetClientHeight())) {
                nearAimSprite_->SetPosition(WinApp::GetInstance()->ClientToUi(nearScreenPosition));
                nearAimSprite_->Update();
                isNearAimVisible_ = true;
            }
        }
    }
    aimSprite_->SetEffectStrength(player.IsHomingMissileSelected() ? kHomingReticleMode : kAssaultReticleMode);
    constexpr float kMissileReadyFlashDurationSeconds = 0.22f;
    const float missileReloadRatio = player.GetMissileReloadRatio();
    const bool isHomingReloadSelected = player.IsHomingMissileSelected();
    const bool hasReloadWeaponChanged = isHomingReloadSelected != wasHomingReloadSelected_;
    missileReadyFlashRemainingSeconds_ = (std::max)(0.0f,
        missileReadyFlashRemainingSeconds_ - TimeManager::GetInstance()->GetDeltaTime());
    if (hasReloadWeaponChanged || missileReloadRatio < 1.0f) {
        missileReadyFlashRemainingSeconds_ = 0.0f;
    } else if (previousMissileReloadRatio_ < 1.0f) {
        missileReadyFlashRemainingSeconds_ = kMissileReadyFlashDurationSeconds;
    }
    previousMissileReloadRatio_ = missileReloadRatio;
    wasHomingReloadSelected_ = isHomingReloadSelected;
    aimSprite_->SetEffectThreshold(missileReloadRatio);
    aimSprite_->SetEffectPhase(missileReadyFlashRemainingSeconds_ / kMissileReadyFlashDurationSeconds);
    const auto& hud = GetPlayerSettingsConfig().hud;
    const float elapsedSinceSwitch = hud.weaponSwitchDisplaySeconds - weaponSwitchRemainingSeconds_;
    const float switchPulse = std::clamp(1.0f - elapsedSinceSwitch / hud.weaponSwitchReticlePulseSeconds,
        0.0f, 1.0f);
    const float turnRemaining = std::clamp(1.0f - elapsedSinceSwitch / hud.weaponSwitchCrosshairTurnSeconds,
        0.0f, 1.0f);
    float turnAngle = 0.0f;
    if (turnRemaining > 0.0f) {
        turnAngle = kHalfPi * (1.0f - turnRemaining * turnRemaining * turnRemaining);
    }
    const Vector3& weaponColor = isHomingReloadSelected ? hud.homingWeaponColor : hud.assaultWeaponColor;
    aimSprite_->SetEffectAmplitude(switchPulse);
    aimSprite_->SetEffectSpeed(turnAngle);
    aimSprite_->SetColor({ weaponColor.x, weaponColor.y, weaponColor.z, 1.0f });
    aimSprite_->SetPosition(aimUiPosition);
    aimSprite_->Update();
    overheatGaugeSprite_->SetPosition(aimUiPosition);
    overheatGaugeSprite_->SetEffectAmplitude(switchPulse);
    overheatGaugeSprite_->SetEffectSpeed(-turnAngle);
    overheatGaugeSprite_->SetColor({ weaponColor.x, weaponColor.y, weaponColor.z, 1.0f });
    overheatGaugeSprite_->SetEffectThreshold(player.GetHeatRatio());
    constexpr float kOverheatReadyFlashDurationSeconds = 0.22f;
    const bool isWeaponOverheated = player.IsOverheated();
    overheatReadyFlashRemainingSeconds_ = (std::max)(0.0f,
        overheatReadyFlashRemainingSeconds_ - TimeManager::GetInstance()->GetDeltaTime());
    if (isWeaponOverheated) {
        overheatReadyFlashRemainingSeconds_ = 0.0f;
    } else if (wasReticleOverheated_) {
        overheatReadyFlashRemainingSeconds_ = kOverheatReadyFlashDurationSeconds;
    }
    wasReticleOverheated_ = isWeaponOverheated;
    overheatGaugeSprite_->SetEffectPhase(
        overheatReadyFlashRemainingSeconds_ / kOverheatReadyFlashDurationSeconds);
    float overheatStrength = 0.0f;
    if (isWeaponOverheated) {
        overheatStrength = 1.0f;
    }
    overheatGaugeSprite_->SetEffectStrength(overheatStrength);
    overheatGaugeSprite_->Update();
    std::vector<Vector3> homingLockPositions;
    player.GetHomingLockPositions(homingLockPositions);
    const size_t markerCount =
        (std::min)(homingLockPositions.size(), homingLockSprites_.size());
    for (size_t index = 0; index < markerCount; ++index) {
        homingLockSprites_[index]->SetPosition(
            WinApp::GetInstance()->ClientToUi(camera.WorldToScreen(homingLockPositions[index])));
        homingLockSprites_[index]->Update();
    }

    // 命中ヒットマーカー（レティクル中央から4本の斜めティックが弾けて消える）。
    const float deltaTime = (std::max)(0.0f, TimeManager::GetInstance()->GetDeltaTime());
    if (hitMarkerRemainingSeconds_ > 0.0f) {
        hitMarkerRemainingSeconds_ = (std::max)(0.0f, hitMarkerRemainingSeconds_ - deltaTime);
        const float progress = 1.0f - (hitMarkerRemainingSeconds_ / (std::max)(kMinHitMarkerDurationSeconds, hitMarkerDurationSeconds_));
        const float easedOut = Easing::EaseOutQuad(progress);
        const float alpha = Easing::Clamp01(1.0f - progress * progress);

        HitMarkerVisual visual = kNormalHitMarkerVisual;
        if (hitMarkerKind_ == HitMarkerKind::Kill) {
            visual = kKillHitMarkerVisual;
        } else if (hitMarkerKind_ == HitMarkerKind::Guarded) {
            visual = kGuardedHitMarkerVisual;
        }

        const float radius = visual.startRadius + (visual.endRadius - visual.startRadius) * easedOut;
        constexpr float kQuarterPi = std::numbers::pi_v<float> * 0.25f;
        for (size_t i = 0; i < hitMarkerSprites_.size(); ++i) {
            const float angle = kQuarterPi * static_cast<float>(2 * i + 1);
            const Vector2 pos {
                aimUiPosition.x + std::cos(angle) * radius,
                aimUiPosition.y + std::sin(angle) * radius
            };
            auto& outline = *hitMarkerOutlineSprites_[i];
            outline.SetPosition(pos);
            outline.SetSize({ visual.tickLength + kHitMarkerOutlinePadding, visual.tickThickness + kHitMarkerOutlinePadding });
            outline.SetRotation(-angle);
            outline.SetColor({ kHitMarkerOutlineColorRgb.x, kHitMarkerOutlineColorRgb.y, kHitMarkerOutlineColorRgb.z, alpha * kHitMarkerOutlineAlphaScale });
            outline.Update();

            auto& tick = *hitMarkerSprites_[i];
            tick.SetPosition(pos);
            tick.SetSize({ visual.tickLength, visual.tickThickness });
            tick.SetRotation(-angle);
            tick.SetColor({ visual.color.x, visual.color.y, visual.color.z, alpha });
            tick.Update();
        }
    }
}

// 命中時のヒットマーカー演出を開始する。
void PlayerHud::TriggerHitMarker(HitMarkerKind kind)
{
    // 撃破演出中は弱いヒットで上書きしない。
    if (hitMarkerRemainingSeconds_ > 0.0f && hitMarkerKind_ == HitMarkerKind::Kill && kind != HitMarkerKind::Kill) {
        return;
    }
    hitMarkerKind_ = kind;
    hitMarkerDurationSeconds_ = (kind == HitMarkerKind::Kill) ? kKillHitMarkerDurationSeconds : kNormalHitMarkerDurationSeconds;
    hitMarkerRemainingSeconds_ = hitMarkerDurationSeconds_;
}

// 武器の名前を更新する。
void PlayerHud::UpdateWeaponName(const Player& player)
{
    if (weaponHudNameText_) {
        weaponHudNameText_->SetText(player.GetCurrentWeaponDisplayName());
        FitWeaponNameSingleLine(*weaponHudNameText_);
    }
}

// レティクルを描画する。
void PlayerHud::DrawReticles(const Player& player) const
{
    // 遠方の武器照準を先に描き、近距離の枠を手前に重ねる。
    if (player.IsHomingMissileSelected()) {
        aimSprite_->Draw();
    } else {
        overheatGaugeSprite_->Draw();
    }
    if (isNearAimVisible_ && !player.IsDead()) {
        nearAimSprite_->Draw();
    }
    if (hitMarkerRemainingSeconds_ > 0.0f && !player.IsDead()) {
        for (const auto& outline : hitMarkerOutlineSprites_) {
            if (outline) { outline->Draw(); }
        }
        for (const auto& tick : hitMarkerSprites_) {
            if (tick) { tick->Draw(); }
        }
    }
    std::vector<Vector3> homingLockPositions;
    player.GetHomingLockPositions(homingLockPositions);
    const size_t markerCount =
        (std::min)(homingLockPositions.size(), homingLockSprites_.size());
    for (size_t index = 0; index < markerCount; ++index) {
        homingLockSprites_[index]->Draw();
    }
}

// スプライトを描画する。
void PlayerHud::DrawSprites(bool isPaused) const
{
    HudFrame::Draw(weaponHudFrameSprites_);
    if (weaponHudBgSprite_) weaponHudBgSprite_->Draw();
    if (!isPaused && weaponHudIconSprite_) weaponHudIconSprite_->Draw();
    if (arePlayerGaugesVisible_) {
        playerHpArcSprite_->Draw();
        playerShieldPipsSprite_->Draw();
    }
    if (!isPaused && isWeaponSwitchVisible_) {
        weaponSwitchIconSprite_->Draw();
    }
}

// テキストを描画する。
void PlayerHud::DrawText() const
{
    if (weaponHudLabelText_) weaponHudLabelText_->Draw();
    if (weaponHudNameText_) weaponHudNameText_->Draw();
    if (isWeaponSwitchVisible_) weaponSwitchNameText_->Draw();
}
