#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <memory>
#include <vector>

class Camera;
class Player;

// 機体の照準・武器・耐久状態を画面に表示する。
class PlayerHud {
public:
    void InitializeReticles();
    void InitializeWeaponPanel(const char* defaultFont, const char* weaponFont);
    void InitializeGauges();
    void InitializePlayerState(const Player& player, const char* weaponFont);

    void UpdateReticles(const Player& player, const Camera& camera);
    void UpdateWeaponName(const Player& player);
    void UpdateWeaponIcons(const Player& player, const Camera& camera, bool isBossDefeated);
    void UpdateGauges(const Player& player, const Camera& camera);
    void HideGauges() { arePlayerGaugesVisible_ = false; }

    void DrawReticles(const Player& player) const;
    void DrawSprites(bool isPaused) const;
    void DrawText() const;

private:
    friend class ShadowTestStage;

    std::unique_ptr<Sprite> aimSprite_;
    std::unique_ptr<Sprite> nearAimSprite_;
    bool isNearAimVisible_ = false;
    float previousMissileReloadRatio_ = 1.0f;
    bool wasHomingReloadSelected_ = false;
    float missileReadyFlashRemainingSeconds_ = 0.0f;
    std::unique_ptr<Sprite> overheatGaugeSprite_;
    bool wasReticleOverheated_ = false;
    float overheatReadyFlashRemainingSeconds_ = 0.0f;
    std::vector<std::unique_ptr<Sprite>> homingLockSprites_;
    std::unique_ptr<Sprite> weaponHudBgSprite_;
    std::unique_ptr<Sprite> weaponHudIconSprite_;
    std::unique_ptr<Sprite> weaponSwitchIconSprite_;
    std::unique_ptr<Text> weaponSwitchNameText_;
    int previousWeaponIconIndex_ = 0;
    float weaponSwitchRemainingSeconds_ = 0.0f;
    float weaponSwitchHorizontalOffsetPixels_ = 0.0f;
    bool isWeaponSwitchPlacementPending_ = false;
    bool isWeaponSwitchVisible_ = false;

    std::vector<std::unique_ptr<Sprite>> weaponHudFrameSprites_;
    std::unique_ptr<Text> weaponHudLabelText_;
    std::unique_ptr<Text> weaponHudNameText_;

    // 機体の左右に重ねる円弧ゲージ。
    std::unique_ptr<Sprite> playerHpArcSprite_;
    std::unique_ptr<Sprite> playerShieldPipsSprite_;
    float lastShieldRatio_ = 1.0f;
    float shieldPipFlashSeconds_ = 0.0f;
    bool arePlayerGaugesVisible_ = false;
};
