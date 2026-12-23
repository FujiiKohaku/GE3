#include "App/Game/UI/CircuitVisorHud.h"

#include "App/Game/Player/Player.h"
#include "App/Game/Config/UiSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/math/Easing.h"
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

// 初期アルファ定数
constexpr float kInitialWingAlpha = 0.42f;
constexpr float kInitialNodeAlpha = 0.45f;

// 熱量・シールド・被弾のカラー＆アルファ合成定数
constexpr float kHeatBlendStartRatio = 0.35f;
constexpr float kHeatBlendSpan = 0.65f;
constexpr float kShieldDangerThresholdRatio = 0.65f;
constexpr float kShieldCriticalBlinkFreq = 22.0f;
constexpr float kShieldBreakBlinkFreq = 34.0f;
constexpr float kShieldDangerColorBlend = 0.65f;
constexpr float kShieldActiveColorBlend = 0.80f;
constexpr float kShieldDeflectColorBlend = 0.90f;
constexpr float kShieldRecoverColorBlend = 0.70f;
constexpr float kShieldBreakColorBase = 0.60f;
constexpr float kShieldBreakColorBlinkAmp = 0.35f;
constexpr float kDamageColorBlend = 0.85f;
constexpr float kBrokenDimAlphaDelta = -0.10f;
constexpr float kHeatAlphaBoost = 0.16f;
constexpr float kOverheatAlphaBoost = 0.12f;
constexpr float kShieldGlowAlphaBoost = 0.24f;
constexpr float kShieldCriticalAlphaBoost = 0.14f;
constexpr float kShieldDeflectAlphaBoost = 0.28f;
constexpr float kShieldBreakAlphaBoost = 0.28f;
constexpr float kShieldBreakAlphaBase = 0.4f;
constexpr float kShieldBreakAlphaBlinkAmp = 0.6f;
constexpr float kShieldRecoverAlphaBoost = 0.18f;
constexpr float kDamageAlphaBoost = 0.22f;

// 反動・丸ノード内部比率定数
constexpr float kBreakJitterRatio = 0.85f;
constexpr float kNodeStreamSlotPhaseStep = 1.1f;
constexpr float kNodeAlphaBaseRatio = 0.65f;
constexpr float kNodeAlphaWaveRatio = 0.35f;
constexpr float kNodeScaleBase = 0.82f;
constexpr float kNodeScaleWaveAmp = 0.14f;
constexpr float kNodeScaleShieldBoost = 0.15f;
constexpr float kNodeScaleDeflectBoost = 0.22f;
constexpr float kLockedNodeWhiteBlend = 0.45f;
constexpr float kLockedNodeAlpha = 0.96f;
}

void CircuitVisorHud::Initialize()
{
    const auto& cfg = GetUiSettingsConfig().circuitVisorHud;
    leftWingSprite_ = std::make_unique<Sprite>();
    leftWingSprite_->Initialize(SpriteManager::GetInstance(), kLeftWingTexturePath);
    leftWingSprite_->SetAnchorPoint({ 0.0f, 0.0f });
    leftWingSprite_->SetSize({ cfg.wingDrawWidth, kWingDrawHeight });
    leftWingSprite_->SetColor({ cfg.normalCyan.x, cfg.normalCyan.y, cfg.normalCyan.z, kInitialWingAlpha });
    leftWingSprite_->Update();

    rightWingSprite_ = std::make_unique<Sprite>();
    rightWingSprite_->Initialize(SpriteManager::GetInstance(), kRightWingTexturePath);
    rightWingSprite_->SetAnchorPoint({ 0.0f, 0.0f });
    rightWingSprite_->SetSize({ cfg.wingDrawWidth, kWingDrawHeight });
    rightWingSprite_->SetColor({ cfg.normalCyan.x, cfg.normalCyan.y, cfg.normalCyan.z, kInitialWingAlpha });
    rightWingSprite_->Update();

    for (auto& node : nodeSprites_) {
        node = std::make_unique<Sprite>();
        node->Initialize(SpriteManager::GetInstance(), kNodeGlowTexturePath);
        node->SetAnchorPoint({ 0.5f, 0.5f });
        node->SetSize({ cfg.nodeBaseSize, cfg.nodeBaseSize });
        node->SetColor({ cfg.normalCyan.x, cfg.normalCyan.y, cfg.normalCyan.z, kInitialNodeAlpha });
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
    const uint64_t deflectCount = player.GetShieldDeflectCount();
    const uint64_t breakCount = player.GetShieldBreakCount();
    const bool isShieldBroken = player.IsShieldBroken();
    if (hasShieldCounters_) {
        if (deflectCount > previousShieldDeflectCount_) {
            shieldDeflectFlashSeconds_ = cfg.shieldDeflectFlashDurationSeconds;
        }
        if (breakCount > previousShieldBreakCount_) {
            shieldBreakFlashSeconds_ = cfg.shieldBreakFlashDurationSeconds;
        }
        if (wasShieldBroken_ && !isShieldBroken) {
            shieldRecoverFlashSeconds_ = cfg.shieldRecoverFlashDurationSeconds;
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
    shieldGlow_ = MathUtility::ApproachExp(shieldGlow_, shieldTarget, cfg.shieldGlowFollowRate, dt);

    // 機体のレール内移動に合わせたわずかなバイザーパララックス
    const Vector3& railOffset = player.GetRailOffset();
    const Vector2 targetParallax {
        std::clamp(-railOffset.x * cfg.parallaxRailFactorX, -cfg.parallaxMaxX, cfg.parallaxMaxX),
        std::clamp(railOffset.y * cfg.parallaxRailFactorY, -cfg.parallaxMaxY, cfg.parallaxMaxY)
    };
    smoothedParallax_.x = MathUtility::ApproachExp(smoothedParallax_.x, targetParallax.x, cfg.parallaxFollowRate, dt);
    smoothedParallax_.y = MathUtility::ApproachExp(smoothedParallax_.y, targetParallax.y, cfg.parallaxFollowRate, dt);

    // 熱量・シールド（耐久残量・弾き・ブレイク・復旧）・被弾を合成したバイザーカラー
    const float heatRatio = player.IsOverheated() ? 1.0f : Easing::Clamp01(player.GetHeatRatio());
    const float heatBlend = Easing::Clamp01((heatRatio - kHeatBlendStartRatio) / kHeatBlendSpan);
    const float damageRatio = (cfg.damageFlashDurationSeconds > 0.0f)
        ? (damageFlashSeconds_ / cfg.damageFlashDurationSeconds)
        : 0.0f;
    const float deflectRatio = shieldDeflectFlashSeconds_ / cfg.shieldDeflectFlashDurationSeconds;
    const float breakRatio = shieldBreakFlashSeconds_ / cfg.shieldBreakFlashDurationSeconds;
    const float recoverRatio = shieldRecoverFlashSeconds_ / cfg.shieldRecoverFlashDurationSeconds;

    const float breath = 0.5f + 0.5f * std::sin(elapsedSeconds_ * cfg.breathFreq);
    const float overheatPulse = player.IsOverheated()
        ? (0.5f + 0.5f * std::sin(elapsedSeconds_ * cfg.overheatPulseFreq))
        : 0.0f;

    // シールド耐久残量に応じた高圧シアン点滅（残り1ヒット時は高速点滅）
    const float shieldRatio = Easing::Clamp01(player.GetShieldRatio());
    const float shieldDanger = Easing::Clamp01((kShieldDangerThresholdRatio - shieldRatio) / kShieldDangerThresholdRatio);
    const bool isShieldCritical = player.IsShieldActive() && player.GetShieldRemainingHits() == 1;
    const float shieldCriticalBlink = isShieldCritical
        ? (0.5f + 0.5f * std::sin(elapsedSeconds_ * kShieldCriticalBlinkFreq))
        : 0.0f;
    const float breakBlink = (breakRatio > 0.0f)
        ? (0.5f + 0.5f * std::sin(elapsedSeconds_ * kShieldBreakBlinkFreq))
        : 0.0f;

    const Vector3 shieldActiveColor = MathUtility::LerpVector3Clamped(
        cfg.shieldWhiteCyan, cfg.shieldIceBlue, shieldDanger * kShieldDangerColorBlend);

    Vector3 visorColor = MathUtility::LerpVector3Clamped(cfg.normalCyan, cfg.overheatOrange, heatBlend);
    visorColor = MathUtility::LerpVector3Clamped(visorColor, shieldActiveColor, shieldGlow_ * kShieldActiveColorBlend);
    visorColor = MathUtility::LerpVector3Clamped(visorColor, cfg.shieldFlashWhite, deflectRatio * kShieldDeflectColorBlend);
    visorColor = MathUtility::LerpVector3Clamped(visorColor, cfg.shieldWhiteCyan, recoverRatio * kShieldRecoverColorBlend);
    visorColor = MathUtility::LerpVector3Clamped(visorColor, cfg.shieldFlashWhite,
        breakRatio * (kShieldBreakColorBase + kShieldBreakColorBlinkAmp * breakBlink));
    visorColor = MathUtility::LerpVector3Clamped(visorColor, cfg.damageRed, damageRatio * kDamageColorBlend);

    const float brokenDim = (isShieldBroken && breakRatio <= 0.0f) ? kBrokenDimAlphaDelta : 0.0f;
    const float baseAlpha = cfg.baseVisorAlpha + brokenDim + cfg.breathAlphaAmp * breath + kHeatAlphaBoost * heatBlend
        + kOverheatAlphaBoost * overheatPulse + kShieldGlowAlphaBoost * shieldGlow_ + kShieldCriticalAlphaBoost * shieldCriticalBlink
        + kShieldDeflectAlphaBoost * deflectRatio + kShieldBreakAlphaBoost * breakRatio * (kShieldBreakAlphaBase + kShieldBreakAlphaBlinkAmp * breakBlink)
        + kShieldRecoverAlphaBoost * recoverRatio + kDamageAlphaBoost * damageRatio;
    const float clampedAlpha = std::clamp(baseAlpha, cfg.minVisorAlpha, cfg.maxVisorAlpha);

    // 被弾・ブレイク時のガタつき＆シールド弾き・破砕時の外側反動
    const float jitterIntensity = (std::max)(damageRatio, breakRatio * kBreakJitterRatio);
    const float impactJitterX = std::sin(elapsedSeconds_ * cfg.impactJitterFreqX) * jitterIntensity * cfg.impactJitterAmpX;
    const float impactJitterY = std::cos(elapsedSeconds_ * cfg.impactJitterFreqY) * jitterIntensity * cfg.impactJitterAmpY;
    const float shieldExpand = shieldGlow_ * cfg.shieldGlowExpandPixels + deflectRatio * cfg.shieldDeflectExpandPixels
        + breakRatio * cfg.shieldBreakExpandPixels + damageRatio * cfg.damageExpandPixels;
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
        const float streamWave = 0.5f + 0.5f * std::sin(elapsedSeconds_ * cfg.nodeStreamWaveFreq - static_cast<float>(slot) * kNodeStreamSlotPhaseStep);

        Vector3 nodeColor = visorColor;
        float nodeAlpha = clampedAlpha * (kNodeAlphaBaseRatio + kNodeAlphaWaveRatio * streamWave);
        float nodeScale = kNodeScaleBase + kNodeScaleWaveAmp * streamWave + kNodeScaleShieldBoost * shieldGlow_ + kNodeScaleDeflectBoost * deflectRatio;
        if (isLockedNode) {
            nodeColor = MathUtility::LerpVector3Clamped(cfg.homingLockColor, { 1.0f, 1.0f, 1.0f }, kLockedNodeWhiteBlend);
            nodeAlpha = kLockedNodeAlpha;
            nodeScale = cfg.lockedNodeBaseScale + cfg.lockedNodePulseAmp * std::sin(elapsedSeconds_ * cfg.lockedNodePulseFreq + static_cast<float>(i));
        }

        auto& node = *nodeSprites_[i];
        node.SetPosition({ nodeX, nodeY });
        node.SetSize({ cfg.nodeBaseSize * nodeScale, cfg.nodeBaseSize * nodeScale });
        node.SetColor({ nodeColor.x, nodeColor.y, nodeColor.z, Easing::Clamp01(nodeAlpha) });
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
