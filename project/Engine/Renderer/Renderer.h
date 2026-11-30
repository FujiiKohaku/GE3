#pragma once

#include <memory>
#include <cstdint>
#include <array>
#include "Engine/Debug/GpuTimestampTimer.h"
#if defined(ENABLE_DEVELOPMENT_TOOLS)
#include "externals/json.hpp"
#endif

class OffscreenRenderer;
class PostEffectManager;
class SceneManager;
class ShadowMapRenderer;
class LocalShadowRenderer;
class MotionVectorRenderer;
class DlssSuperResolution;
class TemporalSuperResolution;
class ScreenSpaceReflection;
class ScreenSpaceGlobalIllumination;
class DxrRenderer;
class DxrShadowRenderer;
class DxrReflectionRenderer;
class DxrGlobalIlluminationRenderer;
class DxrLocalShadowRenderer;

enum class RenderQualityPreset { Quality, Balanced, Performance, Custom };

class Renderer {
public:
    Renderer();
    ~Renderer();

    void Initialize();
    bool ToggleFullscreen();
    void WarmUpDlaa();
    void PrepareDlaaForGameplay();
    void Update();
    void DrawImGui();
    void Draw(SceneManager* sceneManager);
    PostEffectManager* GetPostEffectManager() const { return postEffectManager_.get(); }
    MotionVectorRenderer* GetMotionVectorRenderer() const { return motionVectorRenderer_.get(); }
    TemporalSuperResolution* GetTemporalSuperResolution() const { return temporalSuperResolution_.get(); }
    void SetTemporalAntiAliasing(bool isEnabled, bool isFxaaEnabled);
    bool SetRenderQualityPreset(RenderQualityPreset preset);
    RenderQualityPreset GetRenderQualityPreset() const;
    bool ApplyRecommendedRenderResolution();
    bool SetLowResolutionRendering(bool isEnabled, uint32_t width = 960, uint32_t height = 540);
    bool IsLowResolutionRenderingEnabled() const { return isLowResolutionRenderingEnabled_; }
    uint32_t GetSceneRenderWidth() const { return sceneRenderWidth_; }
    uint32_t GetSceneRenderHeight() const { return sceneRenderHeight_; }
    DlssSuperResolution* GetDlssSuperResolution() const { return dlssSuperResolution_.get(); }
    ScreenSpaceReflection* GetScreenSpaceReflection() const { return screenSpaceReflection_.get(); }
    ScreenSpaceGlobalIllumination* GetScreenSpaceGlobalIllumination() const { return screenSpaceGlobalIllumination_.get(); }
    DxrRenderer* GetDxrRenderer() const { return dxrRenderer_.get(); }
    DxrShadowRenderer* GetDxrShadowRenderer() const { return dxrShadowRenderer_.get(); }
    DxrReflectionRenderer* GetDxrReflectionRenderer() const { return dxrReflectionRenderer_.get(); }
    DxrGlobalIlluminationRenderer* GetDxrGlobalIlluminationRenderer() const { return dxrGlobalIlluminationRenderer_.get(); }
    DxrLocalShadowRenderer* GetDxrLocalShadowRenderer() const { return dxrLocalShadowRenderer_.get(); }
    void SetAntiAliasing(bool isDlaaEnabled, bool isFxaaEnabled);
    uint32_t GetAntiAliasingMode() const;
    void CycleAntiAliasing(int direction);
    bool IsDlaaAvailable() const;
    bool IsDlaaActive() const;
    double GetFrameGpuTimeMs() const { return frameTimer_.GetDurationMs(); }
    double GetDlaaGpuTimeMs() const { return dlaaTimer_.GetDurationMs(); }
    bool HasGpuTimingSample() const { return frameTimer_.HasSample(); }
    bool HasDlaaTimingSample() const { return dlaaTimer_.HasSample(); }
    void EnableStageGpuBenchmark();
    void EnableDetailedStageGpuBenchmark();
    bool IsDetailedStageGpuBenchmarkEnabled() const { return isDetailedStageGpuBenchmarkEnabled_; }
    void SetDetailedStagePosition(double railDistance, size_t enemyBulletCount)
    {
        detailedStageRailDistance_ = railDistance;
        detailedStageEnemyBulletCount_ = enemyBulletCount;
    }
    double GetDetailedStageRailDistance() const { return detailedStageRailDistance_; }
    size_t GetDetailedStageEnemyBulletCount() const { return detailedStageEnemyBulletCount_; }
    double GetStageEnemyGpuTimeMs() const { return stageEnemyTimer_.GetDurationMs(); }
    double GetStageTransparentGpuTimeMs() const { return stageTransparentTimer_.GetDurationMs(); }
    double GetStageParticleGpuTimeMs() const { return stageParticleTimer_.GetDurationMs(); }
    double GetStageMotionVectorGpuTimeMs() const { return stageMotionVectorTimer_.GetDurationMs(); }
    GpuTimestampTimer& GetStageEnemyTimer() { return stageEnemyTimer_; }
    double GetStageShadowGpuTimeMs() const { return stageShadowTimer_.GetDurationMs(); }
    double GetStageOceanGpuTimeMs() const { return stageOceanTimer_.GetDurationMs(); }
    uint32_t GetStageOceanSubmittedTriangleCount() const { return stageOceanSubmittedTriangleCount_; }
    uint32_t GetStageOceanDrawCallCount() const { return stageOceanDrawCallCount_; }
    void SetStageOceanSubmissionCounts(uint32_t triangleCount, uint32_t drawCallCount)
    {
        stageOceanSubmittedTriangleCount_ = triangleCount;
        stageOceanDrawCallCount_ = drawCallCount;
    }
    double GetStageLevelMeshGpuTimeMs() const { return stageLevelMeshTimer_.GetDurationMs(); }
    size_t GetStageSubmittedLevelMeshCount() const { return stageSubmittedLevelMeshCount_; }
    void SetStageSubmittedLevelMeshCount(size_t count) { stageSubmittedLevelMeshCount_ = count; }
    GpuTimestampTimer* GetStageLevelMeshTimer()
    {
        if (stageLevelMeshTimer_.IsAvailable()) { return &stageLevelMeshTimer_; }
        return nullptr;
    }
    GpuTimestampTimer* GetStageOceanTimer()
    {
        if (stageOceanTimer_.IsAvailable()) { return &stageOceanTimer_; }
        return nullptr;
    }
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    nlohmann::json GetDevelopmentState() const;
    nlohmann::json GetDevelopmentControls() const;
    bool SetDevelopmentBool(const std::string& key, bool isEnabled);
    bool ExecuteDevelopmentCommand(const std::string& key);
#endif

private:
    void ApplySceneRenderResolution();
    uint64_t UpdateTemporalRadianceRevision();
    std::array<float, 21> previousTemporalRadiance_ {};
    std::array<float, 3> previousTemporalSunDirection_ {};
    uint64_t temporalRadianceRevision_ = 0;
    bool hasTemporalRadiance_ = false;
    bool isLowResolutionRenderingEnabled_ = false;
    bool hasAttemptedDlaaInitialization_ = false;
    uint32_t lowResolutionWidth_ = 960;
    uint32_t lowResolutionHeight_ = 540;
    uint32_t sceneRenderWidth_ = 1280;
    uint32_t sceneRenderHeight_ = 720;
    uint32_t displayRenderWidth_ = 1280;
    uint32_t displayRenderHeight_ = 720;
    struct AntiAliasingSample {
        uint32_t sampleCount = 0;
        double frameTotalMs = 0;
        double dlaaTotalMs = 0;
        double finalPassTotalMs = 0;
    };
    void RecordGpuSample();
    GpuTimestampTimer frameTimer_;
    GpuTimestampTimer stageMotionVectorTimer_;
    GpuTimestampTimer dlaaTimer_;
    GpuTimestampTimer stageShadowTimer_;
    GpuTimestampTimer stageOceanTimer_;
    GpuTimestampTimer stageLevelMeshTimer_;
    GpuTimestampTimer stageEnemyTimer_;
    GpuTimestampTimer stageTransparentTimer_;
    GpuTimestampTimer stageParticleTimer_;
    double detailedStageRailDistance_ = 0.0;
    size_t detailedStageEnemyBulletCount_ = 0;
    size_t stageSubmittedLevelMeshCount_ = 0;
    uint32_t stageOceanSubmittedTriangleCount_ = 0;
    uint32_t stageOceanDrawCallCount_ = 0;
    bool isStageGpuBenchmarkEnabled_ = false;
    bool isDetailedStageGpuBenchmarkEnabled_ = false;
    std::array<AntiAliasingSample, 6> antiAliasingSamples_ = {};
    uint32_t warmupFrames_ = 32;
    uint32_t previousAntiAliasingMode_ = UINT_MAX;
    uint64_t comparisonSceneRevision_ = UINT64_MAX;
    std::unique_ptr<MotionVectorRenderer> motionVectorRenderer_;
    std::unique_ptr<DlssSuperResolution> dlssSuperResolution_;
    std::unique_ptr<TemporalSuperResolution> temporalSuperResolution_;
    std::unique_ptr<ScreenSpaceReflection> screenSpaceReflection_;
    std::unique_ptr<ScreenSpaceGlobalIllumination> screenSpaceGlobalIllumination_;
    std::unique_ptr<DxrRenderer> dxrRenderer_;
    std::unique_ptr<DxrShadowRenderer> dxrShadowRenderer_;
    std::unique_ptr<DxrReflectionRenderer> dxrReflectionRenderer_;
    std::unique_ptr<DxrGlobalIlluminationRenderer> dxrGlobalIlluminationRenderer_;
    std::unique_ptr<DxrLocalShadowRenderer> dxrLocalShadowRenderer_;
    uint64_t previousLocalShadowSettingsRevision_ = 0;
    bool wasRtLocalShadowActive_ = false;
    bool wasRtGlobalIlluminationActive_ = false;
    uint64_t previousRtGlobalIlluminationSettingsRevision_ = 0;
    uint64_t previousGlobalIlluminationSettingsRevision_ = 0;
    uint64_t motionSceneRevision_ = 0;
    std::array<float, 4> previousLightingComponents_ = {-1, -1, -1, -1};
    std::unique_ptr<LocalShadowRenderer> localShadowRenderer_;
    std::unique_ptr<ShadowMapRenderer> shadowRenderer_;
    std::unique_ptr<OffscreenRenderer> offscreenRenderer_;
    std::unique_ptr<PostEffectManager> postEffectManager_;
};
