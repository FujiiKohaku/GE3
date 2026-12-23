#include "App/Scene/Gameplay/Pause/PauseMenuTransition.h"

#include "Engine/2D/SpriteManager.h"
#include "Engine/Math/Easing.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr Vector2 kCenterAnchor { 0.5f, 0.5f };

constexpr Vector2 kWingTileSize { 1152.0f, 864.0f };
constexpr int kWingAtlasColumns = 2;
constexpr float kHandoffOverscan = 1.42f;
constexpr float kHandoffVerticalFov = 0.45f;
// 同じ外翼の頂点を、切り替え用画像と待機画像のそれぞれで測ったUV。
constexpr Vector2 kHandoffAnchor { 0.501938f, 0.492028f };
constexpr Vector2 kHandoffReference { 0.4048f, 0.5421f };
constexpr Vector2 kIdleAnchor { 0.50f, 0.36f };
constexpr Vector2 kIdleReference { 0.478f, 0.376f };
constexpr float kIdleWingWidth = 1440.0f;
constexpr float kIdleWingRotation = -0.05f;
constexpr Vector2 kIdleWingAnchorPosition { 52.0f, 268.0f };
// Live2D 用の4層パーツ（外側の長羽・中段の風切羽・内側の次列羽・肩と雨覆）の関節ピボットUV。
constexpr std::array<Vector2, 4> kWingLayerPivots{{
    { 0.54f, 0.33f },
    { 0.42f, 0.39f },
    { 0.24f, 0.47f },
    { 0.14f, 0.48f },
}};

// 散る羽パーティクルの物理・フェード定数
constexpr float kScatterAirDragRate = 2.3f;
constexpr float kScatterGravityAcceleration = 22.0f;
constexpr float kScatterFadeInSeconds = 0.10f;
constexpr float kScatterFadeOutStartRatio = 0.55f;
constexpr float kScatterFadeOutDurationRatio = 0.45f;
constexpr float kScatterFlutterRotationAmplitude = 0.22f;
constexpr float kScatterScalePulseBase = 0.85f;
constexpr float kScatterScalePulseAmplitude = 0.15f;
constexpr float kScatterScalePulseFrequencyRatio = 0.7f;
constexpr float kFeatherAspectHeightRatio = 0.5f;

// 翼の遷移・呼吸アニメーション定数
constexpr float kWingTimeWrapSeconds = 24.0f;
constexpr float kIdleAlphaFadeInPhase = 0.18f;
constexpr float kHandoffFadeOutPhase = 0.24f;
constexpr float kHandoffImageAspectRatio = 9.0f / 16.0f;
constexpr float kIdleWingAspectRatio = 0.75f;
constexpr float kWingMatchMinWidthRatio = 0.65f;
constexpr float kWingMatchMaxWidthRatio = 1.5f;
constexpr float kHandoffShrinkScale = 0.90f;
constexpr float kHandoffPositionLerpFactor = 0.35f;
constexpr float kTwoPi = MathUtility::kTwoPi;
constexpr float kWingWaveSpeed = 1.95f;
constexpr float kRootDriftAmplitudePixels = 2.5f;
constexpr float kRootBreathAmplitudePixels = 6.5f;
constexpr float kWingBreathScaleXAmplitude = 0.007f;
constexpr float kWingBreathScaleXPhaseLag = 0.35f;
constexpr float kWingBreathScaleYAmplitude = 0.011f;
constexpr float kRootBreathRotationAmplitude = 0.016f;
constexpr float kInnerWaveRotationAmplitude = 0.024f;
constexpr float kInnerWavePhaseLag = 0.60f;
constexpr float kMidWaveRotationAmplitude = 0.032f;
constexpr float kMidWavePhaseLag = 1.15f;
constexpr float kMidEntryWhipAmplitude = 0.055f;
constexpr float kOuterWaveRotationAmplitude = 0.030f;
constexpr float kOuterWavePhaseLag = 1.75f;
constexpr float kOuterEntryWhipAmplitude = 0.045f;

Vector2 OffsetRotated(const Vector2& origin, const Vector2& offset, float rotation)
{
    const float c = std::cos(rotation);
    const float s = std::sin(rotation);
    return { origin.x + offset.x * c + offset.y * s, origin.y - offset.x * s + offset.y * c };
}
}

void PauseMenuTransition::Initialize(const PauseMenuTransitionSettings& settings)
{
    settings_ = settings;
    coverProgress_ = settings_.coverSeconds / settings_.durationSeconds;
    revealProgress_ = coverProgress_ + settings_.revealDelayProgress;
    scatterIdleTimeSeconds_ = kMinimumScatterIdleTimeSeconds;
    for (const auto& feather : settings_.scatterFeathers) {
        scatterIdleTimeSeconds_ = (std::max)(scatterIdleTimeSeconds_, feather.motion.durationSeconds);
    }
    featherScatterTimeSeconds_ = scatterIdleTimeSeconds_;

    fadeSprite_ = std::make_unique<Sprite>();
    fadeSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    fadeSprite_->SetPosition({});
    fadeSprite_->SetSize({ WinApp::kClientWidth, WinApp::kClientHeight });
    fadeSprite_->SetColor({ settings_.fadeColor.x, settings_.fadeColor.y, settings_.fadeColor.z, 0.0f });
    fadeSprite_->Update();
    wingHandoffSprite_ = std::make_unique<Sprite>();
    wingHandoffSprite_->Initialize(SpriteManager::GetInstance(),
        "resources/Textures/UI/SettingsWingHandoff.png");
    wingHandoffSprite_->SetAnchorPoint(kHandoffAnchor);
    for (size_t i = 0; i < wingSprites_.size(); ++i) {
        auto& wing = wingSprites_[i];
        wing = std::make_unique<Sprite>();
        wing->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/SettingsRightWing.png");
        wing->SetTextureLeftTop({ (static_cast<int>(i) % kWingAtlasColumns) * kWingTileSize.x + 1.0f,
            (static_cast<int>(i) / kWingAtlasColumns) * kWingTileSize.y + 1.0f });
        wing->SetTextureSize({ kWingTileSize.x - 2.0f, kWingTileSize.y - 2.0f });
        wing->SetAnchorPoint(kWingLayerPivots[i]);
    }
    for (auto& feather : scatterFeatherSprites_) {
        feather = std::make_unique<Sprite>();
        feather->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/SettingsFeather.png");
        feather->SetAnchorPoint(kCenterAnchor);
        feather->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
        feather->Update();
    }
}

void PauseMenuTransition::Reset(bool shouldAnimateOpening)
{
    wingScreenMatch_.reset();
    wingTimeSeconds_ = 0.0f;
    progress_ = 1.0f;
    featherScatterTimeSeconds_ = scatterIdleTimeSeconds_;
    if (shouldAnimateOpening) {
        progress_ = 0.0f;
        featherScatterTimeSeconds_ = 0.0f;
    }
}

void PauseMenuTransition::Update(float deltaTimeSeconds, float verticalFovRadians)
{
    if (progress_ < 1.0f) {
        const float nextProgress = std::clamp(
            progress_ + deltaTimeSeconds / settings_.durationSeconds, 0.0f, 1.0f);
        // 翼で覆ったポーズを最低1フレーム描いてから、設定画面を表示する。
        if (progress_ < coverProgress_ && nextProgress >= coverProgress_) {
            progress_ = coverProgress_;
        } else {
            progress_ = nextProgress;
        }
        const float reveal = std::clamp((progress_ - revealProgress_) /
            (settings_.flashEndProgress - revealProgress_), 0.0f, 1.0f);
        const float cover = std::clamp((progress_ - coverProgress_) /
            (revealProgress_ - coverProgress_), 0.0f, 1.0f);
        const float alpha = settings_.fadeColor.w * cover * (1.0f - Easing::SmoothStep(reveal));
        fadeSprite_->SetColor({ settings_.fadeColor.x, settings_.fadeColor.y, settings_.fadeColor.z, alpha });
        fadeSprite_->Update();
    }
    UpdateWing(deltaTimeSeconds, verticalFovRadians);
    UpdateScatterFeathers(deltaTimeSeconds);
}

void PauseMenuTransition::UpdateScatterFeathers(float deltaTimeSeconds)
{
    if (!scatterFeatherSprites_[0]) { return; }
    if (progress_ < revealProgress_) {
        for (auto& feather : scatterFeatherSprites_) {
            feather->SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
            feather->Update();
        }
        return;
    }
    featherScatterTimeSeconds_ = (std::min)(featherScatterTimeSeconds_ + deltaTimeSeconds, scatterIdleTimeSeconds_);
    for (size_t i = 0; i < scatterFeatherSprites_.size(); ++i) {
        const auto& spec = settings_.scatterFeathers[i];
        auto& sprite = *scatterFeatherSprites_[i];
        if (featherScatterTimeSeconds_ >= spec.motion.durationSeconds) {
            sprite.SetColor({ 1.0f, 1.0f, 1.0f, 0.0f });
            sprite.Update();
            continue;
        }
        const float t = featherScatterTimeSeconds_;
        const float ratio = t / spec.motion.durationSeconds;
        // 勢いよく散ってから空気抵抗でふわりと減速する。
        const float dragTravel = MathUtility::AirDragIntegral(kScatterAirDragRate, t);
        const float flutter = std::sin(t * spec.flutterRadiansPerSecond + spec.flutterPhaseRadians) * spec.flutterAmplitudePixels * ratio;
        const float x = spec.motion.startPositionPixels.x + spec.motion.velocityPixelsPerSecond.x * dragTravel;
        const float y = spec.motion.startPositionPixels.y + spec.motion.velocityPixelsPerSecond.y * dragTravel +
            kScatterGravityAcceleration * t * t + flutter;
        const float fadeIn = Easing::SmoothStep(t / kScatterFadeInSeconds);
        const float fadeOut = 1.0f - Easing::SmoothStep((ratio - kScatterFadeOutStartRatio) / kScatterFadeOutDurationRatio);
        const float rot = spec.motion.baseRotationRadians + spec.motion.spinRadiansPerSecond * dragTravel +
            kScatterFlutterRotationAmplitude * std::cos(t * spec.flutterRadiansPerSecond + spec.flutterPhaseRadians);
        const float scalePulse = kScatterScalePulseBase + kScatterScalePulseAmplitude *
            std::cos(t * spec.flutterRadiansPerSecond * kScatterScalePulseFrequencyRatio + spec.flutterPhaseRadians);
        sprite.SetPosition({ x, y });
        sprite.SetSize({ spec.motion.sizePixels, spec.motion.sizePixels * kFeatherAspectHeightRatio * scalePulse });
        sprite.SetRotation(rot);
        sprite.SetColor({ settings_.scatterColor.x, settings_.scatterColor.y, settings_.scatterColor.z,
            spec.maximumAlpha * settings_.scatterColor.w * fadeIn * fadeOut });
        sprite.Update();
    }
}

void PauseMenuTransition::UpdateWing(float deltaTimeSeconds, float verticalFovRadians)
{
    if (!wingSprites_[0]) { return; }
    if (progress_ >= revealProgress_) {
        wingTimeSeconds_ = std::fmod(wingTimeSeconds_ + deltaTimeSeconds, kWingTimeWrapSeconds);
    }
    const float phase = std::clamp((progress_ - revealProgress_) /
        (1.0f - revealProgress_), 0.0f, 1.0f);
    const float settle = 1.0f - Easing::EaseInCubic(1.0f - phase);
    const float idleAlpha = Easing::SmoothStep(phase / kIdleAlphaFadeInPhase);
    const float handoffFade = std::clamp(phase / kHandoffFadeOutPhase, 0.0f, 1.0f);
    const float handoffAlpha = 1.0f - Easing::SmoothStep(handoffFade);
    constexpr Vector2 kHandoffSpan{ kHandoffReference.x - kHandoffAnchor.x,
        (kHandoffReference.y - kHandoffAnchor.y) * kHandoffImageAspectRatio };
    constexpr Vector2 kIdleSpan{ kIdleReference.x - kIdleAnchor.x,
        (kIdleReference.y - kIdleAnchor.y) * kIdleWingAspectRatio };
    const float handoffSpanLength = std::hypot(kHandoffSpan.x, kHandoffSpan.y);
    const float idleSpanLength = std::hypot(kIdleSpan.x, kIdleSpan.y);
    const float imageAngleDifference = std::atan2(kHandoffSpan.y, kHandoffSpan.x) -
        std::atan2(kIdleSpan.y, kIdleSpan.x);
    const float endWidth = kIdleWingWidth * idleSpanLength / handoffSpanLength;
    const float overscan = kHandoffOverscan * std::tan(kHandoffVerticalFov * 0.5f) /
        std::tan(verticalFovRadians * 0.5f);
    float startWidth = WinApp::kClientWidth * overscan;
    float startRotation = 0.0f;
    Vector2 start{ WinApp::kClientWidth * 0.5f + (kHandoffAnchor.x - 0.5f) * startWidth,
        WinApp::kClientHeight * 0.5f + (kHandoffAnchor.y - 0.5f) * startWidth * kHandoffImageAspectRatio };
    if (wingScreenMatch_) {
        const auto& [first, second] = *wingScreenMatch_;
        const Vector2 difference{ (second.x - first.x) * WinApp::kClientWidth,
            (second.y - first.y) * WinApp::kClientHeight };
        const float width = std::hypot(difference.x, difference.y) / handoffSpanLength;
        if (width > startWidth * kWingMatchMinWidthRatio && width < startWidth * kWingMatchMaxWidthRatio) {
            start = { first.x * WinApp::kClientWidth, first.y * WinApp::kClientHeight };
            startWidth = width;
            startRotation = std::atan2(kHandoffSpan.y, kHandoffSpan.x) -
                std::atan2(difference.y, difference.x);
        }
    }
    const float width = std::exp(std::lerp(std::log(startWidth), std::log(endWidth), settle));
    const float handoffWidth = std::lerp(startWidth, startWidth * kHandoffShrinkScale, handoffFade);
    const float endRotation = kIdleWingRotation + imageAngleDifference;
    const float rotation = MathUtility::LerpAngleRadians(startRotation, endRotation, settle);
    const Vector2 end = kIdleWingAnchorPosition;
    const float liveWeight = idleAlpha * settle;
    const float waveTime = wingTimeSeconds_ * kWingWaveSpeed;
    const float rootBreath = std::sin(waveTime);
    const float rootDrift = std::cos(waveTime * 0.5f);
    const Vector2 position{ std::lerp(start.x, end.x, settle) + kRootDriftAmplitudePixels * rootDrift * liveWeight,
        std::lerp(start.y, end.y, settle) + kRootBreathAmplitudePixels * rootBreath * liveWeight };
    if (progress_ < 1.0f) {
        const Vector2 handoffPosition{ std::lerp(start.x, end.x, handoffFade * kHandoffPositionLerpFactor),
            std::lerp(start.y, end.y, handoffFade * kHandoffPositionLerpFactor) };
        wingHandoffSprite_->SetSize({ handoffWidth, handoffWidth * kHandoffImageAspectRatio });
        wingHandoffSprite_->SetPosition(handoffPosition);
        wingHandoffSprite_->SetRotation(rotation);
        wingHandoffSprite_->SetColor({ 1.0f, 1.0f, 1.0f, handoffAlpha });
        wingHandoffSprite_->Update();
    }

    // 4層パーツを肩→肘/中手首→外手首の階層で連結し、Live2D風の時間差しなりを作る。
    const float idleBaseWidth = kIdleWingWidth * width / endWidth;
    const float scaleX = 1.0f + kWingBreathScaleXAmplitude * std::sin(waveTime - kWingBreathScaleXPhaseLag) * liveWeight;
    const float scaleY = 1.0f + kWingBreathScaleYAmplitude * rootBreath * liveWeight;
    const Vector2 layerSize{ idleBaseWidth * scaleX, idleBaseWidth * kIdleWingAspectRatio * scaleY };
    const float baseRotation = rotation - imageAngleDifference;
    // 遷移直後の減速時に羽先がわずかにしなって戻る慣性フォロー。
    const float entryWhip = std::sin(phase * std::numbers::pi_v<float>) * (1.0f - settle) * idleAlpha;

    const float rootRotation = baseRotation + kRootBreathRotationAmplitude * rootBreath * liveWeight;
    const Vector2 rootLocalFromAnchor{ (kWingLayerPivots[3].x - kIdleAnchor.x) * layerSize.x,
        (kWingLayerPivots[3].y - kIdleAnchor.y) * layerSize.y };
    const Vector2 rootPosition = OffsetRotated(position, rootLocalFromAnchor, rootRotation);

    const Vector2 innerLocalFromRoot{ (kWingLayerPivots[2].x - kWingLayerPivots[3].x) * layerSize.x,
        (kWingLayerPivots[2].y - kWingLayerPivots[3].y) * layerSize.y };
    const Vector2 innerPosition = OffsetRotated(rootPosition, innerLocalFromRoot, rootRotation);
    const float innerRotation = rootRotation + kInnerWaveRotationAmplitude * std::sin(waveTime - kInnerWavePhaseLag) * liveWeight;

    const Vector2 midLocalFromRoot{ (kWingLayerPivots[1].x - kWingLayerPivots[3].x) * layerSize.x,
        (kWingLayerPivots[1].y - kWingLayerPivots[3].y) * layerSize.y };
    const Vector2 midPosition = OffsetRotated(rootPosition, midLocalFromRoot, rootRotation);
    const float midRotation = rootRotation + kMidWaveRotationAmplitude * std::sin(waveTime - kMidWavePhaseLag) * liveWeight -
        kMidEntryWhipAmplitude * entryWhip;

    const Vector2 outerLocalFromMid{ (kWingLayerPivots[0].x - kWingLayerPivots[1].x) * layerSize.x,
        (kWingLayerPivots[0].y - kWingLayerPivots[1].y) * layerSize.y };
    const Vector2 outerPosition = OffsetRotated(midPosition, outerLocalFromMid, midRotation);
    const float outerRotation = midRotation + kOuterWaveRotationAmplitude * std::sin(waveTime - kOuterWavePhaseLag) * liveWeight -
        kOuterEntryWhipAmplitude * entryWhip;

    const std::array<Vector2, 4> layerPositions{ outerPosition, midPosition, innerPosition, rootPosition };
    const std::array<float, 4> layerRotations{ outerRotation, midRotation, innerRotation, rootRotation };
    for (size_t i = 0; i < wingSprites_.size(); ++i) {
        auto& sprite = *wingSprites_[i];
        sprite.SetColor({ 1.0f, 1.0f, 1.0f, idleAlpha });
        sprite.SetPosition(layerPositions[i]);
        sprite.SetSize(layerSize);
        sprite.SetRotation(layerRotations[i]);
        sprite.Update();
    }
}

float PauseMenuTransition::GetAnimationProgress() const
{
    return (std::min)(progress_ / coverProgress_, 1.0f);
}

bool PauseMenuTransition::IsAnimationActive() const
{
    return progress_ < revealProgress_;
}

bool PauseMenuTransition::AreControlsVisible() const
{
    return progress_ >= settings_.controlsProgress;
}

void PauseMenuTransition::DrawWing() const
{
    // 開いた瞬間に散る羽は、大翼と設定UIより後ろのレイヤーへ描画する。
    for (const auto& feather : scatterFeatherSprites_) { feather->Draw(); }
    for (const auto& wing : wingSprites_) { wing->Draw(); }
    if (progress_ < 1.0f) { wingHandoffSprite_->Draw(); }
}

void PauseMenuTransition::DrawFade() const
{
    if (progress_ >= coverProgress_ && progress_ < 1.0f) {
        fadeSprite_->Draw();
    }
}
