#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include <memory>
#include <utility>
#include <vector>

namespace HudFrame {
inline constexpr Vector4 kPlayerActionCyan { 0.325f, 0.847f, 0.910f, 1.0f };
inline constexpr Vector4 kHudIvory { 0.910f, 0.870f, 0.750f, 1.0f };
inline constexpr Vector4 kHudPanel { 0.025f, 0.055f, 0.100f, 0.84f };
inline constexpr float kHudCornerThickness = 6.0f;
inline constexpr float kInitializeHudFrameYOffset = 6.0f;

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

// HUDフレームを初期化する。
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
    constexpr float kBorder = 3.0f;
    constexpr float kCornerLength = 28.0f;

    AddHudFramePart(sprites, topLeft, size, kHudPanel);
    AddHudFramePart(sprites, topLeft, { size.x, kBorder }, kHudIvory);
    AddHudFramePart(sprites, { topLeft.x, topLeft.y + size.y - kBorder }, { size.x, kBorder }, kHudIvory);
    AddHudFramePart(sprites, topLeft, { kBorder, size.y }, kHudIvory);
    AddHudFramePart(sprites, { topLeft.x + size.x - kBorder, topLeft.y }, { kBorder, size.y }, kHudIvory);
    AddHudFramePart(sprites, topLeft, { kCornerLength, kHudCornerThickness }, accentColor);
    AddHudFramePart(
        sprites,
        { topLeft.x + size.x - kCornerLength, topLeft.y + size.y - kInitializeHudFrameYOffset },
        { kCornerLength, kHudCornerThickness },
        accentColor);
}

// HUDフレームを描画する。
inline void Draw(const std::vector<std::unique_ptr<Sprite>>& sprites)
{
    for (const std::unique_ptr<Sprite>& sprite : sprites) {
        sprite->Draw();
    }
}
}
