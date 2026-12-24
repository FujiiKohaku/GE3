#pragma once
#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/math/MathStruct.h"
#include <array>
#include <memory>
#include <string>

class BaseBoss;
class Camera;

// ボス頭上に追従し、3D歯車リングの色・回転・フラッシュと同期するHPゲージHUD。
class BossHpHud {
public:
    // スプライトとテキストを初期化する。
    void Initialize(const char* fontPath);
    // ボス状態とカメラに応じて表示位置・残量・連動演出を更新する。
    void Update(const BaseBoss* boss, const Camera& camera, float deltaTimeSeconds);
    // ゲージのスプライトを描画する。
    void DrawSprites() const;
    // ボス名・状態テキストを描画する。
    void DrawText() const;

private:
    static constexpr size_t kTickCount = 4;

    std::unique_ptr<Sprite> panelBgSprite_;
    std::unique_ptr<Sprite> topBorderSprite_;
    std::unique_ptr<Sprite> bottomBorderSprite_;
    std::unique_ptr<Sprite> accentBarSprite_;
    std::unique_ptr<Sprite> gearBackdropSprite_;
    std::unique_ptr<Sprite> gearIconSprite_;
    std::unique_ptr<Sprite> trackSprite_;
    std::unique_ptr<Sprite> headTrailSprite_;
    std::unique_ptr<Sprite> headFillSprite_;
    std::unique_ptr<Sprite> shieldTrailSprite_;
    std::unique_ptr<Sprite> shieldFillSprite_;
    std::array<std::unique_ptr<Sprite>, kTickCount> tickSprites_;

    std::unique_ptr<Text> bossNameText_;
    std::unique_ptr<Text> phaseStatusText_;

    Vector2 smoothedPosition_ {};
    bool hasSmoothedPosition_ = false;
    float alpha_ = 0.0f;
    float displayedHeadTrail_ = 1.0f;
    float displayedShieldTrail_ = 1.0f;
    float previousHeadFraction_ = 1.0f;
    float previousShieldFraction_ = 1.0f;
    float damageFlashSeconds_ = 0.0f;
    float phaseBreakSpinBoost_ = 0.0f;
    float extraSpinRadians_ = 0.0f;
    float lastGearSpinRadians_ = 0.0f;
    bool wasHeadVulnerable_ = false;
    std::string cachedBossName_;
    std::string cachedPhaseStatus_;
};
