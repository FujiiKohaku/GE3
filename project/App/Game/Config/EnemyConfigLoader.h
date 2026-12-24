// 通常敵の戦闘バランス・落下演出パラメータを SettingsJson/Enemy/ から読み込む設定ローダー。
#pragma once

#include "Engine/math/MathStruct.h"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

struct EnemyFallOutConfig {
    float gravity = 42.0f;
    float maxDurationSeconds = 4.0f;
    float smokeIntervalSeconds = 0.09f;
    float offscreenMarginPixels = 160.0f;
    Vector3 initialVelocity { 6.0f, 5.0f, 3.0f };
    Vector3 initialAngularVelocity { 3.2f, 4.5f, 5.2f };
};

struct EnemyBulletCommonConfig {
    float cullDistanceBehindPlayer = 120.0f;
    float approachWarningSeconds = 0.45f;
    float approachFlashLeadSeconds = 0.10f;
    float approachFlashDurationSeconds = 0.09f;
};

struct EnemyCommonConfig {
    Vector3 defaultScale { 2.0f, 2.0f, 2.0f };
    float defaultCollisionRadius = 3.0f;
    float shootingRange = 280.0f;
    EnemyFallOutConfig fallOut;
    EnemyBulletCommonConfig bullet;
    float defaultNormalMapStrength = 0.2f;
    float defaultRoughness = 0.38f;
    float defaultMetallic = 0.60f;
    float defaultSpecularStrength = 0.75f;
    float appearanceRoughness = 0.25f;
    float appearanceMetallic = 0.15f;
    float appearanceSpecularStrength = 0.65f;
    float eyeTravelRadiusRatioX = 0.80f;
    float eyeTravelMaxX = 0.14f;
    float eyeTravelRadiusRatioY = 0.55f;
    float eyeTravelMaxY = 0.10f;
    float eyeSmoothingRate = 14.0f;
    float bodyHover = 0.035f;
    float recoilDurationSeconds = 0.16f;
    float gazeGain = 8.0f;
    float sidePartWaveFrequency = 3.5f;
    float sidePartOffsetX = 0.09f;
    float sidePartOffsetY = 0.14f;
    float tailOffsetY = 0.18f;
    float tailWaveFrequency = 7.0f;
    float cannonRecoilOffsetZ = 0.11f;
    float tankOffsetY = 0.07f;
    float tankWaveFrequency = 2.4f;
    float bulletTrailWidthScale = 1.3f;
    float bulletTrailOpacity = 0.80f;
    float bulletAuraRadiusScale = 2.4f;
};

struct NormalEnemyTypeConfig {
    float hp = 4.0f;
    Vector3 scale { 3.0f, 3.0f, 3.0f };
    float fireIntervalSeconds = 2.0f;
    float bulletSpeed = 0.48f;
    bool radialShotEnabled = true;
    int32_t radialBulletCount = 8;
    float radialSpreadAngleDegrees = 15.0f;
    float leadPredictionRatio = 0.65f;
    float maxLeadDistanceRatio = 0.75f;
};

struct ArmoredEnemyTypeConfig {
    float hp = 10.0f;
    Vector3 scale { 2.6f, 2.6f, 2.6f };
    Vector4 color { 0.38f, 0.42f, 0.50f, 1.0f };
    int32_t fireIntervalFrames = 60;
    float bulletSpeed = 0.80f;
    bool radialShotEnabled = false;
};

struct MoveEnemyTypeConfig {
    float hp = 4.0f;
    float moveSpeed = 2.0f;
    float amplitude = 5.0f;
    float frequency = 2.0f;
    float fireIntervalSeconds = 1.0f;
    float bulletSpeed = 0.80f;
    float sineWaveForwardSpeedMultiplier = 1.5f;
};

struct SwarmEnemyFormationConfig {
    float spiralSpinSpeed = 2.4f;
    float spiralRadiusX = 4.5f;
    float spiralRadiusY = 8.0f;
    float spiralDepthZ = 3.0f;
    float wallSpacingX = 2.5f;
    float wallSpacingY = 6.0f;
    float wallWaveFreqZ = 3.0f;
    float wallWaveAmpZ = 1.2f;
    float glyphHalfWidth = 9.0f;
    float glyphTopY = 8.0f;
    float glyphBottomY = -6.0f;
    float glyphHeightSpan = 14.0f;
    float glyphWaveFreqY = 3.2f;
    float glyphWavePhaseStepY = 0.35f;
    float glyphWaveAmpY = 0.45f;
    float glyphWaveFreqZ = 2.0f;
    float glyphWavePhaseStepZ = 0.22f;
    float glyphWaveAmpZ = 1.3f;
    float diamondSpacingX = 2.6f;
    float diamondTopY = 8.0f;
    float diamondSpacingY = 4.0f;
    float diamondWaveFreqZ = 2.4f;
    float diamondWaveRowPhaseStepZ = 0.6f;
    float diamondWaveAmpZ = 0.8f;
    float waveTimeSpeed = 2.8f;
    float waveSpacingX = 1.45f;
    float waveAmpY = 6.5f;
    float waveAmpZ = 2.2f;
    float waveSlotPhaseStep = 0.72f;
    float arrowBaseOffsetX = -10.0f;
    float arrowSpanX = 13.0f;
    float arrowHalfHeightY = 8.0f;
    float arrowWaveFreqY = 3.0f;
    float arrowWavePhaseStepY = 0.3f;
    float arrowWaveAmpY = 0.35f;
    float arrowWaveFreqZ = 2.2f;
    float arrowWavePhaseStepZ = 0.2f;
    float arrowWaveAmpZ = 1.1f;
    Vector4 glyphArrowColor { 1.0f, 0.25f, 0.82f, 1.0f };
    Vector4 diamondColor { 1.0f, 0.82f, 0.18f, 1.0f };
    Vector4 waveColor { 0.35f, 1.0f, 0.30f, 1.0f };
    Vector4 defaultColor { 0.20f, 0.95f, 1.0f, 1.0f };
};

struct SwarmEnemyTypeConfig {
    float hp = 1.0f;
    Vector3 scale { 0.58f, 0.58f, 0.58f };
    float collisionRadius = 1.15f;
    float exitX = 40.0f;
    float startX = 38.0f;
    float bulletSpeed = 1.15f;
    float fadeOutDurationSeconds = 0.70f;
    float attackIntervalBaseSeconds = 0.90f;
    float attackIntervalSlotStepSeconds = 0.12f;
    float initialAttackDelayBaseSeconds = 0.35f;
    float initialAttackDelaySlotStepSeconds = 0.13f;
    int32_t maximumShots = 2;
    float predictionRatio = 0.45f;
    float stage01FirstShotDelaySeconds = 0.65f;
    float stage01ShotSpacingSeconds = 0.25f;
    float rollSwingFreq = 4.0f;
    float rollSwingAmpRadians = 0.28f;
    float rollSwingSlotPhaseStep = 0.25f;
    float bulletWavePhaseStep = 0.72f;
    SwarmEnemyFormationConfig formation;
};

struct NormalEnemyBulletConfig {
    Vector4 color { 0.48f, 0.0f, 0.0f, 1.0f };
    Vector3 scale { 0.70f, 0.70f, 0.70f };
    float maxLifeTimeSeconds = 20.0f;
    float collisionRadius = 1.5f;
};

struct PaintBulletConfig {
    Vector4 color { 1.0f, 0.0f, 0.0f, 1.0f };
    Vector3 scale { 0.6f, 0.6f, 0.6f };
    float maxLifeTimeSeconds = 20.0f;
};

struct TurretEnemyBulletConfig {
    float displayScale = 0.45f;
    float collisionRadius = 2.25f;
    float speedMultiplier = 5.0f;
    float maxLifeTimeSeconds = 20.0f;
    Vector4 color { 0.65f, 0.12f, 1.0f, 1.0f };
    Vector4 trailColor { 0.65f, 0.20f, 1.0f, 0.65f };
    float trailMaxLength = 16.0f;
    float trailWidth = 0.38f;
};

struct TrackingEnemyBulletConfig {
    float launchDurationSeconds = 0.45f;
    float launchUpSpeed = 0.55f;
    float missileStartSpeed = 0.15f;
    float missileMaxSpeed = 1.35f;
    float accelDurationSeconds = 1.50f;
    float trackingRate = 0.060f;
    float trackingDurationSeconds = 1.50f;
    float passCheckDelaySeconds = 0.25f;
    float maximumLeadSeconds = 1.0f;
    Vector3 scale { 0.45f, 0.45f, 0.45f };
    float maxLifeTimeSeconds = 20.0f;
    float collisionRadius = 1.8f;
    int32_t damage = 2;
};

struct SwarmPulseBulletConfig {
    Vector3 scale { 0.22f, 0.22f, 0.22f };
    float maxLifeTimeSeconds = 20.0f;
    float collisionRadius = 1.0f;
    int32_t damage = 1;
    Vector4 color { 1.0f, 0.0f, 0.0f, 1.0f };
    float verticalWaveRatio = 0.55f;
    float spinSpeedRadiansPerSecond = 13.2f;
};

struct PaintShooterEnemyTypeConfig {
    float hp = 7.0f;
    float fireIntervalSeconds = 1.5f;
    float bulletSpeed = 0.85f;
};

struct DashEnemyTypeConfig {
    float teleportDespawnDistance = 300.0f;
    float passBehindFinishDistance = -60.0f;
    float activationMaxVerticalOffset = 40.0f;
    float activationMaxHorizontalOffset = 70.0f;
    float stagingHorizontalOffsetLimit = 40.0f;
    float stagingVerticalOffsetLimit = 24.0f;
    float entrySideOffsetDistance = 35.0f;
    float exitSpeed = 45.0f;
    Vector4 idleColor { 0.70f, 0.78f, 0.88f, 1.0f };
    Vector4 lockedColor { 1.0f, 0.20f, 0.16f, 1.0f };
    Vector4 dashColor { 1.0f, 0.04f, 0.02f, 1.0f };
    float warningSideLateralOffset = 3.3f;
    float warningCenterLineWidth = 0.28f;
    float warningSideLineWidth = 0.10f;
    float warningLockedAlpha = 0.95f;
    float warningIdleAlpha = 0.5f;
    float warningSideAlpha = 0.32f;
    Vector3 warningColorRgb { 1.0f, 0.0f, 0.0f };
    float dashTrailMaxLength = 12.0f;
    float dashTrailWidth = 1.5f;
    float dashTrailAlpha = 0.22f;
    Vector3 dashTrailColorRgb { 1.0f, 0.0f, 0.0f };
};

struct StrafeEnemyTypeConfig {
    Vector3 scale { 4.0f, 2.5f, 4.0f };
    Vector4 color { 1.0f, 0.65f, 0.08f, 1.0f };
    float passedDistance = 30.0f;
    float teleportDistance = 240.0f;
};

struct LoopEnemyTypeConfig {
    Vector3 scale { 2.4f, 1.8f, 4.2f };
    Vector4 color { 1.0f, 0.48f, 0.12f, 1.0f };
    float defaultActivationDistance = 120.0f;
    float passedDistance = 30.0f;
    float teleportDistance = 240.0f;
};

struct PaceEnemyTypeConfig {
    float displayScale = 4.0f;
    float passedDistance = 30.0f;
    float teleportDistance = 240.0f;
};

struct TurretEnemyTypeConfig {
    float passedDistance = 40.0f;
    float aimToleranceCosine = 0.9961947f;
    float displayScale = 3.5f;
    float turnSpeedRadiansPerSecond = 1.5707963f;
    float minimumPitchRadians = -1.0471976f;
    float maximumPitchRadians = 0.1745329f;
    Vector3 yawPivotOffset { 0.0f, 0.62f, 0.0f };
    Vector3 barrelPivotOffset { 0.0f, 0.50f, 0.0f };
    Vector3 aimPivotOffset { 0.0f, 1.12f, 0.0f };
    Vector3 muzzleLocalOffset { 0.0f, 0.03f, 2.28f };
    float partRoughness = 0.4f;
    float partMetallic = 0.35f;
    float partSpecularStrength = 0.65f;
    float muzzleFlashMinScale = 0.55f;
    float muzzleFlashScaleGain = 0.65f;
    Vector3 muzzleFlashColorRgb { 1.8f, 1.35f, 2.0f };
    float flashDurationSeconds = 0.07f;
    float recoilKickSeconds = 0.035f;
    float recoilDurationSeconds = 0.24f;
    float recoilDistance = 0.20f;
    float initialShotDelaySeconds = 0.35f;
};

struct TutorialTargetTypeConfig {
    Vector4 glowColor { 5.0f, 1.3f, 0.12f, 1.0f };
    float targetRadius = 2.5f;
    float forwardOffset = 85.0f;
    float targetSpacing = 10.0f;
    float swayFrequency = 0.65f;
    float swayAmplitude = 4.0f;
};

struct EnemyAppearanceModelConfig {
    std::string stage;
    std::string appearance;
    std::string model;
};

struct EnemyAppearancePartConfig {
    std::string appearance;
    std::string model;
    std::string motion;
};

struct EnemyAppearancesConfig {
    std::vector<EnemyAppearanceModelConfig> stageModels {
        { "stage03", "NormalEnemy", "Enemy/Frozen/NormalEnemy.obj" },
        { "stage03", "MoveEnemy", "Enemy/Frozen/MoveEnemy.obj" },
        { "stage03", "ArmoredEnemy", "Enemy/Frozen/ArmoredEnemy.obj" },
        { "stage03", "PaintShooterEnemy", "Enemy/Frozen/PaintShooterEnemy.obj" },
        { "stage03", "SwarmEnemy", "Enemy/Frozen/SwarmEnemy.obj" },
        { "stage01", "NormalEnemy", "Enemy/Ruins/NormalEnemy_Body.obj" },
        { "stage01", "MoveEnemy", "Enemy/Ruins/MoveEnemy_Body.obj" },
        { "stage01", "ArmoredEnemy", "Enemy/Ruins/ArmoredEnemy_Body.obj" },
        { "stage01", "PaintShooterEnemy", "Enemy/Ruins/PaintShooterEnemy_Body.obj" },
        { "stage01", "SwarmEnemy", "Enemy/Ruins/SwarmEnemy_Body.obj" },
    };
    std::vector<EnemyAppearancePartConfig> parts {
        { "NormalEnemy", "Enemy/Ruins/NormalEnemy_Eye.obj", "Eye" },
        { "NormalEnemy", "Enemy/Ruins/NormalEnemy_Left.obj", "Left" },
        { "NormalEnemy", "Enemy/Ruins/NormalEnemy_Right.obj", "Right" },
        { "MoveEnemy", "Enemy/Ruins/MoveEnemy_Eye.obj", "Eye" },
        { "MoveEnemy", "Enemy/Ruins/MoveEnemy_Left.obj", "Left" },
        { "MoveEnemy", "Enemy/Ruins/MoveEnemy_Right.obj", "Right" },
        { "MoveEnemy", "Enemy/Ruins/MoveEnemy_Cannon.obj", "Cannon" },
        { "ArmoredEnemy", "Enemy/Ruins/ArmoredEnemy_Eye.obj", "Eye" },
        { "ArmoredEnemy", "Enemy/Ruins/ArmoredEnemy_Left.obj", "Left" },
        { "ArmoredEnemy", "Enemy/Ruins/ArmoredEnemy_Right.obj", "Right" },
        { "ArmoredEnemy", "Enemy/Ruins/ArmoredEnemy_Cannon.obj", "Cannon" },
        { "SwarmEnemy", "Enemy/Ruins/SwarmEnemy_Tail.obj", "Tail" },
        { "PaintShooterEnemy", "Enemy/Ruins/PaintShooterEnemy_Eye.obj", "Eye" },
        { "PaintShooterEnemy", "Enemy/Ruins/PaintShooterEnemy_Left.obj", "Left" },
        { "PaintShooterEnemy", "Enemy/Ruins/PaintShooterEnemy_Right.obj", "Right" },
        { "PaintShooterEnemy", "Enemy/Ruins/PaintShooterEnemy_Cannon.obj", "Cannon" },
        { "PaintShooterEnemy", "Enemy/Ruins/PaintShooterEnemy_Tank.obj", "Tank" },
    };

    std::string_view FindModel(std::string_view stage, std::string_view appearance) const
    {
        for (const auto& entry : stageModels) {
            if (entry.stage == stage && entry.appearance == appearance) {
                return entry.model;
            }
        }
        return {};
    }
};

struct EnemySettingsConfig {
    EnemyCommonConfig common;
    NormalEnemyTypeConfig normal;
    ArmoredEnemyTypeConfig armored;
    MoveEnemyTypeConfig move;
    SwarmEnemyTypeConfig swarm;
    PaintShooterEnemyTypeConfig paintShooter;
    DashEnemyTypeConfig dash;
    StrafeEnemyTypeConfig strafe;
    LoopEnemyTypeConfig loop;
    PaceEnemyTypeConfig pace;
    TurretEnemyTypeConfig turret;
    TutorialTargetTypeConfig tutorialTarget;
    NormalEnemyBulletConfig normalBullet;
    PaintBulletConfig paintBullet;
    TurretEnemyBulletConfig turretBullet;
    TrackingEnemyBulletConfig trackingBullet;
    SwarmPulseBulletConfig swarmPulseBullet;
    EnemyAppearancesConfig appearances;
};

// 読み込み済みの通常敵設定を返す（初回は自動読み込み）。
const EnemySettingsConfig& GetEnemySettingsConfig();

// SettingsJson/Enemy/ の各JSONファイルを再読み込みする。
void ReloadEnemySettingsConfig();

// 通常敵・敵弾設定JSONの読み込み・保持・再読み込みを担当するローダークラス。
class EnemyConfigLoader final {
public:
    static const EnemySettingsConfig& Get() { return GetEnemySettingsConfig(); }
    static void Reload() { ReloadEnemySettingsConfig(); }
};
