// スプライトや画像の表示・配置を確認するための開発用シーン。
#pragma once

#include "App/Scene/Common/BaseScene.h"
#include "Engine/2D/Sprite.h"
#include <array>
#include <cstddef>
#include <memory>

class SpriteTestScene : public BaseScene {
public:
    // 検証用の画像とスプライトを作り、表示位置や色を設定する。
    void Initialize() override;
    // スプライトテストシーンの終了処理を行う。
    void Finalize() override;
    // 検証用の入力や時間変化を、スプライトの配置・表示へ反映する。
    void Update() override;
    // 画面に重ねる2D要素を描画する。
    void Draw2D() override;
    // シーン内の3D要素を描画する。
    void Draw3D() override;
    // このシーンではこの描画経路を使用しないため、処理を行わない。
    void DrawParticle() override;
    // ImGuiの編集・確認用UIを描画する。
    void DrawImGui() override;

private:
    // デモを切り替える。
    void ChangeDemo(int direction);
    // 選択中デモを適用する。
    void ApplySelectedDemo();

private:
    std::unique_ptr<Sprite> backgroundSprite_;
    std::unique_ptr<Sprite> previewFrameSprite_;
    std::unique_ptr<Sprite> previewSprite_;
    std::size_t selectedDemoIndex_ = 0;

    const std::array<const char*, 70> materialFolders_ = {
        "Standard",
        "Wave",
        "Shake",
        "Pulse",
        "Twist",
        "Shear",
        "Bounce",
        "Ripple",
        "Jelly",
        "Grayscale",
        "Invert",
        "UVWave",
        "Pixelate",
        "Vignette",
        "Scanline",
        "Chromatic",
        "Dissolve",
        "Posterize",
        "RadialPulse",
        "ColorCycle",
        "Swing",
        "Squash",
        "Curtain",
        "Spiral",
        "Bulge",
        "Pinch",
        "PageCurl",
        "Wind",
        "Orbit",
        "Flip3D",
        "Elastic",
        "SineScale",
        "CornerPin",
        "Slant",
        "Breathing",
        "Sepia",
        "Threshold",
        "Neon",
        "Mosaic",
        "Mirror",
        "Kaleidoscope",
        "CRT",
        "Glitch",
        "Noise",
        "Fade",
        "Border",
        "CircleMask",
        "CheckerFade",
        "HeatHaze",
        "RainbowWave",
        "Shockwave",
        "DiamondWarp",
        "FanFold",
        "Pendulum",
        "Pop",
        "Ribbon",
        "VerticalStretch",
        "FishEyeMesh",
        "CornerWave",
        "WaveZoom",
        "Hologram",
        "Halftone",
        "Emboss",
        "EdgeDetect",
        "Toon",
        "HSVShift",
        "DropShadow",
        "Glow",
        "Blur",
        "OldFilm"
    };
};
