#pragma once

#include "Engine/PostEffect/Volumetric/FogVolumeManager.h"
#include <optional>

class SceneManager;
class VolumetricLightRenderer;

struct StageUnderwaterLightingSettings {
    Vector4 directionalColor{};
    Vector3 directionalDirection{};
    float directionalIntensity = 0.0f;
    Vector4 ambientColor{};
    bool isDirectionalEnabled = false;
};

class StageUnderwaterPresentation {
public:
    void Configure(bool isEnabled, float surfaceHeight);
    void UpdateFog(float cameraHeight, float deltaTimeSeconds);
    void ApplyLighting(const StageUnderwaterLightingSettings& lighting) const;
    void Reset(const StageUnderwaterLightingSettings& lighting);

private:
    struct SurfaceFog {
        Vector4 sceneColor;
        LocalFogParameters local;
        float fogDensity;
        float lightIntensity;
        float maxDistance;
        float anisotropy;
    };

    void RestoreSurfaceFog(SceneManager& sceneManager, FogVolumeManager* fog, VolumetricLightRenderer* volume);

    bool isEnabled_ = false;
    float surfaceHeight_ = 0.0f;
    float blend_ = 0.0f;
    float elapsedSeconds_ = 0.0f;
    std::optional<SurfaceFog> surfaceFog_;
};
