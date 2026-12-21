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

    backdropSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    topAccentLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    bottomAccentLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    leftLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 1.0f, 0.5f });
    rightLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.0f, 0.5f });
    leftGlowLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 1.0f, 0.5f }, kBlendModeAdd);
    rightGlowLineSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.0f, 0.5f }, kBlendModeAdd);
    leftGearGlowSprite_ = CreatePresentationSprite(kGlowTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    rightGearGlowSprite_ = CreatePresentationSprite(kGlowTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    leftGearSprite_ = CreatePresentationSprite(kGearTexturePath, { 0.5f, 0.5f });
    rightGearSprite_ = CreatePresentationSprite(kGearTexturePath, { 0.5f, 0.5f });
    leftDiamondSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    rightDiamondSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f });
    lightSweepSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);
    lightSweepCoreSprite_ = CreatePresentationSprite(kWhiteTexturePath, { 0.5f, 0.5f }, kBlendModeAdd);

    titleText_ = std::make_unique<Text>();
    titleText_->Initialize(fontPath);
    titleText_->SetAnchorPoint({ 0.5f, 0.5f });
    titleText_->SetHorizontalAlignment(TextHorizontalAlignment::Center);
    titleText_->SetFontSize(cfg.titleFontSize);
    titleText_->SetLetterSpacing(cfg.titleLetterSpacing);
    titleText_->SetOutlineWidth(1.0f);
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
    mainNameText_->SetOutlineWidth(2.0f);
    mainNameText_->SetShadowOffset({ 2.5f, 3.5f });
    ApplyTextAppearance(*mainNameText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, 0.0f);
    mainNameText_->SetText("GEARNAKE");
    mainNameText_->Update();

    subtitleText_ = std::make_unique<Text>();
    subtitleText_->Initialize(fontPath);
    subtitleText_->SetAnchorPoint({ 0.5f, 0.5f });
    subtitleText_->SetHorizontalAlignment(TextHorizontalAlignment::Center);
    subtitleText_->SetFontSize(cfg.subtitleFontSize);
    subtitleText_->SetLetterSpacing(cfg.subtitleLetterSpacing);
    subtitleText_->SetOutlineWidth(1.0f);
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
    isLightSweepVisible_ = false;
    hasPlayedForCurrentBoss_ = false;
    hasTitleText_ = false;
    hasSubtitleText_ = false;
    trackedBoss_ = nullptr;
    elapsedSeconds_ = 0.0f;
    gearAngleRadians_ = 0.0f;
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
    baseMainHalfWidth_ = (std::max)(mainNameText_->Measure().x * 0.5f, 110.0f);
    lastAppliedMainFontSize_ = cfg.mainFontSize;

    titleText_->SetFontSize(cfg.titleFontSize);
    titleText_->SetLetterSpacing(cfg.titleLetterSpacing);
    titleText_->SetText(titleStr);
    titleText_->Update();
    baseTitleHalfWidth_ = (std::max)(titleText_->Measure().x * 0.5f, 60.0f);

    subtitleText_->SetFontSize(cfg.subtitleFontSize);
    subtitleText_->SetLetterSpacing(cfg.subtitleLetterSpacing);
    subtitleText_->SetText(subtitleStr);
    subtitleText_->Update();

    elapsedSeconds_ = 0.0f;
    gearAngleRadians_ = 0.0f;
    isPlaying_ = true;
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
        return;
    }

    const float t = elapsedSeconds_;

    // 1. 全体のフェードアウト（2.1〜2.5秒）
    const float fadeOutProgress = NormalizedRange(t, cfg.holdEndSeconds, cfg.totalDurationSeconds);
    const float fadeOutFactor = 1.0f - EaseInCubic(fadeOutProgress);

    // 2. 歯車の出現（0.0〜0.2秒）＆回転速度遷移
    const float gearInProgress = NormalizedRange(t, 0.0f, cfg.gearInEndSeconds);
    const float gearScale = (0.28f + 0.72f * EaseOutBack(gearInProgress)) * (0.75f + 0.25f * fadeOutFactor);
    const float gearAlpha = EaseOutCubic(gearInProgress) * fadeOutFactor;
    const float spinSpeed = (t < cfg.nameSlamEndSeconds)
        ? cfg.gearFastSpinRadPerSec
        : cfg.gearSlowSpinRadPerSec;
    gearAngleRadians_ += spinSpeed * dt;

    // 3. 装飾ラインの展開（0.2〜0.4秒）と収縮（2.1〜2.5秒）
    const float lineExpandProgress = EaseOutCubic(NormalizedRange(t, cfg.gearInEndSeconds, cfg.lineExpandEndSeconds));
    const float lineFactor = lineExpandProgress * fadeOutFactor;

    // 4. メイン名（GEARNAKE）の叩きつけ（0.4〜0.6秒）
    const float slamProgress = NormalizedRange(t, cfg.lineExpandEndSeconds, cfg.nameSlamEndSeconds);
    const bool isNameVisible = t >= cfg.lineExpandEndSeconds;
    const float slamEase = EaseInCubic(slamProgress);
    const float mainScale = isNameVisible
        ? (cfg.mainSlamStartScale + (1.0f - cfg.mainSlamStartScale) * slamEase)
        : cfg.mainSlamStartScale;
    const float mainAlpha = isNameVisible ? (EaseOutCubic(Clamp01(slamProgress * 1.4f)) * fadeOutFactor) : 0.0f;

    // 叩きつけ着地直後のマイクロシェイク＆シアンフラッシュ（0.60〜0.74秒）
    const float impactElapsed = t - cfg.nameSlamEndSeconds;
    float impactShakeX = 0.0f;
    float impactShakeY = 0.0f;
    float impactFlash = 0.0f;
    if (impactElapsed >= 0.0f && impactElapsed < 0.14f) {
        const float decay = 1.0f - (impactElapsed / 0.14f);
        impactFlash = decay * decay;
        impactShakeX = std::sin(impactElapsed * 115.0f) * 3.5f * decay;
        impactShakeY = std::cos(impactElapsed * 145.0f) * 2.5f * decay;
    }

    // 5. 二つ名とカタカナのフェードイン（0.6〜0.8秒）
    const float subFadeProgress = EaseOutCubic(NormalizedRange(t, cfg.nameSlamEndSeconds, cfg.subFadeEndSeconds));
    const float subAlpha = subFadeProgress * fadeOutFactor;

    // 6. 白い光のスウィープ（0.8〜1.2秒）
    const float sweepProgress = NormalizedRange(t, cfg.sweepStartSeconds, cfg.sweepEndSeconds);
    const bool isSweepActive = t >= cfg.sweepStartSeconds && t <= cfg.sweepEndSeconds;
    isLightSweepVisible_ = isSweepActive;
    const float sweepEnvelope = isSweepActive ? std::sin(sweepProgress * std::numbers::pi_v<float>) : 0.0f;

    // 維持中の微弱なシアン脈動
    const float cyanPulse = 0.72f + 0.28f * std::sin(t * 5.2f);

    // 画面レイアウト座標計算（下から25%がデフォルト）
    const float screenWidth = static_cast<float>(WinApp::kClientWidth);
    const float screenHeight = static_cast<float>(WinApp::kClientHeight);
    const float centerX = screenWidth * 0.5f + impactShakeX;
    const float centerY = screenHeight * cfg.centerYRatio + impactShakeY;

    // ラインと歯車の横配置（文字幅に合わせて干渉しないように確保）
    const float lineInnerHalfGap = baseMainHalfWidth_ + 18.0f;
    const float lineOuterHalfSpan = (std::max)(cfg.lineMaxHalfWidth, lineInnerHalfGap + 68.0f);
    const float maxLineSegmentLength = (std::max)(24.0f, lineOuterHalfSpan - lineInnerHalfGap);
    const float currentLineLength = maxLineSegmentLength * lineFactor;
    const float gearDistanceFromCenter = lineOuterHalfSpan + cfg.gearOffsetFromLine;

    // 背面視認性補助帯
    const float backdropAlpha = EaseOutCubic(NormalizedRange(t, 0.0f, cfg.lineExpandEndSeconds)) * fadeOutFactor;
    const float backdropCurrentWidth = cfg.backdropWidth * (0.45f + 0.55f * lineExpandProgress) * (0.6f + 0.4f * fadeOutFactor);
    backdropSprite_->SetPosition({ centerX, centerY });
    backdropSprite_->SetSize({ backdropCurrentWidth, cfg.backdropHeight });
    backdropSprite_->SetColor({
        cfg.backdropColor.x, cfg.backdropColor.y, cfg.backdropColor.z,
        cfg.backdropColor.w * backdropAlpha
    });
    backdropSprite_->Update();

    // 上下の極細シアンアクセントライン
    const float accentLineWidth = (gearDistanceFromCenter * 2.0f - 24.0f) * lineFactor;
    const float accentAlpha = (0.42f * cyanPulse + 0.45f * impactFlash) * fadeOutFactor;
    topAccentLineSprite_->SetPosition({ centerX, centerY - cfg.backdropHeight * 0.46f });
    topAccentLineSprite_->SetSize({ accentLineWidth, cfg.subLineThickness });
    topAccentLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, accentAlpha });
    topAccentLineSprite_->Update();

    bottomAccentLineSprite_->SetPosition({ centerX, centerY + cfg.backdropHeight * 0.46f });
    bottomAccentLineSprite_->SetSize({ accentLineWidth, cfg.subLineThickness });
    bottomAccentLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, accentAlpha });
    bottomAccentLineSprite_->Update();

    // 左右の金属装飾ライン（中央側から外側へ伸びる）
    const float leftLineAnchorX = centerX - lineInnerHalfGap;
    const float rightLineAnchorX = centerX + lineInnerHalfGap;

    leftLineSprite_->SetPosition({ leftLineAnchorX, centerY });
    leftLineSprite_->SetSize({ currentLineLength, cfg.lineThickness });
    leftLineSprite_->SetColor({
        cfg.lineMetalColor.x, cfg.lineMetalColor.y, cfg.lineMetalColor.z,
        cfg.lineMetalColor.w * lineFactor
    });
    leftLineSprite_->Update();

    rightLineSprite_->SetPosition({ rightLineAnchorX, centerY });
    rightLineSprite_->SetSize({ currentLineLength, cfg.lineThickness });
    rightLineSprite_->SetColor({
        cfg.lineMetalColor.x, cfg.lineMetalColor.y, cfg.lineMetalColor.z,
        cfg.lineMetalColor.w * lineFactor
    });
    rightLineSprite_->Update();

    // 装飾ライン上のシアン発光アクセント
    const float glowLineAlpha = (0.55f * cyanPulse + 0.45f * impactFlash) * lineFactor;
    leftGlowLineSprite_->SetPosition({ leftLineAnchorX, centerY });
    leftGlowLineSprite_->SetSize({ currentLineLength, cfg.lineThickness * 2.4f });
    leftGlowLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, glowLineAlpha * 0.55f });
    leftGlowLineSprite_->Update();

    rightGlowLineSprite_->SetPosition({ rightLineAnchorX, centerY });
    rightGlowLineSprite_->SetSize({ currentLineLength, cfg.lineThickness * 2.4f });
    rightGlowLineSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, glowLineAlpha * 0.55f });
    rightGlowLineSprite_->Update();

    // 左右の歯車＆背面シアングロー
    const Vector2 leftGearPos { centerX - gearDistanceFromCenter, centerY };
    const Vector2 rightGearPos { centerX + gearDistanceFromCenter, centerY };
    const float currentGearSize = cfg.gearSize * gearScale;
    const float currentGearGlowSize = cfg.gearGlowSize * gearScale * (0.94f + 0.08f * cyanPulse + 0.16f * impactFlash);
    const float gearGlowAlpha = (0.48f * cyanPulse + 0.42f * impactFlash) * gearAlpha;

    leftGearGlowSprite_->SetPosition(leftGearPos);
    leftGearGlowSprite_->SetSize({ currentGearGlowSize, currentGearGlowSize });
    leftGearGlowSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, gearGlowAlpha });
    leftGearGlowSprite_->Update();

    rightGearGlowSprite_->SetPosition(rightGearPos);
    rightGearGlowSprite_->SetSize({ currentGearGlowSize, currentGearGlowSize });
    rightGearGlowSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, gearGlowAlpha });
    rightGearGlowSprite_->Update();

    const Vector4 currentGearColor {
        std::clamp(cfg.gearColor.x + 0.25f * impactFlash, 0.0f, 1.0f),
        std::clamp(cfg.gearColor.y + 0.25f * impactFlash, 0.0f, 1.0f),
        std::clamp(cfg.gearColor.z + 0.25f * impactFlash, 0.0f, 1.0f),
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

    // 二つ名左右のダイヤ装飾（◇ 海淵の機械大蛇 ◇）
    const float titleSlideY = (1.0f - subFadeProgress) * 8.0f;
    const float titleY = centerY + cfg.titleOffsetY + titleSlideY;
    const float diamondAlpha = hasTitleText_ ? subAlpha : 0.0f;
    const float diamondOffsetX = baseTitleHalfWidth_ + 18.0f;
    const float diamondRotation = std::numbers::pi_v<float> * 0.25f;

    leftDiamondSprite_->SetPosition({ centerX - diamondOffsetX, titleY });
    leftDiamondSprite_->SetSize({ cfg.diamondSize, cfg.diamondSize });
    leftDiamondSprite_->SetRotation(diamondRotation);
    leftDiamondSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, diamondAlpha * 0.92f });
    leftDiamondSprite_->Update();

    rightDiamondSprite_->SetPosition({ centerX + diamondOffsetX, titleY });
    rightDiamondSprite_->SetSize({ cfg.diamondSize, cfg.diamondSize });
    rightDiamondSprite_->SetRotation(diamondRotation);
    rightDiamondSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, diamondAlpha * 0.92f });
    rightDiamondSprite_->Update();

    // 白い光のスウィープ（0.8〜1.2秒）
    const float sweepHalfTravel = baseMainHalfWidth_ + 90.0f;
    const float sweepX = centerX - sweepHalfTravel + (sweepHalfTravel * 2.0f) * EaseOutCubic(sweepProgress);
    const float sweepTiltRadians = 0.28f;
    lightSweepSprite_->SetPosition({ sweepX, centerY });
    lightSweepSprite_->SetSize({ 56.0f, cfg.mainFontSize * 1.45f });
    lightSweepSprite_->SetRotation(sweepTiltRadians);
    lightSweepSprite_->SetColor({ cfg.glowCyan.x, cfg.glowCyan.y, cfg.glowCyan.z, sweepEnvelope * 0.42f * fadeOutFactor });
    lightSweepSprite_->Update();

    lightSweepCoreSprite_->SetPosition({ sweepX, centerY });
    lightSweepCoreSprite_->SetSize({ 18.0f, cfg.mainFontSize * 1.35f });
    lightSweepCoreSprite_->SetRotation(sweepTiltRadians);
    lightSweepCoreSprite_->SetColor({ 1.0f, 1.0f, 1.0f, sweepEnvelope * 0.85f * fadeOutFactor });
    lightSweepCoreSprite_->Update();

    // テキスト更新：メイン名（GEARNAKE）
    const float targetMainFontSize = cfg.mainFontSize * mainScale;
    if (std::fabs(targetMainFontSize - lastAppliedMainFontSize_) > 0.05f) {
        mainNameText_->SetFontSize(targetMainFontSize);
        lastAppliedMainFontSize_ = targetMainFontSize;
    }
    const Vector4 flashedMainColor {
        std::clamp(cfg.mainTextColor.x + (1.0f - cfg.mainTextColor.x) * (impactFlash + sweepEnvelope * 0.5f), 0.0f, 1.0f),
        std::clamp(cfg.mainTextColor.y + (1.0f - cfg.mainTextColor.y) * (impactFlash + sweepEnvelope * 0.5f), 0.0f, 1.0f),
        std::clamp(cfg.mainTextColor.z + (1.0f - cfg.mainTextColor.z) * (impactFlash + sweepEnvelope * 0.5f), 0.0f, 1.0f),
        cfg.mainTextColor.w
    };
    mainNameText_->SetPosition({ centerX, centerY });
    ApplyTextAppearance(*mainNameText_, flashedMainColor, cfg.outlineColor, cfg.shadowColor, mainAlpha);
    mainNameText_->Update();

    // テキスト更新：二つ名（海淵の機械大蛇）
    if (hasTitleText_) {
        titleText_->SetPosition({ centerX, titleY });
        ApplyTextAppearance(*titleText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, subAlpha);
        titleText_->Update();
    }

    // テキスト更新：カタカナ（ギアネーク）
    if (hasSubtitleText_) {
        const float subtitleSlideY = -(1.0f - subFadeProgress) * 8.0f;
        subtitleText_->SetPosition({ centerX, centerY + cfg.subtitleOffsetY + subtitleSlideY });
        ApplyTextAppearance(*subtitleText_, cfg.mainTextColor, cfg.outlineColor, cfg.shadowColor, subAlpha * 0.94f);
        subtitleText_->Update();
    }
}

void BossNamePresentation::DrawSprites()
{
    if (!isInitialized_ || !isPlaying_) {
        return;
    }

    backdropSprite_->Draw();
    topAccentLineSprite_->Draw();
    bottomAccentLineSprite_->Draw();
    leftGlowLineSprite_->Draw();
    rightGlowLineSprite_->Draw();
    leftLineSprite_->Draw();
    rightLineSprite_->Draw();
    leftGearGlowSprite_->Draw();
    rightGearGlowSprite_->Draw();
    leftGearSprite_->Draw();
    rightGearSprite_->Draw();
    if (hasTitleText_) {
        leftDiamondSprite_->Draw();
        rightDiamondSprite_->Draw();
    }
}

void BossNamePresentation::DrawLightSweep()
{
    if (!isInitialized_ || !isPlaying_ || !isLightSweepVisible_) {
        return;
    }

    lightSweepSprite_->Draw();
    lightSweepCoreSprite_->Draw();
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
