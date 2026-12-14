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
    // ステージUnderwater演出に設定を反映する。
    void Configure(bool isEnabled, float surfaceHeight);
    // 霧を更新する。
    void UpdateFog(float cameraHeight, float deltaTimeSeconds, bool isFogEnabled);
    // 照明を適用する。
    void ApplyLighting(const StageUnderwaterLightingSettings& lighting) const;
    // ステージUnderwater演出を初期状態に戻す。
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

    // 水面霧を復元する。
    void RestoreSurfaceFog(SceneManager& sceneManager, FogVolumeManager* fog, VolumetricLightRenderer* volume);

    bool isEnabled_ = false;
    float surfaceHeight_ = 0.0f;
    float blend_ = 0.0f;
    float elapsedSeconds_ = 0.0f;
    std::optional<SurfaceFog> surfaceFog_;
};
