// ボス登場時に機械仕掛けのエンブレムとボス名を画面下部へ演出表示するHUDコンポーネント。
#include "App/Game/UI/BossNamePresentation.h"

#include "App/Game/Boss/Common/BaseBoss.h"
#include "App/Game/Config/UiSettingsConfig.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/FontManager.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr const char* kWhiteTexturePath = "resources/Textures/white.png";
constexpr const char* kGearTexturePath = "resources/Textures/UI/HudBossGearIcon.png";
constexpr const char* kGlowTexturePath = "resources/Textures/UI/HudCircuitNodeGlow.png";

float Clamp01(float value)
{
    return std::clamp(value, 0.0f, 1.0f);
}

float NormalizedRange(float value, float start, float end)
{
    const float span = (std::max)(end - start, 0.0001f);
    return Clamp01((value - start) / span);
}

float EaseOutCubic(float t)
{
    const float u = 1.0f - Clamp01(t);
    return 1.0f - u * u * u;
}

float EaseInCubic(float t)
{
    const float clamped = Clamp01(t);
    return clamped * clamped * clamped;
}

float EaseOutQuint(float t)
{
    const float u = 1.0f - Clamp01(t);
    return 1.0f - u * u * u * u * u;
}

float EaseOutBack(float t)
{
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    const float u = Clamp01(t) - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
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
    const auto& cfg = GetUiSettingsConfig().bossNamePresentation;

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
    titleText_->SetOutlineWidth(1.2f);
    titleText_->SetShadowOffset({ 1.5f, 2.0f });
    ApplyTextAppearance(*titleText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, 0.0f);
    titleText_->SetText("海淵の機械大蛇");
    titleText_->Update();

    mainNameText_ = std::make_unique<Text>();
    mainNameText_->Initialize(fontPath);
    mainNameText_->SetAnchorPoint({ 0.5f, 0.5f });
    mainNameText_->SetHorizontalAlignment(TextHorizontalAlignment::Center);
    mainNameText_->SetFontSize(cfg.mainFontSize);
    mainNameText_->SetLetterSpacing(cfg.mainLetterSpacing);
    mainNameText_->SetOutlineWidth(2.4f);
    mainNameText_->SetShadowOffset({ 3.0f, 4.0f });
    ApplyTextAppearance(*mainNameText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, 0.0f);
    mainNameText_->SetText("GEARNAKE");
    mainNameText_->Update();

    subtitleText_ = std::make_unique<Text>();
    subtitleText_->Initialize(fontPath);
    subtitleText_->SetAnchorPoint({ 0.5f, 0.5f });
    subtitleText_->SetHorizontalAlignment(TextHorizontalAlignment::Center);
    subtitleText_->SetFontSize(cfg.subtitleFontSize);
    subtitleText_->SetLetterSpacing(cfg.subtitleLetterSpacing);
    subtitleText_->SetOutlineWidth(1.2f);
    subtitleText_->SetShadowOffset({ 1.5f, 2.0f });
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
    const auto& cfg = GetUiSettingsConfig().bossNamePresentation;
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
    baseMainHalfWidth_ = (std::max)(mainNameText_->Measure().x * 0.5f, 118.0f);
    lastAppliedMainFontSize_ = cfg.mainFontSize;

    titleText_->SetFontSize(cfg.titleFontSize);
    titleText_->SetLetterSpacing(cfg.titleLetterSpacing);
    titleText_->SetText(titleStr);
    titleText_->Update();
    baseTitleHalfWidth_ = (std::max)(titleText_->Measure().x * 0.5f, 64.0f);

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

    const auto& cfg = GetUiSettingsConfig().bossNamePresentation;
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
    const float exitCollapse = EaseInCubic(NormalizedRange(exitProgress, 0.15f, 0.85f));
    const float exitAlphaFactor = 1.0f - EaseInCubic(NormalizedRange(exitProgress, 0.0f, 0.78f));
    const float exitShutterHeight = 1.0f - 0.94f * exitCollapse;
    const float exitFlashEnvelope = isExiting
        ? std::sin(NormalizedRange(exitProgress, 0.35f, 1.0f) * std::numbers::pi_v<float>)
        : 0.0f;

    // 2. バナー登場（シャッター展開：0.0〜0.28秒）
    const float openProgress = EaseOutQuint(NormalizedRange(t, 0.0f, 0.28f));
    const float shutterHeightFactor = (0.04f + 0.96f * openProgress) * exitShutterHeight;
    const float bannerAlphaFactor = EaseOutCubic(NormalizedRange(t, 0.0f, 0.14f)) * (1.0f - EaseInCubic(NormalizedRange(exitProgress, 0.55f, 1.0f)));

    // 3. 歯車の出現（0.0〜0.22秒）＆回転速度遷移（退場時は逆回転ブースト）
    const float gearInProgress = NormalizedRange(t, 0.0f, cfg.gearInEndSeconds);
    const float gearScale = (0.22f + 0.78f * EaseOutBack(gearInProgress)) * (0.65f + 0.35f * exitAlphaFactor);
    const float gearAlpha = EaseOutCubic(gearInProgress) * exitAlphaFactor;

    const float impactElapsed = t - cfg.nameSlamEndSeconds;
    float impactShakeX = 0.0f;
    float impactShakeY = 0.0f;
    float impactFlash = 0.0f;
    float impactShockProgress = 0.0f;
    bool isImpactShockActive = false;
    if (impactElapsed >= 0.0f && impactElapsed < 0.24f) {
        impactShockProgress = Clamp01(impactElapsed / 0.24f);
        isImpactShockActive = true;
        const float decay = 1.0f - Clamp01(impactElapsed / 0.16f);
        impactFlash = decay * decay;
        impactShakeX = std::sin(impactElapsed * 125.0f) * 4.5f * decay;
        impactShakeY = std::cos(impactElapsed * 155.0f) * 3.0f * decay;
    }

    float spinSpeed = cfg.gearSlowSpinRadPerSec;
    if (t < cfg.nameSlamEndSeconds) {
        spinSpeed = cfg.gearFastSpinRadPerSec;
    } else if (impactElapsed >= 0.0f && impactElapsed < 0.20f) {
        spinSpeed = cfg.gearSlowSpinRadPerSec + 7.5f * (1.0f - impactElapsed / 0.20f);
    } else if (isExiting) {
        // 退場開始時に逆回転でロック解除する動き
        spinSpeed = -cfg.gearFastSpinRadPerSec * (0.45f + 0.90f * exitProgress);
    }
    gearAngleRadians_ += spinSpeed * dt;
    crestGearAngleRadians_ += (isExiting ? -1.8f : 0.28f) * dt;

    // 4. 装飾ラインの展開（0.22〜0.42秒）と退場時の高速収縮
    const float lineExpandProgress = EaseOutCubic(NormalizedRange(t, cfg.gearInEndSeconds, cfg.lineExpandEndSeconds));
    const float lineRetractFactor = 1.0f - EaseInCubic(NormalizedRange(exitProgress, 0.0f, 0.65f));
    const float lineFactor = lineExpandProgress * lineRetractFactor;

    // 5. メイン名（GEARNAKE）の叩きつけ（0.42〜0.62秒）
    const float slamProgress = NormalizedRange(t, cfg.lineExpandEndSeconds, cfg.nameSlamEndSeconds);
    const bool isNameVisible = t >= cfg.lineExpandEndSeconds;
    const float slamEase = EaseInCubic(slamProgress);
    const float mainScale = isNameVisible
        ? (cfg.mainSlamStartScale + (1.0f - cfg.mainSlamStartScale) * slamEase)
        : cfg.mainSlamStartScale;
    const float mainTextExitAlpha = 1.0f - EaseInCubic(NormalizedRange(exitProgress, 0.0f, 0.55f));
    const float mainAlpha = isNameVisible ? (EaseOutCubic(Clamp01(slamProgress * 1.45f)) * mainTextExitAlpha) : 0.0f;

    // 6. 二つ名とカタカナのフェードイン（0.62〜0.84秒）
    const float subFadeProgress = EaseOutCubic(NormalizedRange(t, cfg.nameSlamEndSeconds, cfg.subFadeEndSeconds));
    const float subAlpha = subFadeProgress * mainTextExitAlpha;

    // 7. ダブル光スウィープ（0.84〜1.32秒）
    const float sweep1Progress = NormalizedRange(t, cfg.sweepStartSeconds, cfg.sweepEndSeconds - 0.12f);
    const bool isSweep1Active = t >= cfg.sweepStartSeconds && t <= (cfg.sweepEndSeconds - 0.12f);
    const float sweep1Envelope = isSweep1Active ? std::sin(sweep1Progress * std::numbers::pi_v<float>) : 0.0f;

    const float sweep2Start = cfg.sweepStartSeconds + 0.14f;
    const float sweep2Progress = NormalizedRange(t, sweep2Start, cfg.sweepEndSeconds);
    const bool isSweep2Active = t >= sweep2Start && t <= cfg.sweepEndSeconds;
    const float sweep2Envelope = isSweep2Active ? std::sin(sweep2Progress * std::numbers::pi_v<float>) : 0.0f;

    isForegroundOverlayVisible_ = isSweep1Active || isSweep2Active || (exitFlashEnvelope > 0.01f);

    // 維持中のシアン脈動
    const float cyanPulse = 0.74f + 0.26f * std::sin(t * 5.6f);

    // 画面レイアウト座標計算（下から25%がデフォルト）
    const float screenWidth = static_cast<float>(WinApp::kClientWidth);
    const float screenHeight = static_cast<float>(WinApp::kClientHeight);
    const float centerX = screenWidth * 0.5f + impactShakeX;
    const float centerY = screenHeight * cfg.centerYRatio + impactShakeY;

    // ラインと歯車の横配置（文字幅に合わせて干渉しないように確保）
    const float lineInnerHalfGap = baseMainHalfWidth_ + 20.0f;
    const float lineOuterHalfSpan = (std::max)(cfg.lineMaxHalfWidth, lineInnerHalfGap + 74.0f);
    const float maxLineSegmentLength = (std::max)(28.0f, lineOuterHalfSpan - lineInnerHalfGap);
    const float currentLineLength = maxLineSegmentLength * lineFactor;
    const float gearDistanceFromCenter = (lineOuterHalfSpan + cfg.gearOffsetFromLine) * (0.86f + 0.14f * openProgress);

    // ── 多層装甲バナー背景（濃いミッドナイトネイビー） ──
    const float currentBannerWidth = cfg.backdropWidth * (0.55f + 0.45f * openProgress) * (1.0f - 0.18f * exitCollapse);
    const float currentBannerHeight = cfg.backdropHeight * shutterHeightFactor;
    const float outerWingWidth = (cfg.backdropWidth + cfg.wingExtraWidth) * (0.50f + 0.50f * lineExpandProgress) * (1.0f - 0.30f * exitCollapse);
    const float outerWingHeight = currentBannerHeight * 0.66f;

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
    backdropInnerPanelSprite_->SetSize({ currentBannerWidth * 0.86f, currentBannerHeight * 0.78f });
    backdropInnerPanelSprite_->SetColor({
        cfg.backdropOuterColor.x * 0.7f, cfg.backdropOuterColor.y * 0.7f, cfg.backdropOuterColor.z * 0.85f,
        0.58f * bannerAlphaFactor
    });
    backdropInnerPanelSprite_->Update();

    // 中央背面の巨大透かし歯車クレスト
    const float crestSize = cfg.crestGearSize * (0.75f + 0.25f * openProgress) * (1.0f - 0.25f * exitCollapse);
    const float crestAlpha = (0.14f * cyanPulse + 0.16f * impactFlash) * bannerAlphaFactor * exitAlphaFactor;
    crestGearSprite_->SetPosition({ centerX, centerY });
    crestGearSprite_->SetSize({ crestSize, crestSize * shutterHeightFactor });
    crestGearSprite_->SetRotation(crestGearAngleRadians_);
    crestGearSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, crestAlpha });
    crestGearSprite_->Update();

    // バナー左右端の斜めカット装飾スラッシュ
    const float slashXOffset = currentBannerWidth * 0.5f + 12.0f;
    const float slashHeight = currentBannerHeight * 0.74f;
    const float slashAlpha = 0.85f * lineFactor;
    leftSlashAccentSprite_->SetPosition({ centerX - slashXOffset, centerY });
    leftSlashAccentSprite_->SetSize({ 5.0f, slashHeight });
    leftSlashAccentSprite_->SetRotation(0.32f);
    leftSlashAccentSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, slashAlpha });
    leftSlashAccentSprite_->Update();

    rightSlashAccentSprite_->SetPosition({ centerX + slashXOffset, centerY });
    rightSlashAccentSprite_->SetSize({ 5.0f, slashHeight });
    rightSlashAccentSprite_->SetRotation(-0.32f);
    rightSlashAccentSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, slashAlpha });
    rightSlashAccentSprite_->Update();

    // ── 上下の二重フレーム（外側ゴールド＋内側シアン発光） ──
    const float halfBannerH = currentBannerHeight * 0.5f;
    const float goldBorderWidth = currentBannerWidth * 0.98f * lineFactor;
    const float goldBorderAlpha = (0.78f + 0.22f * impactFlash) * bannerAlphaFactor * lineRetractFactor;
    topGoldBorderSprite_->SetPosition({ centerX, centerY - halfBannerH });
    topGoldBorderSprite_->SetSize({ goldBorderWidth, 2.0f });
    topGoldBorderSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, goldBorderAlpha });
    topGoldBorderSprite_->Update();

    bottomGoldBorderSprite_->SetPosition({ centerX, centerY + halfBannerH });
    bottomGoldBorderSprite_->SetSize({ goldBorderWidth, 2.0f });
    bottomGoldBorderSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, goldBorderAlpha });
    bottomGoldBorderSprite_->Update();

    const float accentLineWidth = currentBannerWidth * 0.88f * lineFactor;
    const float accentAlpha = (0.58f * cyanPulse + 0.42f * impactFlash) * bannerAlphaFactor;
    topAccentLineSprite_->SetPosition({ centerX, centerY - halfBannerH + 5.0f * shutterHeightFactor });
    topAccentLineSprite_->SetSize({ accentLineWidth, cfg.subLineThickness });
    topAccentLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, accentAlpha });
    topAccentLineSprite_->Update();

    bottomAccentLineSprite_->SetPosition({ centerX, centerY + halfBannerH - 5.0f * shutterHeightFactor });
    bottomAccentLineSprite_->SetSize({ accentLineWidth, cfg.subLineThickness });
    bottomAccentLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, accentAlpha });
    bottomAccentLineSprite_->Update();

    // 四隅のL字ブラケット（左上・右上・左下・右下）
    const float bracketLen = 22.0f * lineFactor;
    const float bracketThick = 3.0f;
    const float halfBannerW = currentBannerWidth * 0.5f;
    const Vector4 bracketColor { cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, 0.92f * lineFactor };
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
    const float subLineLen = currentLineLength * 0.72f;
    const float subLineGapY = 7.0f * shutterHeightFactor;
    const Vector4 subLineColor { cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, 0.78f * lineFactor };

    leftLineSprite_->SetPosition({ leftLineAnchorX, centerY });
    leftLineSprite_->SetSize({ currentLineLength, cfg.lineThickness });
    leftLineSprite_->SetColor({ cfg.lineMetalColor.x, cfg.lineMetalColor.y, cfg.lineMetalColor.z, cfg.lineMetalColor.w * lineFactor });
    leftLineSprite_->Update();

    rightLineSprite_->SetPosition({ rightLineAnchorX, centerY });
    rightLineSprite_->SetSize({ currentLineLength, cfg.lineThickness });
    rightLineSprite_->SetColor({ cfg.lineMetalColor.x, cfg.lineMetalColor.y, cfg.lineMetalColor.z, cfg.lineMetalColor.w * lineFactor });
    rightLineSprite_->Update();

    leftSubLineTopSprite_->SetPosition({ leftLineAnchorX, centerY - subLineGapY });
    leftSubLineTopSprite_->SetSize({ subLineLen, 1.4f });
    leftSubLineTopSprite_->SetColor(subLineColor);
    leftSubLineTopSprite_->Update();

    leftSubLineBottomSprite_->SetPosition({ leftLineAnchorX, centerY + subLineGapY });
    leftSubLineBottomSprite_->SetSize({ subLineLen, 1.4f });
    leftSubLineBottomSprite_->SetColor(subLineColor);
    leftSubLineBottomSprite_->Update();

    rightSubLineTopSprite_->SetPosition({ rightLineAnchorX, centerY - subLineGapY });
    rightSubLineTopSprite_->SetSize({ subLineLen, 1.4f });
    rightSubLineTopSprite_->SetColor(subLineColor);
    rightSubLineTopSprite_->Update();

    rightSubLineBottomSprite_->SetPosition({ rightLineAnchorX, centerY + subLineGapY });
    rightSubLineBottomSprite_->SetSize({ subLineLen, 1.4f });
    rightSubLineBottomSprite_->SetColor(subLineColor);
    rightSubLineBottomSprite_->Update();

    const float glowLineAlpha = (0.62f * cyanPulse + 0.45f * impactFlash) * lineFactor;
    leftGlowLineSprite_->SetPosition({ leftLineAnchorX, centerY });
    leftGlowLineSprite_->SetSize({ currentLineLength, cfg.lineThickness * 2.8f });
    leftGlowLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, glowLineAlpha * 0.62f });
    leftGlowLineSprite_->Update();

    rightGlowLineSprite_->SetPosition({ rightLineAnchorX, centerY });
    rightGlowLineSprite_->SetSize({ currentLineLength, cfg.lineThickness * 2.8f });
    rightGlowLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, glowLineAlpha * 0.62f });
    rightGlowLineSprite_->Update();

    // ── 左右の噛み合う二重歯車機構 ──
    const Vector2 leftGearPos { centerX - gearDistanceFromCenter, centerY };
    const Vector2 rightGearPos { centerX + gearDistanceFromCenter, centerY };
    const float currentGearSize = cfg.gearSize * gearScale;
    const float currentSubGearSize = cfg.subGearSize * gearScale;
    const float currentGearGlowSize = cfg.gearGlowSize * gearScale * (0.94f + 0.08f * cyanPulse + 0.22f * impactFlash);
    const float gearGlowAlpha = (0.58f * cyanPulse + 0.42f * impactFlash) * gearAlpha;
    const float diamondBackdropSize = currentGearSize * 0.92f;

    leftGearBackdropSprite_->SetPosition(leftGearPos);
    leftGearBackdropSprite_->SetSize({ diamondBackdropSize, diamondBackdropSize });
    leftGearBackdropSprite_->SetRotation(std::numbers::pi_v<float> * 0.25f);
    leftGearBackdropSprite_->SetColor({ cfg.backdropOuterColor.x, cfg.backdropOuterColor.y, cfg.backdropOuterColor.z, 0.94f * gearAlpha });
    leftGearBackdropSprite_->Update();

    rightGearBackdropSprite_->SetPosition(rightGearPos);
    rightGearBackdropSprite_->SetSize({ diamondBackdropSize, diamondBackdropSize });
    rightGearBackdropSprite_->SetRotation(std::numbers::pi_v<float> * 0.25f);
    rightGearBackdropSprite_->SetColor({ cfg.backdropOuterColor.x, cfg.backdropOuterColor.y, cfg.backdropOuterColor.z, 0.94f * gearAlpha });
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
    const float subGearOffsetX = currentGearSize * 0.50f;
    const float subGearOffsetY = -currentGearSize * 0.42f * shutterHeightFactor;
    const Vector4 currentSubGearColor {
        std::clamp(cfg.subGearColor.x + 0.22f * impactFlash, 0.0f, 1.0f),
        std::clamp(cfg.subGearColor.y + 0.22f * impactFlash, 0.0f, 1.0f),
        std::clamp(cfg.subGearColor.z + 0.22f * impactFlash, 0.0f, 1.0f),
        cfg.subGearColor.w * gearAlpha
    };
    leftSubGearSprite_->SetPosition({ leftGearPos.x + subGearOffsetX, leftGearPos.y + subGearOffsetY });
    leftSubGearSprite_->SetSize({ currentSubGearSize, currentSubGearSize });
    leftSubGearSprite_->SetRotation(-gearAngleRadians_ * 1.65f);
    leftSubGearSprite_->SetColor(currentSubGearColor);
    leftSubGearSprite_->Update();

    rightSubGearSprite_->SetPosition({ rightGearPos.x - subGearOffsetX, rightGearPos.y + subGearOffsetY });
    rightSubGearSprite_->SetSize({ currentSubGearSize, currentSubGearSize });
    rightSubGearSprite_->SetRotation(gearAngleRadians_ * 1.65f);
    rightSubGearSprite_->SetColor(currentSubGearColor);
    rightSubGearSprite_->Update();

    const Vector4 currentGearColor {
        std::clamp(cfg.gearColor.x + 0.28f * impactFlash, 0.0f, 1.0f),
        std::clamp(cfg.gearColor.y + 0.28f * impactFlash, 0.0f, 1.0f),
        std::clamp(cfg.gearColor.z + 0.28f * impactFlash, 0.0f, 1.0f),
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
    const float titleSlideY = (1.0f - subFadeProgress) * 9.0f;
    const float titleY = centerY + cfg.titleOffsetY * shutterHeightFactor + titleSlideY;
    const float diamondAlpha = hasTitleText_ ? subAlpha : 0.0f;
    const float diamondOffsetX = baseTitleHalfWidth_ + 18.0f;
    const float titleLineLen = 44.0f * subFadeProgress * lineRetractFactor;
    const float diamondRotation = std::numbers::pi_v<float> * 0.25f;

    leftDiamondSprite_->SetPosition({ centerX - diamondOffsetX, titleY });
    leftDiamondSprite_->SetSize({ cfg.diamondSize, cfg.diamondSize });
    leftDiamondSprite_->SetRotation(diamondRotation);
    leftDiamondSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, diamondAlpha * 0.95f });
    leftDiamondSprite_->Update();

    rightDiamondSprite_->SetPosition({ centerX + diamondOffsetX, titleY });
    rightDiamondSprite_->SetSize({ cfg.diamondSize, cfg.diamondSize });
    rightDiamondSprite_->SetRotation(diamondRotation);
    rightDiamondSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, diamondAlpha * 0.95f });
    rightDiamondSprite_->Update();

    leftTitleLineSprite_->SetPosition({ centerX - diamondOffsetX - 10.0f, titleY });
    leftTitleLineSprite_->SetSize({ titleLineLen, 1.6f });
    leftTitleLineSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, diamondAlpha * 0.85f });
    leftTitleLineSprite_->Update();

    rightTitleLineSprite_->SetPosition({ centerX + diamondOffsetX + 10.0f, titleY });
    rightTitleLineSprite_->SetSize({ titleLineLen, 1.6f });
    rightTitleLineSprite_->SetColor({ cfg.gearColor.x, cfg.gearColor.y, cfg.gearColor.z, diamondAlpha * 0.85f });
    rightTitleLineSprite_->Update();

    // ── インパクト水平衝撃波（叩きつけ着地時） ──
    const float shockWidth = (cfg.backdropWidth * 0.6f) + (screenWidth * 0.65f) * EaseOutCubic(impactShockProgress);
    const float shockHeight = 14.0f * (1.0f - impactShockProgress) + 2.0f;
    const float shockAlpha = isImpactShockActive ? (1.0f - impactShockProgress) * 0.85f : 0.0f;
    impactShockLineSprite_->SetPosition({ centerX, centerY });
    impactShockLineSprite_->SetSize({ shockWidth, shockHeight });
    impactShockLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, shockAlpha });
    impactShockLineSprite_->Update();

    // ── ダブル光スウィープ（0.84〜1.32秒） ──
    const float sweepHalfTravel = baseMainHalfWidth_ + 110.0f;
    const float sweepTiltRadians = 0.28f;
    const float sweep1X = centerX - sweepHalfTravel + (sweepHalfTravel * 2.0f) * EaseOutCubic(sweep1Progress);
    lightSweepSprite_->SetPosition({ sweep1X, centerY });
    lightSweepSprite_->SetSize({ 66.0f, cfg.mainFontSize * 1.55f });
    lightSweepSprite_->SetRotation(sweepTiltRadians);
    lightSweepSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, sweep1Envelope * 0.48f * exitAlphaFactor });
    lightSweepSprite_->Update();

    lightSweepCoreSprite_->SetPosition({ sweep1X, centerY });
    lightSweepCoreSprite_->SetSize({ 20.0f, cfg.mainFontSize * 1.42f });
    lightSweepCoreSprite_->SetRotation(sweepTiltRadians);
    lightSweepCoreSprite_->SetColor({ 1.0f, 1.0f, 1.0f, sweep1Envelope * 0.92f * exitAlphaFactor });
    lightSweepCoreSprite_->Update();

    const float sweep2X = centerX - sweepHalfTravel + (sweepHalfTravel * 2.0f) * EaseOutCubic(sweep2Progress);
    lightSweepTrailSprite_->SetPosition({ sweep2X, centerY });
    lightSweepTrailSprite_->SetSize({ 11.0f, cfg.mainFontSize * 1.35f });
    lightSweepTrailSprite_->SetRotation(sweepTiltRadians);
    lightSweepTrailSprite_->SetColor({ 0.85f, 0.98f, 1.0f, sweep2Envelope * 0.72f * exitAlphaFactor });
    lightSweepTrailSprite_->Update();

    // ── 退場シャットダウン閃光ライン（後演出の締め） ──
    const float exitFlashWidth = currentBannerWidth * (1.15f - 0.85f * NormalizedRange(exitProgress, 0.55f, 1.0f));
    const float exitFlashHeight = 2.0f + 10.0f * exitFlashEnvelope;
    exitFlashLineSprite_->SetPosition({ centerX, centerY });
    exitFlashLineSprite_->SetSize({ exitFlashWidth, exitFlashHeight });
    exitFlashLineSprite_->SetColor({
        0.75f + 0.25f * exitFlashEnvelope,
        0.96f,
        1.0f,
        exitFlashEnvelope * 0.95f
    });
    exitFlashLineSprite_->Update();

    // ── テキスト更新 ──
    const float targetMainFontSize = cfg.mainFontSize * mainScale;
    if (std::fabs(targetMainFontSize - lastAppliedMainFontSize_) > 0.05f) {
        mainNameText_->SetFontSize(targetMainFontSize);
        lastAppliedMainFontSize_ = targetMainFontSize;
    }
    const float textFlash = Clamp01(impactFlash + sweep1Envelope * 0.45f + exitFlashEnvelope * 0.55f);
    const Vector4 flashedMainColor {
        std::clamp(cfg.mainTextColor.x + (1.0f - cfg.mainTextColor.x) * textFlash, 0.0f, 1.0f),
        std::clamp(cfg.mainTextColor.y + (1.0f - cfg.mainTextColor.y) * textFlash, 0.0f, 1.0f),
        std::clamp(cfg.mainTextColor.z + (1.0f - cfg.mainTextColor.z) * textFlash, 0.0f, 1.0f),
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
        const float subtitleSlideY = -(1.0f - subFadeProgress) * 9.0f;
        subtitleText_->SetPosition({ centerX, centerY + cfg.subtitleOffsetY * shutterHeightFactor + subtitleSlideY });
        ApplyTextAppearance(*subtitleText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, subAlpha * 0.96f);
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
