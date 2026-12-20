#pragma once
#include "Engine/2D/Sprite.h"
#include "Engine/math/MathStruct.h"
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

class Player;

// 画面左右端に配置し、サーキットラインと羽モチーフを機体状態と連動させるバイザーHUD。
class CircuitVisorHud {
public:
    // 左右のサーキット翼と6個のノードスプライトを初期化する。
    void Initialize();
    // プレイヤーの熱量・シールド・ロックオン・移動に応じて発光と位置を更新する。
    void Update(const Player& player, float deltaTimeSeconds);
    // バイザーHUDを描画する。
    void DrawSprites() const;

private:
    static constexpr size_t kNodeCount = 6; // 左3個 + 右3個（ホーミング最大6ロックと対応）

    std::unique_ptr<Sprite> leftWingSprite_;
    std::unique_ptr<Sprite> rightWingSprite_;
    std::array<std::unique_ptr<Sprite>, kNodeCount> nodeSprites_;
    std::vector<Vector3> scratchLockPositions_;

    Vector2 smoothedParallax_ {};
    float elapsedSeconds_ = 0.0f;
    float shieldGlow_ = 0.0f;
    float damageFlashSeconds_ = 0.0f;
    float shieldDeflectFlashSeconds_ = 0.0f;
    float shieldBreakFlashSeconds_ = 0.0f;
    float shieldRecoverFlashSeconds_ = 0.0f;
    int previousHp_ = -1;
    uint64_t previousShieldDeflectCount_ = 0;
    uint64_t previousShieldBreakCount_ = 0;
    bool hasShieldCounters_ = false;
    bool wasShieldBroken_ = false;
};
