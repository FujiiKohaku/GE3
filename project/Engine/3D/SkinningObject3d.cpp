#include <algorithm>
#include "SkinningObject3d.h"
#include "Engine/math/MatrixMath.h"
#include "Model.h"
#include "ModelManager.h"
#include "SkinCluster.h"
#include "SkinningObject3dManager.h"
#include "Object3dManager.h"
#include "Object3dRootParameter.h"
#include "Engine/Raytracing/DxrRenderer.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#pragma region
void SkinningObject3d::Initialize(SkinningObject3dManager* skinningObject3DManager)
{
    assert(model_ && "Call SetModel() before Initialize()");
    assert(playAnimation_ && "Call SetAnimation() before Initialize()");

    uint32_t vertexCount = 0;
    for (const auto& primitive : model_->GetModelData().primitives) {
        vertexCount += static_cast<uint32_t>(primitive.vertices.size());
    }
    // Manager を保持
    skinningObject3dManager_ = skinningObject3DManager;


    camera_ = skinningObject3dManager_->GetDefaultCamera();

    // ================================
    // Transform 定数バッファ
    // ================================
    transformationMatrixResource = skinningObject3dManager_->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));

    transformationMatrixResource->SetName(L"SkinningObject3d::TransformCB");

    transformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));

    transformationMatrixData->WVP = MatrixMath::MakeIdentity4x4();
    transformationMatrixData->World = MatrixMath::MakeIdentity4x4();
    transformationMatrixData->WorldInverseTranspose = MatrixMath::MakeIdentity4x4();

    // ================================
    // Material 定数バッファ
    // ================================
    materialResource = skinningObject3dManager_->GetDxCommon()->CreateBufferResource(sizeof(Material));

    materialResource->SetName(L"SkinningObject3d::MaterialCB");

    materialResource->Map(
        0, nullptr, reinterpret_cast<void**>(&materialData_));

    constexpr float kDefaultShininess = 32.0f;
    constexpr float kDefaultRoughness = 0.55f;
    constexpr float kDefaultSpecularStrength = 0.35f;

    materialData_->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    materialData_->enableLighting = false;
    materialData_->uvTransform = MatrixMath::MakeIdentity4x4();
    materialData_->shininess = kDefaultShininess;
    materialData_->roughness = kDefaultRoughness;
    materialData_->metallic = 0.0f;
    materialData_->specularStrength = kDefaultSpecularStrength;
    materialData_->surfacePadding = 0.0f;
    materialData_->normalMapEnabled = 0;
    materialData_->normalMapStrength = 0.0f;
    materialData_->normalMapFlipY = 0.0f;
    materialData_->normalMapPadding = 0.0f;
    materialData_->raytracingShadingVariant = 0;
    materialData_->metallicRoughnessMapEnabled = 0;
    materialData_->materialPadding = 0;
    materialData_->alphaCutoff = 0.0f;
    materialData_->enableEnvironmentMap = false;
    materialData_->environmentCoefficient = 0.0f;
    // =====================================================
    // SkinningInformation 用CB
    // =====================================================
    skinningInformationResource_ = skinningObject3dManager_->GetDxCommon()->CreateBufferResource(sizeof(SkinningInformation));
    assert(skinningInformationResource_);

    skinningInformationResource_->SetName(L"SkinningObject3d::SkinningInformationCB");

    HRESULT hrMap = skinningInformationResource_->Map(0, nullptr, reinterpret_cast<void**>(&skinningInformationData_));
    assert(SUCCEEDED(hrMap));
    assert(skinningInformationData_);

    skinningInformationData_->numVertices = vertexCount;
    skinningInformationData_->numJoints = static_cast<uint32_t>(playAnimation_->GetSkeleton()->GetJoints().size());
    // ================================
    // Transform 初期値
    // ================================
    baseTransform_ = {
        { 1.0f, 1.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f }
    };

    animTransform_ = {
        { 1.0f, 1.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f }
    };

    constexpr EulerTransform kDefaultCameraTransform {
        { 1.0f, 1.0f, 1.0f },
        { 0.3f, 0.0f, 0.0f },
        { 0.0f, 4.0f, -10.0f }
    };
    cameraTransform = kDefaultCameraTransform;

    skinClusterData_ = SkinCluster::CreateSkinCluster(DirectXCommon::GetInstance()->GetDevice(), *playAnimation_->GetSkeleton(), model_->GetModelData());

    CreateSkinningResources();

   // TextureManager::GetInstance()->LoadTexture("resources/Textures/skybox.dds");
    //environmentTextureHandle_ = TextureManager::GetInstance()->GetSrvHandleGPU("resources/Textures/skybox.dds");
    assert(skinningObject3dManager_);
    assert(skinningObject3dManager_->GetDxCommon());
    assert(camera_);

    assert(model_ && "SkinningObject3d::Initialize: model_ is null. Call SetModel() before Initialize().");
    assert(playAnimation_ && "SkinningObject3d::Initialize: playAnimation_ is null. Call SetAnimation() before Initialize().");
}
#pragma endregion
#pragma region

void SkinningObject3d::Update()
{
    if (transformationMatrixData == nullptr) {
        return;
    }
    if (camera_ == nullptr) {
        return;
    }

    // ================================

    // ================================

    Matrix4x4 baseMatrix = MatrixMath::MakeAffineMatrix(
        baseTransform_.scale,
        baseTransform_.rotate,
        baseTransform_.translate);

    Matrix4x4 animMatrix = MatrixMath::MakeAffineMatrix(
        animTransform_.scale,
        animTransform_.rotate,
        animTransform_.translate);

    worldMatrix_ = MatrixMath::Multiply(animMatrix, baseMatrix);

    Matrix4x4 worldViewProjectionMatrix;

    if (camera_) {
        const Matrix4x4& viewProjectionMatrix = camera_->GetViewProjectionMatrix();
        worldViewProjectionMatrix = MatrixMath::Multiply(worldMatrix_, viewProjectionMatrix);
    } else {
        worldViewProjectionMatrix = worldMatrix_;
    }

    // ================================

    // ================================
    transformationMatrixData->WVP = worldViewProjectionMatrix;



    transformationMatrixData->World = worldMatrix_;


    Matrix4x4 invWorld = MatrixMath::Inverse(worldMatrix_);
    transformationMatrixData->WorldInverseTranspose = MatrixMath::Transpose(invWorld);

    if (playAnimation_) {
        SkinCluster::UpdateSkinCluster(skinClusterData_, *playAnimation_->GetSkeleton());
    }
    // スキニング
    DispatchSkinning();
}
#pragma endregion
#pragma region
void SkinningObject3d::Draw()
{
    if (shouldUseFrustumCulling_ && camera_ && !IsVisible(*camera_)) { return; }
    // Keep the frozen pose while applying the current debug camera.
    if (camera_) {
        transformationMatrixData->WVP = MatrixMath::Multiply(
            worldMatrix_, camera_->GetViewProjectionMatrix());
    }
    ID3D12GraphicsCommandList* commandList = skinningObject3dManager_->GetDxCommon()->GetCommandList();
    auto* dxrRenderer = DxrRenderer::GetActive();
    bool isDxrEligible = dxrRenderer != nullptr && IsRaytracingEligible();
    std::string drawPixelShaderPath = pixelShaderPath_;
    if (isDxrEligible && dxrRenderer->ShouldCaptureReflections()) {
        const std::string kMaterialRoot = "resources/Shaders/3D/Object3D/";
        const std::string kMaterials[] = {"Standard", "Toon"};
        for (const auto& materialName : kMaterials) {
            if (pixelShaderPath_ != kMaterialRoot + materialName + "/Render.PS.hlsl") { continue; }
            std::string captureFolder = "Reflections";
            if (shouldReceiveShadow_ && dxrRenderer->ShouldCaptureDirectionalShadows()) { captureFolder = "ReflectionsWithSun"; }
            if (dxrRenderer->ShouldCaptureLocalShadows()) {
                captureFolder = "LocalShadows";
                if (shouldReceiveShadow_ && dxrRenderer->ShouldCaptureDirectionalShadows()) { captureFolder = "LocalShadowsWithSun"; }
            }
            drawPixelShaderPath = kMaterialRoot + "Raytracing/" + captureFolder + "/" + materialName + "/Render.PS.hlsl";
            break;
        }
    }
    else if (isDxrEligible && shouldReceiveShadow_ && dxrRenderer->ShouldCaptureDirectionalShadows()) {
        const std::string kMaterialRoot = "resources/Shaders/3D/Object3D/";
        const std::string kSupportedMaterials[] = {"Standard", "Toon"};
        for (const std::string& materialName : kSupportedMaterials) {
            if (pixelShaderPath_ == kMaterialRoot + materialName + "/Render.PS.hlsl") {
                drawPixelShaderPath = kMaterialRoot + "Raytracing/" + materialName + "/Render.PS.hlsl";
                break;
            }
        }
    }
    skinningObject3dManager_->BindPipeline(drawPixelShaderPath);
    commandList->SetGraphicsRootConstantBufferView(RootParameterIndex(Object3dRootParameter::RtLocalShadowSettings), Object3dManager::GetInstance()->GetRtLocalShadowConstantsAddress());
    uint32_t shouldReceiveLocalShadow = 0; if (shouldReceiveShadow_) { shouldReceiveLocalShadow = 1; }
    commandList->SetGraphicsRoot32BitConstant(RootParameterIndex(Object3dRootParameter::RtLocalShadowReceiver), shouldReceiveLocalShadow, 0);

    commandList->SetGraphicsRootConstantBufferView(
        RootParameterIndex(Object3dRootParameter::Material),
        materialResource->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(
        RootParameterIndex(Object3dRootParameter::TransformationMatrix),
        transformationMatrixResource->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(
        RootParameterIndex(Object3dRootParameter::Camera), camera_->GetGPUAddress());
    commandList->SetGraphicsRootDescriptorTable(
        RootParameterIndex(Object3dRootParameter::NormalTexture),
        TextureManager::GetInstance()->GetSrvHandleGPU(normalMapTextureKey_));
    commandList->SetGraphicsRootDescriptorTable(RootParameterIndex(Object3dRootParameter::MetallicRoughnessTexture),
        TextureManager::GetInstance()->GetSrvHandleGPU(metallicRoughnessTextureKey_));
    commandList->SetGraphicsRootDescriptorTable(
        RootParameterIndex(Object3dRootParameter::EnvironmentTexture),
        SkinningObject3dManager::GetInstance()->GetEnvironmentTexture());

    uint32_t vertexOffset = 0;

    const ModelData& modelData = model_->GetModelData();

    for (const auto& primitive : modelData.primitives) {

        const MaterialData& material = model_->GetMaterial(primitive.materialIndex);
        D3D12_GPU_DESCRIPTOR_HANDLE textureHandle = TextureManager::GetInstance()->GetSrvHandleGPU(material.textureFilePath);
        commandList->SetGraphicsRootDescriptorTable(
            RootParameterIndex(Object3dRootParameter::Texture), textureHandle);

        D3D12_VERTEX_BUFFER_VIEW vbView = {};
        vbView.BufferLocation = skinnedVertexResource_->GetGPUVirtualAddress() + sizeof(VertexData) * vertexOffset;

        vbView.SizeInBytes = static_cast<UINT>(sizeof(VertexData) * primitive.vertices.size());

        vbView.StrideInBytes = sizeof(VertexData);

        commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        commandList->IASetVertexBuffers(0, 1, &vbView);

        if (!primitive.indices.empty()) {
            commandList->IASetIndexBuffer(&primitive.ibView);
            commandList->DrawIndexedInstanced(static_cast<UINT>(primitive.indices.size()), 1, 0, 0, 0);
        } else {
            commandList->DrawInstanced(static_cast<UINT>(primitive.vertices.size()), 1, 0, 0);
        }

        vertexOffset += static_cast<uint32_t>(primitive.vertices.size());
    }
    QueueMotionVectors();
    if (isDxrEligible && dxrRenderer->ShouldUseDrawSubmission()) { SubmitRaytracing(*dxrRenderer); }
}

bool SkinningObject3d::IsRaytracingEligible() const {
    return isRaytracingEnabled_ && model_ && materialData_ && skinningObject3dManager_
        && (materialData_->color.w >= 1.0f || materialData_->alphaCutoff > 0) && skinnedGeometryRevision_ != 0
        && skinningObject3dManager_->GetBlendMode() == kBlendModeNone;
}
void SkinningObject3d::SubmitRaytracing(DxrRenderer& renderer) const {
    if (!IsRaytracingEligible()) { return; }
    auto bounds = TransformDxrSceneBounds(raytracingBounds_, worldMatrix_);
    DxrMaterialTextures textures;
    textures.normal = TextureManager::GetInstance()->GetSrvHandleGPU(normalMapTextureKey_);
    textures.metallicRoughness = TextureManager::GetInstance()->GetSrvHandleGPU(metallicRoughnessTextureKey_);
    renderer.QueueDeformed(this, *model_, worldMatrix_, *materialData_, skinnedVertexResource_.Get(),
        skinnedGeometryRevision_, shouldCastShadow_, skinnedVertexState_, shouldReceiveShadow_, &bounds, &textures);
}
void SkinningObject3d::SetMetallicRoughnessMap(const std::string& filePath) {
    if (!materialData_) { return; }
    metallicRoughnessTextureKey_.clear(); materialData_->metallicRoughnessMapEnabled = 0;
    if (!filePath.empty()) {
        metallicRoughnessTextureKey_ = TextureManager::GetInstance()->LoadLinearTexture(filePath);
        if (!metallicRoughnessTextureKey_.empty()) { materialData_->metallicRoughnessMapEnabled = 1; }
    }
}
bool SkinningObject3d::SetRaytracingBounds(const DxrSceneBounds& localBounds) {
    if (localBounds.radius == -1) { raytracingBounds_ = {}; return true; }
    if (!IsValidDxrSceneBounds(localBounds)) { return false; }
    raytracingBounds_ = localBounds; return true;
}
bool SkinningObject3d::IsVisible(const Camera& camera) const {
    auto bounds = TransformDxrSceneBounds(raytracingBounds_, worldMatrix_);
    return IsDxrSceneBoundsVisible(bounds, camera.GetUnjitteredViewProjectionMatrix());
}

void SkinningObject3d::QueueMotionVectors()
{
    auto* renderer = MotionVectorRenderer::GetActive();
    if (renderer == nullptr || model_ == nullptr || camera_ == nullptr) { return; }
    if (renderer->IsQueued(motionHistory_)) { return; }
    if (!previousSkinnedVertexResource_) {
        D3D12_HEAP_PROPERTIES heap = {};
        heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        auto description = skinnedVertexResource_->GetDesc();
        description.Flags = D3D12_RESOURCE_FLAG_NONE;
        HRESULT result = DirectXCommon::GetInstance()->GetDevice()->CreateCommittedResource(
            &heap, D3D12_HEAP_FLAG_NONE, &description, D3D12_RESOURCE_STATE_COMMON,
            nullptr, IID_PPV_ARGS(&previousSkinnedVertexResource_));
        if (FAILED(result)) { throw std::runtime_error("Previous skinned vertex buffer creation failed"); }
        previousSkinnedVertexResource_->SetName(L"MotionVector::PreviousSkinnedVertices");
        auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(previousSkinnedVertexResource_.Get(),
            D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
        DirectXCommon::GetInstance()->GetCommandList()->ResourceBarrier(1, &barrier);
        ResetMotionHistory();
    }
    uint32_t vertexOffset = 0;
    for (const auto& primitive : model_->GetModelData().primitives) {
        D3D12_VERTEX_BUFFER_VIEW currentVertices = {};
        currentVertices.BufferLocation = skinnedVertexResource_->GetGPUVirtualAddress() + sizeof(VertexData) * vertexOffset;
        currentVertices.SizeInBytes = static_cast<UINT>(sizeof(VertexData) * primitive.vertices.size());
        currentVertices.StrideInBytes = sizeof(VertexData);
        auto previousVertices = currentVertices;
        previousVertices.BufferLocation = previousSkinnedVertexResource_->GetGPUVirtualAddress() + sizeof(VertexData) * vertexOffset;
        renderer->Queue(currentVertices, previousVertices, primitive.ibView,
            static_cast<uint32_t>(primitive.vertices.size()), static_cast<uint32_t>(primitive.indices.size()),
            worldMatrix_, *camera_, motionHistory_, L"", {}, false,
            materialData_, TextureManager::GetInstance()->GetSrvHandleGPU(model_->GetMaterial(primitive.materialIndex).textureFilePath));
        vertexOffset += static_cast<uint32_t>(primitive.vertices.size());
    }
    renderer->QueueVertexHistoryCopy(skinnedVertexResource_.Get(), previousSkinnedVertexResource_.Get());
    renderer->CommitHistory(motionHistory_, worldMatrix_, *camera_, {});
}

void SkinningObject3d::SetMaterial(const std::string& materialFolderPath)
{
    pixelShaderPath_ = materialFolderPath + "/Render.PS.hlsl";
}

void SkinningObject3d::SetEnableLighting(bool enable)
{
    SetShadingMode(enable ? MaterialShadingMode::Toon : MaterialShadingMode::Unlit);
}

void SkinningObject3d::SetShadingMode(MaterialShadingMode mode)
{
    if (materialData_) {
        materialData_->enableLighting = static_cast<int32_t>(mode);
    }

    switch (mode) {
    case MaterialShadingMode::Standard:
        SetMaterial("resources/Shaders/3D/Object3D/Standard");
        break;
    case MaterialShadingMode::Ice:
        SetMaterial("resources/Shaders/3D/Object3D/Ice");
        break;
    case MaterialShadingMode::ArchivePaper:
        SetMaterial("resources/Shaders/3D/Object3D/ArchivePaper");
        break;
    case MaterialShadingMode::ArchiveLeather:
        SetMaterial("resources/Shaders/3D/Object3D/ArchiveLeather");
        break;
    case MaterialShadingMode::ArchiveBrass:
        SetMaterial("resources/Shaders/3D/Object3D/ArchiveBrass");
        break;
    case MaterialShadingMode::Toon:
        SetMaterial("resources/Shaders/3D/Object3D/Toon");
        break;
    case MaterialShadingMode::Unlit:
    default:
        SetMaterial("resources/Shaders/3D/Object3D/Unlit");
        break;
    }
}
SkinningObject3d::~SkinningObject3d()
{
    if (transformationMatrixResource) {
        transformationMatrixResource->Unmap(0, nullptr);
    }

    if (materialResource) {
        materialResource->Unmap(0, nullptr);
    }

    if (skinningInformationResource_ && skinningInformationData_) {
        skinningInformationResource_->Unmap(0, nullptr);
        skinningInformationData_ = nullptr;
    }

    SrvManager* srvManager = SrvManager::GetInstance();
    if (inputVertexSrvIndex_ != kInvalidDescriptorIndex) {
        srvManager->Free(inputVertexSrvIndex_);
        inputVertexSrvIndex_ = kInvalidDescriptorIndex;
    }
    if (influenceSrvIndex_ != kInvalidDescriptorIndex) {
        srvManager->Free(influenceSrvIndex_);
        influenceSrvIndex_ = kInvalidDescriptorIndex;
    }
    if (paletteSrvIndex_ != kInvalidDescriptorIndex) {
        srvManager->Free(paletteSrvIndex_);
        paletteSrvIndex_ = kInvalidDescriptorIndex;
    }
    if (skinnedVertexUavIndex_ != kInvalidDescriptorIndex) {
        srvManager->Free(skinnedVertexUavIndex_);
        skinnedVertexUavIndex_ = kInvalidDescriptorIndex;
    }
}
void SkinningObject3d::CreateSkinningResources()
{
    previousDxrPalette_.clear();
    skinnedGeometryRevision_ = 0;
    previousSkinnedVertexResource_.Reset();
    ResetMotionHistory();
    assert(skinningObject3dManager_);
    assert(skinningObject3dManager_->GetDxCommon());
    assert(model_);

    ID3D12Device* device = skinningObject3dManager_->GetDxCommon()->GetDevice();
    assert(device);

    uint32_t vertexCount = 0;
    for (const auto& primitive : model_->GetModelData().primitives) {
        vertexCount += static_cast<uint32_t>(primitive.vertices.size());
    }

    assert(vertexCount > 0);

    uint32_t bufferSize = sizeof(VertexData) * vertexCount;

    influenceResource_ = skinClusterData_.influenceResource;
    paletteResource_ = skinClusterData_.paletteResource;

    // =====================================================

    // 全 primitive の頂点めE本にまとめる
    // =====================================================
    inputVertexResource_ = skinningObject3dManager_->GetDxCommon()->CreateBufferResource(bufferSize);
    assert(inputVertexResource_);

    inputVertexResource_->SetName(L"SkinningObject3d::InputVertexResource");

    VertexData* mappedInputVertices = nullptr;
    HRESULT hr = inputVertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&mappedInputVertices));
    assert(SUCCEEDED(hr));
    assert(mappedInputVertices);

    uint32_t copyOffset = 0;

    for (const auto& primitive : model_->GetModelData().primitives) {
        uint32_t primitiveVertexCount = static_cast<uint32_t>(primitive.vertices.size());

        for (uint32_t vertexIndex = 0; vertexIndex < primitiveVertexCount; ++vertexIndex) {
            mappedInputVertices[copyOffset + vertexIndex] = primitive.vertices[vertexIndex];
        }

        copyOffset += primitiveVertexCount;
    }

    assert(copyOffset == vertexCount);

    // =====================================================

    // =====================================================
    D3D12_HEAP_PROPERTIES heapProperties = {};
    heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC resourceDesc = {};
    resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    resourceDesc.Width = bufferSize;
    resourceDesc.Height = 1;
    resourceDesc.DepthOrArraySize = 1;
    resourceDesc.MipLevels = 1;
    resourceDesc.SampleDesc.Count = 1;
    resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    resourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;

    hr = device->CreateCommittedResource(
        &heapProperties,
        D3D12_HEAP_FLAG_NONE,
        &resourceDesc,
        D3D12_RESOURCE_STATE_COMMON,
        nullptr,
        IID_PPV_ARGS(&skinnedVertexResource_));
    assert(SUCCEEDED(hr));
    assert(skinnedVertexResource_);

    skinnedVertexResource_->SetName(L"SkinningObject3d::SkinnedVertexResource");
    skinnedVertexState_ = D3D12_RESOURCE_STATE_COMMON;

    // =====================================================
    // 描画用 VBV
    // =====================================================
    skinnedVertexBufferView_.BufferLocation = skinnedVertexResource_->GetGPUVirtualAddress();
    skinnedVertexBufferView_.SizeInBytes = bufferSize;
    skinnedVertexBufferView_.StrideInBytes = sizeof(VertexData);

    // =====================================================
    // UAV
    // =====================================================
    skinnedVertexUavIndex_ = SrvManager::GetInstance()->Allocate();

    D3D12_UNORDERED_ACCESS_VIEW_DESC uavDesc = {};
    uavDesc.Format = DXGI_FORMAT_UNKNOWN;
    uavDesc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    uavDesc.Buffer.FirstElement = 0;
    uavDesc.Buffer.NumElements = vertexCount;
    uavDesc.Buffer.StructureByteStride = sizeof(VertexData);
    uavDesc.Buffer.CounterOffsetInBytes = 0;
    uavDesc.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_NONE;

    D3D12_CPU_DESCRIPTOR_HANDLE uavHandle = SrvManager::GetInstance()->GetCPUDescriptorHandle(skinnedVertexUavIndex_);

    device->CreateUnorderedAccessView(
        skinnedVertexResource_.Get(),
        nullptr,
        &uavDesc,
        uavHandle);

    // =====================================================
    // input vertex SRV
    // =====================================================
    inputVertexSrvIndex_ = SrvManager::GetInstance()->Allocate();

    D3D12_SHADER_RESOURCE_VIEW_DESC inputSrvDesc = {};
    inputSrvDesc.Format = DXGI_FORMAT_UNKNOWN;
    inputSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    inputSrvDesc.Buffer.FirstElement = 0;
    inputSrvDesc.Buffer.NumElements = vertexCount;
    inputSrvDesc.Buffer.StructureByteStride = sizeof(VertexData);
    inputSrvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
    inputSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

    device->CreateShaderResourceView(
        inputVertexResource_.Get(),
        &inputSrvDesc,
        SrvManager::GetInstance()->GetCPUDescriptorHandle(inputVertexSrvIndex_));

    // =====================================================
    // influence SRV
    // =====================================================
    influenceSrvIndex_ = SrvManager::GetInstance()->Allocate();

    D3D12_SHADER_RESOURCE_VIEW_DESC influenceSrvDesc = {};
    influenceSrvDesc.Format = DXGI_FORMAT_UNKNOWN;
    influenceSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    influenceSrvDesc.Buffer.FirstElement = 0;
    influenceSrvDesc.Buffer.NumElements = vertexCount;
    influenceSrvDesc.Buffer.StructureByteStride = sizeof(SkinCluster::VertexInfluence);
    influenceSrvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
    influenceSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

    device->CreateShaderResourceView(
        influenceResource_.Get(),
        &influenceSrvDesc,
        SrvManager::GetInstance()->GetCPUDescriptorHandle(influenceSrvIndex_));

    // =====================================================
    // palette SRV
    // =====================================================
    paletteSrvIndex_ = SrvManager::GetInstance()->Allocate();

    D3D12_SHADER_RESOURCE_VIEW_DESC paletteSrvDesc = {};
    paletteSrvDesc.Format = DXGI_FORMAT_UNKNOWN;
    paletteSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    paletteSrvDesc.Buffer.FirstElement = 0;
    paletteSrvDesc.Buffer.NumElements = static_cast<UINT>(playAnimation_->GetSkeleton()->GetJoints().size());
    paletteSrvDesc.Buffer.StructureByteStride = sizeof(SkinCluster::WellForGPU);
    paletteSrvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
    paletteSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

    device->CreateShaderResourceView(
        paletteResource_.Get(),
        &paletteSrvDesc,
        SrvManager::GetInstance()->GetCPUDescriptorHandle(paletteSrvIndex_));
}

void SkinningObject3d::DispatchSkinning()
{
    assert(skinningObject3dManager_);
    assert(skinningObject3dManager_->GetDxCommon());
    assert(skinnedVertexResource_);

    ID3D12GraphicsCommandList* commandList = skinningObject3dManager_->GetDxCommon()->GetCommandList();
    assert(commandList);

    uint32_t vertexCount = 0;
    for (const auto& primitive : model_->GetModelData().primitives) {
        vertexCount += static_cast<uint32_t>(primitive.vertices.size());
    }

    // =========================================
    // UAVに遷移
    // =========================================
    D3D12_RESOURCE_BARRIER barrierBefore = {};
    barrierBefore.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrierBefore.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrierBefore.Transition.pResource = skinnedVertexResource_.Get();
    barrierBefore.Transition.StateBefore = skinnedVertexState_;
    barrierBefore.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    barrierBefore.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

    commandList->ResourceBarrier(1, &barrierBefore);
    skinnedVertexState_ = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;

    // =========================================
    // Compute設宁E
    // =========================================
    commandList->SetPipelineState(skinningObject3dManager_->GetComputePipelineState());
    commandList->SetComputeRootSignature(skinningObject3dManager_->GetComputeRootSignature());
    ID3D12DescriptorHeap* descriptorHeaps[] = { SrvManager::GetInstance()->GetDescriptorHeap() };
    commandList->SetDescriptorHeaps(1, descriptorHeaps);
    // =========================================

    // t0 : input vertex
    // t1 : influence
    // t2 : palette
    // u0 : output skinned vertex
    // =========================================

    commandList->SetComputeRootDescriptorTable(0, SrvManager::GetInstance()->GetGPUDescriptorHandle(paletteSrvIndex_));

    commandList->SetComputeRootDescriptorTable(1, SrvManager::GetInstance()->GetGPUDescriptorHandle(inputVertexSrvIndex_));

    commandList->SetComputeRootDescriptorTable(2, SrvManager::GetInstance()->GetGPUDescriptorHandle(influenceSrvIndex_));

    commandList->SetComputeRootDescriptorTable(3, SrvManager::GetInstance()->GetGPUDescriptorHandle(skinnedVertexUavIndex_));

    commandList->SetComputeRootConstantBufferView(4, skinningInformationResource_->GetGPUVirtualAddress());
    // =========================================
    // Dispatch
    // numthreads(1024,1,1) 前提
    // =========================================
    uint32_t threadGroupSizeX = 1024;
    uint32_t dispatchCountX = (vertexCount + threadGroupSizeX - 1) / threadGroupSizeX;

    commandList->Dispatch(dispatchCountX, 1, 1);

    // =========================================
    // UAVバリア
    // =========================================
    D3D12_RESOURCE_BARRIER uavBarrier = {};
    uavBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
    uavBarrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    uavBarrier.UAV.pResource = skinnedVertexResource_.Get();

    commandList->ResourceBarrier(1, &uavBarrier);

    // =========================================
    // Drawで使える状態に戻ぁE
    // =========================================
    D3D12_RESOURCE_BARRIER barrierAfter = {};
    barrierAfter.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrierAfter.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrierAfter.Transition.pResource = skinnedVertexResource_.Get();
    barrierAfter.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    barrierAfter.Transition.StateAfter = D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
    barrierAfter.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

    commandList->ResourceBarrier(1, &barrierAfter);
    skinnedVertexState_ = D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
    // Compare the small joint palette rather than reading GPU vertices back to the CPU.
    const auto& palette = skinClusterData_.mappedPalette;
    bool hasPoseChanged = previousDxrPalette_.size() != palette.size();
    if (!hasPoseChanged && !palette.empty()) {
        hasPoseChanged = std::memcmp(previousDxrPalette_.data(), palette.data(),
            palette.size_bytes()) != 0;
    }
    if (hasPoseChanged) {
        previousDxrPalette_.assign(palette.begin(), palette.end());
        ++skinnedGeometryRevision_;
        if (skinnedGeometryRevision_ == 0) { ++skinnedGeometryRevision_; }
    }
}
#pragma endregion

void SkinningObject3d::SetNormalMap(const std::string& filePath, float strength, bool flipY)
{
    if (materialData_ == nullptr) { return; }
    normalMapTextureKey_.clear();
    materialData_->normalMapEnabled = 0;
    if (!filePath.empty()) {
        normalMapTextureKey_ = TextureManager::GetInstance()->LoadLinearTexture(filePath);
        if (!normalMapTextureKey_.empty()) { materialData_->normalMapEnabled = 1; }
    }
    SetNormalMapStrength(strength);
    materialData_->normalMapFlipY = 0.0f;
    if (flipY) { materialData_->normalMapFlipY = 1.0f; }
}

void SkinningObject3d::SetNormalMapStrength(float strength)
{
    if (materialData_ == nullptr) { return; }
    materialData_->normalMapStrength = std::clamp(strength, 0.0f, 2.0f);
}
bool SkinningObject3d::SetAlphaCutoff(float alphaCutoff) {
    if (!materialData_ || !std::isfinite(alphaCutoff) || alphaCutoff < 0 || alphaCutoff > 1) { return false; }
    materialData_->alphaCutoff = alphaCutoff;
    ResetMotionHistory();
    return true;
}
