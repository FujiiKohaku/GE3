#pragma once

#include "Engine/Camera/Camera.h"
#include "Engine/DirectXCommon/DirectXCommon.h"
#include "Engine/blend/blendutil.h"
#include "Engine/TextureManager/TextureManager.h"
#include "Object3dRootParameter.h"
#include "TransparentDrawQueue.h"
#include <string>
#include <unordered_map>
#include <vector>

class ShadowMapRenderer;
class LocalShadowRenderer;
class Object3d;
class VolumetricLightRenderer;

class Object3dManager {
public:
    // Append the static-object VS parameters after the shared root slots.
    static constexpr uint32_t kVertexShaderParametersRootIndex =
        RootParameterIndex(Object3dRootParameter::Count);
    static constexpr uint32_t kShadowConstantsRootIndex = kVertexShaderParametersRootIndex + 1;
    static constexpr uint32_t kShadowTextureRootIndex = kShadowConstantsRootIndex + 1;
    static constexpr uint32_t kShadowReceiverRootIndex = kShadowTextureRootIndex + 1;
    static constexpr uint32_t kLocalShadowConstantsRootIndex = kShadowReceiverRootIndex + 1;
    static constexpr uint32_t kLocalShadowTextureRootIndex = kLocalShadowConstantsRootIndex + 1;
    static constexpr uint32_t kFogConstantsRootIndex = kLocalShadowTextureRootIndex + 1;
    static constexpr uint32_t kVolumeConstantsRootIndex = kFogConstantsRootIndex + 1;
    static constexpr uint32_t kObjectFogFlagsRootIndex = kVolumeConstantsRootIndex + 1;
    static constexpr uint32_t kVolumeShadowRootIndex = kObjectFogFlagsRootIndex + 1;
    static constexpr uint32_t kVolumeLocalShadowRootIndex = kVolumeShadowRootIndex + 1;
    void BeginTransparentCollection();
    bool QueueTransparent(Object3d& object);
    void CancelTransparentDraw(Object3d* object);
    void DrawTransparent(D3D12_GPU_VIRTUAL_ADDRESS fogConstants, bool distanceFogEnabled,
        const VolumetricLightRenderer& volume);
    bool IsTransparentCompositionActive() const { return transparentCompositionActive_; }
    const std::string& GetTransparentShader(const std::string& shader) const;
    void BindObjectFog(bool enabled);
    bool QueueOpaqueFogMask(Object3d& object);
    void DrawOpaqueFogMask();
    bool IsOpaqueFogMaskActive() const { return opaqueFogMaskActive_; }
    void SetLocalShadowRenderer(LocalShadowRenderer* renderer) { localShadowRenderer_ = renderer; }
    void SetShadowRenderer(ShadowMapRenderer* renderer) { shadowRenderer_ = renderer; }
    void BindShadowResources(bool receiveShadow,
        uint32_t constantsIndex = kShadowConstantsRootIndex,
        uint32_t textureIndex = kShadowTextureRootIndex,
        uint32_t receiverIndex = kShadowReceiverRootIndex);
    // Singleton インターフェース
    static Object3dManager* GetInstance();
    static void Finalize();

    //=========================================
    // 初期化処理
    //=========================================
    void Initialize(DirectXCommon* dxCommon);

    //=========================================
    // 共通描画前処理
    //=========================================
    void PreDraw();

    // getter
    DirectXCommon* GetDxCommon() const { return dxCommon_; }
    Camera* GetDefaultCamera() const { return defaultCamera_; }
    BlendMode GetBlendMode() const { return static_cast<BlendMode>(currentBlendMode); }

    // setter
    void SetDefaultCamera(Camera* camera) { defaultCamera_ = camera; }
    void SetBlendMode(BlendMode mode)
    {
        currentBlendMode = mode;
    }
    void SetNormalPSO();
    void SetGlowPSO();
    // Call between frames, after waiting for GPU work to finish.
    void ReloadMaterialPipelines();
    static constexpr const char* kDefaultMaterialVertexShader =
        "resources/Shaders/3D/Object3D/Object3d.VS.hlsl";
    void BindPipeline(const std::string& pixelShaderPath, bool transparent = false,
        bool transparentDepthWrite = false,
        const std::string& vertexShaderPath = kDefaultMaterialVertexShader);

    enum class MaterialPass { Scene, TransparentComposition, OpaqueFogMask };
    void WarmUpMaterialPipeline(const std::string& pixelShaderPath, bool isTransparent,
        MaterialPass pass);

    D3D12_GPU_DESCRIPTOR_HANDLE GetEnvironmentTexture();
    D3D12_GPU_VIRTUAL_ADDRESS GetRtLocalShadowConstantsAddress() const;
    void SetEnvironmentTexture(D3D12_GPU_DESCRIPTOR_HANDLE handle);

private:
    TransparentDrawQueue<Object3d> transparentDraws_;
    std::vector<Object3d*> opaqueFogDraws_;
    bool opaqueFogMaskActive_ = false;
    bool hasOpaqueFogExclusion_ = false;
    bool transparentCollectionActive_ = false;
    bool transparentCompositionActive_ = false;
    uint32_t activeFogFlags_ = 0;
    Microsoft::WRL::ComPtr<ID3D12Resource> disabledVolumeConstants_;
    static std::unique_ptr<Object3dManager> instance_;
    // Singleton：外部から new できないようにする
    Object3dManager() = default;
    Object3dManager(const Object3dManager&) = delete;
    Object3dManager& operator=(const Object3dManager&) = delete;

public:
    class ConstructorKey {
        ConstructorKey() = default;
        friend class Object3dManager;
    };
    explicit Object3dManager(ConstructorKey);
    ~Object3dManager();

private:
    void CreateRootSignature();
    void CreateGraphicsPipeline();
    ID3D12PipelineState* GetOrCreateMaterialPipeline(
        const std::string& pixelShaderPath, BlendMode blendMode, bool isTransparent,
        bool isTransparentDepthWrite, const std::string& vertexShaderPath, MaterialPass pass);
    Microsoft::WRL::ComPtr<ID3D12PipelineState> CreateMaterialPipeline(
        const std::string& pixelShaderPath, BlendMode blendMode, bool transparent,
        bool transparentDepthWrite, const std::string& vertexShaderPath, MaterialPass pass);

private:
    ShadowMapRenderer* shadowRenderer_ = nullptr;
    LocalShadowRenderer* localShadowRenderer_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> disabledLocalShadowConstants_;
    Microsoft::WRL::ComPtr<ID3D12Resource> disabledRtLocalShadowConstants_;
    uint32_t nullLocalShadowSrv_ = 0xffffffffu;
    Microsoft::WRL::ComPtr<ID3D12Resource> disabledShadowConstants_;
    uint32_t nullShadowSrv_ = 0xffffffffu;
    DirectXCommon* dxCommon_ = nullptr;
    Camera* defaultCamera_ = nullptr;

    // RootSignature / PSO
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature = nullptr;
    // Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState = nullptr;
    // PSOを保存する配列

    // 通常描画
    std::unordered_map<std::string, Microsoft::WRL::ComPtr<ID3D12PipelineState>> materialPipelineCache_;

    // Glow描画
    Microsoft::WRL::ComPtr<ID3D12PipelineState> glowPipelineStates[kCountOfBlendMode];

    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;
    D3D12_GPU_DESCRIPTOR_HANDLE environmentHandle_;
    int currentBlendMode = kBlendModeNormal;

    // 環境マップ
    D3D12_GPU_DESCRIPTOR_HANDLE environmentTextureHandle_ = {};
    D3D12_GPU_DESCRIPTOR_HANDLE defaultEnvironmentTextureHandle_ = {};
};
