#pragma once

#include "Engine/DirectXCommon/DirectXCommon.h"
#include "Engine/math/MathStruct.h"
#include <d3d12.h>
#include <wrl.h>

class GpuTimestampTimer;

class FogRenderer {
    friend class PostEffectManager;
public:
    void Initialize(DirectXCommon* dxCommon);

    ~FogRenderer();
    void ResizeSceneTargets();
    void ResolveParticleDepth(Vector2 jitterUv, GpuTimestampTimer* gpuTimer = nullptr);
    D3D12_CPU_DESCRIPTOR_HANDLE GetParticleDepthDsv() const;
    D3D12_GPU_DESCRIPTOR_HANDLE GetParticleDepthSrv() const;
    ID3D12Resource* GetParticleDepthTexture() const;
    void FinishParticleDepth();
    void BeginObjectFogMask();
    void EndObjectFogMask();
    D3D12_GPU_DESCRIPTOR_HANDLE GetObjectFogMaskSrv() const;
    void PreDrawDepth();
    void PostDrawDepth();
    void PrepareDepthForParticleDraw();
    void Apply(
        D3D12_GPU_DESCRIPTOR_HANDLE sceneColorHandle,
        D3D12_GPU_VIRTUAL_ADDRESS fogConstantBufferView);

    D3D12_CPU_DESCRIPTOR_HANDLE GetDepthDSVHandle() const;
    D3D12_GPU_DESCRIPTOR_HANDLE GetDepthSRVHandle() const;
    ID3D12Resource* GetDepthTexture() const { return depthResource_.Get(); }

private:
    void CreateRootSignature();
    void CreatePipelineState();
    void CreateDepthResolvePipeline();
    void CreateDepthResource();
    void CreateDepthDSV();
    void CreateDepthSRV();
    void TransitionDepthResource(D3D12_RESOURCE_STATES nextState);
    void CreateObjectFogMask();

private:
    DirectXCommon* dxCommon_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> objectFogMask_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> objectFogMaskRtvHeap_;
    uint32_t objectFogMaskSrvIndex_ = UINT_MAX;
    D3D12_RESOURCE_STATES objectFogMaskState_ = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;

    Microsoft::WRL::ComPtr<ID3D12Resource> depthResource_;
    D3D12_CPU_DESCRIPTOR_HANDLE depthDSVHandle_ {};
    D3D12_CPU_DESCRIPTOR_HANDLE depthSRVHandleCPU_ {};
    D3D12_GPU_DESCRIPTOR_HANDLE depthSRVHandleGPU_ {};
    uint32_t depthSRVIndex_ = UINT_MAX;
    bool shouldUseParticleDepth_ = false;
    bool useResolvedParticleDepth_ = false;
    uint32_t sceneWidth_ = 1280;
    uint32_t sceneHeight_ = 720;
    Microsoft::WRL::ComPtr<ID3D12Resource> particleDepth_;
    Microsoft::WRL::ComPtr<ID3D12Resource> depthResolveConstants_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> particleDepthHeap_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> depthResolvePipeline_;
    uint32_t particleDepthSrvIndex_ = UINT_MAX;
    D3D12_RESOURCE_STATES particleDepthState_ = D3D12_RESOURCE_STATE_DEPTH_WRITE;
    D3D12_RESOURCE_STATES depthResourceState_ = D3D12_RESOURCE_STATE_DEPTH_WRITE;

    D3D12_VIEWPORT viewport_ {};
    D3D12_RECT scissorRect_ {};
};
