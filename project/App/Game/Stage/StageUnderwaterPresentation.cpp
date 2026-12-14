#include "StageUnderwaterPresentation.h"

#include "App/Game/VisualPresetLibrary.h"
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

    constexpr float kBlendDepth = 12.0f;
    const float depthRatio = std::clamp((surfaceHeight_ - cameraHeight) / kBlendDepth, 0.0f, 1.0f);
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
    constexpr Vector3 kUnderwaterFogColor{ 0.012f, 0.105f, 0.145f };
    constexpr float kUnderwaterFogDensity = 0.0065f;
    constexpr float kUnderwaterHeightFalloff = 0.018f;
    constexpr float kUnderwaterNoiseScale = 0.018f;
    constexpr Vector3 kUnderwaterNoiseVelocity{ 0.10f, 0.0f, 0.04f };
    constexpr float kUnderwaterLightIntensity = 0.55f;
    constexpr float kUnderwaterFogDistance = 380.0f;
    constexpr float kUnderwaterAnisotropy = 0.48f;

    const Vector3 sceneFogColor = Lerp(
        { surface.sceneColor.x, surface.sceneColor.y, surface.sceneColor.z }, kUnderwaterFogColor, blend_);
    sceneManager->SetSceneFogColor({ sceneFogColor.x, sceneFogColor.y, sceneFogColor.z, surface.sceneColor.w });
    fog->SetColor(Lerp(surface.local.color, kUnderwaterFogColor, blend_));
    volume->SetFogDensity(surface.fogDensity + (kUnderwaterFogDensity - surface.fogDensity) * blend_);
    const float baseHeight = surface.local.baseHeight + (surfaceHeight_ - surface.local.baseHeight) * blend_;
    const float density = surface.local.heightDensity + (kUnderwaterFogDensity - surface.local.heightDensity) * blend_;
    const float heightFalloff =
        surface.local.heightFalloff + (kUnderwaterHeightFalloff - surface.local.heightFalloff) * blend_;
    fog->SetHeightFog(baseHeight, density, heightFalloff);
    fog->SetNoiseParameters(surface.local.noiseScale + (kUnderwaterNoiseScale - surface.local.noiseScale) * blend_,
        surface.local.noiseStrength * (1.0f - blend_),
        Lerp(surface.local.noiseVelocity, kUnderwaterNoiseVelocity, blend_));
    volume->SetLightIntensity(surface.lightIntensity + (kUnderwaterLightIntensity - surface.lightIntensity) * blend_);
    volume->SetMaxDistance(surface.maxDistance + (kUnderwaterFogDistance - surface.maxDistance) * blend_);
    volume->SetAnisotropy(surface.anisotropy + (kUnderwaterAnisotropy - surface.anisotropy) * blend_);
}

// 照明を適用する。
void StageUnderwaterPresentation::ApplyLighting(const StageUnderwaterLightingSettings& lighting) const
{
    if (!isEnabled_) {
        return;
    }
    auto* lights = LightManager::GetInstance();
    const Vector4& directionalColor = lighting.directionalColor;
    const Vector4& ambientColor = lighting.ambientColor;
    const Vector3 color = Lerp({ directionalColor.x, directionalColor.y, directionalColor.z },
        { 0.52f, 0.86f, 0.92f }, blend_);
    const Vector3 direction = Normalize(Lerp(lighting.directionalDirection, { 0.38f, -0.82f, 0.43f }, blend_));
    float intensity = lighting.directionalIntensity + (0.82f - lighting.directionalIntensity) * blend_;
    if (!lighting.isDirectionalEnabled) {
        intensity = 0.0f;
    }
    lights->SetDirectional({ color.x, color.y, color.z, 1.0f }, direction, intensity);
    lights->SetAmbientColor(Lerp({ ambientColor.x, ambientColor.y, ambientColor.z },
        { 0.12f, 0.27f, 0.34f }, blend_));
    lights->SetAmbientIntensity(ambientColor.w + (0.22f - ambientColor.w) * blend_);
    const LightingPreset surface = VisualPresetLibrary::GetInstance().GetLighting("stage01");
    lights->SetHemisphereColors(Lerp(surface.skyColor, { 0.22f, 0.48f, 0.58f }, blend_),
        Lerp(surface.groundColor, { 0.035f, 0.10f, 0.14f }, blend_));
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
