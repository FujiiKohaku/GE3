#pragma once

#include "Engine/math/MathStruct.h"
#include <array>
#include <cstdint>

// 全ボス共通の演出設定。
struct BossCommonSettings {
    float partHitScaleDurationSeconds = 0.15f;
    float partHitScaleIncrease = 0.20f;
};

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
    float waitDurationSeconds = 4.0f;
    float fireDurationSeconds = 3.0f;
    float fadeOutDurationSeconds = 0.5f;
    float maxLength = 400.0f;
    float extendSpeedPerSecond = 1000.0f;
    float fireWidth = 3.5f;
    float fadeOutShrinkSpeedPerSecond = 8.0f;
    float chargeAimFollowBlend = 0.08f;
    float fireAimFollowBlend = 0.015f;
    float fadeOutAimFollowBlend = 0.01f;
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
    float coilAngleRate = 2.35f;
    float coilSegmentAngleRadians = 0.65f;
    float coilSegmentHeightRate = 0.46f;
    float barrageSegmentAngleRadians = 0.17f;
    float barrageAngularSpeedRadiansPerSecond = 0.35f;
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
    float effectIntervalSeconds = 0.14f;
    Vector4 chargedBulletColor { 1.0f, 0.0f, 0.0f, 1.0f };
    Vector4 chargingHeadColor { 1.0f, 0.48f, 0.08f, 1.0f };
    Vector4 firingHeadColor { 1.0f, 0.08f, 0.02f, 1.0f };
    float chargePulseAdd = 0.12f;
    float chargePulseFrequency = 24.0f;
    float chargePulseAmplitude = 0.08f;
};

struct FearWormLineMissileAttackSettings {
    float formationDurationSeconds = 1.0f;
    float aimWaitDurationSeconds = 2.0f;
    float fireIntervalSeconds = 0.45f;
    float postFireCooldownSeconds = 1.8f;
    float targetOffsetX = 20.0f;
    float attackHeight = 15.0f;
    float targetForwardOffset = 75.0f;
    float formationWaveScaleY = 3.2f;
    float formationWaveScaleZ = 2.0f;
    float formationWaveFrequency = 4.2f;
    float formationDepthFrequencyRate = 0.8f;
    float formationVerticalPhaseStepRadians = 0.8f;
    float formationDepthPhaseStepRadians = 0.6f;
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
    float spiralAngleSpeed = 2.5f;
    float barrageAngleSpeed = 4.0f;
    float spreadWaveFrequency = 2.5f;
    float spreadHalfRange = 0.22f;
};

struct FearWormWeaveSpreadAttackSettings {
    float angleRate = 1.35f;
    float width = 13.0f;
    float height = 7.0f;
    float verticalAmplitude = 9.0f;
    float spreadAngleRadians = 0.14f;
    float verticalFrequency = 2.0f;
    float depthAmplitude = 2.5f;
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

struct FearWormMovementSettings {
    float orbitAngularSpeed = 0.72f;
    float orbitRadiusX = 16.0f;
    float orbitRadiusY = 7.0f;
    float orbitHeight = 7.0f;
    float orbitLateralSwayFrequency = 2.0f;
    float orbitLateralSwayAmplitude = 2.0f;
    float orbitDepthSwayFrequency = 0.80f;
    float orbitDepthSwayAmplitude = 3.0f;
    float driftHorizontalFrequency = 0.65f;
    float driftHorizontalAmplitude = 8.0f;
    float driftHeight = 8.0f;
    float driftVerticalFrequency = 0.85f;
    float driftVerticalAmplitude = 4.5f;
    float driftDepthFrequency = 0.50f;
    float driftDepthAmplitude = 2.0f;
};

struct FearWormWaitSettings {
    float activationLeadDistance = 160.0f;
    float fallbackMoveXFrequency = 1.00f;
    float fallbackMoveXAmplitude = 6.0f;
    float fallbackMoveYFrequency = 1.30f;
    float fallbackMoveYAmplitude = 2.5f;
    float fallbackMoveZFrequency = 0.60f;
    float fallbackMoveZAmplitude = 3.0f;
    float waitingOffsetX = -34.0f;
    float waitingOffsetY = 18.0f;
    float waitingExtraForwardOffset = 22.0f;
};

struct FearWormEntrySettings {
    float shadowDurationSeconds = 2.0f;
    float flightDurationSeconds = 2.4f;
    float segmentDelaySeconds = 0.075f;
    float headTurnSeconds = 2.1f;
    float turnRadius = 24.0f;
    float gearJoinSeconds = 0.90f;
    float gearFillSeconds = 1.50f;
    float surfaceOffsetX = 0.0f;
    float surfaceOffsetZ = 124.0f;
    float turnLiftHeight = 11.0f;
    float submergeDepthY = 12.0f;
    float arcExtraHeight = 25.0f;
    float arcMinHeight = 50.0f;
    float waveFrequency = 5.2f;
    float waveSegmentPhaseStep = 0.70f;
    float lateralWaveAmplitude = 6.0f;
    float verticalWaveAmplitude = 1.8f;
    float forwardWaveAmplitude = 2.0f;
    float splashHeightOffset = 1.0f;
    Vector3 surfaceScale { 42.0f, 68.0f, 1.0f };
    float surfaceHeightOffset = 2.5f;
    float surfaceVisualOffsetZ = -14.0f;
};

struct FearWormSettings {
    FearWormCoreSettings core;
    FearWormWaitSettings wait;
    FearWormMovementSettings movement;
    FearWormEntrySettings entry;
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
    Vector3 muzzleOffset { 0.0f, -2.0f, -15.0f };
    Vector4 bulletColor { 1.0f, 0.0f, 0.0f, 1.0f };
    Vector3 centerBulletScale { 0.46f, 0.46f, 0.95f };
    Vector3 ringBulletScale { 0.42f, 0.42f, 0.90f };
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
    Vector4 bulletColor { 1.0f, 0.0f, 0.0f, 1.0f };
    Vector4 chargedColor { 1.65f, 0.45f, 2.80f, 1.0f };
    Vector3 bulletScale { 0.30f, 0.30f, 1.25f };
    Vector3 centerBulletScale { 0.44f, 0.44f, 1.70f };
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
    float floorOffsetBelowHover = 55.0f;
    float passedPillarDistance = 10.0f;
    std::array<float, 3> laneOffsets { -15.0f, 0.0f, 15.0f };
    std::array<float, 3> spikeOffsets { -4.0f, 0.0f, 4.0f };
};

struct IceJellyfishAttacksSettings {
    IceJellyfishPulseBarrageSettings pulseBarrage;
    IceJellyfishIceSpearSettings iceSpear;
    IceJellyfishIcePillarSettings icePillar;
};

struct IceJellyfishPoseSettings {
    float bodyAlpha = 0.95f;
    float minimumWaveSpeed = 0.95f;
    float maximumWaveSpeed = 1.35f;
    float minimumWaveAmplitude = 0.82f;
    float maximumWaveAmplitude = 1.25f;
    float maximumPoseDeltaSeconds = 0.1f;
    float floatFrequency = 1.10f;
    float bellLiftAmplitude = 0.8f;
    float radialContraction = 0.10f;
    float bellHeightContraction = 0.20f;
    float shadowPaddingBase = 1.2f;
    float shadowPaddingRadiusFactor = 0.020f;
    float tentacleShadowPaddingBase = 1.2f;
    float tentacleShadowPaddingRadiusFactor = 0.020f;
    float tentacleAzimuthOffset = 0.25f;
    float waveSpeedVariationWeight = 0.15f;
    float wavePhaseVariationWeight = 0.35f;
    float tentacleRootRadius = 10.5f;
    float tentacleRootHeight = -1.2f;
    float contractionFrequency = 0.72f;
    float rootBend = 0.30f;
    float rootBendAmplitude = 0.44f;
    float rootContractionBend = 0.42f;
    float waveDelayPerSegment = 0.68f;
    float waveDelayAcceleration = 0.045f;
    float bendWaveFrequency = 1.15f;
    float tipCurlFrequency = 1.30f;
    float tipCurlDelay = 0.90f;
    float tipCurlAmplitude = 0.36f;
    float bendPerSegment = 0.045f;
    float bendAzimuthPhaseWeight = 0.35f;
    float bendWaveAmplitude = 0.095f;
    float bendWaveAmplitudePerSegment = 0.017f;
    float contractionBend = 0.025f;
    float contractionBendPerSegment = 0.010f;
    float swayFrequency = 0.95f;
    float swayDelayPerSegment = 0.58f;
    float swayAmplitude = 0.025f;
    float swayAmplitudePerSegment = 0.011f;
    float swayTipAmplitude = 0.14f;
    float rootFollowRate = 9.0f;
    float followRateTipReduction = 6.0f;
    float segmentBaseLength = 5.4f;
    float segmentLengthReduction = 0.32f;
    float segmentLengthScale = 1.5f;
    float stretchAmplitude = 0.025f;
    float stretchTipAmplitude = 0.035f;
    float segmentBaseWidth = 6.6f;
    float segmentWidthReduction = 0.88f;
    float tipEndRatio = 0.025f;
    float jointSpacingRatio = 0.94f;
    float pillarModelHeightOffset = 0.35f;
    float pillarBaseHeightVariation = 0.88f;
    float pillarHeightVariationStep = 0.08f;
    float pillarModelWidth = 4.0f;
    float pillarModelHeight = 11.0f;
    float pillarRotationCenterIndex = 2.5f;
    float pillarRotationStep = 0.08f;
    Vector4 bellColor { 0.65f, 0.86f, 1.0f, 0.95f };
    Vector4 coreHitColor { 4.0f, 3.4f, 2.8f, 1.0f };
    Vector4 exposedCoreColor { 3.6f, 1.8f, 0.35f, 1.0f };
    Vector4 coreColor { 2.8f, 1.25f, 0.25f, 1.0f };
    Vector4 tentacleColor { 0.55f, 0.80f, 1.0f, 0.95f };
    Vector3 coreOffset { 0.0f, -2.0f, 0.0f };
    float bellWaveAmplitude = 1.5f;
    float tentacleWaveAmplitude = 0.12f;
};

struct IceJellyfishCollisionSettings {
    float bellRadius = 22.0f;
    float bellAnimationFrequency = 1.10f;
    float primaryWaveXFrequency = 0.16f;
    float primaryWaveZFrequency = 0.12f;
    float primaryWaveWeight = 0.65f;
    float secondaryWavePhaseOffset = 0.45f;
    float secondaryWaveXFrequency = 0.11f;
    float secondaryWaveZFrequency = 0.18f;
    float secondaryWaveWeight = 0.35f;
    float radialPulseAmplitudeScale = 0.020f;
    float legacyPulseRadialScale = 0.018f;
    float legacyPulseHeightScale = 0.025f;
    float bellSurfaceHeightOffset = 0.5f;
    float panelWidthPadding = 0.12f;
    float panelLengthPadding = 0.3f;
    float panelThickness = 1.65f;
    float rimToothRadius = 21.45f;
    float rimToothHeight = -1.55f;
    Vector3 rimToothSize { 1.5f, 3.1f, 4.4f };
    std::array<float, 7> domeRadii { 0.0f, 4.4f, 8.8f, 13.2f, 17.3f, 20.3f, 22.0f };
    std::array<float, 7> domeHeights { 12.0f, 11.7f, 10.9f, 9.4f, 7.2f, 4.3f, 0.0f };
    int32_t domeSlices = 32;
    int32_t rimToothCount = 16;
};

struct IceJellyfishSettings {
    IceJellyfishCoreSettings core;
    IceJellyfishPoseSettings pose;
    IceJellyfishCollisionSettings collision;
    IceJellyfishAttacksSettings attacks;
};

struct BossSettingsConfig {
    BossCommonSettings common;
    FearWormSettings fearWorm;
    IceJellyfishSettings iceJellyfish;
};

// ロード済みのボス戦闘バランス設定を返す（初回アクセス時に自動ロード）。
const BossSettingsConfig& GetBossSettingsConfig();

// resources/SettingsJson/Boss/ 配下の各ボスJSONを再読み込みする。
void ReloadBossSettingsConfig();

// ボス設定JSONの読み込み・保持・再読み込みを担当するローダークラス。
class BossConfigLoader final {
public:
    static const BossSettingsConfig& Get() { return GetBossSettingsConfig(); }
    static void Reload() { ReloadBossSettingsConfig(); }
};
