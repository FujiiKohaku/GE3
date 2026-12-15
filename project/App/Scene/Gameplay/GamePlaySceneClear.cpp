#include "App/Scene/Gameplay/GamePlayScene.h"

#include "App/Game/Common/GameTiming.h"
#include "App/Game/UI/HudFrame.h"
#include "App/Scene/Common/PageTransition.h"
#include "App/Scene/Common/SceneManager.h"
#include "App/Scene/Title/TitleScene/TitleScene.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "Engine/3D/OceanSurface.h"
#include "Engine/3D/SkyBox/SkyBox.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Input/Input.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/audio/SoundManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

namespace {
constexpr const char* kResultFont = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr float kCameraMoveSeconds = 1.1f;
constexpr float kTitleRevealSeconds = 0.75f;
constexpr float kScoreRevealSeconds = 1.30f;
constexpr float kDefeatedRevealSeconds = 1.65f;
constexpr float kContinueRevealSeconds = 2.05f;
constexpr float kMinimumFlightSpeedUnitsPerSecond = 7.0f;
constexpr float kExitFadeSeconds = 0.45f;
constexpr Vector2 kResultPosition { 48.0f, 158.0f };
constexpr Vector2 kResultSize { 408.0f, 354.0f };
constexpr Vector2 kLeftAnchor { 0.0f, 0.5f };
constexpr Vector2 kRightAnchor { 1.0f, 0.5f };
constexpr Vector4 kResultWhite { 0.92f, 0.97f, 1.0f, 1.0f };
constexpr Vector4 kFadeColor { 0.0f, 0.0f, 0.0f, 1.0f };

// 結果テキストを作成する。
std::unique_ptr<Text> CreateResultText(const std::string& label, const Vector2& position,
    const Vector2& anchor, float fontSize, const Vector4& color)
{
    auto text = std::make_unique<Text>();
    text->Initialize(kResultFont);
    text->SetText(label);
    text->SetPosition(position);
    text->SetAnchorPoint(anchor);
    text->SetFontSize(fontSize);
    text->SetColor(color);
    text->Update();
    return text;
}
}

// ステージを描画したまま機体へ回り込み、リザルトを重ねる。
void GamePlayScene::BeginClearPresentation()
{
    hasStartedClearPresentation_ = true;
    clearFlightStartPosition_ = player_->GetTranslate();
    const Vector3 flightForward = player_->GetFlightForward();
    const Vector3 horizontalForward { flightForward.x, 0.0f, flightForward.z };
    clearFlightDirection_ = Normalize(horizontalForward);
    if (Vector3Length(horizontalForward) <= 0.001f) {
        const float yaw = player_->GetRotate().y;
        clearFlightDirection_ = { -std::sin(yaw), 0.0f, std::cos(yaw) };
    }
    float flightSpeedPerStep = railSpeed_;
    if (stageSettings_.allRangeMode) {
        const Vector3 velocity = player_->GetAutomaticWorldVelocity();
        flightSpeedPerStep = std::hypot(velocity.x, velocity.z);
    }
    clearFlightSpeedUnitsPerSecond_ = (std::max)(kMinimumFlightSpeedUnitsPerSecond,
        flightSpeedPerStep * GameTiming::CalculateReferenceStep(1.0f));
    clearCameraStartPosition_ = camera_->GetTranslate();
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

    HudFrame::Initialize(clearResultFrame_, kResultPosition, kResultSize, {}, HudFrame::kPlayerActionCyan);
    clearTitleText_ = CreateResultText("STAGE CLEAR", { 72.0f, 208.0f }, kLeftAnchor, 38.0f, HudFrame::kPlayerActionCyan);
    const std::string* stageName = &stageSettings_.name;
    if (stageName->empty()) { stageName = &stageId_; }
    clearStageText_ = CreateResultText(*stageName, { 74.0f, 259.0f }, kLeftAnchor, 20.0f, kResultWhite);
    clearScoreLabel_ = CreateResultText("SCORE", { 74.0f, 325.0f }, kLeftAnchor, 20.0f, HudFrame::kPlayerActionCyan);
    clearScoreValue_ = CreateResultText(std::to_string(scoreHud_.GetScore()),
        { 428.0f, 325.0f }, kRightAnchor, 32.0f, kResultWhite);
    clearDefeatedLabel_ = CreateResultText("撃破数", { 74.0f, 390.0f }, kLeftAnchor, 20.0f, HudFrame::kPlayerActionCyan);
    clearDefeatedValue_ = CreateResultText(std::to_string(defeatedTargetCount_),
        { 428.0f, 390.0f }, kRightAnchor, 27.0f, kResultWhite);
    clearReturnText_ = CreateResultText("タイトルへ戻る [ENTER / SPACE]",
        { 74.0f, 467.0f }, kLeftAnchor, 18.0f, kResultWhite);

    clearFadeSprite_ = std::make_unique<Sprite>();
    clearFadeSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    clearFadeSprite_->SetSize({ WinApp::kClientWidth, WinApp::kClientHeight });
    clearFadeSprite_->Update();
}

// クリア演出を更新する。
void GamePlayScene::UpdateClearPresentation()
{
    if (!hasStartedClearPresentation_) { BeginClearPresentation(); }

    const float deltaTimeSeconds = TimeManager::GetInstance()->GetUnscaledDeltaTime();
    clearPresentationSeconds_ += deltaTimeSeconds;
    UpdateClearCamera(deltaTimeSeconds);
    if (OceanSurface* ocean = stageFloor_.GetOceanSurface()) {
        ocean->Update(deltaTimeSeconds);
        ocean->UpdatePlayerWake(player_->GetTranslate(), clearFlightDirection_, true, deltaTimeSeconds);
    }

    const Input* input = Input::GetInstance();
    if (clearExitSeconds_ >= 0.0f) {
        if (clearExitSeconds_ >= kExitFadeSeconds) { return; }
        clearExitSeconds_ += deltaTimeSeconds;
        const float opacity = std::clamp(clearExitSeconds_ / kExitFadeSeconds, 0.0f, 1.0f);
        clearFadeSprite_->SetColor({ 0.0f, 0.0f, 0.0f, opacity });
        if (clearExitSeconds_ >= kExitFadeSeconds) {
            PageTransition::RequestReveal(kFadeColor, kExitFadeSeconds);
            SceneManager::GetInstance()->SetNextScene(std::make_unique<TitleScene>(TitleScene::Entry::AfterClear));
        }
        return;
    }

    const bool isUsingGamepad = input && input->IsUsingGamepad();
    const char* returnMessage = "タイトルへ戻る [ENTER / SPACE]";
    if (isUsingGamepad) { returnMessage = "タイトルへ戻る [A / B]"; }
    clearReturnText_->SetText(returnMessage);
    clearReturnText_->Update();
    const bool shouldConfirm = input && (input->IsKeyTrigger(DIK_SPACE) || input->IsKeyTrigger(DIK_RETURN) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_A) || input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_B));
    if (shouldConfirm) {
        if (hasSkippedClearResults_ || clearPresentationSeconds_ >= kContinueRevealSeconds) {
            clearExitSeconds_ = 0.0f;
            clearFadeSprite_->SetColor({ 0.0f, 0.0f, 0.0f, 0.0f });
        } else {
            hasSkippedClearResults_ = true;
        }
    }
}

// クリアカメラを更新する。
void GamePlayScene::UpdateClearCamera(float deltaTimeSeconds)
{
    constexpr float kPresentationFov = 0.6f;
    constexpr float kPi = std::numbers::pi_v<float>;
    const float progress = std::clamp(clearPresentationSeconds_ / kCameraMoveSeconds, 0.0f, 1.0f);
    const float blend = progress * progress * (3.0f - 2.0f * progress);

    const Vector3& forward = clearFlightDirection_;
    const float flightDistance = clearFlightSpeedUnitsPerSecond_ * clearPresentationSeconds_;
    const Vector3 flightOffset = forward * flightDistance;
    const Vector3 playerPosition = clearFlightStartPosition_ + flightOffset;

    const auto playerMatrix = MatrixMath::MakeAffineMatrix(player_->GetScale(), player_->GetRotate(), playerPosition);
    const Vector3 center = MatrixMath::Transform(clearPlayerBoundsCenter_, playerMatrix);
    Vector3 right {}, up {};
    StageRail::CalculateBasis(forward, right, up);
    const Vector3 startOffset = clearCameraStartPosition_ + flightOffset - center;
    const float startRight = Dot(startOffset, right);
    const float startForward = Dot(startOffset, forward);
    const float startAngle = std::atan2(startRight, startForward);
    const float angleDelta = std::remainder(kPi * 0.25f - startAngle, 2.0f * kPi);
    const float angle = startAngle + angleDelta * blend;

    const Vector3 scale = player_->GetScale();
    const float radius = (std::max)(4.5f, clearPlayerBoundsRadius_ *
        (std::max)({ std::abs(scale.x), std::abs(scale.y), std::abs(scale.z) }));
    const float halfFov = (std::min)(kPresentationFov * 0.5f,
        std::atan(std::tan(kPresentationFov * 0.5f) * camera_->GetAspectRatio()));
    const float distance = radius * 1.45f / std::sin(halfFov);
    const float horizontalDistance = std::lerp(std::hypot(startRight, startForward), distance, blend);
    const float height = std::lerp(Dot(startOffset, up), distance * 0.18f, blend);
    const Vector3 cameraPosition = center + (right * std::sin(angle) + forward * std::cos(angle)) * horizontalDistance +
        up * height;
    const Vector3 screenRight = Normalize(Cross(Vector3 { 0.0f, 1.0f, 0.0f }, center - cameraPosition));
    const Vector3 resultTarget = center - screenRight * (distance * 0.20f);
    camera_->SetFovY(std::lerp(clearCameraStartFov_, kPresentationFov, blend));
    camera_->LookAt(cameraPosition, Lerp(clearCameraStartTarget_ + flightOffset, resultTarget, blend));
    camera_->Update();
    player_->UpdateClearFlight(playerPosition, forward, deltaTimeSeconds);
    if (skyBox_) { skyBox_->Update(camera_.get()); }
}

// クリア演出を描画する。
void GamePlayScene::DrawClearPresentation() const
{
    if (hasSkippedClearResults_ || clearPresentationSeconds_ >= kTitleRevealSeconds) {
        HudFrame::Draw(clearResultFrame_);
        TextRenderer::GetInstance()->PreDraw();
        clearTitleText_->Draw();
        clearStageText_->Draw();
        if (hasSkippedClearResults_ || clearPresentationSeconds_ >= kScoreRevealSeconds) {
            clearScoreLabel_->Draw();
            clearScoreValue_->Draw();
        }
        if (hasSkippedClearResults_ || clearPresentationSeconds_ >= kDefeatedRevealSeconds) {
            clearDefeatedLabel_->Draw();
            clearDefeatedValue_->Draw();
        }
        if (hasSkippedClearResults_ || clearPresentationSeconds_ >= kContinueRevealSeconds) {
            clearReturnText_->Draw();
        }
    }
    if (clearExitSeconds_ > 0.0f) {
        SpriteManager::GetInstance()->PreDraw();
        clearFadeSprite_->Draw();
    }
}
