#pragma once
#include "externals/json.hpp"

#include "Engine/DirectXCommon/DirectXCommon.h"
#include "Engine/PostEffect/CopyImageRenderer.h"
#include "Engine/PostEffect/VolumetricCloud/VolumetricCloudSettings.h"
#include "Engine/PostEffect/Exposure/AutoExposureRenderer.h"
#include "Engine/Debug/GpuTimestampTimer.h"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <wrl.h>

class Camera;
class BloomRenderer;
class VolumetricLightRenderer;
class VolumetricCloudRenderer;
class FogVolumeManager;
class FogManager;
class FogRenderer;
class SceneManager;

class PostEffectManager {
public:
    PostEffectManager();
    ~PostEffectManager();

    void Initialize(DirectXCommon* dxCommon);
    // Shared by standalone editors and the game. Applying never writes a file.
    nlohmann::json GetPresetConfig() const;
    bool ApplyPresetConfig(const nlohmann::json& config, std::string& error);
    bool LoadPreset(const std::string& path, std::string& error);
    bool SavePreset(const std::string& path, std::string& error) const;
    // Call at a pristine frame boundary. Shader errors leave every current pipeline intact.
    bool ReloadShaders(std::string& error);
    uint64_t GetShaderRevision() const { return shaderRevision_; }
    std::vector<std::filesystem::path> GetShaderSourcePaths(const nlohmann::json* preset = nullptr) const;
    // Optional LDR output for an embedded preview. Caller manages resource transitions.
    void SetOutputTarget(D3D12_CPU_DESCRIPTOR_HANDLE rtv, uint32_t width, uint32_t height);
    void ClearOutputTarget();
    void Update(Camera* camera);
    void UpdateCameraInputs(Camera* camera);
    void SubmitCloudLayer(const Camera& camera, float seaLevel, const VolumetricCloudSettings& settings,
        const Vector4& entryPlane, const CloudWake& wake);
    bool SetSsao(bool isEnabled, float strength, float radius, float bias);
    bool SetToneMapping(uint32_t mode, float compensationEv);
    AutoExposureRenderer* GetAutoExposureRenderer() const { return autoExposureRenderer_.get(); }
    void DrawImGui();
    void SetFxaaEnabled(bool enabled) { fxaaEnabled_ = enabled; }
    bool IsFxaaEnabled() const { return fxaaEnabled_; }
    double GetFinalPassGpuTimeMs() const { return finalPassTimer_.GetDurationMs(); }
    void EnableFinalPassGpuTiming()
    {
        if (!finalPassTimer_.IsAvailable()) { finalPassTimer_.Initialize(true); }
    }
    void EnableDetailedGpuTiming();
    void ResetDetailedGpuTiming();
    void ReadCompletedGpuTiming();
    double GetDistanceFogGpuTimeMs() const { return distanceFogTimer_.GetDurationMs(); }
    double GetOutlineGpuTimeMs() const;
    double GetParticleDepthResolveGpuTimeMs() const { return particleDepthResolveTimer_.GetDurationMs(); }
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    void RegisterDevelopmentPanel();
    nlohmann::json GetDevelopmentControls() const;
    bool SetDevelopmentBool(const std::string& key, bool isEnabled);
    bool SetDevelopmentNumber(const std::string& key, double value);
    bool ExecuteDevelopmentCommand(const std::string& key);
    nlohmann::json GetDevelopmentSettings() const;
    std::string GetDevelopmentSettingsJson() const;
    bool ApplyDevelopmentSetting(const std::string& key, const std::string& value);
    void ClearDevelopmentPassOverrides() { passOverrides_.clear(); cameraShakeOverride_.reset(); }
#endif

    void ResizeSceneTargets();
    void ResizeDisplayTargets();
    void ResolveSceneColor(D3D12_GPU_DESCRIPTOR_HANDLE colorSrv);
    void SetParticleDepthJitter(Vector2 jitterUv) { particleDepthJitterUv_ = jitterUv; }
    void PreDrawDepth();
    void BeginObjectFogMask();
    void EndObjectFogMask();
    void PostDrawDepth();
    void PrepareDepthForParticleDraw();
    void SetIndirectLightingDebugVisible(bool isVisible) { isIndirectLightingDebugVisible_ = isVisible; }
    void SetIndirectTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle);
    void SetNormalTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle)
    {
        normalTextureHandle_ = handle;
    }

    void Apply(SceneManager* sceneManager, D3D12_GPU_DESCRIPTOR_HANDLE sceneColorHandle);
    void PrepareSceneForParticleDraw(
        SceneManager* sceneManager,
        D3D12_GPU_DESCRIPTOR_HANDLE sceneColorHandle);
    void PrepareSceneForTemporalResolve(SceneManager* sceneManager, D3D12_GPU_DESCRIPTOR_HANDLE sceneColorHandle);
    ID3D12Resource* GetSceneColorTexture() const;
    D3D12_GPU_DESCRIPTOR_HANDLE GetSceneColorSrv() const;
    void ReplaceSceneColor(D3D12_GPU_DESCRIPTOR_HANDLE colorSrv);
    void BeginParticleDraw();
    void EndParticleDraw();
    void ApplyAfterParticleDraw(SceneManager* sceneManager);

    D3D12_CPU_DESCRIPTOR_HANDLE GetDepthDSVHandle() const;
    ID3D12Resource* GetDepthTexture() const;
    D3D12_GPU_DESCRIPTOR_HANDLE GetDepthSrv() const;
    D3D12_GPU_VIRTUAL_ADDRESS GetFogConstantBufferView() const;
    CopyImageRenderer* GetCopyImageRenderer() const { return copyImageRenderer_.get(); }
    BloomRenderer* GetBloomRenderer() const { return bloomRenderer_.get(); }
    FogVolumeManager* GetFogVolumeManager() const { return fogVolumeManager_.get(); }
    VolumetricLightRenderer* GetVolumetricLightRenderer() const { return volumetricLightRenderer_.get(); }

private:
    void EnsurePresetPipelines(const std::vector<PostEffectType>& types);
    nlohmann::json presetConfig_;
    uint64_t shaderRevision_ = 0;
    D3D12_CPU_DESCRIPTOR_HANDLE outputRtv_ {};
    uint32_t outputWidth_ = 0;
    uint32_t outputHeight_ = 0;
    class RenderTarget {
    public:
        ~RenderTarget();
        void Initialize(DirectXCommon* dxCommon, uint32_t rtvIndex, uint32_t width = 1280, uint32_t height = 720);
        void BeginRender();
        void BeginRenderWithDepth(
            D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle);
        void EndRender();
        D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU() const;
        ID3D12Resource* GetTexture() const { return resource_.Get(); }

    private:
        void CreateResource();
        void CreateViews(uint32_t rtvIndex);
        void Transition(D3D12_RESOURCE_STATES nextState);

        DirectXCommon* dxCommon_ = nullptr;
        Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
        D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_ {};
        D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU_ {};
        D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU_ {};
        uint32_t srvIndex_ = UINT_MAX;
        uint32_t width_ = 1280;
        uint32_t height_ = 720;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvHeap_;
        D3D12_RESOURCE_STATES currentState_ = D3D12_RESOURCE_STATE_RENDER_TARGET;
        D3D12_VIEWPORT viewport_ {};
        D3D12_RECT scissorRect_ {};
        DXGI_FORMAT format_ = DXGI_FORMAT_R16G16B16A16_FLOAT;
        float clearColor_[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    };

private:
    void FinishSceneColor(D3D12_GPU_DESCRIPTOR_HANDLE inputHandle);
    void ApplyPostEffectToCurrentTarget(PostEffectType type, D3D12_GPU_DESCRIPTOR_HANDLE inputHandle);
    GpuTimestampTimer* FindOutlineTimer(PostEffectType type);
    void UpdatePostEffectParameters(SceneManager* sceneManager);
    std::unordered_map<PostEffectType, Vector3> defaultEffectParameters_;
    void SetBackBufferRenderTarget();
    uint32_t GetNextPingPongIndex(uint32_t currentIndex) const;

    static const uint32_t kPingPongRenderTargetCount = 2;
    static const uint32_t kFirstPingPongRTVIndex = 3;

    DirectXCommon* dxCommon_ = nullptr;
    std::unique_ptr<CopyImageRenderer> copyImageRenderer_;
    std::unique_ptr<BloomRenderer> bloomRenderer_;
    std::unique_ptr<AutoExposureRenderer> autoExposureRenderer_;
    Camera* exposureCamera_ = nullptr;
    uint64_t exposureCameraHistoryId_ = 0;
    float exposureDeltaSeconds_ = 1.0f / 60.0f;
    std::unique_ptr<FogVolumeManager> fogVolumeManager_;
    std::unique_ptr<VolumetricLightRenderer> volumetricLightRenderer_;
    std::unique_ptr<VolumetricCloudRenderer> cloudRenderer_;
    const Camera* cloudCamera_ = nullptr;
    float cloudSeaLevel_ = 0.0f;
    VolumetricCloudSettings cloudSettings_;
    Vector4 cloudEntryPlane_ {};
    CloudWake cloudWake_ {};
    bool sceneDepthReady_ = false;
    bool isIndirectLightingDebugVisible_ = false;
    std::unique_ptr<FogManager> fogManager_;
    std::unique_ptr<FogRenderer> fogRenderer_;
    uint64_t sceneFogRevision_ = 0;
    uint64_t sceneExposureRevision_ = 0;
    std::array<RenderTarget, kPingPongRenderTargetCount> pingPongRenderTargets_;
    std::array<RenderTarget, kPingPongRenderTargetCount> sceneRenderTargets_;
    std::array<RenderTarget, kPingPongRenderTargetCount>& GetActiveTargets();
    const std::array<RenderTarget, kPingPongRenderTargetCount>& GetActiveTargets() const;
    bool isNativeComposition_ = true;
    Vector2 particleDepthJitterUv_ {};
    uint32_t particleCompositionTargetIndex_ = 0;
    bool isAnimationEnabled_ = true;
    bool fxaaEnabled_ = true;
    GpuTimestampTimer finalPassTimer_;
    GpuTimestampTimer distanceFogTimer_;
    GpuTimestampTimer particleDepthResolveTimer_;
    GpuTimestampTimer depthOutlineTimer_;
    GpuTimestampTimer luminanceOutlineTimer_;
    GpuTimestampTimer combinedOutlineTimer_;
    bool isDetailedGpuTimingEnabled_ = false;
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    std::unordered_map<int, bool> passOverrides_;
    std::optional<float> cameraShakeOverride_;
#endif
    D3D12_GPU_DESCRIPTOR_HANDLE normalTextureHandle_ {};
    D3D12_GPU_DESCRIPTOR_HANDLE indirectTextureHandle_ {};
};
