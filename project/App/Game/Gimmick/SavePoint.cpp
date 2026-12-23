#include "App/Game/Gimmick/SavePoint.h"

#include "App/Game/Config/GimmickSettingsConfig.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>

namespace {
struct ArrivalPanelPart {
    const char* texturePath;
    Vector2 offset;
    Vector2 size;
    float rotation;
    Vector4 color;
};

constexpr const char* kCompactFrameTexture = "resources/Textures/UI/HudTutorialCompactFrame.png";
constexpr Vector4 kAccentColor { 0.325f, 0.847f, 0.910f, 0.95f };
constexpr ArrivalPanelPart kArrivalPanelParts[] = {
    { kCompactFrameTexture, { 0.0f, 0.0f }, { 760.0f, 108.0f }, 0.0f, { 1.0f, 1.0f, 1.0f, 0.96f } },
};
constexpr float kBodyRoughness = 0.4f;
constexpr float kBodyMetallic = 0.4f;
constexpr float kBodySpecularStrength = 0.5f;
constexpr Vector3 kBoundaryColorRgb { 0.08f, 0.8f, 1.0f };
constexpr float kInitialArrivalFontSize = 54.0f;
constexpr float kIdlePulseSpeed = 2.0f;
constexpr float kIdleGlowBaseStrength = 1.4f;
constexpr float kIdleGlowAmplitude = 0.2f;
constexpr float kActivatedBoundaryInitialAlpha = 0.28f;
constexpr float kActivatedGlowBaseStrength = 1.3f;
constexpr float kActivatedGlowBurstStrength = 2.0f;
constexpr float kHudBaseScale = 0.88f;
constexpr float kReferenceWidthPixels = 1920.0f;
constexpr float kReferenceHeightPixels = 1080.0f;
constexpr float kArrivalPanelCenterYRatio = 0.39f;
constexpr float kArrivalFlashDurationSeconds = 0.18f;
constexpr float kArrivalTextOffsetX = 16.0f;
constexpr float kArrivalTextOffsetY = -2.0f;
constexpr float kArrivalTextBaseFontSize = 42.0f;
}

// セーブ地点のインスタンスを作る。
SavePoint::SavePoint() = default;
// セーブ地点のインスタンスを破棄する。
SavePoint::~SavePoint() = default;

// セーブ地点を初期化する。
void SavePoint::Initialize(const SavePointSettings& settings, const Vector3& playerPosition)
{
    const auto& cfg = GetGimmickSettingsConfig().savePoint;
    settings_ = settings;
    previousPlayerPosition_ = playerPosition;
    hasActivated_ = false;
    animationTimeSeconds_ = 0.0f;
    arrivalRemainingSeconds_ = 0.0f;
    body_ = std::make_unique<Object3d>();
    body_->Initialize(Object3dManager::GetInstance());
    body_->SetModel(ModelManager::GetInstance()->Load("Environment/SavePoint/SavePointBody.obj"));
    body_->SetScale(settings_.scale);
    body_->SetTranslate(settings_.position);
    body_->SetRotate({ 0.0f, settings_.yawRadians, 0.0f });
    body_->SetEnableLighting(true);
    body_->SetSurfaceProperties(kBodyRoughness, kBodyMetallic, kBodySpecularStrength);
    body_->Update();
    glow_ = std::make_unique<Object3d>();
    glow_->Initialize(Object3dManager::GetInstance());
    glow_->SetModel(ModelManager::GetInstance()->Load("Environment/SavePoint/SavePointGlow.obj"));
    glow_->SetScale(settings_.scale);
    glow_->SetTranslate(settings_.position);
    glow_->SetRotate({ 0.0f, settings_.yawRadians, 0.0f });
    glow_->SetEnableLighting(false);
    glow_->Update();
    boundary_ = std::make_unique<Object3d>();
    boundary_->Initialize(Object3dManager::GetInstance());
    boundary_->SetModel(ModelManager::GetInstance()->CreatePlane("resources/Textures/white.png"));
    boundary_->SetTranslate({ settings_.position.x,
        settings_.position.y + cfg.boundaryCenterHeight * settings_.scale.y, settings_.position.z });
    boundary_->SetRotate({ 0.0f, settings_.yawRadians, 0.0f });
    boundary_->SetScale({ cfg.boundaryHalfWidth * 2.0f * settings_.scale.x,
        cfg.boundaryHeight * settings_.scale.y, 1.0f });
    boundary_->SetColor({ kBoundaryColorRgb.x, kBoundaryColorRgb.y, kBoundaryColorRgb.z, cfg.boundaryOpacity });
    boundary_->SetEnableLighting(false);
    boundary_->SetTransparent(true);
    boundary_->Update();
    arrivalText_ = std::make_unique<Text>();
    arrivalText_->Initialize("resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf");
    arrivalText_->SetText(cfg.arrivalText);
    arrivalText_->SetAnchorPoint({ 0.5f, 0.5f });
    arrivalText_->SetFontSize(kInitialArrivalFontSize);
    arrivalText_->Update();
    arrivalPanel_.clear();
    for (const auto& part : kArrivalPanelParts) {
        auto sprite = std::make_unique<Sprite>();
        sprite->Initialize(SpriteManager::GetInstance(), part.texturePath);
        sprite->SetAnchorPoint({ 0.5f, 0.5f });
        sprite->SetRotation(part.rotation);
        arrivalPanel_.push_back(std::move(sprite));
    }
}

// 通路を通過したかを返す。
bool SavePoint::IsPassageCrossed(const SavePointSettings& settings,
    const Vector3& previousPosition, const Vector3& currentPosition)
{
    if (settings.scale.x <= 0.0f || settings.scale.y <= 0.0f) { return false; }
    const float forwardX = std::sin(settings.yawRadians);
    const float forwardZ = std::cos(settings.yawRadians);
    const float previousDistance = (previousPosition.x - settings.position.x) * forwardX
        + (previousPosition.z - settings.position.z) * forwardZ;
    const float currentDistance = (currentPosition.x - settings.position.x) * forwardX
        + (currentPosition.z - settings.position.z) * forwardZ;
    if (previousDistance > 0.0f || currentDistance <= 0.0f) { return false; }
    const float crossingRatio = -previousDistance / (currentDistance - previousDistance);
    const float crossingX = previousPosition.x
        + (currentPosition.x - previousPosition.x) * crossingRatio - settings.position.x;
    const float crossingZ = previousPosition.z
        + (currentPosition.z - previousPosition.z) * crossingRatio - settings.position.z;
    const float localX = crossingX * forwardZ - crossingZ * forwardX;
    const float localY = previousPosition.y
        + (currentPosition.y - previousPosition.y) * crossingRatio - settings.position.y;
    const auto& cfg = GetGimmickSettingsConfig().savePoint;
    const float triggerHalfWidth = (std::max)(cfg.boundaryHalfWidth * settings.scale.x, cfg.minTriggerHalfWidth);
    const float triggerHalfHeight = (std::max)(cfg.boundaryHeight * 0.5f * settings.scale.y, cfg.minTriggerHalfHeight);
    const float centerHeight = cfg.boundaryCenterHeight * settings.scale.y;
    return std::abs(localX) <= triggerHalfWidth
        && localY >= centerHeight - triggerHalfHeight
        && localY <= centerHeight + triggerHalfHeight;
}

// セーブ地点を更新する。
bool SavePoint::Update(const Vector3& playerPosition, float deltaTimeSeconds)
{
    const auto& cfg = GetGimmickSettingsConfig().savePoint;
    const float elapsedSeconds = (std::max)(deltaTimeSeconds, 0.0f);
    animationTimeSeconds_ += elapsedSeconds;
    arrivalRemainingSeconds_ = (std::max)(0.0f, arrivalRemainingSeconds_ - elapsedSeconds);
    bool hasJustActivated = false;
    if (!hasActivated_ && IsPassageCrossed(settings_, previousPlayerPosition_, playerPosition)) {
        hasActivated_ = true;
        hasJustActivated = true;
        arrivalRemainingSeconds_ = cfg.arrivalDurationSeconds;
    }
    previousPlayerPosition_ = playerPosition;
    const float idlePulse = std::sin(animationTimeSeconds_ * kIdlePulseSpeed);
    float boundaryAlpha = cfg.boundaryOpacity + cfg.boundaryOpacityAmplitude * idlePulse;
    float glowStrength = kIdleGlowBaseStrength + kIdleGlowAmplitude * idlePulse;
    if (hasActivated_) {
        const float activationSeconds = cfg.arrivalDurationSeconds - arrivalRemainingSeconds_;
        const float fadeRatio = (std::max)(0.0f, 1.0f - activationSeconds / cfg.boundaryFadeSeconds);
        boundaryAlpha = kActivatedBoundaryInitialAlpha * fadeRatio;
        glowStrength = kActivatedGlowBaseStrength + kActivatedGlowBurstStrength * fadeRatio;
    }
    glow_->SetColor({ glowStrength, glowStrength, glowStrength, 1.0f });
    boundary_->SetColor({ kBoundaryColorRgb.x, kBoundaryColorRgb.y, kBoundaryColorRgb.z, boundaryAlpha });
    if (arrivalRemainingSeconds_ > 0.0f) {
        // Sprite and Text both draw in the fixed UI coordinate space.
        constexpr float kClientWidthPixels = static_cast<float>(WinApp::kClientWidth);
        constexpr float kClientHeightPixels = static_cast<float>(WinApp::kClientHeight);
        const float hudScale = kHudBaseScale * (std::min)(
            kClientWidthPixels / kReferenceWidthPixels, kClientHeightPixels / kReferenceHeightPixels);
        const Vector2 center { kClientWidthPixels * 0.5f, kClientHeightPixels * kArrivalPanelCenterYRatio };
        const float opacity = (std::min)(1.0f, arrivalRemainingSeconds_ / cfg.arrivalFadeSeconds);
        const float flash = (std::max)(0.0f, 1.0f -
            (cfg.arrivalDurationSeconds - arrivalRemainingSeconds_) / kArrivalFlashDurationSeconds);
        for (size_t i = 0; i < arrivalPanel_.size(); ++i) {
            const auto& part = kArrivalPanelParts[i];
            auto& sprite = arrivalPanel_[i];
            Vector4 color = part.color;
            color.w *= opacity;
            if (part.color.w == kAccentColor.w) {
                color.x += (1.0f - color.x) * flash;
                color.y += (1.0f - color.y) * flash;
            }
            sprite->SetColor(color);
            sprite->SetPosition({ center.x + part.offset.x * hudScale, center.y + part.offset.y * hudScale });
            sprite->SetSize({ part.size.x * hudScale, part.size.y * hudScale });
            sprite->Update();
        }
        arrivalText_->SetPosition({ center.x + kArrivalTextOffsetX * hudScale, center.y + kArrivalTextOffsetY * hudScale });
        const float fontSize = kArrivalTextBaseFontSize * hudScale;
        if (arrivalText_->GetFontSize() != fontSize) { arrivalText_->SetFontSize(fontSize); }
        arrivalText_->SetColor({ 1.0f, 1.0f, 1.0f, opacity });
        arrivalText_->Update();
    }
    return hasJustActivated;
}

// シーン内の3D要素を描画する。
void SavePoint::Draw3D()
{
    const auto& cfg = GetGimmickSettingsConfig().savePoint;
    const float forwardDistance = (settings_.position.x - previousPlayerPosition_.x) * std::sin(settings_.yawRadians)
        + (settings_.position.z - previousPlayerPosition_.z) * std::cos(settings_.yawRadians);
    if (forwardDistance < -cfg.behindDistance || forwardDistance > cfg.previewDistance) { return; }
    body_->Draw();
    glow_->Draw();
    if (!hasActivated_ || arrivalRemainingSeconds_ > cfg.arrivalDurationSeconds - cfg.boundaryFadeSeconds) {
        boundary_->Draw();
    }
}

// 到着パネルを描画する。
void SavePoint::DrawArrivalPanel()
{
    if (arrivalRemainingSeconds_ <= 0.0f) { return; }
    for (const auto& sprite : arrivalPanel_) { sprite->Draw(); }
}

// 画面に重ねる2D要素を描画する。
void SavePoint::Draw2D()
{
    if (arrivalRemainingSeconds_ > 0.0f) { arrivalText_->Draw(); }
}
