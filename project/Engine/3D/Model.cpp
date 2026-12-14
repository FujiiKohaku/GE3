#include "Engine/Debug/Profiler/StartupTiming.h"
#include "Engine/Debug/Profiler/FpsMonitor.h"
#include "Model.h"
#include "ModelCommon.h"
#include "Object3dRootParameter.h"
#include "Engine/Logger/Logger.h"
#include "Engine/TextureManager/TextureManager.h"
#include <cassert>
#include <cstring>
#include <algorithm>
#include <cfloat>
#include <format>

namespace {
Microsoft::WRL::ComPtr<ID3D12Resource> CreateMeshBufferWithLog(DirectXCommon& dxCommon,
    std::string_view modelPath, size_t primitiveIndex, std::string_view bufferType, size_t sizeBytes)
{
    if (!DirectXCommon::IsGpuShutdownDiagnosticsEnabled()) {
        return dxCommon.CreateBufferResource(sizeBytes);
    }

    Logger::Log(std::format("[ModelBufferCreate] begin path={} primitive={} buffer={} bytes={}",
        modelPath, primitiveIndex, bufferType, sizeBytes));
    Logger::Flush();
    auto resource = dxCommon.CreateBufferResource(sizeBytes);
    Logger::Log(std::format("[ModelBufferCreate] end path={} primitive={} buffer={} bytes={} resource={}",
        modelPath, primitiveIndex, bufferType, sizeBytes, static_cast<const void*>(resource.Get())));
    Logger::Flush();
    return resource;
}

void ReleaseMeshBufferWithLog(Microsoft::WRL::ComPtr<ID3D12Resource>& resource,
    std::string_view modelPath, size_t primitiveIndex, std::string_view bufferType,
    size_t sizeBytes, D3D12_GPU_VIRTUAL_ADDRESS gpuAddress)
{
    if (!resource) { return; }

    Logger::Log(std::format(
        "[ModelBufferShutdown] begin path={} primitive={} buffer={} bytes={} resource={} gpuAddress=0x{:016X}",
        modelPath, primitiveIndex, bufferType, sizeBytes, static_cast<const void*>(resource.Get()), gpuAddress));
    Logger::Flush();
    const unsigned long remainingReferenceCount = resource.Reset();
    Logger::Log(std::format("[ModelBufferShutdown] end path={} primitive={} buffer={} remainingReferences={}",
        modelPath, primitiveIndex, bufferType, remainingReferenceCount));
    Logger::Flush();
}
}

// ===============================================
// モデル初期化処理
// ===============================================
void Model::Initialize(ModelCommon* modelCommon,const std::string& directorypath,const std::string& filename)
{
    FpsScope fpsScope("Resource.ModelLoad");
    StartupTimingScope startupScope("Resource.ModelInitialize");
    modelCommon_ = modelCommon;
    modelData_ = Object3d::LoadModeFile(directorypath, filename);
    CreateMeshResources(filename);
}

void Model::Initialize(ModelCommon* modelCommon, const ModelData& modelData)
{
    FpsScope fpsScope("Resource.ModelUpload");
    StartupTimingScope startupScope("Resource.ModelInitialize");
    modelCommon_ = modelCommon;
    modelData_ = modelData;
    CreateMeshResources("<generated>");
}

void Model::CreateMeshResources(std::string_view modelPath)
{
    StartupTimingScope startupScope("Resource.ModelMeshUpload");
    Vector3 minimum { FLT_MAX, FLT_MAX, FLT_MAX };
    Vector3 maximum { -FLT_MAX, -FLT_MAX, -FLT_MAX };
    for (const auto& primitive : modelData_.primitives) {
        for (const auto& vertex : primitive.vertices) {
            minimum.x = (std::min)(minimum.x, vertex.position.x);
            minimum.y = (std::min)(minimum.y, vertex.position.y);
            minimum.z = (std::min)(minimum.z, vertex.position.z);
            maximum.x = (std::max)(maximum.x, vertex.position.x);
            maximum.y = (std::max)(maximum.y, vertex.position.y);
            maximum.z = (std::max)(maximum.z, vertex.position.z);
        }
    }
    boundsCenter_ = (minimum + maximum) * 0.5f;
    boundsRadius_ = Vector3Length(maximum - minimum) * 0.5f;
    auto* dx = modelCommon_->GetDxCommon();

    for (size_t primitiveIndex = 0; primitiveIndex < modelData_.primitives.size(); ++primitiveIndex) {
        MeshPrimitive& primitive = modelData_.primitives[primitiveIndex];
        assert(!primitive.vertices.empty());

        // ===== Vertex Buffer =====
        const size_t vertexSizeBytes = sizeof(VertexData) * primitive.vertices.size();
        primitive.vertexResource = CreateMeshBufferWithLog(
            *dx, modelPath, primitiveIndex, "vertex", vertexSizeBytes);

        primitive.vertexResource->SetName(L"MeshPrimitive::VertexBuffer");

        VertexData* vtx = nullptr;
        primitive.vertexResource->Map(0, nullptr, reinterpret_cast<void**>(&vtx));
        std::memcpy(vtx, primitive.vertices.data(), vertexSizeBytes);

        primitive.vbView.BufferLocation = primitive.vertexResource->GetGPUVirtualAddress();
        primitive.vbView.SizeInBytes = UINT(vertexSizeBytes);
        primitive.vbView.StrideInBytes = sizeof(VertexData);

        // ===== Index Buffer=====
        if (!primitive.indices.empty()) {
            const size_t indexSizeBytes = sizeof(uint32_t) * primitive.indices.size();
            primitive.indexResource = CreateMeshBufferWithLog(
                *dx, modelPath, primitiveIndex, "index", indexSizeBytes);

            uint32_t* idx = nullptr;
            primitive.indexResource->Map(0, nullptr, reinterpret_cast<void**>(&idx));
            std::memcpy(idx, primitive.indices.data(), indexSizeBytes);

            primitive.ibView.BufferLocation = primitive.indexResource->GetGPUVirtualAddress();
            primitive.ibView.SizeInBytes = UINT(indexSizeBytes);
            primitive.ibView.Format = DXGI_FORMAT_R32_UINT;
        }
    }

    if (modelData_.materials.empty()) {
        modelData_.materials.push_back(MaterialData {});
    }

    for (MaterialData& material : modelData_.materials) {
        if (material.textureFilePath.empty()) {
            material.textureFilePath = "resources/Textures/BaseColor_Cube.png";
        }
        TextureManager::GetInstance()->LoadTexture(material.textureFilePath);
    }
}

void Model::ReleaseMeshBuffersForShutdownDiagnostics(std::string_view modelPath)
{
    for (size_t primitiveIndex = 0; primitiveIndex < modelData_.primitives.size(); ++primitiveIndex) {
        MeshPrimitive& primitive = modelData_.primitives[primitiveIndex];
        // MeshPrimitiveの通常のメンバー破棄順に合わせる。
        ReleaseMeshBufferWithLog(primitive.indexResource, modelPath, primitiveIndex, "index",
            primitive.indices.size() * sizeof(uint32_t), primitive.ibView.BufferLocation);
        ReleaseMeshBufferWithLog(primitive.vertexResource, modelPath, primitiveIndex, "vertex",
            primitive.vertices.size() * sizeof(VertexData), primitive.vbView.BufferLocation);
    }
}

// ===============================================
// モデル描画処理
// ===============================================
void Model::Draw()
{
    auto* commandList = modelCommon_->GetDxCommon()->GetCommandList();

    for (const MeshPrimitive& primitive : modelData_.primitives) {

        // topology
        commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        // vertex buffer
        commandList->IASetVertexBuffers(0, 1, &primitive.vbView);

        const MaterialData& material = GetMaterial(primitive.materialIndex);
        D3D12_GPU_DESCRIPTOR_HANDLE textureHandle = TextureManager::GetInstance()->GetSrvHandleGPU(material.textureFilePath);
        commandList->SetGraphicsRootDescriptorTable(
            RootParameterIndex(Object3dRootParameter::Texture), textureHandle);

        // draw
        if (!primitive.indices.empty()) {
            commandList->IASetIndexBuffer(&primitive.ibView);
            commandList->DrawIndexedInstanced(UINT(primitive.indices.size()), 1, 0, 0, 0);
        } else {
            commandList->DrawInstanced(UINT(primitive.vertices.size()), 1, 0, 0);
        }
    }
}

void Model::SetTexture(const std::string& filePath, uint32_t materialIndex)
{
    if (materialIndex >= modelData_.materials.size()) {
        modelData_.materials.resize(materialIndex + 1);
    }

    MaterialData& material = modelData_.materials[materialIndex];
    material.textureFilePath = filePath;
    TextureManager::GetInstance()->LoadTexture(filePath);
}

const std::string& Model::GetTexture(uint32_t materialIndex) const
{
    return GetMaterial(materialIndex).textureFilePath;
}

const MaterialData& Model::GetMaterial(uint32_t materialIndex) const
{
    assert(!modelData_.materials.empty());
    if (materialIndex >= modelData_.materials.size()) {
        return modelData_.materials[0];
    }
    return modelData_.materials[materialIndex];
}

void Model::DrawDepth(uint32_t textureRootIndex)
{
    auto* cmd = modelCommon_->GetDxCommon()->GetCommandList();
    for (const MeshPrimitive& primitive : modelData_.primitives) {
        if (textureRootIndex != UINT_MAX) {
            cmd->SetGraphicsRootDescriptorTable(textureRootIndex,
                TextureManager::GetInstance()->GetSrvHandleGPU(GetMaterial(primitive.materialIndex).textureFilePath));
        }
        cmd->IASetVertexBuffers(0, 1, &primitive.vbView);
        if (!primitive.indices.empty()) {
            cmd->IASetIndexBuffer(&primitive.ibView);
            cmd->DrawIndexedInstanced(static_cast<UINT>(primitive.indices.size()), 1, 0, 0, 0);
        } else {
            cmd->DrawInstanced(static_cast<UINT>(primitive.vertices.size()), 1, 0, 0);
        }
    }
}
