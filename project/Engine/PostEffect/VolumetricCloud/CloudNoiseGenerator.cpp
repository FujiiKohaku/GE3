#include "CloudNoiseGenerator.h"
#include "Engine/SrvManager/SrvManager.h"
#include <stdexcept>

namespace {
constexpr UINT kResolution = 128;
constexpr UINT kGroupSize = 4;
}

void CloudNoiseGenerator::Initialize(DirectXCommon& graphics)
{
    auto* device = graphics.GetDevice();
    auto* descriptors = SrvManager::GetInstance();
    const auto heap = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    const auto texture = CD3DX12_RESOURCE_DESC::Tex3D(DXGI_FORMAT_R8G8B8A8_UNORM,
        kResolution, kResolution, kResolution, 1, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &texture,
        D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&noise_)))) {
        throw std::runtime_error("Cloud noise texture creation failed");
    }
    const auto srvIndex = descriptors->Allocate();
    const auto uavIndex = descriptors->Allocate();
    device->CreateShaderResourceView(noise_.Get(), nullptr, descriptors->GetCPUDescriptorHandle(srvIndex));
    device->CreateUnorderedAccessView(noise_.Get(), nullptr, nullptr, descriptors->GetCPUDescriptorHandle(uavIndex));
    noiseSrv_ = descriptors->GetGPUDescriptorHandle(srvIndex);
    noiseUav_ = descriptors->GetGPUDescriptorHandle(uavIndex);

    CD3DX12_DESCRIPTOR_RANGE output(D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0);
    CD3DX12_ROOT_PARAMETER parameter;
    parameter.InitAsDescriptorTable(1, &output);
    CD3DX12_ROOT_SIGNATURE_DESC description(1, &parameter);
    Microsoft::WRL::ComPtr<ID3DBlob> signature;
    if (FAILED(D3D12SerializeRootSignature(&description, D3D_ROOT_SIGNATURE_VERSION_1, &signature, nullptr)) ||
        FAILED(device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(),
            IID_PPV_ARGS(&rootSignature_)))) {
        throw std::runtime_error("Cloud noise root signature creation failed");
    }
    const auto shader = graphics.LoadCompiledShader(L"resources/Shaders/PostEffect/VolumetricCloud/CloudNoise.CS.hlsl");
    D3D12_COMPUTE_PIPELINE_STATE_DESC pipeline {};
    pipeline.pRootSignature = rootSignature_.Get();
    pipeline.CS = {shader->GetBufferPointer(), shader->GetBufferSize()};
    if (FAILED(device->CreateComputePipelineState(&pipeline, IID_PPV_ARGS(&pipeline_)))) {
        throw std::runtime_error("Cloud noise pipeline creation failed");
    }
}

D3D12_GPU_DESCRIPTOR_HANDLE CloudNoiseGenerator::Generate(ID3D12GraphicsCommandList* commands)
{
    if (!isGenerated_) {
        commands->SetComputeRootSignature(rootSignature_.Get());
        commands->SetPipelineState(pipeline_.Get());
        commands->SetComputeRootDescriptorTable(0, noiseUav_);
        constexpr UINT kGroups = kResolution / kGroupSize;
        commands->Dispatch(kGroups, kGroups, kGroups);
        const auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(noise_.Get(),
            D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        commands->ResourceBarrier(1, &barrier);
        isGenerated_ = true;
    }
    return noiseSrv_;
}
