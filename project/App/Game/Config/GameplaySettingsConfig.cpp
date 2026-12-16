// ゲームプレイ中のカメラ追従・水中表現・ステージ照明/フォグ・戦闘フィードバック設定ローダー。
#include "App/Game/Config/GameplaySettingsConfig.h"
#include "App/Game/Config/JsonReadHelper.h"

namespace {
using namespace JsonReadHelper;
constexpr const char* kCameraAndPresentationPath = "resources/SettingsJson/Gameplay/CameraAndPresentation.json";
constexpr const char* kCombatFlowPath = "resources/SettingsJson/Gameplay/CombatFlow.json";

GameplaySettingsConfig gGameplaySettings;
bool gIsGameplaySettingsLoaded = false;

void LoadCameraAndPresentation(GameplaySettingsConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kCameraAndPresentationPath, root, "GameplaySettingsConfig")) {
        return;
    }

    if (const auto it = root.find("Camera"); it != root.end() && it->is_object()) {
        const auto& c = *it;
        ReadFloat(c, "RailFovFollowRate", dst.camera.railFovFollowRate, 0.001f);
        ReadFloat(c, "RailPositionFollowRate", dst.camera.railPositionFollowRate, 0.001f);
        ReadFloat(c, "RailForwardFollowRate", dst.camera.railForwardFollowRate, 0.001f);
        ReadFloat(c, "HorizontalFollowFactor", dst.camera.horizontalFollowFactor, 0.0f);
        ReadFloat(c, "LookHorizontalFactor", dst.camera.lookHorizontalFactor, 0.0f);
        ReadFloat(c, "AllRangeFovFollowRate", dst.camera.allRangeFovFollowRate, 0.01f);
        ReadFloat(c, "AllRangePositionFollowRate", dst.camera.allRangePositionFollowRate, 0.01f);
        ReadFloat(c, "AllRangeLookAheadDistance", dst.camera.allRangeLookAheadDistance, 1.0f);
        ReadFloat(c, "DeathFollowRate", dst.camera.deathFollowRate, 0.001f);
        ReadFloat(c, "RuinsCameraPullbackEnd", dst.camera.ruinsCameraPullbackEnd, 0.0f);
        ReadFloat(c, "RuinsCameraReturnStart", dst.camera.ruinsCameraReturnStart, 0.0f);
        ReadFloat(c, "RuinsEntryFovYRadians", dst.camera.ruinsEntryFovYRadians, 0.1f);
    }

    if (const auto it = root.find("Underwater"); it != root.end() && it->is_object()) {
        const auto& u = *it;
        ReadFloat(u, "BlendDepth", dst.underwater.blendDepth, 0.1f);
        ReadVec3(u, "FogColor", dst.underwater.fogColor);
        ReadFloat(u, "FogDensity", dst.underwater.fogDensity, 0.0f);
        ReadFloat(u, "HeightFalloff", dst.underwater.heightFalloff, 0.0f);
        ReadFloat(u, "NoiseScale", dst.underwater.noiseScale, 0.0f);
        ReadVec3(u, "NoiseVelocity", dst.underwater.noiseVelocity);
        ReadFloat(u, "LightIntensity", dst.underwater.lightIntensity, 0.0f);
        ReadFloat(u, "FogDistance", dst.underwater.fogDistance, 1.0f);
        ReadFloat(u, "Anisotropy", dst.underwater.anisotropy, 0.0f);
        ReadVec3(u, "DirectionalColor", dst.underwater.directionalColor);
        ReadVec3(u, "DirectionalDirection", dst.underwater.directionalDirection);
        ReadFloat(u, "DirectionalIntensity", dst.underwater.directionalIntensity, 0.0f);
        ReadVec3(u, "AmbientColor", dst.underwater.ambientColor);
        ReadFloat(u, "AmbientIntensity", dst.underwater.ambientIntensity, 0.0f);
        ReadVec3(u, "HemisphereSkyColor", dst.underwater.hemisphereSkyColor);
        ReadVec3(u, "HemisphereGroundColor", dst.underwater.hemisphereGroundColor);
    }

    if (const auto it = root.find("StageLightingAndFog"); it != root.end() && it->is_object()) {
        const auto& l = *it;
        ReadBool(l, "Stage01FogEnabled", dst.lightingAndFog.stage01FogEnabled);
        ReadBool(l, "Stage01OceanCloudsEnabled", dst.lightingAndFog.stage01OceanCloudsEnabled);
        ReadVec3(l, "Stage01SurfaceFogColor", dst.lightingAndFog.stage01SurfaceFogColor);
        ReadFloat(l, "Stage01SurfaceVolumetricFogDensity", dst.lightingAndFog.stage01SurfaceVolumetricFogDensity, 0.0f);
        ReadFloat(l, "Stage01SurfaceVolumetricFogMaxDistance", dst.lightingAndFog.stage01SurfaceVolumetricFogMaxDistance, 1.0f);
        ReadFloat(l, "Stage01CameraNearClip", dst.lightingAndFog.stage01CameraNearClip, 0.01f);
        ReadFloat(l, "Stage01CameraFarClip", dst.lightingAndFog.stage01CameraFarClip, 10.0f);
        ReadVec3(l, "FrozenFogColor", dst.lightingAndFog.frozenFogColor);
        ReadVec3(l, "FrozenFogNoiseVelocity", dst.lightingAndFog.frozenFogNoiseVelocity);
        ReadVec4(l, "BossSpotLightColor", dst.lightingAndFog.bossSpotLightColor);
        ReadVec3(l, "BossSpotLightOffset", dst.lightingAndFog.bossSpotLightOffset);
        ReadVec3(l, "BossSpotLightDirection", dst.lightingAndFog.bossSpotLightDirection);
        ReadFloat(l, "BossSpotLightIntensity", dst.lightingAndFog.bossSpotLightIntensity, 0.0f);
        ReadFloat(l, "BossSpotLightDistance", dst.lightingAndFog.bossSpotLightDistance, 1.0f);
        ReadFloat(l, "BossSpotLightDecay", dst.lightingAndFog.bossSpotLightDecay, 0.0f);
        ReadFloat(l, "BossSpotLightCosAngle", dst.lightingAndFog.bossSpotLightCosAngle, -1.0f);
        ReadVec4(l, "BossPointLightColor", dst.lightingAndFog.bossPointLightColor);
        ReadVec3(l, "BossPointLightOffset", dst.lightingAndFog.bossPointLightOffset);
        ReadFloat(l, "BossPointLightIntensity", dst.lightingAndFog.bossPointLightIntensity, 0.0f);
        ReadFloat(l, "BossPointLightRadius", dst.lightingAndFog.bossPointLightRadius, 1.0f);
        ReadFloat(l, "BossPointLightDecay", dst.lightingAndFog.bossPointLightDecay, 0.0f);
    }
}

void LoadCombatFlow(GameplaySettingsConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kCombatFlowPath, root, "GameplaySettingsConfig")) {
        return;
    }

    if (const auto it = root.find("DamageAndFeedback"); it != root.end() && it->is_object()) {
        const auto& d = *it;
        ReadFloat(d, "CameraShakeTimeSeconds", dst.damageAndFeedback.cameraShakeTimeSeconds, 0.01f);
        ReadFloat(d, "CameraShakeDurationSeconds", dst.damageAndFeedback.cameraShakeDurationSeconds, 0.01f);
        ReadFloat(d, "PlayerDeathAfterExplosionDelaySeconds", dst.damageAndFeedback.playerDeathAfterExplosionDelaySeconds, 0.0f);
        ReadFloat(d, "DamageVignetteBaseStrength", dst.damageAndFeedback.damageVignetteBaseStrength, 0.0f);
        ReadFloat(d, "DamageVignettePulseOffset", dst.damageAndFeedback.damageVignettePulseOffset, 0.0f);
        ReadFloat(d, "DamageVignettePulseFrequency", dst.damageAndFeedback.damageVignettePulseFrequency, 0.0f);
        ReadFloat(d, "ElectricGateShockDurationSeconds", dst.damageAndFeedback.electricGateShockDurationSeconds, 0.01f);
        ReadIntMin(d, "LowHpWarningThreshold", dst.damageAndFeedback.lowHpWarningThreshold, 0);
        ReadBool(d, "EnableCircuitVisorHud", dst.damageAndFeedback.enableCircuitVisorHud);
    }

    if (const auto it = root.find("RuinsAndStageFlow"); it != root.end() && it->is_object()) {
        const auto& r = *it;
        ReadFloat(r, "RuinsEntryCameraStartDistance", dst.ruinsAndFlow.ruinsEntryCameraStartDistance, 0.0f);
        ReadFloat(r, "RuinsEntryStartDistance", dst.ruinsAndFlow.ruinsEntryStartDistance, 0.0f);
        ReadFloat(r, "RuinsEntryEndDistance", dst.ruinsAndFlow.ruinsEntryEndDistance, 0.0f);
        ReadFloat(r, "BossWarpLeadDistance", dst.ruinsAndFlow.bossWarpLeadDistance, 0.0f);
        ReadFloat(r, "TutorialInitializingEndSeconds", dst.ruinsAndFlow.tutorialInitializingEndSeconds, 0.0f);
        ReadFloat(r, "TutorialStartTitleEndSeconds", dst.ruinsAndFlow.tutorialStartTitleEndSeconds, 0.0f);
        ReadFloat(r, "TutorialControlsEnableSeconds", dst.ruinsAndFlow.tutorialControlsEnableSeconds, 0.0f);
        ReadFloat(r, "TutorialIntroDurationSeconds", dst.ruinsAndFlow.tutorialIntroDurationSeconds, 0.05f);
    }
}
} // namespace

const GameplaySettingsConfig& GetGameplaySettingsConfig()
{
    if (!gIsGameplaySettingsLoaded) {
        ReloadGameplaySettingsConfig();
    }
    return gGameplaySettings;
}

void ReloadGameplaySettingsConfig()
{
    GameplaySettingsConfig loaded {};
    LoadCameraAndPresentation(loaded);
    LoadCombatFlow(loaded);
    gGameplaySettings = loaded;
    gIsGameplaySettingsLoaded = true;
}
