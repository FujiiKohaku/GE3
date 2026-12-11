#include "App/Game/UI/CircuitVisorHud.h"

#include "App/Game/Player/Player.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Winapp/WinApp.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr const char* kLeftWingTexturePath = "resources/Textures/UI/HudCircuitWingLeft.png";
constexpr const char* kRightWingTexturePath = "resources/Textures/UI/HudCircuitWingRight.png";
constexpr const char* kNodeGlowTexturePath = "resources/Textures/UI/HudCircuitNodeGlow.png";

constexpr float kTextureWidth = 256.0f;
constexpr float kWingDrawWidth = 216.0f;
constexpr float kWingDrawHeight = static_cast<float>(WinApp::kClientHeight);
constexpr float kWingEdgeInset = -12.0f;
constexpr float kNodeBaseSize = 36.0f;
constexpr float kDamageFlashDuration = 0.28f;

// 256x720 テクスチャ上の左翼ノード中心座標（上・中・下）。
constexpr std::array<Vector2, 3> kLeftNodeTexCoords {{
    { 163.0f, 230.0f },
    { 145.0f, 360.0f },
    { 163.0f, 490.0f },
}};

constexpr Vector3 kNormalCyan { 0.34f, 0.88f, 1.00f };
constexpr Vector3 kShieldWhiteCyan { 0.72f, 0.96f, 1.00f };
constexpr Vector3 kOverheatOrange { 1.00f, 0.44f, 0.12f };
constexpr Vector3 kDamageRed { 1.00f, 0.20f, 0.18f };
constexpr Vector3 kHomingLockColor { 0.82f, 0.56f, 1.00f };

Vector3 LerpColor(const Vector3& a, const Vector3& b, float t)
{
    const float k = std::clamp(t, 0.0f, 1.0f);
    return {
        a.x + (b.x - a.x) * k,
        a.y + (b.y - a.y) * k,
        a.z + (b.z - a.z) * k
    };
}
}

void CircuitVisorHud::Initialize()
{
    leftWingSprite_ = std::make_unique<Sprite>();
    leftWingSprite_->Initialize(SpriteManager::GetInstance(), kLeftWingTexturePath);
    leftWingSprite_->SetAnchorPoint({ 0.0f, 0.0f });
    leftWingSprite_->SetSize({ kWingDrawWidth, kWingDrawHeight });
    leftWingSprite_->SetColor({ kNormalCyan.x, kNormalCyan.y, kNormalCyan.z, 0.42f });
    leftWingSprite_->Update();

    rightWingSprite_ = std::make_unique<Sprite>();
    rightWingSprite_->Initialize(SpriteManager::GetInstance(), kRightWingTexturePath);
    rightWingSprite_->SetAnchorPoint({ 0.0f, 0.0f });
    rightWingSprite_->SetSize({ kWingDrawWidth, kWingDrawHeight });
    rightWingSprite_->SetColor({ kNormalCyan.x, kNormalCyan.y, kNormalCyan.z, 0.42f });
    rightWingSprite_->Update();

    for (auto& node : nodeSprites_) {
        node = std::make_unique<Sprite>();
        node->Initialize(SpriteManager::GetInstance(), kNodeGlowTexturePath);
        node->SetAnchorPoint({ 0.5f, 0.5f });
        node->SetSize({ kNodeBaseSize, kNodeBaseSize });
        node->SetColor({ kNormalCyan.x, kNormalCyan.y, kNormalCyan.z, 0.45f });
        node->Update();
    }

    smoothedParallax_ = {};
    elapsedSeconds_ = 0.0f;
    shieldGlow_ = 0.0f;
    damageFlashSeconds_ = 0.0f;
    previousHp_ = -1;
}

void CircuitVisorHud::Update(const Player& player, float deltaTimeSeconds)
{
    const float dt = (std::max)(0.0f, deltaTimeSeconds);
    elapsedSeconds_ += dt;

    // 被弾検知
    const int currentHp = player.GetCurrentHp();
    if (previousHp_ >= 0 && currentHp < previousHp_) {
        damageFlashSeconds_ = kDamageFlashDuration;
    }
    previousHp_ = currentHp;
    damageFlashSeconds_ = (std::max)(0.0f, damageFlashSeconds_ - dt);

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

    // 熱量・シールド・被弾を合成したバイザーカラー
    const float heatRatio = player.IsOverheated() ? 1.0f : std::clamp(player.GetHeatRatio(), 0.0f, 1.0f);
    const float heatBlend = std::clamp((heatRatio - 0.35f) / 0.65f, 0.0f, 1.0f);
    const float damageRatio = damageFlashSeconds_ / kDamageFlashDuration;
    const float breath = 0.5f + 0.5f * std::sin(elapsedSeconds_ * 2.2f);
    const float overheatPulse = player.IsOverheated()
        ? (0.5f + 0.5f * std::sin(elapsedSeconds_ * 14.0f))
        : 0.0f;

    Vector3 visorColor = LerpColor(kNormalCyan, kOverheatOrange, heatBlend);
    visorColor = LerpColor(visorColor, kShieldWhiteCyan, shieldGlow_ * 0.75f);
    visorColor = LerpColor(visorColor, kDamageRed, damageRatio * 0.85f);

    const float baseAlpha = 0.36f + 0.05f * breath + 0.16f * heatBlend
        + 0.12f * overheatPulse + 0.24f * shieldGlow_ + 0.22f * damageRatio;
    const float clampedAlpha = std::clamp(baseAlpha, 0.0f, 0.82f);

    const float shieldExpand = shieldGlow_ * 6.0f;
    const float leftX = kWingEdgeInset + smoothedParallax_.x - shieldExpand;
    const float rightX = static_cast<float>(WinApp::kClientWidth) - kWingDrawWidth
        - kWingEdgeInset + smoothedParallax_.x + shieldExpand;
    const float wingY = smoothedParallax_.y;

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
    const float scaleX = kWingDrawWidth / kTextureWidth;

    for (size_t i = 0; i < kNodeCount; ++i) {
        const bool isRight = (i % 2) == 1;
        const size_t slot = i / 2; // 0:上, 1:中, 2:下（左右交互に点灯）
        const Vector2 texCoord = kLeftNodeTexCoords[slot];
        const float nodeX = isRight
            ? (rightX + (kTextureWidth - texCoord.x) * scaleX)
            : (leftX + texCoord.x * scaleX);
        const float nodeY = wingY + texCoord.y;

        const bool isLockedNode = isHomingMode && (i < lockCount);
        const float streamWave = 0.5f + 0.5f * std::sin(elapsedSeconds_ * 3.4f - static_cast<float>(slot) * 1.1f);

        Vector3 nodeColor = visorColor;
        float nodeAlpha = clampedAlpha * (0.65f + 0.35f * streamWave);
        float nodeScale = 0.82f + 0.14f * streamWave + 0.15f * shieldGlow_;
        if (isLockedNode) {
            nodeColor = LerpColor(kHomingLockColor, { 1.0f, 1.0f, 1.0f }, 0.45f);
            nodeAlpha = 0.96f;
            nodeScale = 1.24f + 0.10f * std::sin(elapsedSeconds_ * 12.0f + static_cast<float>(i));
        }

        auto& node = *nodeSprites_[i];
        node.SetPosition({ nodeX, nodeY });
        node.SetSize({ kNodeBaseSize * nodeScale, kNodeBaseSize * nodeScale });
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
