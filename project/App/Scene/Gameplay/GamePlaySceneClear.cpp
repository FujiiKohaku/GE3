#include "App/Scene/Gameplay/GamePlayScene.h"

#include "App/Game/Common/GameTiming.h"
#include "Engine/2D/SpriteManager.h"
#include "App/Game/Config/UiSettingsConfig.h"
#include "App/Scene/Common/PageTransition.h"
#include "App/Scene/Common/SceneManager.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "Engine/3D/OceanSurface.h"
#include "Engine/3D/SkyBox/SkyBox.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Input/Input.h"
#include "Engine/math/Easing.h"
#include "Engine/math/MathUtility.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/audio/SoundManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

namespace {
constexpr const char* kResultFont = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr Vector2 kLeftAnchor { 0.0f, 0.5f };
constexpr Vector2 kRightAnchor { 1.0f, 0.5f };
constexpr float kAnticipationSeconds = 0.21f;
constexpr float kStrikeSeconds = 0.067f;
constexpr float kFlashHoldSeconds = 0.025f;
constexpr float kFlashFallSeconds = 0.115f;
constexpr float kSettleSeconds = 0.26f;
constexpr float kImpactZoom = 1.16f;
constexpr Vector2 kFingerUv { 0.54f, 0.34f };
constexpr Vector2 kFingerPosition { WinApp::kClientWidth * kFingerUv.x, WinApp::kClientHeight * kFingerUv.y };

// 星パーティクル演出のタイミング・回転オフセット
constexpr float kStarPopDurationRatio = 0.32f;
constexpr float kStarFadeStartRatio = 0.55f;
constexpr float kStarFadeDurationRatio = 0.45f;
constexpr float kStarSpinCenterProgress = 0.24f;

// クリア帯・テキストのレイアウトとフォントサイズ
constexpr float kBandAnchorY = 0.46f;
constexpr float kTitleOffsetY = 84.0f;
constexpr float kStageOffsetY = 61.0f;
constexpr float kScoreOffsetY = 130.0f;
constexpr float kDefeatedOffsetY = 194.0f;
constexpr float kTitleBandWidthPadding = 24.0f;
constexpr float kTitleBandHeight = 88.0f;
constexpr float kStageBandWidthInset = 50.0f;
constexpr float kStageBandHeight = 37.0f;
constexpr float kScoreBandHeight = 57.0f;
constexpr float kDefeatedBandWidthInset = 20.0f;
constexpr float kDefeatedBandHeight = 54.0f;
constexpr float kReturnBandWidthInset = 40.0f;
constexpr float kReturnBandHeight = 42.0f;
constexpr float kTitleFontSize = 55.0f;
constexpr float kStageFontSize = 20.0f;
constexpr float kScoreLabelFontSize = 22.0f;
constexpr float kScoreValueFontSize = 32.0f;
constexpr float kScoreValueRightInset = 26.0f;
constexpr float kDefeatedLabelFontSize = 20.0f;
constexpr float kDefeatedValueFontSize = 27.0f;
constexpr float kDefeatedValueRightInset = 46.0f;
constexpr float kReturnFontSize = 18.0f;

// クリアフラッシュ・カメラ演出定数
constexpr float kHorizontalForwardMinLength = 0.001f;
constexpr float kAnticipationFadeMaxOpacity = 0.42f;
constexpr Vector3 kAnticipationFadeRgb { 0.002f, 0.012f, 0.045f };
constexpr Vector3 kImpactFlashRgb { 0.86f, 1.0f, 1.0f };
constexpr float kVictoryCameraNearClip = 0.05f;
constexpr float kAnticipationZoomOutAmount = 0.065f;
constexpr float kFallbackCameraAngleRatio = 0.25f;
constexpr float kFallbackCameraMinRadius = 4.5f;
constexpr float kFallbackCameraDistanceFactor = 1.45f;
constexpr float kFallbackCameraHeightRatio = 0.18f;
constexpr float kFallbackCameraTargetRightShiftRatio = 0.20f;

enum class StarShape { Gold, Cyan, Spark };
struct ClearStar {
    StarShape shape;
    Vector2 offset;
    float size;
    float delaySeconds;
    float durationSeconds;
    float spinRadians;
};

// 顔のある右上を空け、指先から二段に分けて星を飛ばす。
constexpr ClearStar kClearStars[] {
    { StarShape::Gold,  { -280, -173 }, 74, 0.04f, 0.54f,  2.8f },
    { StarShape::Cyan,  { -128, -185 }, 54, 0.06f, 0.46f, -2.2f },
    { StarShape::Gold,  {   24, -159 }, 32, 0.09f, 0.43f,  3.3f },
    { StarShape::Spark, { -375, -126 }, 40, 0.10f, 0.41f,  1.6f },
    { StarShape::Cyan,  { -191,  -38 }, 59, 0.04f, 0.58f, -3.0f },
    { StarShape::Gold,  { -150,  109 }, 48, 0.07f, 0.48f,  3.6f },
    { StarShape::Spark, {  -97,  201 }, 37, 0.11f, 0.39f, -1.7f },
    { StarShape::Cyan,  {  107,  158 }, 46, 0.06f, 0.51f,  2.6f },
    { StarShape::Gold,  {  135,   64 }, 35, 0.10f, 0.42f, -3.0f },
    { StarShape::Spark, {  -56,  -88 }, 33, 0.14f, 0.38f,  1.8f },
    { StarShape::Spark, {    0,    0 }, 153, 0.025f, 0.32f, 0.32f }
};

constexpr float GetStarBurstDurationSeconds()
{
    float durationSeconds = 0.0f;
    for (const auto& star : kClearStars) {
        durationSeconds = (std::max)(durationSeconds, star.delaySeconds + star.durationSeconds);
    }
    return durationSeconds;
}
constexpr float kStarBurstSeconds = GetStarBurstDurationSeconds();

void UpdateClearStar(Sprite& sprite, const ClearStar& star, float resultSeconds)
{
    const float progress = (resultSeconds - star.delaySeconds) / star.durationSeconds;
    if (progress <= 0.0f || progress >= 1.0f) {
        sprite.SetColor({ 1, 1, 1, 0 });
        return;
    }
    const float travel = Easing::EaseOutCubic(progress);
    const float pop = Easing::EaseOutBack(progress / kStarPopDurationRatio);
    const float fade = 1.0f - Easing::SmoothStep((progress - kStarFadeStartRatio) / kStarFadeDurationRatio);
    const float size = star.size * pop * fade;
    sprite.SetPosition({ kFingerPosition.x + star.offset.x * travel, kFingerPosition.y + star.offset.y * travel });
    sprite.SetRotation(star.spinRadians * (progress - kStarSpinCenterProgress));
    sprite.SetSize({ size, size });
    sprite.SetColor({ 1, 1, 1, fade });
    sprite.Update();
}

float GetAnticipation(float resultSeconds)
{
    return Easing::SmoothStep((resultSeconds + kAnticipationSeconds) / (kAnticipationSeconds - kStrikeSeconds));
}

float GetStrike(float resultSeconds)
{
    return Easing::EaseInCubic(1.0f + resultSeconds / kStrikeSeconds);
}

// 指先を固定し、拡大した一枚絵から元の構図へ素早く戻す。
void SetIllustrationZoom(Sprite& illustration, float zoom)
{
    constexpr float kWidth = static_cast<float>(WinApp::kClientWidth);
    constexpr float kHeight = static_cast<float>(WinApp::kClientHeight);
    illustration.SetAnchorPoint(kFingerUv);
    illustration.SetPosition(kFingerPosition);
    illustration.SetSize({ kWidth * zoom, kHeight * zoom });
    illustration.Update();
}
constexpr float kResultAngleRadians = 0.13f;
constexpr Vector4 kResultInk { 0.003f, 0.009f, 0.021f, 1.0f };
constexpr Vector4 kResultAccent { 0.04f, 0.75f, 0.95f, 1.0f };

Vector2 GetBandPoint(const Vector2& origin, float distance)
{
    return { origin.x + distance * std::cos(kResultAngleRadians), origin.y - distance * std::sin(kResultAngleRadians) };
}

enum class FeatherBand { Navy, Cyan };

std::unique_ptr<Sprite> CreateResultBand(const Vector2& origin, float width, float height, FeatherBand style)
{
    // 左側の画面外への延長と、数値の右側に残す羽先の長さ。
    constexpr float kLeftBleed = 80.0f;
    constexpr float kFeatherTip = 116.0f;
    constexpr Vector2 kTileSize { 1280.0f, 128.0f };
    auto band = std::make_unique<Sprite>();
    band->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/VictoryFeatherBands.png");
    band->SetTextureLeftTop({ 0.0f, kTileSize.y * static_cast<float>(style) });
    band->SetTextureSize(kTileSize);
    band->SetAnchorPoint({ 0.0f, kBandAnchorY });
    band->SetPosition(GetBandPoint(origin, -kLeftBleed));
    band->SetSize({ width + kLeftBleed + kFeatherTip, height });
    band->SetRotation(kResultAngleRadians);
    band->Update();
    return band;
}

// 結果テキストを作成する。
std::unique_ptr<Text> CreateResultText(const std::string& label, const Vector2& position,
    const Vector2& anchor, float fontSize, const Vector4& color)
{
    auto text = std::make_unique<Text>();
    text->Initialize(kResultFont);
    text->SetText(label);
    text->SetPosition(position);
    text->SetAnchorPoint(anchor);
    text->SetRotation(kResultAngleRadians);
    text->SetFontSize(fontSize);
    text->SetColor(color);
    text->Update();
    return text;
}
}

// ステージを描画したまま機体へ回り込み、リザルトを重ねる。
void GamePlayScene::BeginClearPresentation()
{
    const auto& cfg = GetUiSettingsConfig().clearResult;
    clearFlightStartPosition_ = player_->GetTranslate();
    const Vector3 flightForward = player_->GetFlightForward();
    const Vector3 horizontalForward { flightForward.x, 0.0f, flightForward.z };
    clearFlightDirection_ = Normalize(horizontalForward);
    if (Vector3Length(horizontalForward) <= kHorizontalForwardMinLength) {
        const float yaw = player_->GetRotate().y;
        clearFlightDirection_ = { -std::sin(yaw), 0.0f, std::cos(yaw) };
    }
    float flightSpeedPerStep = railSpeed_;
    if (stageSettings_.allRangeMode) {
        const Vector3 velocity = player_->GetAutomaticWorldVelocity();
        flightSpeedPerStep = std::hypot(velocity.x, velocity.z);
    }
    clearFlightSpeedUnitsPerSecond_ = (std::max)(cfg.minimumFlightSpeedUnitsPerSecond,
        flightSpeedPerStep * GameTiming::CalculateReferenceStep(1.0f));
    clearCameraStartPosition_ = camera_->GetTranslate();
    clearCameraStartRotation_ = camera_->GetRotate();
    const auto& world = camera_->GetWorldMatrix();
    clearCameraStartTarget_ = clearCameraStartPosition_ +
        Vector3 { world.m[2][0], world.m[2][1], world.m[2][2] } *
        Vector3Length(clearFlightStartPosition_ - clearCameraStartPosition_);
    clearCameraStartFov_ = camera_->GetFovY();

    ResetGameplayPostEffects();
    SceneManager::GetInstance()->SetCameraShakeStrength(0.0f);
    if (Input* input = Input::GetInstance()) {
        input->StopGamepadVibration();
    }
    player_->BeginClearFlight();
    enemyBulletManager_.Clear();
    SoundManager::GetInstance()->Play("StageClear");

    const float width = cfg.resultSize.x;
    const Vector2 titleOrigin { cfg.resultPosition.x, cfg.resultPosition.y + kTitleOffsetY };
    const Vector2 stageOrigin { titleOrigin.x, titleOrigin.y + kStageOffsetY };
    const Vector2 scoreOrigin { titleOrigin.x, titleOrigin.y + kScoreOffsetY };
    const Vector2 defeatedOrigin { titleOrigin.x, titleOrigin.y + kDefeatedOffsetY };
    const Vector2 returnOrigin { titleOrigin.x, cfg.resultPosition.y + cfg.resultSize.y };
    clearTitleBand_ = CreateResultBand(titleOrigin, width + kTitleBandWidthPadding, kTitleBandHeight, FeatherBand::Navy);
    clearStageBand_ = CreateResultBand(stageOrigin, width - kStageBandWidthInset, kStageBandHeight, FeatherBand::Cyan);
    clearScoreBand_ = CreateResultBand(scoreOrigin, width, kScoreBandHeight, FeatherBand::Navy);
    clearDefeatedBand_ = CreateResultBand(defeatedOrigin, width - kDefeatedBandWidthInset, kDefeatedBandHeight, FeatherBand::Navy);
    clearReturnBand_ = CreateResultBand(returnOrigin, width - kReturnBandWidthInset, kReturnBandHeight, FeatherBand::Navy);
    clearTitleText_ = CreateResultText(cfg.titleText, titleOrigin, kLeftAnchor, kTitleFontSize, cfg.resultWhite);
    const std::string* stageName = &stageSettings_.name;
    if (stageName->empty()) { stageName = &stageId_; }
    clearStageText_ = CreateResultText(*stageName, stageOrigin, kLeftAnchor, kStageFontSize, kResultInk);
    clearScoreLabel_ = CreateResultText(cfg.scoreLabel, scoreOrigin, kLeftAnchor, kScoreLabelFontSize, kResultAccent);
    clearScoreValue_ = CreateResultText(std::to_string(scoreHud_.GetScore()),
        GetBandPoint(scoreOrigin, width - kScoreValueRightInset), kRightAnchor, kScoreValueFontSize, cfg.resultWhite);
    clearDefeatedLabel_ = CreateResultText(cfg.defeatedLabel, defeatedOrigin, kLeftAnchor, kDefeatedLabelFontSize, kResultAccent);
    clearDefeatedValue_ = CreateResultText(std::to_string(defeatedTargetCount_),
        GetBandPoint(defeatedOrigin, width - kDefeatedValueRightInset), kRightAnchor, kDefeatedValueFontSize, cfg.resultWhite);
    clearReturnText_ = CreateResultText(cfg.returnPromptKeyboard,
        returnOrigin, kLeftAnchor, kReturnFontSize, cfg.resultWhite);

    clearIllustration_ = std::make_unique<Sprite>();
    clearIllustration_->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/VictoryClear.png");
    SetIllustrationZoom(*clearIllustration_, 1.0f);
    constexpr float kStarTileSize = 256.0f;
    clearStars_.clear();
    clearStars_.reserve(std::size(kClearStars));
    for (const auto& star : kClearStars) {
        auto sprite = std::make_unique<Sprite>();
        sprite->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/VictoryStars.png");
        sprite->SetAnchorPoint({ 0.5f, 0.5f });
        sprite->SetTextureLeftTop({ static_cast<float>(star.shape) * kStarTileSize, 0.0f });
        sprite->SetTextureSize({ kStarTileSize, kStarTileSize });
        clearStars_.push_back(std::move(sprite));
    }
    clearFadeSprite_ = std::make_unique<Sprite>();
    clearFadeSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    clearFadeSprite_->SetSize({ WinApp::kClientWidth, WinApp::kClientHeight });
    clearFadeSprite_->Update();
}

// クリア演出を更新する。
void GamePlayScene::UpdateClearPresentation()
{
    if (!player_->IsClearing()) { BeginClearPresentation(); }

    // 読み込み直後などの長いフレームで急接近やフラッシュを飛ばさない。
    constexpr float kMaxStepSeconds = 1.0f / 30.0f;
    const float deltaTimeSeconds = (std::min)(TimeManager::GetInstance()->GetUnscaledDeltaTime(), kMaxStepSeconds);
    const auto& cfg = GetUiSettingsConfig().clearResult;
    const bool isPlayingFlight = !hasSkippedClearResults_ && clearPresentationSeconds_ < cfg.cameraMoveSeconds;
    clearPresentationSeconds_ += deltaTimeSeconds;
    if (isPlayingFlight) {
        UpdateClearCamera(deltaTimeSeconds);
        if (OceanSurface* ocean = stageFloor_.GetOceanSurface()) {
            ocean->Update(deltaTimeSeconds);
            ocean->UpdatePlayerWake(player_->GetTranslate(), clearFlightDirection_, true, deltaTimeSeconds);
        }
    }

    const float resultSeconds = clearPresentationSeconds_ - cfg.cameraMoveSeconds;
    const Input* input = Input::GetInstance();
    if (!hasSkippedClearResults_ && resultSeconds >= 0.0f && resultSeconds < kStarBurstSeconds) {
        for (size_t index = 0; index < clearStars_.size(); ++index) {
            UpdateClearStar(*clearStars_[index], kClearStars[index], resultSeconds);
        }
    }
    if (clearExitSeconds_ >= 0.0f) {
        if (clearExitSeconds_ >= cfg.exitFadeSeconds) { return; }
        clearExitSeconds_ += deltaTimeSeconds;
        const float opacity = std::clamp(clearExitSeconds_ / cfg.exitFadeSeconds, 0.0f, 1.0f);
        clearFadeSprite_->SetColor({ cfg.fadeColor.x, cfg.fadeColor.y, cfg.fadeColor.z, opacity });
        if (clearExitSeconds_ >= cfg.exitFadeSeconds) {
            PageTransition::RequestReveal(cfg.fadeColor, cfg.exitFadeSeconds);
            SceneManager::GetInstance()->RequestTitleScene(true);
        }
        return;
    }

    if (!hasSkippedClearResults_ && resultSeconds >= -kAnticipationSeconds && resultSeconds < kFlashFallSeconds) {
        if (resultSeconds < 0.0f) {
            const float opacity = kAnticipationFadeMaxOpacity * GetAnticipation(resultSeconds) * (1.0f - GetStrike(resultSeconds));
            clearFadeSprite_->SetColor({ kAnticipationFadeRgb.x, kAnticipationFadeRgb.y, kAnticipationFadeRgb.z, opacity });
        } else {
            const float fade = Easing::SmoothStep((resultSeconds - kFlashHoldSeconds) / (kFlashFallSeconds - kFlashHoldSeconds));
            clearFadeSprite_->SetColor({ kImpactFlashRgb.x, kImpactFlashRgb.y, kImpactFlashRgb.z, 1.0f - fade });
        }
    }
    if (!hasSkippedClearResults_ && resultSeconds >= 0.0f && resultSeconds - deltaTimeSeconds < kSettleSeconds) {
        const float settle = Easing::EaseOutCubic((resultSeconds - kFlashHoldSeconds) / (kSettleSeconds - kFlashHoldSeconds));
        SetIllustrationZoom(*clearIllustration_, std::lerp(kImpactZoom, 1.0f, settle));
    }
    if (input && input->IsUsingGamepad()) {
        clearReturnText_->SetText(cfg.returnPromptGamepad);
    } else {
        clearReturnText_->SetText(cfg.returnPromptKeyboard);
    }
    clearReturnText_->Update();
    const bool shouldConfirm = input && (input->IsKeyTrigger(DIK_SPACE) || input->IsKeyTrigger(DIK_RETURN) ||
        input->IsKeyTrigger(DIK_RIGHT) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_A) || input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_B));
    if (shouldConfirm) {
        if (hasSkippedClearResults_ || resultSeconds >= cfg.continueRevealSeconds) {
            clearExitSeconds_ = 0.0f;
            clearFadeSprite_->SetColor({ cfg.fadeColor.x, cfg.fadeColor.y, cfg.fadeColor.z, 0.0f });
        } else {
            hasSkippedClearResults_ = true;
            SetIllustrationZoom(*clearIllustration_, 1.0f);
        }
    }
}

// クリアカメラを更新する。
void GamePlayScene::UpdateClearCamera(float deltaTimeSeconds)
{
    const auto& cfg = GetUiSettingsConfig().clearResult;
    const float presentationFov = cfg.presentationFov;
    constexpr float kPi = std::numbers::pi_v<float>;
    const float progress = std::clamp(clearPresentationSeconds_ / cfg.cameraMoveSeconds, 0.0f, 1.0f);
    const float blend = Easing::SmoothStep(progress);

    const Vector3& forward = clearFlightDirection_;
    const float flightDistance = clearFlightSpeedUnitsPerSecond_ * clearPresentationSeconds_;
    const Vector3 flightOffset = forward * flightDistance;
    const Vector3 playerPosition = clearFlightStartPosition_ + flightOffset;

    const auto shot = player_->UpdateClearFlight(playerPosition, forward, deltaTimeSeconds, progress);
    if (shot) {
        constexpr float kCameraJoinSeconds = 0.20f;
        const float t = std::clamp(clearPresentationSeconds_ / kCameraJoinSeconds, 0.0f, 1.0f);
        const float join = Easing::SmoothStep(t);
        camera_->SetNearClip(kVictoryCameraNearClip);
        camera_->SetTranslate(Lerp(clearCameraStartPosition_ + flightOffset, shot->position, join));
        camera_->SetRotate({
            MathUtility::LerpAngleRadians(clearCameraStartRotation_.x, shot->rotation.x, join),
            MathUtility::LerpAngleRadians(clearCameraStartRotation_.y, shot->rotation.y, join),
            MathUtility::LerpAngleRadians(clearCameraStartRotation_.z, shot->rotation.z, join)
        });
        const float resultSeconds = clearPresentationSeconds_ - cfg.cameraMoveSeconds;
        const float zoom = std::lerp(1.0f - kAnticipationZoomOutAmount * GetAnticipation(resultSeconds), kImpactZoom, GetStrike(resultSeconds));
        const float fov = 2.0f * std::atan(std::tan(shot->verticalFovRadians * 0.5f) / zoom);
        camera_->SetFovY(std::lerp(clearCameraStartFov_, fov, join));
        camera_->Update();
        if (skyBox_) { skyBox_->Update(camera_.get()); }
        return;
    }

    // 専用カメラのないモデルでは従来の回り込みを使う。
    const auto playerMatrix = MatrixMath::MakeAffineMatrix(player_->GetScale(), player_->GetRotate(), playerPosition);
    const Vector3 center = MatrixMath::Transform(clearPlayerBoundsCenter_, playerMatrix);
    Vector3 right {}, up {};
    StageRail::CalculateBasis(forward, right, up);
    const Vector3 startOffset = clearCameraStartPosition_ + flightOffset - center;
    const float startRight = Dot(startOffset, right);
    const float startForward = Dot(startOffset, forward);
    const float startAngle = std::atan2(startRight, startForward);
    const float angleDelta = std::remainder(kPi * kFallbackCameraAngleRatio - startAngle, 2.0f * kPi);
    const float angle = startAngle + angleDelta * blend;

    const Vector3 scale = player_->GetScale();
    const float radius = (std::max)(kFallbackCameraMinRadius, clearPlayerBoundsRadius_ *
        (std::max)({ std::abs(scale.x), std::abs(scale.y), std::abs(scale.z) }));
    const float halfFov = (std::min)(presentationFov * 0.5f,
        std::atan(std::tan(presentationFov * 0.5f) * camera_->GetAspectRatio()));
    const float distance = radius * kFallbackCameraDistanceFactor / std::sin(halfFov);
    const float horizontalDistance = std::lerp(std::hypot(startRight, startForward), distance, blend);
    const float height = std::lerp(Dot(startOffset, up), distance * kFallbackCameraHeightRatio, blend);
    const Vector3 cameraPosition = center + (right * std::sin(angle) + forward * std::cos(angle)) * horizontalDistance +
        up * height;
    const Vector3 screenRight = Normalize(Cross(Vector3 { 0.0f, 1.0f, 0.0f }, center - cameraPosition));
    const Vector3 resultTarget = center - screenRight * (distance * kFallbackCameraTargetRightShiftRatio);
    camera_->SetFovY(std::lerp(clearCameraStartFov_, presentationFov, blend));
    camera_->LookAt(cameraPosition, Lerp(clearCameraStartTarget_ + flightOffset, resultTarget, blend));
    camera_->Update();
    if (skyBox_) { skyBox_->Update(camera_.get()); }
}

// クリア演出を描画する。
void GamePlayScene::DrawClearPresentation() const
{
    const auto& cfg = GetUiSettingsConfig().clearResult;
    const float resultSeconds = clearPresentationSeconds_ - cfg.cameraMoveSeconds;
    if (hasSkippedClearResults_ || resultSeconds >= 0.0f) { clearIllustration_->Draw(); }
    if (!hasSkippedClearResults_ && resultSeconds >= 0.0f && resultSeconds < kStarBurstSeconds) {
        for (const auto& star : clearStars_) {
            if (star->GetColor().w > 0.0f) { star->Draw(); }
        }
    }
    if (hasSkippedClearResults_ || resultSeconds >= cfg.titleRevealSeconds) {
        const bool isScoreVisible = hasSkippedClearResults_ || resultSeconds >= cfg.scoreRevealSeconds;
        const bool isDefeatedVisible = hasSkippedClearResults_ || resultSeconds >= cfg.defeatedRevealSeconds;
        const bool isReturnVisible = hasSkippedClearResults_ || resultSeconds >= cfg.continueRevealSeconds;
        clearTitleBand_->Draw();
        clearStageBand_->Draw();
        if (isScoreVisible) { clearScoreBand_->Draw(); }
        if (isDefeatedVisible) { clearDefeatedBand_->Draw(); }
        if (isReturnVisible) { clearReturnBand_->Draw(); }
        TextRenderer::GetInstance()->PreDraw();
        clearTitleText_->Draw();
        clearStageText_->Draw();
        if (isScoreVisible) {
            clearScoreLabel_->Draw();
            clearScoreValue_->Draw();
        }
        if (isDefeatedVisible) {
            clearDefeatedLabel_->Draw();
            clearDefeatedValue_->Draw();
        }
        if (isReturnVisible) {
            clearReturnText_->Draw();
        }
    }
    const bool isFlashing = !hasSkippedClearResults_ && resultSeconds >= -kAnticipationSeconds && resultSeconds < kFlashFallSeconds;
    if (clearExitSeconds_ > 0.0f || isFlashing) {
        SpriteManager::GetInstance()->PreDraw();
        clearFadeSprite_->Draw();
    }
}
