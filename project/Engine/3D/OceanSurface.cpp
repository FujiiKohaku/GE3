#include "OceanSurface.h"
#include "Engine/Effect/EffectLightPool.h"
#include "Object3dManager.h"
#include "OceanSurfaceMath.h"

#include "Engine/Camera/Camera.h"
#include "Engine/DirectXCommon/DirectXCommon.h"
#include "Engine/Debug/Profiler/FpsMonitor.h"
#include "Engine/Math/MatrixMath.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Light/LightManager.h"
#include "Engine/Renderer/SceneRenderResolution.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <vector>

namespace {
constexpr float kWaveAmplitudeSum = 0.0f
#define OCEAN_WAVE(dx, dz, f, a, speed, steepness, phase, isDetail) + a
#include "../../resources/Shaders/Game/Ocean/OceanWaveLayers.hlsli"
#undef OCEAN_WAVE
    ;
constexpr float kMaxDisplacementPerAmplitude = kWaveAmplitudeSum * 1.35f;
constexpr float kMaxWakeHeight = 1.90f;
constexpr float kBoundsPadding = 0.25f;

std::array<Vector4, 6> GetClipPlanes(const Matrix4x4& viewProjection)
{
    const Vector4 x{ viewProjection.m[0][0], viewProjection.m[1][0], viewProjection.m[2][0], viewProjection.m[3][0] };
    const Vector4 y{ viewProjection.m[0][1], viewProjection.m[1][1], viewProjection.m[2][1], viewProjection.m[3][1] };
    const Vector4 z{ viewProjection.m[0][2], viewProjection.m[1][2], viewProjection.m[2][2], viewProjection.m[3][2] };
    const Vector4 w{ viewProjection.m[0][3], viewProjection.m[1][3], viewProjection.m[2][3], viewProjection.m[3][3] };
    // Row-vector transform and D3D clip depth 0..w.
    return {{
        { w.x + x.x, w.y + x.y, w.z + x.z, w.w + x.w },
        { w.x - x.x, w.y - x.y, w.z - x.z, w.w - x.w },
        { w.x + y.x, w.y + y.y, w.z + y.z, w.w + y.w },
        { w.x - y.x, w.y - y.y, w.z - y.z, w.w - y.w },
        z,
        { w.x - z.x, w.y - z.y, w.z - z.z, w.w - z.w },
    }};
}

bool IsOceanTileVisible(const std::array<Vector4, 6>& planes, const Vector3& center, const Vector3& extent)
{
    for (const auto& plane : planes) {
        const float distance = plane.x * center.x + plane.y * center.y + plane.z * center.z + plane.w;
        const float radius = std::abs(plane.x) * extent.x + std::abs(plane.y) * extent.y +
            std::abs(plane.z) * extent.z;
        if (distance < -radius) {
            return false;
        }
    }
    return true;
}
}

void OceanSurface::Initialize(Camera* camera, float width, float length, float height)
{
    static_assert(sizeof(OceanConstants) == 288 + 32 * (kMaxWakePoints + EffectLightPool::kCapacity), "Ocean CPU/HLSL constant layout mismatch");
    assert(camera != nullptr);
    camera_ = camera;
    dxCommon_ = DirectXCommon::GetInstance();
    width_ = width;
    length_ = length;
    height_ = height;

    CreateMesh();
    CreateRootSignature();
    CreatePipelineState();

    constantResource_ = dxCommon_->CreateBufferResource(sizeof(OceanConstants));
    HRESULT hr = constantResource_->Map(0, nullptr, reinterpret_cast<void**>(&constants_));
    assert(SUCCEEDED(hr));
    std::memset(constants_, 0, sizeof(OceanConstants));
    Update(0.0f);
}

void OceanSurface::SetEffectLights(const EffectLightPool& pool)
{
    if (!constants_) { return; }
    for (int index = 0; index < pool.GetActiveCount(); ++index) {
        const auto& light = pool.GetActiveLight(index);
        constants_->effectLights[index] = {
            { light.position.x, light.position.y, light.position.z, light.radius },
            { light.color.x * light.intensity, light.color.y * light.intensity,
              light.color.z * light.intensity, light.decay }
        };
    }
    constants_->cloudOffset.z = static_cast<float>(pool.GetActiveCount());
}

void OceanSurface::SetCloudShadow(float strength, float scale, float softness, const Vector2& direction, float speedPerSecond)
{
    if (!constants_) { return; }
    constants_->cloudShadow = { std::clamp(strength, 0.0f, 1.0f), 1.0f / (std::max)(scale, 1.0f),
        std::clamp(softness, 0.001f, 1.0f), 0.0f };
    cloudVelocity_ = {};
    const float length = std::hypot(direction.x, direction.y);
    if (length > 0.0f && std::isfinite(length) && std::isfinite(speedPerSecond)) {
        cloudVelocity_ = { direction.x / length * speedPerSecond, direction.y / length * speedPerSecond };
    }
}

void OceanSurface::Update(float deltaTime)
{
    if (!constants_ || !camera_) {
        return;
    }

    time_ += deltaTime;
    cloudOffset_.x += cloudVelocity_.x * deltaTime;
    cloudOffset_.y += cloudVelocity_.y * deltaTime;
    constants_->cloudOffset.x = cloudOffset_.x;
    constants_->cloudOffset.y = cloudOffset_.y;
    uint32_t activeCount = 0;
    for (uint32_t wakeIndex = 0; wakeIndex < wakeCount_; ++wakeIndex) {
        if (time_ - wakes_[wakeIndex].positionTimeStrength.z < kMaxWakeLifeSeconds) {
            wakes_[activeCount] = wakes_[wakeIndex];
            wakeSources_[activeCount] = wakeSources_[wakeIndex];
            ++activeCount;
        }
    }
    wakeCount_ = activeCount;
    constants_->viewProjection = camera_->GetViewProjectionMatrix();
    const Vector3 scale = { width_, 1.0f, length_ };
    const Vector3 rotation = { 0.0f, 0.0f, 0.0f };
    const Vector3 translation = {
        0.0f, height_, startZ_ + length_ * 0.5f };
    constants_->world = MatrixMath::MakeAffineMatrix(scale, rotation, translation);
    const Vector3 cameraPosition = camera_->GetTranslate();
    constants_->cameraPositionAndTime = { cameraPosition.x, cameraPosition.y, cameraPosition.z, time_ };
    const Matrix4x4& cameraWorld = camera_->GetWorldMatrix();
    const float forwardX = cameraWorld.m[2][0];
    const float forwardZ = cameraWorld.m[2][2];
    const float forwardLength = std::sqrt(forwardX * forwardX + forwardZ * forwardZ);
    waveView_ = { cameraPosition.x, cameraPosition.z, 0.0f, 0.0f };
    if (forwardLength > 0.0001f) {
        waveView_.z = forwardX / forwardLength;
        waveView_.w = forwardZ / forwardLength;
    }
    constants_->waveView = waveView_;
    constants_->waveParameters = { waveAmplitude_, waveFrequency_, 0.0f, 0.0f };
    if (isFineWaveLodEnabled_) {
        // Pixel shader uses the scene viewport, which can differ from the display size.
        constants_->waveParameters.z = 1.0f / static_cast<float>(SceneRenderResolution::GetWidth());
        constants_->waveParameters.w = 1.0f / static_cast<float>(SceneRenderResolution::GetHeight());
    }
    constants_->deepColor = deepColor_;
    constants_->crestColor = crestColor_;
    constants_->wakeMeta = {static_cast<float>(wakeCount_), interactionFocus_.x, interactionFocus_.z, 0.0f};
    constants_->wakes = wakes_;
}

void OceanSurface::Draw()
{
    submittedTriangleCount_ = 0;
    drawCallCount_ = 0;
    if (!pipelineState_ || indexCount_ == 0) {
        return;
    }

    // Refresh the view without advancing the waves during a pause.
    Update(0.0f);
    const DirectionalLight sun = LightManager::GetInstance()->GetDirectionalLight();
    constants_->sunDirectionAndIntensity = { -sun.direction.x, -sun.direction.y, -sun.direction.z, sun.intensity };
    constants_->sunColor = sun.color;

    ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();
    commandList->SetGraphicsRootSignature(rootSignature_.Get());
    commandList->SetPipelineState(pipelineState_.Get());
    commandList->SetGraphicsRootConstantBufferView(0, constantResource_->GetGPUVirtualAddress());
    Object3dManager::GetInstance()->BindShadowResources(true, 1, 2, 3);
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->IASetIndexBuffer(&indexBufferView_);
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    if (isFrustumCullingEnabled_ && width_ > 0.0f && length_ > 0.0f) {
        DrawVisibleTiles(commandList);
    } else {
        DrawIndexRange(commandList, 0, indexCount_);
    }
}

void OceanSurface::DrawVisibleTiles(ID3D12GraphicsCommandList* commandList)
{
    FpsScope fpsScope("Render.OceanTileSubmission");
    const auto planes = GetClipPlanes(constants_->viewProjection);
    const float halfWidth = width_ * 0.5f;
    const float halfLength = length_ * 0.5f;
    const float centerZ = constants_->world.m[3][2];
    std::array<float, kTileColumns + 1> columnEdges;
    std::array<float, kTileRows + 1> rowEdges;
    const float focusX = OceanSurfaceMath::OceanMeshFocus(interactionFocus_.x, waveView_.z);
    const float focusZ = OceanSurfaceMath::OceanMeshFocus(interactionFocus_.z, waveView_.w);
    // The vertex shader applies this same monotonic mapping before displacing the waves.
    for (uint32_t column = 0; column <= kTileColumns; ++column) {
        const float fraction = static_cast<float>(column) / kTileColumns;
        columnEdges[column] = OceanSurfaceMath::OceanFocusedCoordinate(
            fraction, -halfWidth, halfWidth, focusX);
    }
    for (uint32_t row = 0; row <= kTileRows; ++row) {
        const float fraction = static_cast<float>(row) / kTileRows;
        rowEdges[row] = OceanSurfaceMath::OceanFocusedCoordinate(
            fraction, centerZ - halfLength, centerZ + halfLength, focusZ);
    }

    const float horizontalMargin = std::abs(waveAmplitude_) * kMaxDisplacementPerAmplitude + kBoundsPadding;
    const float verticalMargin = horizontalMargin + kMaxWakeHeight;
    uint32_t firstVisibleIndex = 0;
    uint32_t visibleIndexCount = 0;
    for (uint32_t row = 0; row < kTileRows; ++row) {
        const float tileCenterZ = (rowEdges[row] + rowEdges[row + 1]) * 0.5f;
        const float extentZ = (rowEdges[row + 1] - rowEdges[row]) * 0.5f + horizontalMargin;
        for (uint32_t column = 0; column < kTileColumns; ++column) {
            const float tileCenterX = (columnEdges[column] + columnEdges[column + 1]) * 0.5f;
            const float extentX = (columnEdges[column + 1] - columnEdges[column]) * 0.5f + horizontalMargin;
            if (IsOceanTileVisible(planes, { tileCenterX, height_, tileCenterZ },
                    { extentX, verticalMargin, extentZ })) {
                if (visibleIndexCount == 0) {
                    firstVisibleIndex = (row * kTileColumns + column) * kIndicesPerTile;
                }
                visibleIndexCount += kIndicesPerTile;
            } else if (visibleIndexCount != 0) {
                DrawIndexRange(commandList, firstVisibleIndex, visibleIndexCount);
                visibleIndexCount = 0;
            }
        }
    }
    if (visibleIndexCount != 0) {
        DrawIndexRange(commandList, firstVisibleIndex, visibleIndexCount);
    }
}

void OceanSurface::DrawIndexRange(ID3D12GraphicsCommandList* commandList, uint32_t firstIndex, uint32_t indexCount)
{
    commandList->DrawIndexedInstanced(indexCount, 1, firstIndex, 0, 0);
    submittedTriangleCount_ += indexCount / 3;
    ++drawCallCount_;
}

void OceanSurface::CreateMesh()
{
    static_assert(kMeshColumns % kTileCells == 0 && kMeshRows % kTileCells == 0);
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    vertices.reserve(static_cast<size_t>(kMeshColumns + 1) * (kMeshRows + 1));
    indices.reserve(static_cast<size_t>(kMeshColumns) * kMeshRows * 6);

    for (uint32_t z = 0; z <= kMeshRows; ++z) {
        const float v = static_cast<float>(z) / kMeshRows;
        for (uint32_t x = 0; x <= kMeshColumns; ++x) {
            const float u = static_cast<float>(x) / kMeshColumns;
            vertices.push_back({ { u - 0.5f, 0.0f, v - 0.5f, 1.0f } });
        }
    }

    const uint32_t stride = kMeshColumns + 1;
    for (uint32_t tileRow = 0; tileRow < kMeshRows; tileRow += kTileCells) {
        for (uint32_t tileColumn = 0; tileColumn < kMeshColumns; tileColumn += kTileCells) {
            for (uint32_t z = tileRow; z < tileRow + kTileCells; ++z) {
                for (uint32_t x = tileColumn; x < tileColumn + kTileCells; ++x) {
                    const uint32_t topLeft = z * stride + x;
                    const uint32_t topRight = topLeft + 1;
                    const uint32_t bottomLeft = topLeft + stride;
                    const uint32_t bottomRight = bottomLeft + 1;
                    indices.insert(indices.end(), { topLeft, bottomLeft, topRight, topRight, bottomLeft, bottomRight });
                }
            }
        }
    }

    vertexResource_ = dxCommon_->CreateBufferResource(sizeof(Vertex) * vertices.size());
    Vertex* mappedVertices = nullptr;
    HRESULT hr = vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&mappedVertices));
    assert(SUCCEEDED(hr));
    std::memcpy(mappedVertices, vertices.data(), sizeof(Vertex) * vertices.size());
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    vertexBufferView_.SizeInBytes = static_cast<UINT>(sizeof(Vertex) * vertices.size());
    vertexBufferView_.StrideInBytes = sizeof(Vertex);

    indexResource_ = dxCommon_->CreateBufferResource(sizeof(uint32_t) * indices.size());
    uint32_t* mappedIndices = nullptr;
    hr = indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&mappedIndices));
    assert(SUCCEEDED(hr));
    std::memcpy(mappedIndices, indices.data(), sizeof(uint32_t) * indices.size());
    indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
    indexBufferView_.SizeInBytes = static_cast<UINT>(sizeof(uint32_t) * indices.size());
    indexBufferView_.Format = DXGI_FORMAT_R32_UINT;
    indexCount_ = static_cast<uint32_t>(indices.size());
}

void OceanSurface::CreateRootSignature()
{
    D3D12_ROOT_PARAMETER rootParameters[4] {};
    auto& rootParameter = rootParameters[0];
    rootParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    rootParameter.Descriptor.ShaderRegister = 0;

    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameters[1].Descriptor.ShaderRegister = 6;
    D3D12_DESCRIPTOR_RANGE shadowRange {};
    shadowRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    shadowRange.NumDescriptors = 1;
    shadowRange.BaseShaderRegister = 2;
    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameters[2].DescriptorTable = { 1, &shadowRange };
    rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameters[3].Constants = { 7, 0, 1 };
    D3D12_STATIC_SAMPLER_DESC shadowSampler {};
    shadowSampler.Filter = D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    shadowSampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
    shadowSampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
    shadowSampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
    shadowSampler.ComparisonFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
    shadowSampler.BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE;
    shadowSampler.MaxLOD = D3D12_FLOAT32_MAX;
    shadowSampler.ShaderRegister = 1;
    shadowSampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_ROOT_SIGNATURE_DESC desc {};
    desc.pParameters = rootParameters;
    desc.NumParameters = 4;
    desc.pStaticSamplers = &shadowSampler;
    desc.NumStaticSamplers = 1;
    desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;
    HRESULT hr = D3D12SerializeRootSignature(
        &desc, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
    if (FAILED(hr) && errorBlob) {
        Logger::Log(reinterpret_cast<const char*>(errorBlob->GetBufferPointer()));
    }
    assert(SUCCEEDED(hr));
    hr = dxCommon_->GetDevice()->CreateRootSignature(
        0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(),
        IID_PPV_ARGS(&rootSignature_));
    assert(SUCCEEDED(hr));
}

void OceanSurface::CreatePipelineState()
{
    Microsoft::WRL::ComPtr<IDxcBlob> vertexShader =
        dxCommon_->LoadCompiledShader(L"resources/Shaders/Game/Ocean/Ocean.VS.hlsl");
    Microsoft::WRL::ComPtr<IDxcBlob> pixelShader =
        dxCommon_->LoadCompiledShader(L"resources/Shaders/Game/Ocean/Ocean.PS.hlsl");
    assert(vertexShader && pixelShader);

    D3D12_INPUT_ELEMENT_DESC inputElement {};
    inputElement.SemanticName = "POSITION";
    inputElement.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    inputElement.AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;

    D3D12_RASTERIZER_DESC rasterizer {};
    rasterizer.FillMode = D3D12_FILL_MODE_SOLID;
    rasterizer.CullMode = D3D12_CULL_MODE_NONE;
    rasterizer.DepthClipEnable = TRUE;

    D3D12_BLEND_DESC blend {};
    blend.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

    D3D12_DEPTH_STENCIL_DESC depth {};
    depth.DepthEnable = TRUE;
    depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    depth.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

    D3D12_GRAPHICS_PIPELINE_STATE_DESC desc {};
    desc.pRootSignature = rootSignature_.Get();
    desc.InputLayout = { &inputElement, 1 };
    desc.VS = { vertexShader->GetBufferPointer(), vertexShader->GetBufferSize() };
    desc.PS = { pixelShader->GetBufferPointer(), pixelShader->GetBufferSize() };
    desc.RasterizerState = rasterizer;
    desc.BlendState = blend;
    desc.DepthStencilState = depth;
    desc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
    desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    desc.NumRenderTargets = 1;
    desc.RTVFormats[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
    desc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    desc.SampleDesc.Count = 1;

    HRESULT hr = dxCommon_->GetDevice()->CreateGraphicsPipelineState(
        &desc, IID_PPV_ARGS(&pipelineState_));
    assert(SUCCEEDED(hr));
}
