#include "PlayerHud.h"
#include "App/Game/Player/Player.h"
#include "App/Game/UI/HudFrame.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/WinApp/WinApp.h"
#include "Engine/math/MatrixMath.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>

namespace {
constexpr Vector2 kCenteredAnchor { 0.5f, 0.5f };
constexpr Vector2 kPlayerGaugeSizeUi { 144.0f, 144.0f };
// ショックリング用の外周余白を含めたキャンバスサイズ（ピップ自体の見た目は元の144x144と同じ寸法）。
constexpr Vector2 kPlayerShieldGaugeCanvasSizeUi { 192.0f, 192.0f };
constexpr Vector2 kOverheatGaugeSizeUi { 112.0f, 112.0f };
constexpr Vector2 kLockMarkerSizeUi { 84.0f, 84.0f };
constexpr float kAssaultReticleMode = 0.0f;
constexpr float kHomingReticleMode = 1.0f;
constexpr float kLockMarkerReticleMode = 2.0f;
constexpr Vector2 kWeaponHudFramePositionUi { 8.0f, 8.0f };
constexpr Vector2 kWeaponHudBackgroundSizeUi { 304.0f, 108.0f };
constexpr float kWeaponLabelFontSize = 13.5f;
constexpr float kWeaponNameFontSize = 21.0f;
constexpr float kWeaponNameMinFontSize = 12.5f;
constexpr float kWeaponNameSingleLineMaxWidth = 144.0f;
constexpr float kWeaponNameOutlineWidth = 0.8f;
constexpr Vector2 kPersistentWeaponIconSizeUi { 42.0f, 42.0f };
constexpr Vector2 kPersistentWeaponIconInsetUi { 85.5f, 49.6f };
constexpr Vector4 kWeaponLabelDarkColor { 0.008f, 0.015f, 0.030f, 1.0f };
constexpr int kAssaultWeaponIconIndex = 0;
constexpr int kHomingWeaponIconIndex = 2;
constexpr float kWeaponSwitchIconSizeUi = 64.0f;
constexpr float kWeaponSwitchIconHeightAbovePlayer = 126.0f;
constexpr float kWeaponSwitchHorizontalMargin = 100.0f;
constexpr float kWeaponSwitchTopMargin = 48.0f;
constexpr float kWeaponSwitchBottomMargin = 70.0f;
constexpr float kWeaponSwitchAimClearanceX = 100.0f;
constexpr float kWeaponSwitchAimClearanceY = 90.0f;
constexpr float kWeaponSwitchAimOffset = 108.0f;
constexpr float kWeaponSwitchPopScale = 0.14f;
constexpr float kWeaponSwitchDisplaySeconds = 0.8f;
constexpr float kWeaponSwitchReticlePulseSeconds = 0.40f;
constexpr float kWeaponSwitchCrosshairTurnSeconds = 0.16f;
constexpr Vector3 kAssaultWeaponColor { 1.0f, 0.62f, 0.24f };
constexpr Vector3 kHomingWeaponColor { 0.63f, 0.68f, 1.0f };
constexpr float kWeaponSwitchNameOffsetY = 40.0f;
constexpr float kWeaponSwitchNameFontSize = 18.0f;
constexpr float kWeaponSwitchNameOutlineWidth = 2.0f;
constexpr Vector3 kWeaponSwitchNameColor { 0.95f, 0.97f, 1.0f };
constexpr float kWeaponSwitchShadowOpacity = 0.6f;

constexpr Vector4 kInitializeMarkerColor = { 1.0f, 0.15f, 0.05f, 0.95f };
constexpr float kInitializeAimSpritePositionX = 2.0f;
constexpr float kInitializeAimSpritePositionY = 2.0f;
constexpr float kHudFrameLeftInset = 20.0f;
constexpr float kHudFrameBottomInset = 20.0f;
constexpr float kOverheatFrameWidth = 288.0f;
constexpr float kOverheatFrameHeight = 84.0f;
constexpr float kInitializeWeaponHudLabelTextPositionX = 126.0f;
constexpr float kInitializeWeaponHudLabelTextPositionY = 76.5f;
constexpr float kInitializeWeaponHudNameTextPositionX = 126.0f;
constexpr float kInitializeWeaponHudNameTextPositionY = 50.0f;

void FitWeaponNameSingleLine(Text& text)
{
    text.SetMaxWidth(0.0f);
    text.SetFontSize(kWeaponNameFontSize);
    text.Update();
    const float measuredWidth = text.Measure().x;
    if (measuredWidth > kWeaponNameSingleLineMaxWidth && measuredWidth > 1.0f) {
        const float fittedSize = (std::max)(kWeaponNameMinFontSize,
            kWeaponNameFontSize * (kWeaponNameSingleLineMaxWidth / measuredWidth));
        text.SetFontSize(fittedSize);
        text.Update();
    }
}
constexpr float kUpdateHpRatioThreshold = 0.45f;
constexpr Vector4 kPlayerHpGreen { 0.240f, 0.840f, 0.350f, 1.0f };
constexpr Vector4 kHudBrass { 0.714f, 0.541f, 0.290f, 1.0f };
constexpr int kLowHpWarningThreshold = 3;
constexpr Vector4 kDangerVermilion { 1.000f, 0.353f, 0.239f, 1.0f };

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
        "resources/Shaders/Sprite/Standard/Render.VS.hlsl",
        pixelShader);
    gauge->SetSize(kPlayerGaugeSizeUi);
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
        "resources/Shaders/Sprite/Standard/Render.VS.hlsl",
        "resources/Shaders/Sprite/WeaponReticle/Sprite.PS.hlsl");
    aimSprite_->SetSize(PlayerAim::kReticleSizeUi);
    aimSprite_->SetAnchorPoint(kCenteredAnchor);
    aimSprite_->SetPosition({ WinApp::GetInstance()->kClientWidth / kInitializeAimSpritePositionX, WinApp::GetInstance()->kClientHeight / kInitializeAimSpritePositionY });
    aimSprite_->Update();
    // 遠方の武器照準とは別に、近距離の射線を四隅の枠で表示する。
    nearAimSprite_ = std::make_unique<Sprite>();
    nearAimSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/aim.png");
    nearAimSprite_->SetShaderPaths(
        "resources/Shaders/Sprite/Standard/Render.VS.hlsl",
        "resources/Shaders/Sprite/NearReticle/Sprite.PS.hlsl");
    constexpr Vector2 kNearReticleSizeUi { 144.0f, 144.0f };
    nearAimSprite_->SetSize(kNearReticleSizeUi);
    nearAimSprite_->SetAnchorPoint(kCenteredAnchor);
    nearAimSprite_->Update();
    isNearAimVisible_ = false;
    overheatGaugeSprite_ = std::make_unique<Sprite>();
    wasReticleOverheated_ = false;
    overheatReadyFlashRemainingSeconds_ = 0.0f;
    overheatGaugeSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/aim.png");
    overheatGaugeSprite_->SetShaderPaths(
        "resources/Shaders/Sprite/Standard/Render.VS.hlsl",
        "resources/Shaders/Sprite/Overheat/Sprite.PS.hlsl");
    overheatGaugeSprite_->SetSize(kOverheatGaugeSizeUi);
    overheatGaugeSprite_->SetAnchorPoint(kCenteredAnchor);
    overheatGaugeSprite_->SetEffectThreshold(0.0f);
    overheatGaugeSprite_->SetEffectStrength(0.0f);
    overheatGaugeSprite_->SetPosition(aimSprite_->GetPosition());
    overheatGaugeSprite_->Update();

    homingLockSprites_.clear();
    homingLockSprites_.reserve(PlayerWeaponController::kMaxLockCount);
    for (size_t index = 0; index < PlayerWeaponController::kMaxLockCount; ++index) {
        auto marker = std::make_unique<Sprite>();
        marker->Initialize(SpriteManager::GetInstance(), "resources/Textures/aim.png");
        marker->SetShaderPaths(
            "resources/Shaders/Sprite/Standard/Render.VS.hlsl",
            "resources/Shaders/Sprite/WeaponReticle/Sprite.PS.hlsl");
        marker->SetEffectStrength(kLockMarkerReticleMode);
        marker->SetSize(kLockMarkerSizeUi);
        marker->SetAnchorPoint(kCenteredAnchor);
        marker->SetColor(kInitializeMarkerColor);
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
    // 画面左下に表示する現在武器HUD（羽＋六角エンブレム＋斜めシアンタブ）
    weaponHudFrameSprites_.clear();
    weaponHudBgSprite_ = std::make_unique<Sprite>();
    weaponHudBgSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/HudWeaponFrame.png");
    weaponHudBgSprite_->SetSize(kWeaponHudBackgroundSizeUi);
    weaponHudBgSprite_->SetAnchorPoint({ 0.0f, 1.0f });
    weaponHudBgSprite_->SetPosition({ kWeaponHudFramePositionUi.x,
        WinApp::GetInstance()->kClientHeight - kWeaponHudFramePositionUi.y });
    weaponHudBgSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    weaponHudBgSprite_->Update();

    weaponHudLabelText_ = std::make_unique<Text>();
    weaponHudLabelText_->Initialize(defaultFont);
    weaponHudLabelText_->SetAnchorPoint({ 0.0f, 0.5f });
    weaponHudLabelText_->SetText("WEAPON");
    weaponHudLabelText_->SetPosition({ kInitializeWeaponHudLabelTextPositionX,
        WinApp::GetInstance()->kClientHeight - kInitializeWeaponHudLabelTextPositionY });
    weaponHudLabelText_->SetFontSize(kWeaponLabelFontSize);
    weaponHudLabelText_->SetLetterSpacing(1.2f);
    weaponHudLabelText_->SetColor(kWeaponLabelDarkColor);
    weaponHudLabelText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, 0.0f });
    weaponHudLabelText_->Update();

    weaponHudNameText_ = std::make_unique<Text>();
    weaponHudNameText_->Initialize(weaponFont);
    weaponHudNameText_->SetAnchorPoint({ 0.0f, 0.5f });
    weaponHudNameText_->SetText("アサルト");
    weaponHudNameText_->SetPosition({ kInitializeWeaponHudNameTextPositionX,
        WinApp::GetInstance()->kClientHeight - kInitializeWeaponHudNameTextPositionY });
    weaponHudNameText_->SetColor({ 0.97f, 0.99f, 1.0f, 1.0f });
    weaponHudNameText_->SetOutlineWidth(kWeaponNameOutlineWidth);
    FitWeaponNameSingleLine(*weaponHudNameText_);
}

// ゲージを初期化する。
void PlayerHud::InitializeGauges()
{
    constexpr float kGaugeRotation = std::numbers::pi_v<float> / 2.0f;
    playerHpArcSprite_ = CreatePlayerGauge(kGaugeRotation, kPlayerHpGreen,
        "resources/Shaders/Sprite/PlayerHpArc/PlayerHpArc.PS.hlsl");
    playerShieldPipsSprite_ = CreatePlayerGauge(0.0f, HudFrame::kPlayerActionCyan,
        "resources/Shaders/Sprite/PlayerShieldPips/PlayerShieldPips.PS.hlsl");
    playerShieldPipsSprite_->SetSize(kPlayerShieldGaugeCanvasSizeUi);
    playerShieldPipsSprite_->Update();
    arePlayerGaugesVisible_ = false;
}

// プレイヤーの状態を初期化する。
void PlayerHud::InitializePlayerState(const Player& player, const char* weaponFont)
{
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
            "resources/Shaders/Sprite/Standard/Render.VS.hlsl",
            "resources/Shaders/Sprite/WeaponIcon/Sprite.PS.hlsl");
        iconSprite->SetAnchorPoint(kCenteredAnchor);
        iconSprite->SetSize({ kWeaponSwitchIconSizeUi, kWeaponSwitchIconSizeUi });
        iconSprite->SetEffectThreshold(static_cast<float>(kAssaultWeaponIconIndex));
        iconSprite->SetColor({ kAssaultWeaponColor.x, kAssaultWeaponColor.y, kAssaultWeaponColor.z, 1.0f });
        iconSprite->Update();
    }
    weaponHudIconSprite_->SetSize(kPersistentWeaponIconSizeUi);
    weaponHudIconSprite_->SetPosition({ kPersistentWeaponIconInsetUi.x, WinApp::GetInstance()->kClientHeight - kPersistentWeaponIconInsetUi.y });
    weaponHudIconSprite_->Update();
    weaponSwitchNameText_ = std::make_unique<Text>();
    weaponSwitchNameText_->Initialize(weaponFont);
    weaponSwitchNameText_->SetText(player.GetCurrentWeaponDisplayName());
    weaponSwitchNameText_->SetFontSize(kWeaponSwitchNameFontSize);
    weaponSwitchNameText_->SetAnchorPoint({ 0.5f, 0.0f });
    weaponSwitchNameText_->SetOutlineWidth(kWeaponSwitchNameOutlineWidth);
    weaponSwitchNameText_->Update();
}

// 武器アイコンを更新する。
void PlayerHud::UpdateWeaponIcons(const Player& player, const Camera& camera, bool isBossDefeated)
{
    isWeaponSwitchVisible_ = false;
    if (!weaponHudIconSprite_ || !weaponSwitchIconSprite_ ||
        !weaponSwitchNameText_) { return; }

    constexpr float kFadeDurationSeconds = 0.2f;
    constexpr float kPopDurationSeconds = 0.12f;
    const int weaponIconIndex = player.IsHomingMissileSelected() ? kHomingWeaponIconIndex : kAssaultWeaponIconIndex;
    const Vector3& weaponColor = player.IsHomingMissileSelected() ? kHomingWeaponColor : kAssaultWeaponColor;
    weaponHudIconSprite_->SetEffectThreshold(static_cast<float>(weaponIconIndex));
    weaponHudIconSprite_->SetColor({ weaponColor.x, weaponColor.y, weaponColor.z, 1.0f });
    weaponHudIconSprite_->Update();
    weaponSwitchRemainingSeconds_ = (std::max)(0.0f,
        weaponSwitchRemainingSeconds_ - TimeManager::GetInstance()->GetDeltaTime());
    if (weaponIconIndex != previousWeaponIconIndex_) {
        previousWeaponIconIndex_ = weaponIconIndex;
        weaponSwitchRemainingSeconds_ = kWeaponSwitchDisplaySeconds;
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
    Vector2 iconPosition{ playerUiPosition.x + weaponSwitchHorizontalOffsetPixels_, playerUiPosition.y - kWeaponSwitchIconHeightAbovePlayer };
    iconPosition.x = std::clamp(iconPosition.x, kWeaponSwitchHorizontalMargin, uiWidth - kWeaponSwitchHorizontalMargin);
    iconPosition.y = std::clamp(iconPosition.y, kWeaponSwitchTopMargin, uiHeight - kWeaponSwitchBottomMargin);
    if (isWeaponSwitchPlacementPending_) {
        const Vector2 aimPosition = WinApp::GetInstance()->ClientToUi(player.GetAimScreenPosition());
        if (std::abs(iconPosition.x - aimPosition.x) < kWeaponSwitchAimClearanceX &&
            std::abs(iconPosition.y - aimPosition.y) < kWeaponSwitchAimClearanceY) {
            if (aimPosition.x < uiWidth * 0.5f) {
                iconPosition.x = aimPosition.x + kWeaponSwitchAimOffset;
            } else {
                iconPosition.x = aimPosition.x - kWeaponSwitchAimOffset;
            }
            iconPosition.x = std::clamp(iconPosition.x, kWeaponSwitchHorizontalMargin, uiWidth - kWeaponSwitchHorizontalMargin);
        }
        weaponSwitchHorizontalOffsetPixels_ = iconPosition.x - playerUiPosition.x;
        isWeaponSwitchPlacementPending_ = false;
    }
    const float alpha = std::clamp(weaponSwitchRemainingSeconds_ / kFadeDurationSeconds, 0.0f, 1.0f);
    const float popRatio = std::clamp(
        (kWeaponSwitchDisplaySeconds - weaponSwitchRemainingSeconds_) / kPopDurationSeconds, 0.0f, 1.0f);
    const float iconSizePixels = kWeaponSwitchIconSizeUi * (1.0f + kWeaponSwitchPopScale * (1.0f - popRatio));
    weaponSwitchIconSprite_->SetEffectThreshold(static_cast<float>(weaponIconIndex));
    weaponSwitchIconSprite_->SetPosition(iconPosition);
    weaponSwitchIconSprite_->SetSize({ iconSizePixels, iconSizePixels });
    weaponSwitchIconSprite_->SetColor({ weaponColor.x, weaponColor.y, weaponColor.z, alpha });
    weaponSwitchIconSprite_->Update();
    weaponSwitchNameText_->SetPosition({ iconPosition.x, iconPosition.y + kWeaponSwitchNameOffsetY });
    weaponSwitchNameText_->SetColor({ kWeaponSwitchNameColor.x, kWeaponSwitchNameColor.y, kWeaponSwitchNameColor.z, alpha });
    weaponSwitchNameText_->SetOutlineColor({ 0.0f, 0.0f, 0.0f, alpha });
    weaponSwitchNameText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, kWeaponSwitchShadowOpacity * alpha });
    weaponSwitchNameText_->Update();
    isWeaponSwitchVisible_ = true;
}

// ゲージを更新する。
void PlayerHud::UpdateGauges(const Player& player, const Camera& camera, float shieldHighlight)
{
    arePlayerGaugesVisible_ = false;
    if (!playerHpArcSprite_ || !playerShieldPipsSprite_ || player.IsDead()) { return; }

    const auto projectedPosition = ProjectPlayerToUi(player, camera);
    if (!projectedPosition) { return; }
    const Vector2& uiPosition = *projectedPosition;
    float hpRatio = 0.0f;
    const int maxHp = player.GetMaxHp();
    if (maxHp > 0) {
        hpRatio = std::clamp(static_cast<float>(player.GetCurrentHp()) / static_cast<float>(maxHp), 0.0f, 1.0f);
    }

    Vector4 hpColor = kPlayerHpGreen;
    if (player.GetCurrentHp() <= kLowHpWarningThreshold) {
        hpColor = kDangerVermilion;
    } else if (hpRatio < kUpdateHpRatioThreshold) {
        hpColor = kHudBrass;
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
    const float clampedHighlight = std::clamp(shieldHighlight, 0.0f, 1.0f);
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
    const float burstT = std::clamp(shieldPipFlashSeconds_ / flashDuration, 0.0f, 1.0f);

    float shieldGaugeScale = 1.0f;
    Vector2 shakeOffset { 0.0f, 0.0f };
    if (isQteEmphasis) {
        const float hitPopScale = isShieldQteBurstActive_
            ? (1.0f + 0.42f * std::pow(burstT, 2.0f))
            : 1.0f;
        const float highlightPopScale = 1.0f + 0.18f * clampedHighlight;
        shieldGaugeScale = (std::max)(hitPopScale, highlightPopScale);

        if (isShieldQteBurstActive_) {
            const float shakeAmp = std::clamp((burstT - 0.62f) / 0.38f, 0.0f, 1.0f);
            shakeOffset = {
                std::sin(animTime * 68.0f) * 8.0f * shakeAmp,
                std::cos(animTime * 54.0f) * 4.0f * shakeAmp
            };
        }
    }

    playerShieldPipsSprite_->SetSize({
        kPlayerShieldGaugeCanvasSizeUi.x * shieldGaugeScale,
        kPlayerShieldGaugeCanvasSizeUi.y * shieldGaugeScale
    });
    playerShieldPipsSprite_->SetPosition({ uiPosition.x + shakeOffset.x, uiPosition.y + shakeOffset.y });
    constexpr Vector4 kActiveShieldPipColor{ 1.0f, 0.72f, 0.27f, 1.0f };
    constexpr Vector4 kShieldHighlightColor{ 0.94f, 1.0f, 1.0f, 1.0f };
    const Vector4 shieldColor = player.IsShieldActive() ? kActiveShieldPipColor : HudFrame::kPlayerActionCyan;
    playerShieldPipsSprite_->SetColor({
        std::lerp(shieldColor.x, kShieldHighlightColor.x, clampedHighlight * 0.45f),
        std::lerp(shieldColor.y, kShieldHighlightColor.y, clampedHighlight * 0.45f),
        std::lerp(shieldColor.z, kShieldHighlightColor.z, clampedHighlight * 0.45f), shieldColor.w });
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
    const float elapsedSinceSwitch = kWeaponSwitchDisplaySeconds - weaponSwitchRemainingSeconds_;
    const float switchPulse = std::clamp(1.0f - elapsedSinceSwitch / kWeaponSwitchReticlePulseSeconds,
        0.0f, 1.0f);
    const float turnRemaining = std::clamp(1.0f - elapsedSinceSwitch / kWeaponSwitchCrosshairTurnSeconds,
        0.0f, 1.0f);
    float turnAngle = 0.0f;
    if (turnRemaining > 0.0f) {
        turnAngle = 1.5707963f * (1.0f - turnRemaining * turnRemaining * turnRemaining);
    }
    const Vector3& weaponColor = isHomingReloadSelected ? kHomingWeaponColor : kAssaultWeaponColor;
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
        const float progress = 1.0f - (hitMarkerRemainingSeconds_ / (std::max)(0.001f, hitMarkerDurationSeconds_));
        const float easedOut = 1.0f - (1.0f - progress) * (1.0f - progress);
        const float alpha = std::clamp(1.0f - progress * progress, 0.0f, 1.0f);

        float startRadius = 12.0f;
        float endRadius = 21.0f;
        float tickLength = 11.0f;
        float tickThickness = 2.6f;
        Vector3 tickColor { 1.0f, 1.0f, 1.0f };
        if (hitMarkerKind_ == HitMarkerKind::Kill) {
            startRadius = 14.0f;
            endRadius = 28.0f;
            tickLength = 15.0f;
            tickThickness = 3.2f;
            tickColor = { 1.0f, 0.24f, 0.20f };
        } else if (hitMarkerKind_ == HitMarkerKind::Guarded) {
            startRadius = 11.0f;
            endRadius = 15.0f;
            tickLength = 8.5f;
            tickThickness = 2.2f;
            tickColor = { 0.52f, 0.58f, 0.64f };
        }

        const float radius = startRadius + (endRadius - startRadius) * easedOut;
        constexpr float kQuarterPi = 0.78539816f;
        for (size_t i = 0; i < hitMarkerSprites_.size(); ++i) {
            const float angle = kQuarterPi * static_cast<float>(2 * i + 1);
            const Vector2 pos {
                aimUiPosition.x + std::cos(angle) * radius,
                aimUiPosition.y + std::sin(angle) * radius
            };
            auto& outline = *hitMarkerOutlineSprites_[i];
            outline.SetPosition(pos);
            outline.SetSize({ tickLength + 2.4f, tickThickness + 2.4f });
            outline.SetRotation(-angle);
            outline.SetColor({ 0.02f, 0.03f, 0.05f, alpha * 0.85f });
            outline.Update();

            auto& tick = *hitMarkerSprites_[i];
            tick.SetPosition(pos);
            tick.SetSize({ tickLength, tickThickness });
            tick.SetRotation(-angle);
            tick.SetColor({ tickColor.x, tickColor.y, tickColor.z, alpha });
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
    hitMarkerDurationSeconds_ = (kind == HitMarkerKind::Kill) ? 0.24f : 0.14f;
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
