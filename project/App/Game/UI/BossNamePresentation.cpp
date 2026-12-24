// ボス登場時に機械仕掛けのエンブレムとボス名を画面下部へ演出表示するHUDコンポーネント。
#include "App/Game/UI/BossNamePresentation.h"

#include "App/Game/Boss/Common/BaseBoss.h"
#include "App/Game/Config/UiConfigLoader.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/FontManager.h"
#include "Engine/Math/Easing.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr const char* kWhiteTexturePath = "resources/Textures/white.png";
constexpr const char* kGearTexturePath = "resources/Textures/UI/HudBossGearIcon.png";
constexpr const char* kGlowTexturePath = "resources/Textures/UI/HudCircuitNodeGlow.png";
constexpr float kForegroundFlashThreshold = 0.01f;
constexpr float kDiamondRotationRadians = std::numbers::pi_v<float> * 0.25f;
constexpr float kFontSizeChangeEpsilon = 0.05f;

using Easing::Clamp01;
using Easing::EaseInCubic;
using Easing::EaseOutBack;
using Easing::EaseOutCubic;
using Easing::EaseOutQuint;

float NormalizedRange(float value, float start, float end)
{
    return Easing::InverseLerp(start, end, value);
}

std::unique_ptr<Sprite> CreatePresentationSprite(
    const char* texturePath,
    const Vector2& anchor,
    BlendMode blendMode = kBlendModeNormal)
{
    auto sprite = std::make_unique<Sprite>();
    sprite->Initialize(SpriteManager::GetInstance(), texturePath);
    sprite->SetAnchorPoint(anchor);
    sprite->SetBlendMode(blendMode);
    sprite->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
    sprite->Update();
    return sprite;
}
}

void BossNamePresentation::PrepareFont(const char* fontPath)
{
    if (fontPath == nullptr || fontPath[0] == '\0') {
        return;
    }
    if (FontManager* fontManager = FontManager::GetInstance()) {
        const FontHandle fontHandle = fontManager->LoadFont(fontPath);
        fontManager->EnsureGlyphs(fontHandle,
            "GEARNAKE ICE JELLYFISH BOSS "
            "海淵の機械大蛇 ギアネーク");
    }
}

void BossNamePresentation::Initialize(const char* fontPath)
{
    const auto& cfg = UiConfigLoader::Get().bossNamePresentation;

    // 加算合成スプライトPSOが未生成でもゲームプレイ中にスパイクしないよう事前確保する。
    if (SpriteRenderManager* renderManager = SpriteManager::GetInstance()->GetRenderManager()) {
        SpriteGraphicsPipelineDesc addDesc;
        addDesc.blendMode = kBlendModeAdd;
        renderManager->WarmUpPipeline(addDesc);
    }

    backdropOuterSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    backdropSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    backdropInnerPanelSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    crestGearSprite_ = CreatePresentationSprite(kGearTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    leftSlashAccentSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    rightSlashAccentSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });

    topGoldBorderSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    bottomGoldBorderSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    topAccentLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    bottomAccentLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    for (auto& bracket : cornerBrackets_) {
        bracket = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    }

    leftGlowLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 1.0f, 0.5f }, kBlendModeAdd);
    rightGlowLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.0f, 0.5f }, kBlendModeAdd);
    leftLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 1.0f, 0.5f });
    rightLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.0f, 0.5f });
    leftSubLineTopSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 1.0f, 0.5f });
    leftSubLineBottomSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 1.0f, 0.5f });
    rightSubLineTopSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.0f, 0.5f });
    rightSubLineBottomSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.0f, 0.5f });

    leftGearBackdropSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    rightGearBackdropSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    leftGearGlowSprite_ = CreatePresentationSprite(kGlowTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    rightGearGlowSprite_ = CreatePresentationSprite(kGlowTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    leftSubGearSprite_ = CreatePresentationSprite(kGearTexturePath, { 0.5f, 0.5f });
    rightSubGearSprite_ = CreatePresentationSprite(kGearTexturePath, { 0.5f, 0.5f });
    leftGearSprite_ = CreatePresentationSprite(kGearTexturePath, { 0.5f, 0.5f });
    rightGearSprite_ = CreatePresentationSprite(kGearTexturePath, { 0.5f, 0.5f });

    leftTitleLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 1.0f, 0.5f });
    rightTitleLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.0f, 0.5f });
    leftDiamondSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    rightDiamondSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });

    impactShockLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    lightSweepSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    lightSweepCoreSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    lightSweepTrailSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    exitFlashLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);

    titleText_ = std::make_unique<Text>();
    titleText_->Initialize(fontPath);
    titleText_->SetAnchorPoint({ 0.5f, 0.5f });
    titleText_->SetHorizontalAlignment(TextHorizontalAlignment::Center);
    titleText_->SetFontSize(cfg.titleFontSize);
    titleText_->SetLetterSpacing(cfg.titleLetterSpacing);
    titleText_->SetOutlineWidth(cfg.subTextOutlineWidth);
    titleText_->SetShadowOffset(cfg.subTextShadowOffset);
    ApplyTextAppearance(*titleText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, 0.0f);
    titleText_->SetText("海淵の機械大蛇");
    titleText_->Update();

    mainNameText_ = std::make_unique<Text>();
    mainNameText_->Initialize(fontPath);
    mainNameText_->SetAnchorPoint({ 0.5f, 0.5f });
    mainNameText_->SetHorizontalAlignment(TextHorizontalAlignment::Center);
    mainNameText_->SetFontSize(cfg.mainFontSize);
    mainNameText_->SetLetterSpacing(cfg.mainLetterSpacing);
    mainNameText_->SetOutlineWidth(cfg.mainTextOutlineWidth);
    mainNameText_->SetShadowOffset(cfg.mainTextShadowOffset);
    ApplyTextAppearance(*mainNameText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, 0.0f);
    mainNameText_->SetText("GEARNAKE");
    mainNameText_->Update();

    subtitleText_ = std::make_unique<Text>();
    subtitleText_->Initialize(fontPath);
    subtitleText_->SetAnchorPoint({ 0.5f, 0.5f });
    subtitleText_->SetHorizontalAlignment(TextHorizontalAlignment::Center);
    subtitleText_->SetFontSize(cfg.subtitleFontSize);
    subtitleText_->SetLetterSpacing(cfg.subtitleLetterSpacing);
    subtitleText_->SetOutlineWidth(cfg.subTextOutlineWidth);
    subtitleText_->SetShadowOffset(cfg.subTextShadowOffset);
    ApplyTextAppearance(*subtitleText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, 0.0f);
    subtitleText_->SetText("ギアネーク");
    subtitleText_->Update();

    isInitialized_ = true;
    Reset();
}

void BossNamePresentation::Reset()
{
    isPlaying_ = false;
    isForegroundOverlayVisible_ = false;
    hasPlayedForCurrentBoss_ = false;
    hasTitleText_ = false;
    hasSubtitleText_ = false;
    trackedBoss_ = nullptr;
    elapsedSeconds_ = 0.0f;
    gearAngleRadians_ = 0.0f;
    crestGearAngleRadians_ = 0.0f;
    lastAppliedMainFontSize_ = 0.0f;
}

void BossNamePresentation::StartForBoss(const BaseBoss& boss)
{
    const auto& cfg = UiConfigLoader::Get().bossNamePresentation;
    const char* displayName = boss.GetBossDisplayName();
    const char* titlePrefix = boss.GetBossTitlePrefix();
    const char* subtitleName = boss.GetBossSubtitleName();

    const std::string mainStr = (displayName != nullptr && displayName[0] != '\0') ? displayName : "BOSS";
    const std::string titleStr = (titlePrefix != nullptr) ? titlePrefix : "";
    const std::string subtitleStr = (subtitleName != nullptr) ? subtitleName : "";

    hasTitleText_ = !titleStr.empty();
    hasSubtitleText_ = !subtitleStr.empty();

    mainNameText_->SetFontSize(cfg.mainFontSize);
    mainNameText_->SetLetterSpacing(cfg.mainLetterSpacing);
    mainNameText_->SetText(mainStr);
    mainNameText_->Update();
    baseMainHalfWidth_ = (std::max)(mainNameText_->Measure().x * 0.5f, cfg.minMainHalfWidth);
    lastAppliedMainFontSize_ = cfg.mainFontSize;

    titleText_->SetFontSize(cfg.titleFontSize);
    titleText_->SetLetterSpacing(cfg.titleLetterSpacing);
    titleText_->SetText(titleStr);
    titleText_->Update();
    baseTitleHalfWidth_ = (std::max)(titleText_->Measure().x * 0.5f, cfg.minTitleHalfWidth);

    subtitleText_->SetFontSize(cfg.subtitleFontSize);
    subtitleText_->SetLetterSpacing(cfg.subtitleLetterSpacing);
    subtitleText_->SetText(subtitleStr);
    subtitleText_->Update();

    elapsedSeconds_ = 0.0f;
    gearAngleRadians_ = 0.0f;
    crestGearAngleRadians_ = 0.0f;
    isPlaying_ = true;
    isForegroundOverlayVisible_ = false;
    hasPlayedForCurrentBoss_ = true;
}

void BossNamePresentation::ApplyTextAppearance(
    Text& text,
    const Vector4& fillColor,
    const Vector4& outlineColor,
    const Vector4& shadowColor,
    float alpha) const
{
    const float a = Clamp01(alpha);
    text.SetColor({ fillColor.x, fillColor.y, fillColor.z, fillColor.w * a });
    text.SetOutlineColor({ outlineColor.x, outlineColor.y, outlineColor.z, outlineColor.w * a });
    text.SetShadowColor({ shadowColor.x, shadowColor.y, shadowColor.z, shadowColor.w * a });
}

void BossNamePresentation::Update(const BaseBoss* boss, float deltaTimeSeconds)
{
    if (!isInitialized_) {
        return;
    }

    if (boss != trackedBoss_) {
        trackedBoss_ = boss;
        hasPlayedForCurrentBoss_ = false;
        isPlaying_ = false;
        isForegroundOverlayVisible_ = false;
        elapsedSeconds_ = 0.0f;
    }

    if (boss == nullptr) {
        return;
    }

    if (!hasPlayedForCurrentBoss_ && boss->ShouldTriggerNamePresentation()) {
        StartForBoss(*boss);
    }

    if (!isPlaying_) {
        return;
    }

    const auto& cfg = UiConfigLoader::Get().bossNamePresentation;
    const float dt = (std::max)(0.0f, deltaTimeSeconds);
    elapsedSeconds_ += dt;

    if (elapsedSeconds_ >= cfg.totalDurationSeconds) {
        isPlaying_ = false;
        isForegroundOverlayVisible_ = false;
        return;
    }

    const float t = elapsedSeconds_;

    // 1. 退場（後演出：2.15〜2.60秒）
    //    前半で歯車がロック解除逆回転しつつライン収縮、後半でバナーが中央のシアン閃光ラインへ圧縮格納される。
    const float exitProgress = NormalizedRange(t, cfg.holdEndSeconds, cfg.totalDurationSeconds);
    const bool isExiting = t >= cfg.holdEndSeconds;
    const float exitCollapse = EaseInCubic(NormalizedRange(exitProgress, cfg.exitCollapseStartRatio, cfg.exitCollapseEndRatio));
    const float exitAlphaFactor = 1.0f - EaseInCubic(NormalizedRange(exitProgress, 0.0f, cfg.exitAlphaEndRatio));
    const float exitShutterHeight = 1.0f - cfg.exitShutterCollapseScale * exitCollapse;
    const float exitFlashEnvelope = isExiting
        ? std::sin(NormalizedRange(exitProgress, cfg.exitFlashStartRatio, 1.0f) * std::numbers::pi_v<float>)
        : 0.0f;

    // 2. バナー登場（シャッター展開：0.0〜0.28秒）
    const float openProgress = EaseOutQuint(NormalizedRange(t, 0.0f, cfg.bannerOpenDurationSeconds));
    const float shutterHeightFactor = (cfg.bannerShutterMinHeightRatio + cfg.bannerShutterOpenHeightRatio * openProgress) * exitShutterHeight;
    const float bannerAlphaFactor = EaseOutCubic(NormalizedRange(t, 0.0f, cfg.bannerFadeInDurationSeconds)) *
        (1.0f - EaseInCubic(NormalizedRange(exitProgress, cfg.bannerFadeOutStartRatio, 1.0f)));

    // 3. 歯車の出現（0.0〜0.22秒）＆回転速度遷移（退場時は逆回転ブースト）
    const float gearInProgress = NormalizedRange(t, 0.0f, cfg.gearInEndSeconds);
    const float gearScale = (cfg.gearStartScale + cfg.gearScaleGain * EaseOutBack(gearInProgress)) *
        (cfg.gearExitMinScale + cfg.gearExitScaleGain * exitAlphaFactor);
    const float gearAlpha = EaseOutCubic(gearInProgress) * exitAlphaFactor;

    const float impactElapsed = t - cfg.nameSlamEndSeconds;
    float impactShakeX = 0.0f;
    float impactShakeY = 0.0f;
    float impactFlash = 0.0f;
    float impactShockProgress = 0.0f;
    bool isImpactShockActive = false;
    if (impactElapsed >= 0.0f && impactElapsed < cfg.impactShockDurationSeconds) {
        impactShockProgress = Clamp01(impactElapsed / cfg.impactShockDurationSeconds);
        isImpactShockActive = true;
        const float decay = 1.0f - Clamp01(impactElapsed / cfg.impactFlashDecaySeconds);
        impactFlash = decay * decay;
        impactShakeX = std::sin(impactElapsed * cfg.impactShakeFreqX) * cfg.impactShakeAmpX * decay;
        impactShakeY = std::cos(impactElapsed * cfg.impactShakeFreqY) * cfg.impactShakeAmpY * decay;
    }

    float spinSpeed = cfg.gearSlowSpinRadPerSec;
    if (t < cfg.nameSlamEndSeconds) {
        spinSpeed = cfg.gearFastSpinRadPerSec;
    } else if (impactElapsed >= 0.0f && impactElapsed < cfg.impactSpinBoostDurationSeconds) {
        spinSpeed = cfg.gearSlowSpinRadPerSec + cfg.impactSpinBoostRadPerSec * (1.0f - impactElapsed / cfg.impactSpinBoostDurationSeconds);
    } else if (isExiting) {
        // 退場開始時に逆回転でロック解除する動き
        spinSpeed = -cfg.gearFastSpinRadPerSec * (cfg.exitReverseSpinBaseRatio + cfg.exitReverseSpinAccelRatio * exitProgress);
    }
    gearAngleRadians_ += spinSpeed * dt;
    crestGearAngleRadians_ += (isExiting ? cfg.crestGearExitSpinRadPerSec : cfg.crestGearIdleSpinRadPerSec) * dt;

    // 4. 装飾ラインの展開（0.22〜0.42秒）と退場時の高速収縮
    const float lineExpandProgress = EaseOutCubic(NormalizedRange(t, cfg.gearInEndSeconds, cfg.lineExpandEndSeconds));
    const float lineRetractFactor = 1.0f - EaseInCubic(NormalizedRange(exitProgress, 0.0f, cfg.lineRetractEndRatio));
    const float lineFactor = lineExpandProgress * lineRetractFactor;

    // 5. メイン名（GEARNAKE）の叩きつけ（0.42〜0.62秒）
    const float slamProgress = NormalizedRange(t, cfg.lineExpandEndSeconds, cfg.nameSlamEndSeconds);
    const bool isNameVisible = t >= cfg.lineExpandEndSeconds;
    const float slamEase = EaseInCubic(slamProgress);
    const float mainScale = isNameVisible
        ? (cfg.mainSlamStartScale + (1.0f - cfg.mainSlamStartScale) * slamEase)
        : cfg.mainSlamStartScale;
    const float mainTextExitAlpha = 1.0f - EaseInCubic(NormalizedRange(exitProgress, 0.0f, cfg.mainTextExitEndRatio));
    const float mainAlpha = isNameVisible ? (EaseOutCubic(Clamp01(slamProgress * cfg.mainAlphaSlamSpeed)) * mainTextExitAlpha) : 0.0f;

    // 6. 二つ名とカタカナのフェードイン（0.62〜0.84秒）
    const float subFadeProgress = EaseOutCubic(NormalizedRange(t, cfg.nameSlamEndSeconds, cfg.subFadeEndSeconds));
    const float subAlpha = subFadeProgress * mainTextExitAlpha;

    // 7. ダブル光スウィープ（0.84〜1.32秒）
    const float sweep1End = cfg.sweepEndSeconds - cfg.sweep1EarlyEndSeconds;
    const float sweep1Progress = NormalizedRange(t, cfg.sweepStartSeconds, sweep1End);
    const bool isSweep1Active = t >= cfg.sweepStartSeconds && t <= sweep1End;
    const float sweep1Envelope = isSweep1Active ? std::sin(sweep1Progress * std::numbers::pi_v<float>) : 0.0f;

    const float sweep2Start = cfg.sweepStartSeconds + cfg.sweep2DelaySeconds;
    const float sweep2Progress = NormalizedRange(t, sweep2Start, cfg.sweepEndSeconds);
    const bool isSweep2Active = t >= sweep2Start && t <= cfg.sweepEndSeconds;
    const float sweep2Envelope = isSweep2Active ? std::sin(sweep2Progress * std::numbers::pi_v<float>) : 0.0f;

    isForegroundOverlayVisible_ = isSweep1Active || isSweep2Active || (exitFlashEnvelope > kForegroundFlashThreshold);

    // 維持中のシアン脈動
    const float cyanPulse = cfg.cyanPulseBase + cfg.cyanPulseAmp * std::sin(t * cfg.cyanPulseFreq);

    // 画面レイアウト座標計算（下から25%がデフォルト）
    const float screenWidth = static_cast<float>(WinApp::kClientWidth);
    const float screenHeight = static_cast<float>(WinApp::kClientHeight);
    const float centerX = screenWidth * 0.5f + impactShakeX;
    const float centerY = screenHeight * cfg.centerYRatio + impactShakeY;

    // ラインと歯車の横配置（文字幅に合わせて干渉しないように確保）
    const float lineInnerHalfGap = baseMainHalfWidth_ + cfg.lineInnerGapPadding;
    const float lineOuterHalfSpan = (std::max)(cfg.lineMaxHalfWidth, lineInnerHalfGap + cfg.lineMinOuterSpanPadding);
    const float maxLineSegmentLength = (std::max)(cfg.minLineSegmentLength, lineOuterHalfSpan - lineInnerHalfGap);
    const float currentLineLength = maxLineSegmentLength * lineFactor;
    const float gearDistanceFromCenter = (lineOuterHalfSpan + cfg.gearOffsetFromLine) *
        (cfg.gearDistanceBaseRatio + cfg.gearDistanceOpenRatio * openProgress);

    // ── 多層装甲バナー背景（濃いミッドナイトネイビー） ──
    const float currentBannerWidth = cfg.backdropWidth * (cfg.bannerWidthStartRatio + cfg.bannerWidthOpenRatio * openProgress) *
        (1.0f - cfg.bannerWidthExitShrink * exitCollapse);
    const float currentBannerHeight = cfg.backdropHeight * shutterHeightFactor;
    const float outerWingWidth = (cfg.backdropWidth + cfg.wingExtraWidth) * (0.5f + 0.5f * lineExpandProgress) *
        (1.0f - cfg.outerWingWidthExitShrink * exitCollapse);
    const float outerWingHeight = currentBannerHeight * cfg.outerWingHeightRatio;

    backdropOuterSprite_->SetPosition({ centerX, centerY });
    backdropOuterSprite_->SetSize({ outerWingWidth, outerWingHeight });
    backdropOuterSprite_->SetColor({
        cfg.backdropOuterColor.x, cfg.backdropOuterColor.y, cfg.backdropOuterColor.z,
        cfg.backdropOuterColor.w * bannerAlphaFactor
    });
    backdropOuterSprite_->Update();

    backdropSprite_->SetPosition({ centerX, centerY });
    backdropSprite_->SetSize({ currentBannerWidth, currentBannerHeight });
    backdropSprite_->SetColor({
        cfg.backdropColor.x, cfg.backdropColor.y, cfg.backdropColor.z,
        cfg.backdropColor.w * bannerAlphaFactor
    });
    backdropSprite_->Update();

    backdropInnerPanelSprite_->SetPosition({ centerX, centerY });
    backdropInnerPanelSprite_->SetSize({ currentBannerWidth * cfg.innerPanelWidthRatio, currentBannerHeight * cfg.innerPanelHeightRatio });
    backdropInnerPanelSprite_->SetColor({
        cfg.backdropOuterColor.x * cfg.innerPanelRgbDarken,
        cfg.backdropOuterColor.y * cfg.innerPanelRgbDarken,
        cfg.backdropOuterColor.z * cfg.innerPanelBlueDarken,
        cfg.innerPanelAlpha * bannerAlphaFactor
    });
    backdropInnerPanelSprite_->Update();

    // 中央背面の巨大透かし歯車クレスト
    const float crestSize = cfg.crestGearSize * (cfg.crestBaseScaleRatio + cfg.crestOpenScaleRatio * openProgress) *
        (1.0f - cfg.crestExitShrinkRatio * exitCollapse);
    const float crestAlpha = (cfg.crestPulseAlpha * cyanPulse + cfg.crestImpactAlpha * impactFlash) * bannerAlphaFactor * exitAlphaFactor;
    crestGearSprite_->SetPosition({ centerX, centerY });
    crestGearSprite_->SetSize({ crestSize, crestSize * shutterHeightFactor });
    crestGearSprite_->SetRotation(crestGearAngleRadians_);
    crestGearSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, crestAlpha });
    crestGearSprite_->Update();

    // バナー左右端の斜めカット装飾スラッシュ
    const float slashXOffset = currentBannerWidth * 0.5f + cfg.slashBannerMarginX;
    const float slashHeight = currentBannerHeight * cfg.slashHeightRatio;
    const float slashAlpha = cfg.slashAlpha * lineFactor;
    leftSlashAccentSprite_->SetPosition({ centerX - slashXOffset, centerY });
    leftSlashAccentSprite_->SetSize({ cfg.slashWidth, slashHeight });
    leftSlashAccentSprite_->SetRotation(cfg.slashTiltRadians);
    leftSlashAccentSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, slashAlpha });
    leftSlashAccentSprite_->Update();

    rightSlashAccentSprite_->SetPosition({ centerX + slashXOffset, centerY });
    rightSlashAccentSprite_->SetSize({ cfg.slashWidth, slashHeight });
    rightSlashAccentSprite_->SetRotation(-cfg.slashTiltRadians);
    rightSlashAccentSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, slashAlpha });
    rightSlashAccentSprite_->Update();

    // ── 上下の二重フレーム（外側ゴールド＋内側シアン発光） ──
    const float halfBannerH = currentBannerHeight * 0.5f;
    const float goldBorderWidth = currentBannerWidth * cfg.goldBorderWidthRatio * lineFactor;
    const float goldBorderAlpha = (cfg.goldBorderBaseAlpha + cfg.goldBorderImpactAlpha * impactFlash) * bannerAlphaFactor * lineRetractFactor;
    topGoldBorderSprite_->SetPosition({ centerX, centerY - halfBannerH });
    topGoldBorderSprite_->SetSize({ goldBorderWidth, 2.0f });
    topGoldBorderSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, goldBorderAlpha });
    topGoldBorderSprite_->Update();

    bottomGoldBorderSprite_->SetPosition({ centerX, centerY + halfBannerH });
    bottomGoldBorderSprite_->SetSize({ goldBorderWidth, 2.0f });
    bottomGoldBorderSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, goldBorderAlpha });
    bottomGoldBorderSprite_->Update();

    const float accentLineWidth = currentBannerWidth * cfg.accentLineWidthRatio * lineFactor;
    const float accentAlpha = (cfg.accentPulseAlpha * cyanPulse + cfg.accentImpactAlpha * impactFlash) * bannerAlphaFactor;
    topAccentLineSprite_->SetPosition({ centerX, centerY - halfBannerH + cfg.accentLineInsetY * shutterHeightFactor });
    topAccentLineSprite_->SetSize({ accentLineWidth, cfg.subLineThickness });
    topAccentLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, accentAlpha });
    topAccentLineSprite_->Update();

    bottomAccentLineSprite_->SetPosition({ centerX, centerY + halfBannerH - cfg.accentLineInsetY * shutterHeightFactor });
    bottomAccentLineSprite_->SetSize({ accentLineWidth, cfg.subLineThickness });
    bottomAccentLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, accentAlpha });
    bottomAccentLineSprite_->Update();

    // 四隅のL字ブラケット（左上・右上・左下・右下）
    const float bracketLen = cfg.cornerBracketLength * lineFactor;
    const float bracketThick = cfg.cornerBracketThickness;
    const float halfBannerW = currentBannerWidth * 0.5f;
    const Vector4 bracketColor { cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, cfg.cornerBracketAlpha * lineFactor };
    const float signs[4][2] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { -1.0f, 1.0f }, { 1.0f, 1.0f } };
    for (int i = 0; i < 4; ++i) {
        const float sx = signs[i][0];
        const float sy = signs[i][1];
        const float cornerX = centerX + sx * halfBannerW;
        const float cornerY = centerY + sy * halfBannerH;
        // 横棒
        cornerBrackets_[i * 2]->SetPosition({ cornerX - sx * (bracketLen * 0.5f), cornerY });
        cornerBrackets_[i * 2]->SetSize({ bracketLen, bracketThick });
        cornerBrackets_[i * 2]->SetColor(bracketColor);
        cornerBrackets_[i * 2]->Update();
        // 縦棒
        const float vertLen = bracketLen * shutterHeightFactor;
        cornerBrackets_[i * 2 + 1]->SetPosition({ cornerX, cornerY - sy * (vertLen * 0.5f) });
        cornerBrackets_[i * 2 + 1]->SetSize({ bracketThick, vertLen });
        cornerBrackets_[i * 2 + 1]->SetColor(bracketColor);
        cornerBrackets_[i * 2 + 1]->Update();
    }

    // ── メイン名左右の複線装飾ライン ──
    const float leftLineAnchorX = centerX - lineInnerHalfGap;
    const float rightLineAnchorX = centerX + lineInnerHalfGap;
    const float subLineLen = currentLineLength * cfg.subLineLengthRatio;
    const float subLineGapY = cfg.subLineGapY * shutterHeightFactor;
    const Vector4 subLineColor { cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, cfg.subLineAlpha * lineFactor };

    leftLineSprite_->SetPosition({ leftLineAnchorX, centerY });
    leftLineSprite_->SetSize({ currentLineLength, cfg.lineThickness });
    leftLineSprite_->SetColor({ cfg.lineMetalColor.x, cfg.lineMetalColor.y, cfg.lineMetalColor.z, cfg.lineMetalColor.w * lineFactor });
    leftLineSprite_->Update();

    rightLineSprite_->SetPosition({ rightLineAnchorX, centerY });
    rightLineSprite_->SetSize({ currentLineLength, cfg.lineThickness });
    rightLineSprite_->SetColor({ cfg.lineMetalColor.x, cfg.lineMetalColor.y, cfg.lineMetalColor.z, cfg.lineMetalColor.w * lineFactor });
    rightLineSprite_->Update();

    leftSubLineTopSprite_->SetPosition({ leftLineAnchorX, centerY - subLineGapY });
    leftSubLineTopSprite_->SetSize({ subLineLen, cfg.decorSubLineThickness });
    leftSubLineTopSprite_->SetColor(subLineColor);
    leftSubLineTopSprite_->Update();

    leftSubLineBottomSprite_->SetPosition({ leftLineAnchorX, centerY + subLineGapY });
    leftSubLineBottomSprite_->SetSize({ subLineLen, cfg.decorSubLineThickness });
    leftSubLineBottomSprite_->SetColor(subLineColor);
    leftSubLineBottomSprite_->Update();

    rightSubLineTopSprite_->SetPosition({ rightLineAnchorX, centerY - subLineGapY });
    rightSubLineTopSprite_->SetSize({ subLineLen, cfg.decorSubLineThickness });
    rightSubLineTopSprite_->SetColor(subLineColor);
    rightSubLineTopSprite_->Update();

    rightSubLineBottomSprite_->SetPosition({ rightLineAnchorX, centerY + subLineGapY });
    rightSubLineBottomSprite_->SetSize({ subLineLen, cfg.decorSubLineThickness });
    rightSubLineBottomSprite_->SetColor(subLineColor);
    rightSubLineBottomSprite_->Update();

    const float glowLineAlpha = (cfg.glowLinePulseAlpha * cyanPulse + cfg.glowLineImpactAlpha * impactFlash) * lineFactor;
    leftGlowLineSprite_->SetPosition({ leftLineAnchorX, centerY });
    leftGlowLineSprite_->SetSize({ currentLineLength, cfg.lineThickness * cfg.glowLineThicknessMultiplier });
    leftGlowLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, glowLineAlpha * cfg.glowLineAlphaScale });
    leftGlowLineSprite_->Update();

    rightGlowLineSprite_->SetPosition({ rightLineAnchorX, centerY });
    rightGlowLineSprite_->SetSize({ currentLineLength, cfg.lineThickness * cfg.glowLineThicknessMultiplier });
    rightGlowLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, glowLineAlpha * cfg.glowLineAlphaScale });
    rightGlowLineSprite_->Update();

    // ── 左右の噛み合う二重歯車機構 ──
    const Vector2 leftGearPos { centerX - gearDistanceFromCenter, centerY };
    const Vector2 rightGearPos { centerX + gearDistanceFromCenter, centerY };
    const float currentGearSize = cfg.gearSize * gearScale;
    const float currentSubGearSize = cfg.subGearSize * gearScale;
    const float currentGearGlowSize = cfg.gearGlowSize * gearScale *
        (cfg.gearGlowBaseScale + cfg.gearGlowPulseScale * cyanPulse + cfg.gearGlowImpactScale * impactFlash);
    const float gearGlowAlpha = (cfg.gearGlowPulseAlpha * cyanPulse + cfg.gearGlowImpactAlpha * impactFlash) * gearAlpha;
    const float diamondBackdropSize = currentGearSize * cfg.gearDiamondBackdropScale;

    leftGearBackdropSprite_->SetPosition(leftGearPos);
    leftGearBackdropSprite_->SetSize({ diamondBackdropSize, diamondBackdropSize });
    leftGearBackdropSprite_->SetRotation(kDiamondRotationRadians);
    leftGearBackdropSprite_->SetColor({ cfg.backdropOuterColor.x, cfg.backdropOuterColor.y, cfg.backdropOuterColor.z, cfg.gearBackdropAlpha * gearAlpha });
    leftGearBackdropSprite_->Update();

    rightGearBackdropSprite_->SetPosition(rightGearPos);
    rightGearBackdropSprite_->SetSize({ diamondBackdropSize, diamondBackdropSize });
    rightGearBackdropSprite_->SetRotation(kDiamondRotationRadians);
    rightGearBackdropSprite_->SetColor({ cfg.backdropOuterColor.x, cfg.backdropOuterColor.y, cfg.backdropOuterColor.z, cfg.gearBackdropAlpha * gearAlpha });
    rightGearBackdropSprite_->Update();

    leftGearGlowSprite_->SetPosition(leftGearPos);
    leftGearGlowSprite_->SetSize({ currentGearGlowSize, currentGearGlowSize });
    leftGearGlowSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, gearGlowAlpha });
    leftGearGlowSprite_->Update();

    rightGearGlowSprite_->SetPosition(rightGearPos);
    rightGearGlowSprite_->SetSize({ currentGearGlowSize, currentGearGlowSize });
    rightGearGlowSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, gearGlowAlpha });
    rightGearGlowSprite_->Update();

    // 噛み合う小歯車（メイン歯車の斜め内上・逆回転 1.65倍速）
    const float subGearOffsetX = currentGearSize * 0.5f;
    const float subGearOffsetY = -currentGearSize * cfg.subGearOffsetYRatio * shutterHeightFactor;
    const Vector4 currentSubGearColor {
        Clamp01(cfg.subGearColor.x + cfg.subGearImpactColorBoost * impactFlash),
        Clamp01(cfg.subGearColor.y + cfg.subGearImpactColorBoost * impactFlash),
        Clamp01(cfg.subGearColor.z + cfg.subGearImpactColorBoost * impactFlash),
        cfg.subGearColor.w * gearAlpha
    };
    leftSubGearSprite_->SetPosition({ leftGearPos.x + subGearOffsetX, leftGearPos.y + subGearOffsetY });
    leftSubGearSprite_->SetSize({ currentSubGearSize, currentSubGearSize });
    leftSubGearSprite_->SetRotation(-gearAngleRadians_ * cfg.subGearSpinRatio);
    leftSubGearSprite_->SetColor(currentSubGearColor);
    leftSubGearSprite_->Update();

    rightSubGearSprite_->SetPosition({ rightGearPos.x - subGearOffsetX, rightGearPos.y + subGearOffsetY });
    rightSubGearSprite_->SetSize({ currentSubGearSize, currentSubGearSize });
    rightSubGearSprite_->SetRotation(gearAngleRadians_ * cfg.subGearSpinRatio);
    rightSubGearSprite_->SetColor(currentSubGearColor);
    rightSubGearSprite_->Update();

    const Vector4 currentGearColor {
        Clamp01(cfg.gearColor.x + cfg.mainGearImpactColorBoost * impactFlash),
        Clamp01(cfg.gearColor.y + cfg.mainGearImpactColorBoost * impactFlash),
        Clamp01(cfg.gearColor.z + cfg.mainGearImpactColorBoost * impactFlash),
        cfg.gearColor.w * gearAlpha
    };
    leftGearSprite_->SetPosition(leftGearPos);
    leftGearSprite_->SetSize({ currentGearSize, currentGearSize });
    leftGearSprite_->SetRotation(gearAngleRadians_);
    leftGearSprite_->SetColor(currentGearColor);
    leftGearSprite_->Update();

    rightGearSprite_->SetPosition(rightGearPos);
    rightGearSprite_->SetSize({ currentGearSize, currentGearSize });
    rightGearSprite_->SetRotation(-gearAngleRadians_);
    rightGearSprite_->SetColor(currentGearColor);
    rightGearSprite_->Update();

    // ── 二つ名装飾（── ◇ 海淵の機械大蛇 ◇ ──） ──
    const float titleSlideY = (1.0f - subFadeProgress) * cfg.subTextSlideOffsetY;
    const float titleY = centerY + cfg.titleOffsetY * shutterHeightFactor + titleSlideY;
    const float diamondAlpha = hasTitleText_ ? subAlpha : 0.0f;
    const float diamondOffsetX = baseTitleHalfWidth_ + cfg.titleDiamondGapX;
    const float titleLineLen = cfg.titleLineMaxLength * subFadeProgress * lineRetractFactor;

    leftDiamondSprite_->SetPosition({ centerX - diamondOffsetX, titleY });
    leftDiamondSprite_->SetSize({ cfg.diamondSize, cfg.diamondSize });
    leftDiamondSprite_->SetRotation(kDiamondRotationRadians);
    leftDiamondSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, diamondAlpha * cfg.titleDiamondAlphaScale });
    leftDiamondSprite_->Update();

    rightDiamondSprite_->SetPosition({ centerX + diamondOffsetX, titleY });
    rightDiamondSprite_->SetSize({ cfg.diamondSize, cfg.diamondSize });
    rightDiamondSprite_->SetRotation(kDiamondRotationRadians);
    rightDiamondSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, diamondAlpha * cfg.titleDiamondAlphaScale });
    rightDiamondSprite_->Update();

    leftTitleLineSprite_->SetPosition({ centerX - diamondOffsetX - cfg.titleLineDiamondGapX, titleY });
    leftTitleLineSprite_->SetSize({ titleLineLen, cfg.titleLineThickness });
    leftTitleLineSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, diamondAlpha * cfg.titleLineAlphaScale });
    leftTitleLineSprite_->Update();

    rightTitleLineSprite_->SetPosition({ centerX + diamondOffsetX + cfg.titleLineDiamondGapX, titleY });
    rightTitleLineSprite_->SetSize({ titleLineLen, cfg.titleLineThickness });
    rightTitleLineSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, diamondAlpha * cfg.titleLineAlphaScale });
    rightTitleLineSprite_->Update();

    // ── インパクト水平衝撃波（叩きつけ着地時） ──
    const float shockWidth = (cfg.backdropWidth * cfg.shockBaseWidthRatio) + (screenWidth * cfg.shockExpandScreenRatio) * EaseOutCubic(impactShockProgress);
    const float shockHeight = cfg.shockMaxExtraHeight * (1.0f - impactShockProgress) + 2.0f;
    const float shockAlpha = isImpactShockActive ? (1.0f - impactShockProgress) * cfg.shockAlpha : 0.0f;
    impactShockLineSprite_->SetPosition({ centerX, centerY });
    impactShockLineSprite_->SetSize({ shockWidth, shockHeight });
    impactShockLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, shockAlpha });
    impactShockLineSprite_->Update();

    // ── ダブル光スウィープ（0.84〜1.32秒） ──
    const float sweepHalfTravel = baseMainHalfWidth_ + cfg.sweepHalfTravelPadding;
    const float sweep1X = centerX - sweepHalfTravel + (sweepHalfTravel * 2.0f) * EaseOutCubic(sweep1Progress);
    lightSweepSprite_->SetPosition({ sweep1X, centerY });
    lightSweepSprite_->SetSize({ cfg.sweep1Width, cfg.mainFontSize * cfg.sweep1HeightFontRatio });
    lightSweepSprite_->SetRotation(cfg.sweepTiltRadians);
    lightSweepSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, sweep1Envelope * cfg.sweep1Alpha * exitAlphaFactor });
    lightSweepSprite_->Update();

    lightSweepCoreSprite_->SetPosition({ sweep1X, centerY });
    lightSweepCoreSprite_->SetSize({ cfg.sweepCoreWidth, cfg.mainFontSize * cfg.sweepCoreHeightFontRatio });
    lightSweepCoreSprite_->SetRotation(cfg.sweepTiltRadians);
    lightSweepCoreSprite_->SetColor({ 1.0f, 1.0f, 1.0f, sweep1Envelope * cfg.sweepCoreAlpha * exitAlphaFactor });
    lightSweepCoreSprite_->Update();

    const float sweep2X = centerX - sweepHalfTravel + (sweepHalfTravel * 2.0f) * EaseOutCubic(sweep2Progress);
    lightSweepTrailSprite_->SetPosition({ sweep2X, centerY });
    lightSweepTrailSprite_->SetSize({ cfg.sweepTrailWidth, cfg.mainFontSize * cfg.sweepTrailHeightFontRatio });
    lightSweepTrailSprite_->SetRotation(cfg.sweepTiltRadians);
    lightSweepTrailSprite_->SetColor({ cfg.sweepTrailRgb.x, cfg.sweepTrailRgb.y, cfg.sweepTrailRgb.z, sweep2Envelope * cfg.sweepTrailAlpha * exitAlphaFactor });
    lightSweepTrailSprite_->Update();

    // ── 退場シャットダウン閃光ライン（後演出の締め） ──
    const float exitFlashWidth = currentBannerWidth *
        (cfg.exitFlashWidthStartRatio - cfg.exitFlashWidthShrinkRatio * NormalizedRange(exitProgress, cfg.exitFlashShrinkStartRatio, 1.0f));
    const float exitFlashHeight = 2.0f + cfg.exitFlashExtraHeight * exitFlashEnvelope;
    exitFlashLineSprite_->SetPosition({ centerX, centerY });
    exitFlashLineSprite_->SetSize({ exitFlashWidth, exitFlashHeight });
    exitFlashLineSprite_->SetColor({
        cfg.exitFlashRedBase + cfg.exitFlashRedBoost * exitFlashEnvelope,
        cfg.exitFlashGreen,
        1.0f,
        exitFlashEnvelope * cfg.exitFlashAlpha
    });
    exitFlashLineSprite_->Update();

    // ── テキスト更新 ──
    const float targetMainFontSize = cfg.mainFontSize * mainScale;
    if (std::fabs(targetMainFontSize - lastAppliedMainFontSize_) > kFontSizeChangeEpsilon) {
        mainNameText_->SetFontSize(targetMainFontSize);
        lastAppliedMainFontSize_ = targetMainFontSize;
    }
    const float textFlash = Clamp01(impactFlash + sweep1Envelope * cfg.textSweepFlashWeight + exitFlashEnvelope * cfg.textExitFlashWeight);
    const Vector4 flashedMainColor {
        Clamp01(cfg.mainTextColor.x + (1.0f - cfg.mainTextColor.x) * textFlash),
        Clamp01(cfg.mainTextColor.y + (1.0f - cfg.mainTextColor.y) * textFlash),
        Clamp01(cfg.mainTextColor.z + (1.0f - cfg.mainTextColor.z) * textFlash),
        cfg.mainTextColor.w
    };
    mainNameText_->SetPosition({ centerX, centerY });
    ApplyTextAppearance(*mainNameText_, flashedMainColor, cfg.outlineColor, cfg.shadowColor, mainAlpha);
    mainNameText_->Update();

    if (hasTitleText_) {
        titleText_->SetPosition({ centerX, titleY });
        ApplyTextAppearance(*titleText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, subAlpha);
        titleText_->Update();
    }

    if (hasSubtitleText_) {
        const float subtitleSlideY = -(1.0f - subFadeProgress) * cfg.subTextSlideOffsetY;
        subtitleText_->SetPosition({ centerX, centerY + cfg.subtitleOffsetY * shutterHeightFactor + subtitleSlideY });
        ApplyTextAppearance(*subtitleText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, subAlpha * cfg.subtitleAlphaScale);
        subtitleText_->Update();
    }
}

void BossNamePresentation::DrawSprites()
{
    if (!isInitialized_ || !isPlaying_) {
        return;
    }

    backdropOuterSprite_->Draw();
    backdropSprite_->Draw();
    backdropInnerPanelSprite_->Draw();
    crestGearSprite_->Draw();
    leftSlashAccentSprite_->Draw();
    rightSlashAccentSprite_->Draw();

    topGoldBorderSprite_->Draw();
    bottomGoldBorderSprite_->Draw();
    topAccentLineSprite_->Draw();
    bottomAccentLineSprite_->Draw();
    for (const auto& bracket : cornerBrackets_) {
        bracket->Draw();
    }

    leftGlowLineSprite_->Draw();
    rightGlowLineSprite_->Draw();
    leftSubLineTopSprite_->Draw();
    leftSubLineBottomSprite_->Draw();
    rightSubLineTopSprite_->Draw();
    rightSubLineBottomSprite_->Draw();
    leftLineSprite_->Draw();
    rightLineSprite_->Draw();

    leftGearBackdropSprite_->Draw();
    rightGearBackdropSprite_->Draw();
    leftGearGlowSprite_->Draw();
    rightGearGlowSprite_->Draw();
    leftSubGearSprite_->Draw();
    rightSubGearSprite_->Draw();
    leftGearSprite_->Draw();
    rightGearSprite_->Draw();

    if (hasTitleText_) {
        leftTitleLineSprite_->Draw();
        rightTitleLineSprite_->Draw();
        leftDiamondSprite_->Draw();
        rightDiamondSprite_->Draw();
    }

    impactShockLineSprite_->Draw();
}

void BossNamePresentation::DrawText()
{
    if (!isInitialized_ || !isPlaying_) {
        return;
    }

    if (hasTitleText_) {
        titleText_->Draw();
    }
    mainNameText_->Draw();
    if (hasSubtitleText_) {
        subtitleText_->Draw();
    }
}

void BossNamePresentation::DrawLightSweep()
{
    if (!isInitialized_ || !isPlaying_ || !isForegroundOverlayVisible_) {
        return;
    }

    lightSweepSprite_->Draw();
    lightSweepCoreSprite_->Draw();
    lightSweepTrailSprite_->Draw();
    exitFlashLineSprite_->Draw();
}
