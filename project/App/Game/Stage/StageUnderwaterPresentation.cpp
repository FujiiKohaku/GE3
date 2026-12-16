#include "StageUnderwaterPresentation.h"

#include "App/Game/Config/GameplaySettingsConfig.h"
#include "App/Game/Config/VisualPresetLibrary.h"
#include "App/Scene/Common/SceneManager.h"
#include "Engine/Light/LightManager.h"
#include "Engine/Logger/Logger.h"
#include "Engine/PostEffect/Volumetric/VolumetricLightRenderer.h"
#include <algorithm>

// ステージUnderwater演出に設定を反映する。
void StageUnderwaterPresentation::Configure(bool isEnabled, float surfaceHeight)
{
    isEnabled_ = isEnabled;
    surfaceHeight_ = surfaceHeight;
    blend_ = 0.0f;
    elapsedSeconds_ = 0.0f;
    surfaceFog_.reset();
}

// 霧を更新する。
void StageUnderwaterPresentation::UpdateFog(float cameraHeight, float deltaTimeSeconds, bool isFogEnabled)
{
    if (!isEnabled_) {
        return;
    }
    auto* sceneManager = SceneManager::GetInstance();
    auto* volume = sceneManager->GetVolumetricLightRenderer();
    auto* fog = sceneManager->GetFogVolumeManager();
    if (volume == nullptr || fog == nullptr) {
        return;
    }

    const auto& cfg = GetGameplaySettingsConfig().underwater;
    const float depthRatio = std::clamp((surfaceHeight_ - cameraHeight) / cfg.blendDepth, 0.0f, 1.0f);
    blend_ = depthRatio * depthRatio * (3.0f - 2.0f * depthRatio);
    elapsedSeconds_ += deltaTimeSeconds;
    volume->SetUnderwaterAppearance(surfaceHeight_, blend_, elapsedSeconds_);
    if (!isFogEnabled) { return; }

    if (blend_ <= 0.0f) {
        if (surfaceFog_) {
            RestoreSurfaceFog(*sceneManager, fog, volume);
            Logger::Log("[RailBranch] Underwater camera exited");
        }
        return;
    }
    if (!surfaceFog_) {
        const auto& parameters = volume->GetParameters();
        surfaceFog_ = SurfaceFog{ sceneManager->GetSceneFogColor(), fog->GetParameters(),
            parameters.fogDensity, parameters.lightIntensity, parameters.maxDistance, parameters.anisotropy };
        Logger::Log("[RailBranch] Underwater camera entered");
    }

    const SurfaceFog& surface = *surfaceFog_;
    const Vector3 sceneFogColor = Lerp(
        { surface.sceneColor.x, surface.sceneColor.y, surface.sceneColor.z }, cfg.fogColor, blend_);
    sceneManager->SetSceneFogColor({ sceneFogColor.x, sceneFogColor.y, sceneFogColor.z, surface.sceneColor.w });
    fog->SetColor(Lerp(surface.local.color, cfg.fogColor, blend_));
    volume->SetFogDensity(surface.fogDensity + (cfg.fogDensity - surface.fogDensity) * blend_);
    const float baseHeight = surface.local.baseHeight + (surfaceHeight_ - surface.local.baseHeight) * blend_;
    const float density = surface.local.heightDensity + (cfg.fogDensity - surface.local.heightDensity) * blend_;
    const float heightFalloff =
        surface.local.heightFalloff + (cfg.heightFalloff - surface.local.heightFalloff) * blend_;
    fog->SetHeightFog(baseHeight, density, heightFalloff);
    fog->SetNoiseParameters(surface.local.noiseScale + (cfg.noiseScale - surface.local.noiseScale) * blend_,
        surface.local.noiseStrength * (1.0f - blend_),
        Lerp(surface.local.noiseVelocity, cfg.noiseVelocity, blend_));
    volume->SetLightIntensity(surface.lightIntensity + (cfg.lightIntensity - surface.lightIntensity) * blend_);
    volume->SetMaxDistance(surface.maxDistance + (cfg.fogDistance - surface.maxDistance) * blend_);
    volume->SetAnisotropy(surface.anisotropy + (cfg.anisotropy - surface.anisotropy) * blend_);
}

// 照明を適用する。
void StageUnderwaterPresentation::ApplyLighting(const StageUnderwaterLightingSettings& lighting) const
{
    if (!isEnabled_) {
        return;
    }
    const auto& cfg = GetGameplaySettingsConfig().underwater;
    auto* lights = LightManager::GetInstance();
    const Vector4& directionalColor = lighting.directionalColor;
    const Vector4& ambientColor = lighting.ambientColor;
    const Vector3 color = Lerp({ directionalColor.x, directionalColor.y, directionalColor.z },
        cfg.directionalColor, blend_);
    const Vector3 direction = Normalize(Lerp(lighting.directionalDirection, cfg.directionalDirection, blend_));
    float intensity = lighting.directionalIntensity + (cfg.directionalIntensity - lighting.directionalIntensity) * blend_;
    if (!lighting.isDirectionalEnabled) {
        intensity = 0.0f;
    }
    lights->SetDirectional({ color.x, color.y, color.z, 1.0f }, direction, intensity);
    lights->SetAmbientColor(Lerp({ ambientColor.x, ambientColor.y, ambientColor.z },
        cfg.ambientColor, blend_));
    lights->SetAmbientIntensity(ambientColor.w + (cfg.ambientIntensity - ambientColor.w) * blend_);
    const LightingPreset surface = VisualPresetLibrary::GetInstance().GetLighting("stage01");
    lights->SetHemisphereColors(Lerp(surface.skyColor, cfg.hemisphereSkyColor, blend_),
        Lerp(surface.groundColor, cfg.hemisphereGroundColor, blend_));
}

// ステージUnderwater演出を初期状態に戻す。
void StageUnderwaterPresentation::Reset(const StageUnderwaterLightingSettings& lighting)
{
    blend_ = 0.0f;
    ApplyLighting(lighting);
    auto* sceneManager = SceneManager::GetInstance();
    auto* volume = sceneManager->GetVolumetricLightRenderer();
    if (volume != nullptr) {
        volume->SetUnderwaterAppearance(surfaceHeight_, 0.0f, 0.0f);
    }
    RestoreSurfaceFog(*sceneManager, sceneManager->GetFogVolumeManager(), volume);
}

// 水面霧を復元する。
void StageUnderwaterPresentation::RestoreSurfaceFog(
    SceneManager& sceneManager, FogVolumeManager* fog, VolumetricLightRenderer* volume)
{
    if (!surfaceFog_) {
        return;
    }
    const SurfaceFog& surface = *surfaceFog_;
    sceneManager.SetSceneFogColor(surface.sceneColor);
    if (fog != nullptr && volume != nullptr) {
        fog->SetColor(surface.local.color);
        volume->SetFogDensity(surface.fogDensity);
        fog->SetHeightFog(surface.local.baseHeight, surface.local.heightDensity, surface.local.heightFalloff);
        fog->SetNoiseParameters(surface.local.noiseScale, surface.local.noiseStrength, surface.local.noiseVelocity);
        volume->SetLightIntensity(surface.lightIntensity);
        volume->SetMaxDistance(surface.maxDistance);
        volume->SetAnisotropy(surface.anisotropy);
    }
    surfaceFog_.reset();
}
