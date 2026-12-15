#pragma once

#include <cstdint>

// フィアワーム本体のバランス設定。
struct FearWormCoreSettings {
    float headHp = 40.0f;
    float bodyHp = 12.0f;
    int32_t segmentCount = 10;
    float baseMoveSpeed = 0.065f;
    float maxMoveSpeedAdd = 0.25f;
    float headScale = 3.45f;
    float bodyScale = 2.45f;
    float tailScale = 2.15f;
    float collisionRadiusScale = 0.90f;
    float battleHeightOffset = -5.0f;
    float actionRecoverySeconds = 1.6f;
    float movementTransitionSeconds = 0.22f;
    float normalFireIntervalSeconds = 22.0f / 60.0f;
    float missileAttackIntervalSeconds = 18.0f;
    float headMuzzleOffset = 4.2f;
    float deathFreezeDurationSeconds = 0.18f;
    float deathBurstStartSeconds = 0.95f;
    float deathDurationSeconds = 3.65f;
};

struct FearWormBeamAttackSettings {
    int32_t damage = 1;
    float playerCollisionRadius = 1.0f;
    float intimidationDurationSeconds = 2.0f;
    float centeringDurationSeconds = 1.0f;
    float chargeDurationSeconds = 1.5f;
    float chargeLockLeadSeconds = 0.35f;
    float centerHeightOffset = 8.0f;
};

struct FearWormCoilBarrageAttackSettings {
    float formationDurationSeconds = 1.1f;
    float attackDurationSeconds = 2.4f;
    float releaseDurationSeconds = 0.8f;
    float fireIntervalSeconds = 0.6f;
    int32_t bulletCount = 3;
    float spreadRatio = 0.35f;
    float baseRadius = 7.0f;
    float height = 15.0f;
};

struct FearWormDriftBurstAttackSettings {
    int32_t shotCount = 3;
    float shotIntervalSeconds = 0.12f;
};

struct FearWormHeadChargeAttackSettings {
    float chargeDurationSeconds = 0.95f;
    float shotIntervalSeconds = 0.22f;
    int32_t shotMax = 3;
    float bulletSpeed = 1.40f;
    float bulletScale = 0.88f;
    float bulletCollisionRadius = 2.75f;
    int32_t bulletDamage = 3;
    float bulletLifetimeSeconds = 20.0f;
    float headAimFollowRate = 0.18f;
};

struct FearWormLineMissileAttackSettings {
    float formationDurationSeconds = 1.0f;
    float aimWaitDurationSeconds = 2.0f;
    float fireIntervalSeconds = 0.45f;
    float postFireCooldownSeconds = 1.8f;
    float targetOffsetX = 20.0f;
    float attackHeight = 15.0f;
    float targetForwardOffset = 75.0f;
};

struct FearWormSpiralBarrageAttackSettings {
    float threatDurationSeconds = 2.0f;
    float spiralDurationSeconds = 5.0f;
    float fireIntervalSeconds = 0.10f;
    int32_t maxShotsPerUpdate = 3;
    float forwardOffsetAdd = 50.0f;
    float height = 7.0f;
    float maxRadius = 25.0f;
    float minHeight = 1.5f;
};

struct FearWormWeaveSpreadAttackSettings {
    float angleRate = 1.35f;
    float width = 13.0f;
    float height = 7.0f;
    float verticalAmplitude = 9.0f;
    float spreadAngleRadians = 0.14f;
};

struct FearWormAttacksSettings {
    FearWormBeamAttackSettings beam;
    FearWormCoilBarrageAttackSettings coilBarrage;
    FearWormDriftBurstAttackSettings driftBurst;
    FearWormHeadChargeAttackSettings headCharge;
    FearWormLineMissileAttackSettings lineMissile;
    FearWormSpiralBarrageAttackSettings spiralBarrage;
    FearWormWeaveSpreadAttackSettings weaveSpread;
};

struct FearWormSettings {
    FearWormCoreSettings core;
    FearWormAttacksSettings attacks;
};

// アイスジェリーフィッシュ本体のバランス設定。
struct IceJellyfishCoreSettings {
    float maxHp = 120.0f;
    float segmentHp = 9.0f;
    float madModeHealthThreshold = 0.35f;
    float coreDamageMultiplier = 1.5f;
    float coreCollisionRadius = 3.6f;
    float hitFlashSeconds = 0.12f;
    float hoverDistance = 125.0f;
    float hoverHorizontalFrequency = 0.32f;
    float hoverHorizontalAmplitude = 8.0f;
    float hoverVerticalFrequency = 0.72f;
    float hoverVerticalAmplitude = 5.0f;
    float attackIntervalSeconds = 2.0f;
    float deadDurationSeconds = 2.0f;
    float deadFallSpeedUnitsPerSecond = 9.0f;
    float deadForwardSpeedUnitsPerSecond = 5.0f;
};

struct IceJellyfishPulseBarrageSettings {
    int32_t bulletDamage = 1;
    float waveIntervalSeconds = 0.18f;
    float firstWaveSpread = 0.12f;
    float firstWaveSpeed = 0.65f;
    float secondWaveSpread = 0.22f;
    float secondWaveSpeed = 0.62f;
    float finalWaveSpread = 0.08f;
    float finalWaveSpeed = 0.82f;
};

struct IceJellyfishIceSpearSettings {
    int32_t spearCount = 5;
    float bulletBaseSpeed = 0.78f;
    float bulletSpeedPerVolley = 0.06f;
    float bulletSpread = 0.055f;
    int32_t bulletDamage = 1;
    int32_t centerBulletDamage = 2;
    float firstVolleyDelaySeconds = 1.0f;
    float volleyIntervalSeconds = 0.20f;
};

struct IceJellyfishIcePillarSettings {
    int32_t damage = 2;
    float aheadDistance = 190.0f;
    float revealSeconds = 2.0f;
    float waveTimeoutSeconds = 9.0f;
    float modelGrowthSeconds = 0.18f;
    float collisionHalfWidth = 6.5f;
    float collisionHalfDepth = 4.0f;
    float collisionBottomOffset = 2.0f;
    float collisionTopOffset = 40.0f;
};

struct IceJellyfishAttacksSettings {
    IceJellyfishPulseBarrageSettings pulseBarrage;
    IceJellyfishIceSpearSettings iceSpear;
    IceJellyfishIcePillarSettings icePillar;
};

struct IceJellyfishSettings {
    IceJellyfishCoreSettings core;
    IceJellyfishAttacksSettings attacks;
};

struct BossSettingsConfig {
    FearWormSettings fearWorm;
    IceJellyfishSettings iceJellyfish;
};

// ロード済みのボス戦闘バランス設定を返す（初回アクセス時に自動ロード）。
const BossSettingsConfig& GetBossSettingsConfig();

// resources/settingsJson/bosssettings/ 配下の各ボスJSONを再読み込みする。
void ReloadBossSettingsConfig();
