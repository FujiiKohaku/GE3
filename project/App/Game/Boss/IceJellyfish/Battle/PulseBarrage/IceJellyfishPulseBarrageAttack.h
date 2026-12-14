#pragma once

#include "../Common/IceJellyfishAttackMotion.h"
#include <array>
#include <cstddef>
#include <cstdint>

class IceJellyfish;
class IceJellyfishBattleState;

class IceJellyfishPulseBarrageAttack final {
public:
    // アイスジェリーフィッシュパルス弾幕攻撃を初期状態に戻す。
    void Reset();
    // アイスジェリーフィッシュパルス弾幕攻撃を開始する。
    void Start();
    // アイスジェリーフィッシュパルス弾幕攻撃を更新する。
    void Update(IceJellyfish& boss, float deltaTimeSeconds);

private:
    // Jellyfish攻撃テストを実行する。
    friend bool RunJellyfishAttackTests();
    // アイスジェリーフィッシュの状態テストを実行する。
    friend bool RunIceJellyfishStateTests();
    // リングを発射する。
    void FireRing(IceJellyfish& boss,
        int count, float spread, float speed, float angleOffset, bool includeCenter);
    int32_t pulseBarrageWave_ = -1;
    float pulseBarrageTimer_ = 0.0f;
};
