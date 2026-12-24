#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace HudFrame {
inline constexpr Vector4 kPlayerActionCyan { 0.325f, 0.847f, 0.910f, 1.0f };
inline constexpr Vector4 kHudIvory { 0.920f, 0.965f, 1.000f, 0.78f };
inline constexpr Vector4 kHudPanel { 0.018f, 0.036f, 0.068f, 0.90f };
inline constexpr Vector4 kHudSideBorderColor { 0.92f, 0.97f, 1.0f, 0.35f };
inline constexpr float kHudCornerThickness = 5.0f;
inline constexpr float kInitializeHudFrameYOffset = 5.0f;
inline constexpr float kHudFeatherMaxWidth = 86.0f;
inline constexpr float kHudFeatherHeightRatio = 0.65f;
inline constexpr float kHudFeatherAspectHeightRatio = 0.5f;
inline constexpr float kHudFeatherOffsetXRatio = 0.35f;
inline constexpr float kHudFeatherOffsetYRatio = 0.12f;
inline constexpr float kHudFeatherRotationRadians = -0.22f;
inline constexpr Vector4 kHudFeatherColor { 0.94f, 0.98f, 1.0f, 0.86f };

// HUDフレームのパーツを追加する。
inline void AddHudFramePart(
    std::vector<std::unique_ptr<Sprite>>& sprites,
    const Vector2& position,
    const Vector2& size,
    const Vector4& color)
{
    auto sprite = std::make_unique<Sprite>();
    sprite->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    sprite->SetAnchorPoint({ 0.0f, 0.0f });
    sprite->SetPosition(position);
    sprite->SetSize(size);
    sprite->SetColor(color);
    sprite->Update();
    sprites.push_back(std::move(sprite));
}

// HUDフレームを初期化する（黒×白×シアン＋羽の統一デザイン）。
inline void Initialize(std::vector<std::unique_ptr<Sprite>>& sprites,
    const Vector2& position,
    const Vector2& size,
    const Vector2& anchor,
    const Vector4& accentColor)
{
    sprites.clear();
    const Vector2 topLeft {
        position.x - size.x * anchor.x,
        position.y - size.y * anchor.y
    };
    constexpr float kBorder = 2.0f;
    constexpr float kCornerLength = 44.0f;

    AddHudFramePart(sprites, topLeft, size, kHudPanel);
    AddHudFramePart(sprites, topLeft, { size.x, kBorder }, kHudIvory);
    AddHudFramePart(sprites, { topLeft.x, topLeft.y + size.y - kBorder }, { size.x, kBorder }, kHudIvory);
    AddHudFramePart(sprites, topLeft, { kBorder, size.y }, kHudSideBorderColor);
    AddHudFramePart(sprites, { topLeft.x + size.x - kBorder, topLeft.y }, { kBorder, size.y }, kHudSideBorderColor);
    AddHudFramePart(sprites, topLeft, { kCornerLength, kHudCornerThickness }, accentColor);
    AddHudFramePart(
        sprites,
        { topLeft.x + size.x - kCornerLength, topLeft.y + size.y - kInitializeHudFrameYOffset },
        { kCornerLength, kHudCornerThickness },
        accentColor);

    auto feather = std::make_unique<Sprite>();
    feather->Initialize(SpriteManager::GetInstance(), "resources/Textures/UI/SettingsFeather.png");
    feather->SetAnchorPoint({ 0.5f, 0.5f });
    const float featherWidth = (std::min)(kHudFeatherMaxWidth, size.y * kHudFeatherHeightRatio);
    feather->SetSize({ featherWidth, featherWidth * kHudFeatherAspectHeightRatio });
    feather->SetPosition({ topLeft.x + size.x - featherWidth * kHudFeatherOffsetXRatio,
        topLeft.y + size.y - featherWidth * kHudFeatherOffsetYRatio });
    feather->SetRotation(kHudFeatherRotationRadians);
    feather->SetColor(kHudFeatherColor);
    feather->Update();
    sprites.push_back(std::move(feather));
}

// HUDフレームを描画する。
inline void Draw(const std::vector<std::unique_ptr<Sprite>>& sprites)
{
    for (const std::unique_ptr<Sprite>& sprite : sprites) {
        sprite->Draw();
    }
}
}
