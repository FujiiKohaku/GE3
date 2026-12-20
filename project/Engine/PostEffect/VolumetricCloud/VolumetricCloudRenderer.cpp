#include "VolumetricCloudRenderer.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Light/LightManager.h"
#include "Engine/Math/MatrixMath.h"
#include "Engine/Renderer/SceneRenderResolution.h"
#include "Engine/SrvManager/SrvManager.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace {
constexpr DXGI_FORMAT kCloudFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
}

void VolumetricCloudRenderer::Initialize(DirectXCommon& graphics)
{
    graphics_ = &graphics;
    auto* device = graphics.GetDevice();
    noise_.Initialize(graphics);
    CD3DX12_DESCRIPTOR_RANGE ranges[4];
    CD3DX12_ROOT_PARAMETER parameters[5];
    static_assert(sizeof(FrameInputs) == 512);
    parameters[0].InitAsConstantBufferView(0, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    frameBuffer_ = graphics.CreateBufferResource(sizeof(FrameInputs));
    const D3D12_RANGE readRange {0, 0};
    if (!frameBuffer_ || FAILED(frameBuffer_->Map(0, &readRange, &mappedFrame_))) {
        throw std::runtime_error("Cannot map cloud frame constants");
    }
    for (UINT index = 0; index < 4; ++index) {
        ranges[index].Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, index);
        parameters[index + 1].InitAsDescriptorTable(1, &ranges[index], D3D12_SHADER_VISIBILITY_PIXEL);
    }
    CD3DX12_STATIC_SAMPLER_DESC samplers[] {
        CD3DX12_STATIC_SAMPLER_DESC(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR),
        CD3DX12_STATIC_SAMPLER_DESC(1, D3D12_FILTER_MIN_MAG_MIP_LINEAR,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP)
    };
    CD3DX12_ROOT_SIGNATURE_DESC description(_countof(parameters), parameters, _countof(samplers), samplers);
    Microsoft::WRL::ComPtr<ID3DBlob> signature;
    if (FAILED(D3D12SerializeRootSignature(&description, D3D_ROOT_SIGNATURE_VERSION_1, &signature, nullptr)) ||
        FAILED(device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(),
            IID_PPV_ARGS(&rootSignature_)))) {
        throw std::runtime_error("Cloud root signature creation failed");
    }
    raymarchPipeline_ = CreatePipeline(L"resources/Shaders/PostEffect/VolumetricCloud/Raymarch.PS.hlsl");
    compositePipeline_ = CreatePipeline(L"resources/Shaders/PostEffect/VolumetricCloud/Composite.PS.hlsl");
    D3D12_DESCRIPTOR_HEAP_DESC heap {};
    heap.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    heap.NumDescriptors = 1;
    if (FAILED(device->CreateDescriptorHeap(&heap, IID_PPV_ARGS(&targetHeap_)))) {
        throw std::runtime_error("Cloud target heap creation failed");
    }
    targetIndex_ = SrvManager::GetInstance()->Allocate();
    ResizeSceneTargets();
}

Microsoft::WRL::ComPtr<ID3D12PipelineState> VolumetricCloudRenderer::CreatePipeline(const wchar_t* path)
{
    const auto vertex = graphics_->LoadCompiledShader(L"resources/Shaders/PostEffect/Fullscreen.VS.hlsl");
    const auto pixel = graphics_->LoadCompiledShader(path);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pipeline {};
    pipeline.pRootSignature = rootSignature_.Get();
    pipeline.VS = {vertex->GetBufferPointer(), vertex->GetBufferSize()};
    pipeline.PS = {pixel->GetBufferPointer(), pixel->GetBufferSize()};
    pipeline.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    pipeline.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    pipeline.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pipeline.DepthStencilState.DepthEnable = FALSE;
    pipeline.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
    pipeline.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pipeline.NumRenderTargets = 1;
    pipeline.RTVFormats[0] = kCloudFormat;
    pipeline.SampleDesc.Count = 1;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> result;
    if (FAILED(graphics_->GetDevice()->CreateGraphicsPipelineState(&pipeline, IID_PPV_ARGS(&result)))) {
        throw std::runtime_error("Cloud graphics pipeline creation failed");
    }
    return result;
}

void VolumetricCloudRenderer::ResizeSceneTargets()
{
    const UINT width = (SceneRenderResolution::GetWidth() + 1) / 2;
    const UINT height = (SceneRenderResolution::GetHeight() + 1) / 2;
    if (target_ && target_->GetDesc().Width == width && target_->GetDesc().Height == height) { return; }
    auto* device = graphics_->GetDevice();
    const auto heap = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    const auto texture = CD3DX12_RESOURCE_DESC::Tex2D(kCloudFormat, width, height, 1, 1, 1, 0,
        D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
    if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &texture,
        D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(target_.ReleaseAndGetAddressOf())))) {
        throw std::runtime_error("Cloud target creation failed");
    }
    device->CreateRenderTargetView(target_.Get(), nullptr, targetHeap_->GetCPUDescriptorHandleForHeapStart());
    SrvManager::GetInstance()->CreateSRVforTexture2D(targetIndex_, target_.Get(), kCloudFormat, 1);
}

void VolumetricCloudRenderer::Generate(const Camera& camera, float seaLevel, const VolumetricCloudSettings& settings,
    const Vector4& entryPlane, const CloudWake& wake, D3D12_GPU_DESCRIPTOR_HANDLE depth)
{
    auto world = camera.GetWorldMatrix();
    frame_.cameraAndDistance = {world.m[3][0], world.m[3][1], world.m[3][2], settings.maxDistance};
    world.m[3][0] = world.m[3][1] = world.m[3][2] = 0.0f;
    frame_.inverseViewProjection = MatrixMath::Multiply(MatrixMath::Inverse(camera.GetProjectionMatrix()), world);
    frame_.layerAndDensity = {seaLevel + settings.bottomHeight, seaLevel + settings.topHeight, settings.density, settings.coverage};
    frame_.shapeControls = {settings.noiseScale, settings.detailScale, settings.baseVariation, settings.baseSoftness};
    frame_.samplingControls = {static_cast<float>(settings.sampleCount), static_cast<float>(settings.lightSampleCount),
        settings.lightAbsorption, settings.wakeRadius};
    const auto sun = LightManager::GetInstance()->GetDirectionalLight();
    const float intensity = std::clamp(sun.intensity, 0.0f, 1.5f);
    frame_.sunDirectionAndCloudZ = {-sun.direction.x, -sun.direction.y, -sun.direction.z, settings.lowCloudCenterZ};
    frame_.sunColor = {sun.color.x * intensity, sun.color.y * intensity, sun.color.z * intensity, seaLevel + 16.0f};
    frame_.wake = wake;
    frame_.entryPlane = entryPlane;
    frame_.interaction = {settings.lowCloudDensityScale, 0, 0, 0};
    for (const auto& trail : wake.bullets) {
        if (trail.strength <= 0) { continue; }
        frame_.interaction.y = 1;
        if ((std::max)(trail.start.y, trail.end.y) + trail.radius >= frame_.layerAndDensity.x) {
            frame_.interaction.z = 1;
        }
    }
    std::memcpy(mappedFrame_, &frame_, sizeof(frame_));
    depth_ = depth;

    auto* commands = graphics_->GetCommandList();
    ID3D12DescriptorHeap* heaps[] {SrvManager::GetInstance()->GetDescriptorHeap()};
    commands->SetDescriptorHeaps(1, heaps);
    noiseSrv_ = noise_.Generate(commands);
    auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(target_.Get(),
        D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commands->ResourceBarrier(1, &barrier);
    const auto texture = target_->GetDesc();
    const D3D12_VIEWPORT viewport {0, 0, static_cast<float>(texture.Width), static_cast<float>(texture.Height), 0, 1};
    const D3D12_RECT scissor {0, 0, static_cast<LONG>(texture.Width), static_cast<LONG>(texture.Height)};
    const auto targetView = targetHeap_->GetCPUDescriptorHandleForHeapStart();
    commands->RSSetViewports(1, &viewport);
    commands->RSSetScissorRects(1, &scissor);
    commands->OMSetRenderTargets(1, &targetView, FALSE, nullptr);
    Draw(raymarchPipeline_.Get(), {});
    barrier = CD3DX12_RESOURCE_BARRIER::Transition(target_.Get(),
        D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    commands->ResourceBarrier(1, &barrier);
}

void VolumetricCloudRenderer::Composite(D3D12_GPU_DESCRIPTOR_HANDLE sceneColor)
{
    Draw(compositePipeline_.Get(), sceneColor);
}

void VolumetricCloudRenderer::Draw(ID3D12PipelineState* pipeline, D3D12_GPU_DESCRIPTOR_HANDLE source)
{
    auto* commands = graphics_->GetCommandList();
    commands->SetPipelineState(pipeline);
    commands->SetGraphicsRootSignature(rootSignature_.Get());
    commands->SetGraphicsRootConstantBufferView(0, frameBuffer_->GetGPUVirtualAddress());
    commands->SetGraphicsRootDescriptorTable(1, noiseSrv_);
    commands->SetGraphicsRootDescriptorTable(2, depth_);
    if (source.ptr != 0) {
        commands->SetGraphicsRootDescriptorTable(3, source);
        commands->SetGraphicsRootDescriptorTable(4, SrvManager::GetInstance()->GetGPUDescriptorHandle(targetIndex_));
    }
    commands->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commands->DrawInstanced(3, 1, 0, 0);
}
