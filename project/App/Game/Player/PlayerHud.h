#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class Camera;
class Player;

// 機体の照準・武器・耐久状態を画面に表示する。
class PlayerHud {
public:
    enum class HitMarkerKind { Normal, Kill, Guarded };

    // レティクルを初期化する。
    void InitializeReticles();
    // 武器パネルを初期化する。
    void InitializeWeaponPanel(const char* defaultFont, const char* weaponFont);
    // ゲージを初期化する。
    void InitializeGauges();
    // プレイヤーの状態を初期化する。
    void InitializePlayerState(const Player& player, const char* weaponFont);

    // レティクルを更新する。
    void UpdateReticles(const Player& player, const Camera& camera);
    // 初期化済みの照準が実際に表示される UI 座標を返す。
    std::optional<Vector2> GetReticleUiPosition() const
    {
        if (!aimSprite_) { return std::nullopt; }
        return aimSprite_->GetPosition();
    }
    // 命中時のヒットマーカー演出を開始する。
    void TriggerHitMarker(HitMarkerKind kind);
    // 武器の名前を更新する。
    void UpdateWeaponName(const Player& player);
    // 武器アイコンを更新する。
    void UpdateWeaponIcons(const Player& player, const Camera& camera, bool isBossDefeated);
    // ゲージを更新する。
    void UpdateGauges(const Player& player, const Camera& camera, float shieldHighlight = 0.0f);
    // ゲージを非表示にする。
    void HideGauges() { arePlayerGaugesVisible_ = false; }

    // レティクルを描画する。
    void DrawReticles(const Player& player) const;
    // スプライトを描画する。
    void DrawSprites(bool isPaused) const;
    // テキストを描画する。
    void DrawText() const;

private:
    std::unique_ptr<Sprite> aimSprite_;
    std::unique_ptr<Sprite> nearAimSprite_;
    bool isNearAimVisible_ = false;
    float previousMissileReloadRatio_ = 1.0f;
    bool wasHomingReloadSelected_ = false;
    float missileReadyFlashRemainingSeconds_ = 0.0f;
    std::unique_ptr<Sprite> overheatGaugeSprite_;
    bool wasReticleOverheated_ = false;
    float overheatReadyFlashRemainingSeconds_ = 0.0f;
    std::array<std::unique_ptr<Sprite>, 4> hitMarkerOutlineSprites_;
    std::array<std::unique_ptr<Sprite>, 4> hitMarkerSprites_;
    float hitMarkerRemainingSeconds_ = 0.0f;
    float hitMarkerDurationSeconds_ = 0.14f;
    HitMarkerKind hitMarkerKind_ = HitMarkerKind::Normal;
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
    float shieldDamageTrailRatio_ = 1.0f;
    float shieldDamageHoldSeconds_ = 0.0f;
    float shieldLostFromRatio_ = 1.0f;
    float shieldLostToRatio_ = 1.0f;
    bool isShieldQteBurstActive_ = false;
    bool arePlayerGaugesVisible_ = false;
};
