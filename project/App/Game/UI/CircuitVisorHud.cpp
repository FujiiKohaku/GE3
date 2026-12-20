#include "App/Game/UI/CircuitVisorHud.h"

#include "App/Game/Player/Player.h"
#include "App/Game/Config/UiSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/math/MathUtility.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr const char* kLeftWingTexturePath = "resources/Textures/UI/HudCircuitWingLeft.png";
constexpr const char* kRightWingTexturePath = "resources/Textures/UI/HudCircuitWingRight.png";
constexpr const char* kNodeGlowTexturePath = "resources/Textures/UI/HudCircuitNodeGlow.png";
constexpr float kWingDrawHeight = static_cast<float>(WinApp::kClientHeight);

// 256x720 テクスチャ上の左翼ノード中心座標（上・中・下）。
constexpr std::array<Vector2, 3> kLeftNodeTexCoords {{
    { 163.0f, 230.0f },
    { 145.0f, 360.0f },
    { 163.0f, 490.0f },
}};
}

void CircuitVisorHud::Initialize()
{
    const auto& cfg = GetUiSettingsConfig().circuitVisorHud;
    leftWingSprite_ = std::make_unique<Sprite>();
    leftWingSprite_->Initialize(SpriteManager::GetInstance(), kLeftWingTexturePath);
    leftWingSprite_->SetAnchorPoint({ 0.0f, 0.0f });
    leftWingSprite_->SetSize({ cfg.wingDrawWidth, kWingDrawHeight });
    leftWingSprite_->SetColor({ cfg.normalCyan.x, cfg.normalCyan.y, cfg.normalCyan.z, 0.42f });
    leftWingSprite_->Update();

    rightWingSprite_ = std::make_unique<Sprite>();
    rightWingSprite_->Initialize(SpriteManager::GetInstance(), kRightWingTexturePath);
    rightWingSprite_->SetAnchorPoint({ 0.0f, 0.0f });
    rightWingSprite_->SetSize({ cfg.wingDrawWidth, kWingDrawHeight });
    rightWingSprite_->SetColor({ cfg.normalCyan.x, cfg.normalCyan.y, cfg.normalCyan.z, 0.42f });
    rightWingSprite_->Update();

    for (auto& node : nodeSprites_) {
        node = std::make_unique<Sprite>();
        node->Initialize(SpriteManager::GetInstance(), kNodeGlowTexturePath);
        node->SetAnchorPoint({ 0.5f, 0.5f });
        node->SetSize({ cfg.nodeBaseSize, cfg.nodeBaseSize });
        node->SetColor({ cfg.normalCyan.x, cfg.normalCyan.y, cfg.normalCyan.z, 0.45f });
        node->Update();
    }

    smoothedParallax_ = {};
    elapsedSeconds_ = 0.0f;
    shieldGlow_ = 0.0f;
    damageFlashSeconds_ = 0.0f;
    shieldDeflectFlashSeconds_ = 0.0f;
    shieldBreakFlashSeconds_ = 0.0f;
    shieldRecoverFlashSeconds_ = 0.0f;
    previousHp_ = -1;
    previousShieldDeflectCount_ = 0;
    previousShieldBreakCount_ = 0;
    hasShieldCounters_ = false;
    wasShieldBroken_ = false;
}

void CircuitVisorHud::Update(const Player& player, float deltaTimeSeconds)
{
    const auto& cfg = GetUiSettingsConfig().circuitVisorHud;
    const float dt = (std::max)(0.0f, deltaTimeSeconds);
    elapsedSeconds_ += dt;

    // 被弾検知
    const int currentHp = player.GetCurrentHp();
    if (previousHp_ >= 0 && currentHp < previousHp_) {
        damageFlashSeconds_ = cfg.damageFlashDurationSeconds;
    }
    previousHp_ = currentHp;
    damageFlashSeconds_ = (std::max)(0.0f, damageFlashSeconds_ - dt);

    // シールド弾き・ブレイク・復旧検知
    constexpr float kShieldDeflectFlashDuration = 0.22f;
    constexpr float kShieldBreakFlashDuration = 0.55f;
    constexpr float kShieldRecoverFlashDuration = 0.30f;
    const uint64_t deflectCount = player.GetShieldDeflectCount();
    const uint64_t breakCount = player.GetShieldBreakCount();
    const bool isShieldBroken = player.IsShieldBroken();
    if (hasShieldCounters_) {
        if (deflectCount > previousShieldDeflectCount_) {
            shieldDeflectFlashSeconds_ = kShieldDeflectFlashDuration;
        }
        if (breakCount > previousShieldBreakCount_) {
            shieldBreakFlashSeconds_ = kShieldBreakFlashDuration;
        }
        if (wasShieldBroken_ && !isShieldBroken) {
            shieldRecoverFlashSeconds_ = kShieldRecoverFlashDuration;
        }
    }
    previousShieldDeflectCount_ = deflectCount;
    previousShieldBreakCount_ = breakCount;
    wasShieldBroken_ = isShieldBroken;
    hasShieldCounters_ = true;

    shieldDeflectFlashSeconds_ = (std::max)(0.0f, shieldDeflectFlashSeconds_ - dt);
    shieldBreakFlashSeconds_ = (std::max)(0.0f, shieldBreakFlashSeconds_ - dt);
    shieldRecoverFlashSeconds_ = (std::max)(0.0f, shieldRecoverFlashSeconds_ - dt);

    // シールド展開の滑らかな発光
    const float shieldTarget = player.IsShieldActive() ? 1.0f : 0.0f;
    const float shieldFollow = 1.0f - std::exp(-12.0f * dt);
    shieldGlow_ += (shieldTarget - shieldGlow_) * shieldFollow;

    // 機体のレール内移動に合わせたわずかなバイザーパララックス
    const Vector3& railOffset = player.GetRailOffset();
    const Vector2 targetParallax {
        std::clamp(-railOffset.x * 0.35f, -7.0f, 7.0f),
        std::clamp(railOffset.y * 0.30f, -5.0f, 5.0f)
    };
    const float parallaxFollow = 1.0f - std::exp(-10.0f * dt);
    smoothedParallax_.x += (targetParallax.x - smoothedParallax_.x) * parallaxFollow;
    smoothedParallax_.y += (targetParallax.y - smoothedParallax_.y) * parallaxFollow;

    // 熱量・シールド（耐久残量・弾き・ブレイク・復旧）・被弾を合成したバイザーカラー
    const float heatRatio = player.IsOverheated() ? 1.0f : std::clamp(player.GetHeatRatio(), 0.0f, 1.0f);
    const float heatBlend = std::clamp((heatRatio - 0.35f) / 0.65f, 0.0f, 1.0f);
    const float damageRatio = (cfg.damageFlashDurationSeconds > 0.0f)
        ? (damageFlashSeconds_ / cfg.damageFlashDurationSeconds)
        : 0.0f;
    const float deflectRatio = shieldDeflectFlashSeconds_ / kShieldDeflectFlashDuration;
    const float breakRatio = shieldBreakFlashSeconds_ / kShieldBreakFlashDuration;
    const float recoverRatio = shieldRecoverFlashSeconds_ / kShieldRecoverFlashDuration;

    const float breath = 0.5f + 0.5f * std::sin(elapsedSeconds_ * 2.2f);
    const float overheatPulse = player.IsOverheated()
        ? (0.5f + 0.5f * std::sin(elapsedSeconds_ * 14.0f))
        : 0.0f;

    // シールド耐久残量に応じた高圧シアン点滅（残り1ヒット時は高速点滅）
    const float shieldRatio = std::clamp(player.GetShieldRatio(), 0.0f, 1.0f);
    const float shieldDanger = std::clamp((0.65f - shieldRatio) / 0.65f, 0.0f, 1.0f);
    const bool isShieldCritical = player.IsShieldActive() && player.GetShieldRemainingHits() == 1;
    const float shieldCriticalBlink = isShieldCritical
        ? (0.5f + 0.5f * std::sin(elapsedSeconds_ * 22.0f))
        : 0.0f;
    const float breakBlink = (breakRatio > 0.0f)
        ? (0.5f + 0.5f * std::sin(elapsedSeconds_ * 34.0f))
        : 0.0f;

    const Vector3 shieldIceBlue { 0.62f, 0.94f, 1.0f };
    const Vector3 shieldFlashWhite { 0.94f, 0.99f, 1.0f };
    const Vector3 shieldActiveColor = MathUtility::LerpVector3Clamped(
        cfg.shieldWhiteCyan, shieldIceBlue, shieldDanger * 0.65f);

    Vector3 visorColor = MathUtility::LerpVector3Clamped(cfg.normalCyan, cfg.overheatOrange, heatBlend);
    visorColor = MathUtility::LerpVector3Clamped(visorColor, shieldActiveColor, shieldGlow_ * 0.80f);
    visorColor = MathUtility::LerpVector3Clamped(visorColor, shieldFlashWhite, deflectRatio * 0.90f);
    visorColor = MathUtility::LerpVector3Clamped(visorColor, cfg.shieldWhiteCyan, recoverRatio * 0.70f);
    visorColor = MathUtility::LerpVector3Clamped(visorColor, shieldFlashWhite, breakRatio * (0.60f + 0.35f * breakBlink));
    visorColor = MathUtility::LerpVector3Clamped(visorColor, cfg.damageRed, damageRatio * 0.85f);

    const float brokenDim = (isShieldBroken && breakRatio <= 0.0f) ? -0.10f : 0.0f;
    const float baseAlpha = 0.36f + brokenDim + 0.05f * breath + 0.16f * heatBlend
        + 0.12f * overheatPulse + 0.24f * shieldGlow_ + 0.14f * shieldCriticalBlink
        + 0.28f * deflectRatio + 0.28f * breakRatio * (0.4f + 0.6f * breakBlink)
        + 0.18f * recoverRatio + 0.22f * damageRatio;
    const float clampedAlpha = std::clamp(baseAlpha, 0.16f, 0.92f);

    // 被弾・ブレイク時のガタつき＆シールド弾き・破砕時の外側反動
    const float jitterIntensity = (std::max)(damageRatio, breakRatio * 0.85f);
    const float impactJitterX = std::sin(elapsedSeconds_ * 64.0f) * jitterIntensity * 7.5f;
    const float impactJitterY = std::cos(elapsedSeconds_ * 51.0f) * jitterIntensity * 5.0f;
    const float shieldExpand = shieldGlow_ * 6.0f + deflectRatio * 10.0f + breakRatio * 14.0f + damageRatio * 5.0f;
    const float leftX = cfg.wingEdgeInset + smoothedParallax_.x - shieldExpand + impactJitterX;
    const float rightX = static_cast<float>(WinApp::kClientWidth) - cfg.wingDrawWidth
        - cfg.wingEdgeInset + smoothedParallax_.x + shieldExpand + impactJitterX;
    const float wingY = smoothedParallax_.y + impactJitterY;

    leftWingSprite_->SetPosition({ leftX, wingY });
    leftWingSprite_->SetColor({ visorColor.x, visorColor.y, visorColor.z, clampedAlpha });
    leftWingSprite_->Update();

    rightWingSprite_->SetPosition({ rightX, wingY });
    rightWingSprite_->SetColor({ visorColor.x, visorColor.y, visorColor.z, clampedAlpha });
    rightWingSprite_->Update();

    // 左右3個ずつ（計6個）の丸ノード：ホーミングロック数と連動
    scratchLockPositions_.clear();
    const bool isHomingMode = player.IsHomingMissileSelected();
    if (isHomingMode) {
        player.GetHomingLockPositions(scratchLockPositions_);
    }
    const size_t lockCount = scratchLockPositions_.size();
    const float scaleX = cfg.wingDrawWidth / cfg.textureWidth;

    for (size_t i = 0; i < kNodeCount; ++i) {
        const bool isRight = (i % 2) == 1;
        const size_t slot = i / 2; // 0:上, 1:中, 2:下（左右交互に点灯）
        const Vector2 texCoord = kLeftNodeTexCoords[slot];
        const float nodeX = isRight
            ? (rightX + (cfg.textureWidth - texCoord.x) * scaleX)
            : (leftX + texCoord.x * scaleX);
        const float nodeY = wingY + texCoord.y;

        const bool isLockedNode = isHomingMode && (i < lockCount);
        const float streamWave = 0.5f + 0.5f * std::sin(elapsedSeconds_ * 3.4f - static_cast<float>(slot) * 1.1f);

        Vector3 nodeColor = visorColor;
        float nodeAlpha = clampedAlpha * (0.65f + 0.35f * streamWave);
        float nodeScale = 0.82f + 0.14f * streamWave + 0.15f * shieldGlow_ + 0.22f * deflectRatio;
        if (isLockedNode) {
            nodeColor = MathUtility::LerpVector3Clamped(cfg.homingLockColor, { 1.0f, 1.0f, 1.0f }, 0.45f);
            nodeAlpha = 0.96f;
            nodeScale = 1.24f + 0.10f * std::sin(elapsedSeconds_ * 12.0f + static_cast<float>(i));
        }

        auto& node = *nodeSprites_[i];
        node.SetPosition({ nodeX, nodeY });
        node.SetSize({ cfg.nodeBaseSize * nodeScale, cfg.nodeBaseSize * nodeScale });
        node.SetColor({ nodeColor.x, nodeColor.y, nodeColor.z, std::clamp(nodeAlpha, 0.0f, 1.0f) });
        node.Update();
    }
}

void CircuitVisorHud::DrawSprites() const
{
    leftWingSprite_->Draw();
    rightWingSprite_->Draw();
    for (const auto& node : nodeSprites_) {
        node->Draw();
    }
}
