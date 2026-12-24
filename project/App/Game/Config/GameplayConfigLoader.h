// ゲームプレイ中のカメラ追従・水中表現・ステージ照明/フォグ・戦闘フィードバック設定を SettingsJson/Gameplay/ から読み込む。
#pragma once

#include "Engine/math/MathStruct.h"
#include "Engine/Effect/EffectLightPool.h"

struct GameplayCameraSettingsConfig {
    float railFovFollowRate = 0.10f;
    float railPositionFollowRate = 0.20f;
    float railForwardFollowRate = 0.20f;
    float railUpwardOffset = 1.0f;
    float lookAheadDistance = 30.0f;
    float horizontalFollowFactor = 0.20f;
    float lookHorizontalFactor = 0.35f;
    float allRangeFovFollowRate = 8.0f;
    float allRangePositionFollowRate = 9.0f;
    float allRangeUpwardOffset = 2.0f;
    float allRangeLookAheadDistance = 60.0f;
    float deathFollowRate = 0.15f;
    float ruinsCameraPullbackEnd = 6080.0f;
    float ruinsCameraReturnStart = 6148.0f;
    float ruinsEntryFovYRadians = 0.76f;
    float ruinsSideEyeRightOffset = 49.0f;
    float ruinsSideEyeUpOffset = 23.0f;
    float ruinsSideEyeBackOffset = 38.0f;
    float ruinsSideTargetUpOffset = 19.0f;
    float ruinsSideTargetForwardOffset = 8.0f;
};

struct GameplayUnderwaterSettingsConfig {
    float blendDepth = 12.0f;
    Vector3 fogColor { 0.012f, 0.105f, 0.145f };
    float fogDensity = 0.0065f;
    float heightFalloff = 0.018f;
    float noiseScale = 0.018f;
    Vector3 noiseVelocity { 0.10f, 0.0f, 0.04f };
    float lightIntensity = 0.55f;
    float fogDistance = 380.0f;
    float anisotropy = 0.48f;
    Vector3 directionalColor { 0.52f, 0.86f, 0.92f };
    Vector3 directionalDirection { 0.38f, -0.82f, 0.43f };
    float directionalIntensity = 0.82f;
    Vector3 ambientColor { 0.12f, 0.27f, 0.34f };
    float ambientIntensity = 0.22f;
    Vector3 hemisphereSkyColor { 0.22f, 0.48f, 0.58f };
    Vector3 hemisphereGroundColor { 0.035f, 0.10f, 0.14f };
};

struct StageLightingAndFogSettingsConfig {
    bool stage01FogEnabled = true;
    bool stage01OceanCloudsEnabled = true;
    bool isCloudShadowEnabled = false;
    float cloudShadowStrength = 0.4f;
    float cloudShadowScale = 500.0f;
    float cloudShadowSpeedPerSecond = 3.0f;
    Vector2 cloudShadowDirectionXz { 1.0f, 0.3f };
    float cloudShadowSoftness = 0.2f;
    Vector3 stage01SurfaceFogColor { 0.42f, 0.68f, 0.88f };
    float stage01SurfaceVolumetricFogDensity = 0.00045f;
    float stage01SurfaceVolumetricFogMaxDistance = 320.0f;
    float stage01CameraNearClip = 0.5f;
    float stage01CameraFarClip = 5000.0f;
    Vector3 frozenFogColor { 0.68f, 0.82f, 0.94f };
    Vector3 frozenFogNoiseVelocity { 0.8f, 0.0f, 0.3f };
    Vector4 bossSpotLightColor { 0.72f, 0.86f, 1.0f, 1.0f };
    Vector3 bossSpotLightOffset { -55.0f, 100.0f, -45.0f };
    Vector3 bossSpotLightDirection { 0.4f, -0.8f, 0.3f };
    float bossSpotLightIntensity = 0.65f;
    float bossSpotLightDistance = 240.0f;
    float bossSpotLightDecay = 2.0f;
    float bossSpotLightCosAngle = 0.72f;
    Vector4 bossPointLightColor { 0.48f, 0.32f, 1.0f, 1.0f };
    Vector3 bossPointLightOffset { 45.0f, 20.0f, -35.0f };
    float bossPointLightIntensity = 0.45f;
    float bossPointLightRadius = 180.0f;
    float bossPointLightDecay = 2.0f;
};

struct GameplayDamageAndFeedbackConfig {
    float cameraShakeTimeSeconds = 0.45f;
    float cameraShakeDurationSeconds = 0.45f;
    float playerDeathAfterExplosionDelaySeconds = 0.80f;
    float damageVignetteBaseStrength = 0.45f;
    float damageVignettePulseOffset = 0.25f;
    float damageVignettePulseFrequency = 8.5f;
    float electricGateShockDurationSeconds = 0.30f;
    int lowHpWarningThreshold = 3;
    bool enableCircuitVisorHud = false;
};

struct GameplayRuinsAndStageFlowConfig {
    float ruinsEntryCameraStartDistance = 5980.0f;
    float ruinsEntryStartDistance = 6058.0f;
    float ruinsEntryEndDistance = 6198.0f;
    float bossWarpLeadDistance = 60.0f;
    float tutorialInitializingEndSeconds = 1.50f;
    float tutorialStartTitleEndSeconds = 2.30f;
    float tutorialControlsEnableSeconds = 1.50f;
    float tutorialIntroDurationSeconds = 1.50f;
};

struct GameplaySettingsConfig {
    EffectLightPoolSettings effectLightPool;
    GameplayCameraSettingsConfig camera;
    GameplayUnderwaterSettingsConfig underwater;
    StageLightingAndFogSettingsConfig lightingAndFog;
    GameplayDamageAndFeedbackConfig damageAndFeedback;
    GameplayRuinsAndStageFlowConfig ruinsAndFlow;
};

const GameplaySettingsConfig& GetGameplaySettingsConfig();
void ReloadGameplaySettingsConfig();

// ゲームプレイ設定JSONの読み込み・保持・再読み込みを担当するローダークラス。
class GameplayConfigLoader final {
public:
    static const GameplaySettingsConfig& Get() { return GetGameplaySettingsConfig(); }
    static void Reload() { ReloadGameplaySettingsConfig(); }
};
