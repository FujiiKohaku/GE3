#pragma once
#include "Engine/DirectXCommon/DirectXCommon.h"

class CloudNoiseGenerator {
public:
    void Initialize(DirectXCommon& graphics);
    D3D12_GPU_DESCRIPTOR_HANDLE Generate(ID3D12GraphicsCommandList* commands);

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> noise_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipeline_;
    D3D12_GPU_DESCRIPTOR_HANDLE noiseSrv_ {};
    D3D12_GPU_DESCRIPTOR_HANDLE noiseUav_ {};
    bool isGenerated_ = false;
};
