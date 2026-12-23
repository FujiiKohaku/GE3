// ステージギミック・ハザード・アイテム・環境生物の設定を SettingsJson/Gimmick/ から読み込む。
#pragma once

#include "Engine/math/MathStruct.h"
#include <string>

struct SavePointSettingsConfig {
    float boundaryHalfWidth = 3.75f;
    float boundaryHeight = 2.75f;
    float boundaryCenterHeight = 1.42f;
    float boundaryOpacity = 0.225f;
    float boundaryOpacityAmplitude = 0.025f;
    float arrivalDurationSeconds = 1.55f;
    float arrivalFadeSeconds = 0.35f;
    float boundaryFadeSeconds = 0.65f;
    float previewDistance = 1800.0f;
    float behindDistance = 140.0f;
    float minTriggerHalfWidth = 36.0f;
    float minTriggerHalfHeight = 32.0f;
    std::string arrivalText = "チェックポイント到達";
    float bodyRoughness = 0.4f;
    float bodyMetallic = 0.4f;
    float bodySpecularStrength = 0.5f;
    Vector3 boundaryColor { 0.08f, 0.8f, 1.0f };
    float idlePulseSpeed = 2.0f;
    float idleGlowBaseStrength = 1.4f;
    float idleGlowAmplitude = 0.2f;
    float activatedBoundaryInitialAlpha = 0.28f;
    float activatedGlowBaseStrength = 1.3f;
    float activatedGlowBurstStrength = 2.0f;
    float hudBaseScale = 0.88f;
    float arrivalPanelCenterYRatio = 0.39f;
    float arrivalFlashDurationSeconds = 0.18f;
    float arrivalTextOffsetX = 16.0f;
    float arrivalTextOffsetY = -2.0f;
    float arrivalTextBaseFontSize = 42.0f;
    float arrivalPanelWidth = 760.0f;
    float arrivalPanelHeight = 108.0f;
    Vector4 arrivalPanelColor { 1.0f, 1.0f, 1.0f, 0.96f };
};

struct ElectricGateSettingsConfig {
    float shapeIntervalSeconds = 0.06f;
    float lowerArcHeight = 2.20f;
    float arcHeightInterval = 1.35f;
    float arcHalfWidth = 2.05f;
    float arcJitterHeight = 0.16f;
    float arcVisualWidth = 0.14f;
    float visibleDistance = 750.0f;
    float behindVisibleDistance = 100.0f;
    Vector3 dischargeColor { 1.0f, 0.16f, 0.015f };
    float bodyRoughness = 0.4f;
    float bodyMetallic = 0.25f;
    float bodySpecularStrength = 0.5f;
    float branchMidOffsetX = 0.18f;
    float branchMidJitterY = 0.2f;
    float branchEndOffsetX = 0.45f;
    float branchEndJitterY = 0.4f;
    float branchMidSegmentWidth = 0.055f;
    float branchEndSegmentWidth = 0.035f;
    float dischargeAlphaBase = 0.9f;
    float dischargeAlphaFlickerAmplitude = 0.1f;
    float dischargeAlphaFlickerSpeed = 73.0f;
    float emitterIdleBrightness = 0.08f;
    float emitterWarningMinBrightness = 0.4f;
    float emitterWarningBrightnessGain = 2.6f;
    float emitterDischargeBrightness = 4.0f;
    float emitterColorGreenRatio = 0.5f;
    float emitterColorBlueRatio = 0.25f;
};

struct WaterPillarsSettingsConfig {
    int contactDamage = 2;
    float warningDurationSeconds = 3.0f;
    float warningLeadDistance = 120.0f;
    float risingDurationSeconds = 0.35f;
    float activeDurationSeconds = 5.5f;
    float fadingDurationSeconds = 0.75f;
    float previewHeightRatio = 0.16f;
    float collisionHeightRatio = 0.62f;
    float pillarHeight = 52.0f;
    float pillarRadius = 2.8f;
    Vector4 pillarColor { 0.48f, 0.86f, 1.0f, 1.0f };
};

struct RecoveryItemsSettingsConfig {
    Vector3 scale { 0.75f, 0.75f, 0.75f };
    Vector4 color { 0.475f, 0.902f, 0.702f, 1.0f };
    float collisionRadius = 3.0f;
    float rotationSpeed = 0.035f;
    float rotationXMultiplier = 0.65f;
    float bobSpeed = 0.045f;
    float bobHeight = 0.65f;
    int healAmount = 5;
    std::string pickupEffectName = "HealPickup";
};

struct StageFloorSettingsConfig {
    float stage01OceanSideMargin = 250.0f;
    float oceanForwardMargin = 1000.0f;
    float openOceanRadiusMultiplier = 2.0f;
    float openOceanWidthPadding = 2000.0f;
    float openOceanWaveAmplitude = 0.65f;
    float planeWidth = 1000.0f;
    float planeRoughness = 0.90f;
    float planeSpecularStrength = 0.10f;
    float iceRoughness = 0.18f;
    float iceSpecularStrength = 0.65f;
    Vector4 iceColor { 0.54f, 0.73f, 0.86f, 1.0f };
    float bossSceneryClusterSpacing = 245.0f;
    float bossSceneryDrawDistanceAhead = 1120.0f;
    float bossSceneryDrawDistanceBehind = 160.0f;
};

struct FishSchoolSettingsConfig {
    int fishCount = 18;
    Vector3 scale { 0.22f, 0.22f, 0.22f };
    float crossingDurationSeconds = 5.5f;
    float heightOffset = 0.45f;
    float jumpHeight = 2.4f;
    int depthBandCount = 3;
    float depthBandSpacing = 0.18f;
    float pitchAmplitude = 0.32f;
    float cooldownBaseSeconds = 12.0f;
    float cooldownVariationFrequency = 1.73f;
    float cooldownVariationSeconds = 10.0f;
    float crossingHalfWidth = 52.0f;
    float initialCooldownSeconds = 5.0f;
    float waveFrequency = 3.2f;
    float wavePhaseStep = 1.37f;
    int formationColumnCount = 6;
    float formationCenterColumnOffset = 2.5f;
    float formationSideSpacing = 1.7f;
    float formationBaseAheadDistance = 34.0f;
    float formationColumnAheadSpacing = 7.0f;
    float formationRowAheadSpacing = 4.0f;
};

struct SeabirdsSettingsConfig {
    int birdCount = 10;
    Vector3 scale { 1.8f, 0.12f, 0.45f };
    Vector4 color { 0.92f, 0.96f, 1.0f, 1.0f };
    float heightAboveSea = 30.0f;
    int heightBandCount = 4;
    float heightBandSpacing = 6.0f;
    float bobbingFrequency = 1.7f;
    float bobbingAmplitude = 2.0f;
    float bankingFrequency = 3.2f;
    float bankingAmplitude = 0.18f;
    float basePhaseSpeed = 0.32f;
    int speedVariationBandCount = 3;
    float speedVariationStep = 0.035f;
    float phaseOffsetStep = 2.17f;
    int formationLaneCount = 5;
    float formationCenterLaneOffset = 2.0f;
    float formationLaneSpacing = 24.0f;
    float sideSwayAmplitude = 12.0f;
    float baseAheadDistance = 95.0f;
    float laneAheadSpacing = 34.0f;
};

struct GimmickSettingsConfig {
    SavePointSettingsConfig savePoint;
    ElectricGateSettingsConfig electricGate;
    WaterPillarsSettingsConfig waterPillars;
    RecoveryItemsSettingsConfig recoveryItems;
    StageFloorSettingsConfig stageFloor;
    FishSchoolSettingsConfig fishSchool;
    SeabirdsSettingsConfig seabirds;
};

const GimmickSettingsConfig& GetGimmickSettingsConfig();
void ReloadGimmickSettingsConfig();
