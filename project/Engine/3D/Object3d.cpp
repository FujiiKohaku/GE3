#include "Object3d.h"
#include "Engine/Debug/Profiler/StartupTiming.h"
#include <algorithm>
#include "Engine/math/MatrixMath.h"
#include "Model.h"
#include "Engine/Raytracing/DxrRenderer.h"
#include "ModelManager.h"
#include "Object3dManager.h"
#include "Object3dRootParameter.h"
#include "Engine/Time/TimeManager.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "Engine/Shadow/ShadowMapRenderer.h"
#include <cmath>
#include "Engine/Logger/Logger.h"
#pragma region
void Object3d::Initialize(Object3dManager* object3DManager)
{
    // Object3dManagerを保持
    object3dManager_ = object3DManager;
    isWorldUpdatePending_ = true;

    camera_ = object3dManager_->GetDefaultCamera();
    // ================================
    // Transformバッファ初化
    // ================================
    transformationMatrixResource = object3dManager_->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
    transformationMatrixResource->SetName(L"Object3d::TransformCB");
    transformationMatrixResource->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData));
    transformationMatrixData->WVP = MatrixMath::MakeIdentity4x4();
    transformationMatrixData->World = MatrixMath::MakeIdentity4x4();


    materialResource = object3dManager_->GetDxCommon()->CreateBufferResource(sizeof(Material));
    materialResource->SetName(L"Object3d::MaterialCB");

    // マテリアル初期化
    // 書き込み用アドレス取得
    materialResource->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
    *materialData_ = {};


    constexpr float kDefaultShininess = 32.0f;
    constexpr float kDefaultRoughness = 0.55f;
    constexpr float kDefaultSpecularStrength = 0.35f;
    constexpr EulerTransform kDefaultCameraTransform { { 1.0f, 1.0f, 1.0f }, { 0.3f, 0.0f, 0.0f }, { 0.0f, 4.0f, -10.0f } };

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
    materialData_->alphaCutoff = 0.0f;
    materialData_->enableEnvironmentMap = false;
    materialData_->environmentCoefficient = 0.0f;
    // ================================
    // Transform初期値設定
    // ================================
    transform = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    cameraTransform = kDefaultCameraTransform;
   // environmentTextureHandle_ = TextureManager::GetInstance()->GetSrvHandleGPU("resources/Textures/skybox.dds");
}
#pragma endregion
#pragma region

void Object3d::Update()
{
    // ギミックの更新（姿勢が変わったフレームのみ Dirty を立てる）
    if (gimmick_.exists) {
        const float deltaTime = TimeManager::GetInstance()->GetDeltaTime();
        if (deltaTime != 0.0f) {
            if (gimmick_.type == "ROTATION") {
                transform.rotate.x += gimmick_.axis.x * gimmick_.speed * deltaTime;
                transform.rotate.y += gimmick_.axis.y * gimmick_.speed * deltaTime;
                transform.rotate.z += gimmick_.axis.z * gimmick_.speed * deltaTime;
                isWorldUpdatePending_ = true;
            }
            else if (gimmick_.type == "MOVE") {
                gimmickTime_ += gimmick_.speed * deltaTime;
                const float factor = std::sin(gimmickTime_);
                transform.translate.x = baseTranslate_.x + gimmick_.range.x * factor;
                transform.translate.y = baseTranslate_.y + gimmick_.range.y * factor;
                transform.translate.z = baseTranslate_.z + gimmick_.range.z * factor;
                isWorldUpdatePending_ = true;
            }
        }
    }

    // アニメーション中はローカル行列が毎フレーム変化するため Dirty 扱いとする。
    if (animation_ != nullptr && model_ != nullptr) {
        isWorldUpdatePending_ = true;
    }

    // Dirty Flag：姿勢・モデル・アニメーションに変更があったフレームだけワールド行列と逆転置行列・コライダーを再計算する。
    if (isWorldUpdatePending_) {
        UpdateColliders();

        Matrix4x4 localMatrix = MatrixMath::MakeIdentity4x4();
        if (model_) {
            localMatrix = model_->GetModelData().rootNode.localMatrix;
        }
        if (animation_ && model_) {
            localMatrix = animation_->GetLocalMatrix(model_->GetModelData().rootNode.name);
        }

        if (useCustomWorldMatrix_) {
            worldMatrix_ = customWorldMatrix_;
        } else if (useQuaternionRotation_) {
            worldMatrix_ = MatrixMath::Multiply(localMatrix, MatrixMath::MakeAffineMatrix(transform.scale, quaternionRotation_, transform.translate));
        } else {
            worldMatrix_ = MatrixMath::Multiply(localMatrix, MatrixMath::MakeAffineMatrix(transform.scale, transform.rotate, transform.translate));
        }

        if (transformationMatrixData) {
            transformationMatrixData->World = worldMatrix_;
            const Matrix4x4 invWorld = MatrixMath::Inverse(worldMatrix_);
            transformationMatrixData->WorldInverseTranspose = MatrixMath::Transpose(invWorld);
        }

        isWorldUpdatePending_ = false;
        ++worldUpdateRecalculatedCount_;
    } else {
        ++worldUpdateSkippedCount_;
    }

    // WVP はカメラ移動に追従させるため、キャッシュ済みの worldMatrix_ を使って軽量に更新する。
    if (transformationMatrixData) {
        transformationMatrixData->WVP = camera_
            ? MatrixMath::Multiply(worldMatrix_, camera_->GetViewProjectionMatrix())
            : worldMatrix_;
    }
}
#pragma endregion
#pragma region
void Object3d::UpdateColliders()
{
    if (collider_ == nullptr) { return; }
    const Matrix4x4 rotation = MatrixMath::MakeAffineMatrix(
        { 1.0f, 1.0f, 1.0f }, transform.rotate, {});
    if (collider_ != nullptr) {
        const Vector3 offset = rotateColliderOffset_ ?
            MatrixMath::Transform(colliderOffset_, rotation) : colliderOffset_;
        collider_->SetCenter(transform.translate + offset);
        collider_->SetRotation(transform.rotate);
    }
    for (const ColliderAttachment& attachment : additionalColliders_) {
        const Vector3 offset = attachment.rotateOffset ?
            MatrixMath::Transform(attachment.offset, rotation) : attachment.offset;
        attachment.collider->SetCenter(transform.translate + offset);
        attachment.collider->SetRotation(transform.rotate);
    }
}

void Object3d::Draw()
{
    if (shouldUseFrustumCulling_ && camera_ && !IsVisible(*camera_)) { return; }
    if (!object3dManager_->IsTransparentCompositionActive() && !object3dManager_->IsOpaqueFogMaskActive()) {
        if (object3dManager_->QueueTransparent(*this)) return;
        const bool opaqueMaskRegistered = object3dManager_->QueueOpaqueFogMask(*this);
        if (!fogEnabled_ && !opaqueMaskRegistered && !fogWarningReported_) {
            Logger::Warning("Object fog OFF unsupported in this draw path: " + pixelShaderPath_);
            fogWarningReported_ = true;
        }
    }
    if (receiveShadow_) {
        if (pixelShaderPath_ == "resources/Shaders/3D/Object3D/Toon/Render.PS.hlsl") {
            SetMaterial("resources/Shaders/3D/Object3D/ShadowToon");
        } else if (pixelShaderPath_ == "resources/Shaders/3D/Object3D/Standard/Render.PS.hlsl") {
            SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
        }
    }
    // The camera can move while gameplay updates are paused.
    if (camera_) {
        transformationMatrixData->WVP = MatrixMath::Multiply(
            worldMatrix_, camera_->GetViewProjectionMatrix());
    }
    ID3D12GraphicsCommandList* commandList = object3dManager_->GetDxCommon()->GetCommandList();
    auto* dxrRenderer = DxrRenderer::GetActive();
    bool isDxrEligible = !object3dManager_->IsOpaqueFogMaskActive() && dxrRenderer != nullptr && IsRaytracingEligible();
    std::string drawPixelShaderPath = pixelShaderPath_;
    if (object3dManager_->IsTransparentCompositionActive()) {
        drawPixelShaderPath = object3dManager_->GetTransparentShader(pixelShaderPath_);
    }
    if (object3dManager_->IsOpaqueFogMaskActive()) drawPixelShaderPath = "resources/Shaders/3D/Object3D/FogMask/Render.PS.hlsl";
    if (isDxrEligible && dxrRenderer->ShouldCaptureReflections()) {
        const std::string kMaterialRoot = "resources/Shaders/3D/Object3D/";
        const std::string kMaterials[] = {"Standard", "ShadowStandard", "Toon", "ShadowToon"};
        for (const auto& materialName : kMaterials) {
            if (pixelShaderPath_ != kMaterialRoot + materialName + "/Render.PS.hlsl") { continue; }
            std::string captureFolder = "Reflections";
            if (receiveShadow_ && dxrRenderer->ShouldCaptureDirectionalShadows()) { captureFolder = "ReflectionsWithSun"; }
            if (dxrRenderer->ShouldCaptureLocalShadows()) {
                captureFolder = "LocalShadows";
                if (receiveShadow_ && dxrRenderer->ShouldCaptureDirectionalShadows()) { captureFolder = "LocalShadowsWithSun"; }
            }
            drawPixelShaderPath = kMaterialRoot + "Raytracing/" + captureFolder + "/" + materialName + "/Render.PS.hlsl";
            break;
        }
    }
    else if (isDxrEligible && receiveShadow_ && dxrRenderer->ShouldCaptureDirectionalShadows()) {
        const std::string kMaterialRoot = "resources/Shaders/3D/Object3D/";
        const std::string kSupportedMaterials[] = {"Standard", "ShadowStandard", "Toon", "ShadowToon"};
        for (const std::string& materialName : kSupportedMaterials) {
            if (pixelShaderPath_ == kMaterialRoot + materialName + "/Render.PS.hlsl") {
                drawPixelShaderPath = kMaterialRoot + "Raytracing/" + materialName + "/Render.PS.hlsl";
                break;
            }
        }
    }
    object3dManager_->BindPipeline(
        drawPixelShaderPath, transparent_, transparentDepthWrite_, vertexShaderPath_);
    commandList->SetGraphicsRoot32BitConstants(
        Object3dManager::kVertexShaderParametersRootIndex, 4, &vertexShaderParameters_, 0);
    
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
        Object3dManager::GetInstance()->GetEnvironmentTexture());

    object3dManager_->BindShadowResources(receiveShadow_);
    if (object3dManager_->IsTransparentCompositionActive() || object3dManager_->IsOpaqueFogMaskActive()) object3dManager_->BindObjectFog(fogEnabled_);
    commandList->SetGraphicsRootConstantBufferView(RootParameterIndex(Object3dRootParameter::RtLocalShadowSettings), object3dManager_->GetRtLocalShadowConstantsAddress());
    uint32_t shouldReceiveLocalShadow = 0; if (receiveShadow_) { shouldReceiveLocalShadow = 1; }
    commandList->SetGraphicsRoot32BitConstant(RootParameterIndex(Object3dRootParameter::RtLocalShadowReceiver), shouldReceiveLocalShadow, 0);
    if (model_) {
        model_->Draw();
    }
    if (!object3dManager_->IsTransparentCompositionActive() && !object3dManager_->IsOpaqueFogMaskActive()) QueueMotionVectors();
    if (isDxrEligible && dxrRenderer->ShouldUseDrawSubmission()) { SubmitRaytracing(*dxrRenderer); }
}

bool Object3d::IsRaytracingEligible() const {
    return isRaytracingEnabled_ && model_ && !transparent_ && materialData_
        && (materialData_->color.w >= 1.0f || materialData_->alphaCutoff > 0)
        && vertexShaderPath_ == "resources/Shaders/3D/Object3D/Object3d.VS.hlsl";
}
void Object3d::SubmitRaytracing(DxrRenderer& renderer) const {
    if (!IsRaytracingEligible()) { return; }
    Material material = *materialData_;
    if (pixelShaderPath_ == "resources/Shaders/3D/Object3D/ShadowToon/Render.PS.hlsl"
        || (receiveShadow_ && material.enableLighting == static_cast<int32_t>(MaterialShadingMode::Toon))) {
        material.raytracingShadingVariant = 1;
    }
    DxrMaterialTextures textures;
    textures.normal = TextureManager::GetInstance()->GetSrvHandleGPU(normalMapTextureKey_);
    textures.metallicRoughness = TextureManager::GetInstance()->GetSrvHandleGPU(metallicRoughnessTextureKey_);
    renderer.Queue(this, *model_, worldMatrix_, material, castShadow_, receiveShadow_, &textures);
}
void Object3d::SetMetallicRoughnessMap(const std::string& filePath) {
    if (!materialData_) { return; }
    metallicRoughnessTextureKey_.clear(); materialData_->metallicRoughnessMapEnabled = 0;
    if (!filePath.empty()) {
        metallicRoughnessTextureKey_ = TextureManager::GetInstance()->LoadLinearTexture(filePath);
        if (!metallicRoughnessTextureKey_.empty()) { materialData_->metallicRoughnessMapEnabled = 1; }
    }
}
bool Object3d::IsVisible(const Camera& camera) const {
    if (!model_ || vertexShaderPath_ != "resources/Shaders/3D/Object3D/Object3d.VS.hlsl") { return true; }
    auto bounds = TransformDxrSceneBounds({model_->GetBoundsCenter(), model_->GetBoundsRadius()}, worldMatrix_);
    return IsDxrSceneBoundsVisible(bounds, camera.GetUnjitteredViewProjectionMatrix());
}

void Object3d::QueueMotionVectors()
{
    auto* renderer = MotionVectorRenderer::GetActive();
    if (renderer == nullptr || model_ == nullptr || camera_ == nullptr || transparent_) { return; }
    if (renderer->IsQueued(motionHistory_)) { return; }
    // Custom deformation requires an explicitly supplied matching motion shader.
    if (vertexShaderPath_ != "resources/Shaders/3D/Object3D/Object3d.VS.hlsl" && motionVectorShaderPath_.empty()) { return; }
    for (const auto& primitive : model_->GetModelData().primitives) {
        if (primitive.mode != PrimitiveMode::Triangles) { continue; }
        renderer->Queue(primitive.vbView, primitive.vbView, primitive.ibView,
            static_cast<uint32_t>(primitive.vertices.size()), static_cast<uint32_t>(primitive.indices.size()),
            worldMatrix_, *camera_, motionHistory_, motionVectorShaderPath_, vertexShaderParameters_, shadowMaterial_.isDoubleSided,
            materialData_, TextureManager::GetInstance()->GetSrvHandleGPU(model_->GetMaterial(primitive.materialIndex).textureFilePath));
    }
    renderer->CommitHistory(motionHistory_, worldMatrix_, *camera_, vertexShaderParameters_);
}

void Object3d::SetMaterial(const std::string& materialFolderPath)
{
    constexpr float kFloorMaterialRoughness = 0.90f;
    constexpr float kFloorMaterialSpecular = 0.10f;
    constexpr float kIceMaterialRoughness = 0.25f;
    constexpr float kIceMaterialSpecular = 0.85f;
    constexpr float kBrassMaterialRoughness = 0.32f;
    constexpr float kBrassMaterialMetallic = 0.80f;
    constexpr float kBrassMaterialSpecular = 0.90f;

    pixelShaderPath_ = materialFolderPath + "/Render.PS.hlsl";
    if (materialFolderPath.find("Floor") != std::string::npos || materialFolderPath.find("Ground") != std::string::npos) {
        SetSurfaceProperties(kFloorMaterialRoughness, 0.0f, kFloorMaterialSpecular);
    } else if (materialFolderPath.find("Ice") != std::string::npos) {
        SetSurfaceProperties(kIceMaterialRoughness, 0.0f, kIceMaterialSpecular);

    } else if (materialFolderPath.find("Brass") != std::string::npos) {
        SetSurfaceProperties(kBrassMaterialRoughness, kBrassMaterialMetallic, kBrassMaterialSpecular);
    }
}

void Object3d::SetEnableLighting(bool enable)
{
    SetShadingMode(enable ? MaterialShadingMode::Toon : MaterialShadingMode::Unlit);
}

void Object3d::SetShadingMode(MaterialShadingMode mode)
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
#pragma endregion
#pragma region
// ===============================================
// OBJファイルの読み込み
// ===============================================
ModelData Object3d::LoadModeFile(const std::string& directoryPath,
    const std::string filename)
{
    StartupTimingScope startupScope("Resource.ModelParse");
    ModelData modelData;

    Assimp::Importer importer;
    std::string filePath = directoryPath + "/" + filename;
    std::filesystem::path modelFilePath(filePath);
    std::filesystem::path modelDirectory = modelFilePath.parent_path(); // Model Path

    std::filesystem::path p(filePath);
    if (!std::filesystem::exists(p)) {
        OutputDebugStringA("FILE NOT FOUND: ");
        OutputDebugStringA(filePath.c_str());
        OutputDebugStringA("\n");
        assert(false);
    }
    char cwd[MAX_PATH];
    GetCurrentDirectoryA(MAX_PATH, cwd);
    OutputDebugStringA("CWD: ");
    OutputDebugStringA(cwd);
    OutputDebugStringA("\n");

    const aiScene* scene = nullptr;
    {
        StartupTimingScope assimpScope("Model.AssimpReadFile");
        scene = importer.ReadFile(
            filePath.c_str(),
            aiProcess_Triangulate | aiProcess_GenSmoothNormals |
                aiProcess_FlipWindingOrder | aiProcess_FlipUVs);
    }

    assert(scene);
    assert(scene->HasMeshes());

    // -------------------------
    // Mesh -> MeshPrimitive
    // -------------------------
    uint32_t globalVertexOffset = 0;
    for (uint32_t meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex) {
        aiMesh* mesh = scene->mMeshes[meshIndex];

        MeshPrimitive primitive;
        primitive.materialIndex = mesh->mMaterialIndex;
        primitive.mode = PrimitiveMode::Triangles; // 今E固定でOK

        // ---- vertices ----
        for (uint32_t v = 0; v < mesh->mNumVertices; ++v) {
            VertexData vertex {};

            aiVector3D pos = mesh->mVertices[v];
            aiVector3D nrm(0, 1, 0);
            if (mesh->HasNormals()) {
                nrm = mesh->mNormals[v];
            }

            aiVector3D uv = mesh->HasTextureCoords(0)
                ? mesh->mTextureCoords[0][v]
                : aiVector3D(0, 0, 0);

            // 右扁EↁE左手！E反転EE
            vertex.position = { -pos.x, pos.y, pos.z, 1.0f };
            vertex.normal = { -nrm.x, nrm.y, nrm.z };
            vertex.texcoord = { uv.x, uv.y };

            primitive.vertices.push_back(vertex);
        }

        // ---- indices ----
        if (mesh->HasFaces()) {
            for (uint32_t f = 0; f < mesh->mNumFaces; ++f) {
                aiFace& face = mesh->mFaces[f];
                // Triangulate してるEで 3 のはぁE
                for (uint32_t i = 0; i < face.mNumIndices; ++i) {
                    primitive.indices.push_back(face.mIndices[i]);
                }
            }
        }
        // indices が空なめEdrawArrays 扱ぁEOK

        for (uint32_t boneIndex = 0; boneIndex < mesh->mNumBones; ++boneIndex) {
            aiBone* bone = mesh->mBones[boneIndex];

            std::string jointName = bone->mName.C_Str();
            JointWeightData& jointWeightData = modelData.skinClusterData[jointName];

            aiMatrix4x4 bindPoseMatrixAssimp = bone->mOffsetMatrix.Inverse();
            aiVector3D scale, translate;
            aiQuaternion rotate;
            bindPoseMatrixAssimp.Decompose(scale, rotate, translate);

            Matrix4x4 bindPoseMatrix = MatrixMath::MakeAffineMatrix(
                { scale.x, scale.y, scale.z },
                { rotate.x, -rotate.y, -rotate.z, rotate.w },
                { -translate.x, translate.y, translate.z });

            jointWeightData.inverseBindPoseMatrix = MatrixMath::Inverse(bindPoseMatrix);

            for (uint32_t weightIndex = 0;
                weightIndex < bone->mNumWeights;
                ++weightIndex) {

                jointWeightData.vertexWeights.push_back({ bone->mWeights[weightIndex].mWeight,
                    globalVertexOffset + bone->mWeights[weightIndex].mVertexId });
            }
        }

        globalVertexOffset += mesh->mNumVertices;
        modelData.primitives.push_back(primitive);
    }
    modelData.materials.resize(scene->mNumMaterials);
    if (modelData.materials.empty()) {
        modelData.materials.push_back(MaterialData {});
    }

    for (uint32_t materialIndex = 0; materialIndex < scene->mNumMaterials; ++materialIndex) {
        aiMaterial* material = scene->mMaterials[materialIndex];
        MaterialData& materialData = modelData.materials[materialIndex];
        materialData.textureFilePath = "resources/Textures/BaseColor_Cube.png";

        aiTextureType textureType = aiTextureType_BASE_COLOR;
        if (material->GetTextureCount(textureType) == 0) {
            textureType = aiTextureType_DIFFUSE;
        }

        if (material->GetTextureCount(textureType) > 0) {
            aiString textureFilePath;
            material->GetTexture(textureType, 0, &textureFilePath);

            std::string tex = textureFilePath.C_Str();
            const aiTexture* embeddedTexture = scene->GetEmbeddedTexture(textureFilePath.C_Str());
            if (embeddedTexture != nullptr) {
                std::string embeddedTextureKey = "embedded://";
                embeddedTextureKey += modelFilePath.lexically_normal().generic_string();
                embeddedTextureKey += "/";
                embeddedTextureKey += tex;

                if (embeddedTexture->mHeight == 0) {
                    TextureManager::GetInstance()->LoadTextureFromMemory(
                        embeddedTextureKey,
                        reinterpret_cast<const uint8_t*>(embeddedTexture->pcData),
                        embeddedTexture->mWidth);
                } else {
                    TextureManager::GetInstance()->LoadTextureFromBGRA(
                        embeddedTextureKey,
                        reinterpret_cast<const uint8_t*>(embeddedTexture->pcData),
                        embeddedTexture->mWidth,
                        embeddedTexture->mHeight);
                }
                materialData.textureFilePath = embeddedTextureKey;
            }


            else if (!tex.empty()) {

                std::filesystem::path fullPath = modelDirectory / tex; // Model Path

                if (std::filesystem::exists(fullPath)) {
                    materialData.textureFilePath = fullPath.lexically_normal().string();
                }
            }
        }
    }


    // -------------------------

    // -------------------------
    modelData.rootNode = ReadNode(scene->mRootNode);

    return modelData;
}
#pragma endregion

void Object3d::SetModel(const std::string& filePath)
{
    constexpr float kDefaultModelRoughness = 0.58f;
    constexpr float kDefaultModelSpecular = 0.32f;
    constexpr float kIceModelRoughness = 0.22f;
    constexpr float kIceModelSpecular = 0.85f;
    constexpr float kCharacterModelRoughness = 0.30f;
    constexpr float kCharacterModelMetallic = 0.72f;
    constexpr float kCharacterModelSpecular = 0.90f;
    constexpr float kTerrainModelRoughness = 0.88f;
    constexpr float kTerrainModelSpecular = 0.12f;

    ResetMotionHistory();

    model_ = ModelManager::GetInstance()->FindModel(filePath);
    isWorldUpdatePending_ = true;
    modelFilePath_ = filePath;
    SetSurfaceProperties(kDefaultModelRoughness, 0.0f, kDefaultModelSpecular);
    if (filePath.find("Ice") != std::string::npos || filePath.find("ice") != std::string::npos) {
        SetSurfaceProperties(kIceModelRoughness, 0.0f, kIceModelSpecular);
    } else if (filePath.find("Player") != std::string::npos || filePath.find("Enemy") != std::string::npos || filePath.find("Boss") != std::string::npos) {
        SetSurfaceProperties(kCharacterModelRoughness, kCharacterModelMetallic, kCharacterModelSpecular);
    } else if (filePath.find("ground") != std::string::npos || filePath.find("floor") != std::string::npos || filePath.find("island") != std::string::npos) {
        SetSurfaceProperties(kTerrainModelRoughness, 0.0f, kTerrainModelSpecular);
    }
}
Node Object3d::ReadNode(aiNode* node)
{
    Node result;

    aiVector3D scale, translate;
    aiQuaternion rotate;

    node->mTransformation.Decompose(scale, rotate, translate);


    result.transform.scale = { scale.x, scale.y, scale.z };


    result.transform.rotate = {
        rotate.x,
        -rotate.y,
        -rotate.z,
        rotate.w
    };

    // 平行移動：X反転
    result.transform.translate = {
        -translate.x,
        translate.y,
        translate.z
    };


    result.localMatrix = MatrixMath::MakeAffineMatrix(
        result.transform.scale,
        result.transform.rotate,
        result.transform.translate);

    result.name = node->mName.C_Str();

    result.children.resize(node->mNumChildren);
    for (uint32_t i = 0; i < node->mNumChildren; ++i) {
        result.children[i] = ReadNode(node->mChildren[i]);
    }

    return result;
}
const Node& Object3d::GetRootNode() const
{
    assert(model_);
    return model_->GetModelData().rootNode;
}

void Object3d::SetAnimation(PlayAnimation* anim)
{
    animation_ = anim;
    isWorldUpdatePending_ = true;
}

Object3d::~Object3d()
{
    if (object3dManager_) object3dManager_->CancelTransparentDraw(this);
    if (transformationMatrixResource) {
        transformationMatrixResource->Unmap(0, nullptr);
    }

    if (materialResource) {
        materialResource->Unmap(0, nullptr);
    }
}

void Object3d::DrawShadow(ShadowMapRenderer& renderer, bool opaqueTransparentShadow)
{
    if (!castShadow_ || (transparent_ && !opaqueTransparentShadow) || model_ == nullptr) { return; }
    Vector3 center = MatrixMath::Transform(model_->GetBoundsCenter(), worldMatrix_);
    float squaredScale = 0.0f;
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            squaredScale += worldMatrix_.m[row][column] * worldMatrix_.m[row][column];
        }
    }
    float localRadius = model_->GetBoundsRadius();
    localRadius += shadowMaterial_.boundsPadding;
    float radius = localRadius * std::sqrt(squaredScale);
    if (!renderer.Intersects(center, radius)) { return; }
    renderer.BindObject(worldMatrix_, shadowMaterial_, vertexShaderParameters_);
    if (materialData_ && materialData_->alphaCutoff > 0) {
        // Custom depth deformation must supply a matching UV output before supporting masks.
        if (!shadowMaterial_.vertexShaderPath.empty()) { return; }
        renderer.BindAlphaMaterial(materialResource->GetGPUVirtualAddress(), shadowMaterial_.isDoubleSided);
        model_->DrawDepth(ShadowMapRenderer::kAlphaTextureRootIndex);
    } else { model_->DrawDepth(); }
}

void Object3d::SetSurfaceProperties(float roughness, float metallic, float specularStrength)
{
    constexpr float kMinSurfaceRoughness = 0.08f;
    if (materialData_ == nullptr) { return; }
    materialData_->roughness = std::clamp(roughness, kMinSurfaceRoughness, 1.0f);
    materialData_->metallic = std::clamp(metallic, 0.0f, 1.0f);
    materialData_->specularStrength = std::clamp(specularStrength, 0.0f, 2.0f);
}

void Object3d::SetShadowBoundsPadding(float boundsPadding)
{
    if (std::isfinite(boundsPadding) && boundsPadding >= 0.0f) {
        shadowMaterial_.boundsPadding = boundsPadding;
    }
}
bool Object3d::SetShadowMaterial(const ShadowMaterialSettings& settings)
{
    if (!std::isfinite(settings.boundsPadding) || settings.boundsPadding < 0.0f) { return false; }
    shadowMaterial_ = settings;
    return true;
}
float Object3d::GetModelBoundsRadius() const
{
    if (model_ == nullptr) { return 0.0f; }
    return model_->GetBoundsRadius();
}

bool Object3d::IsModelBeyondPlane(const Vector3& point, const Vector3& normal) const
{
    if (model_ == nullptr) { return false; }
    const Vector3 center = MatrixMath::Transform(model_->GetBoundsCenter(), worldMatrix_);
    const Vector3 localNormal {
        Dot(normal, { worldMatrix_.m[0][0], worldMatrix_.m[0][1], worldMatrix_.m[0][2] }),
        Dot(normal, { worldMatrix_.m[1][0], worldMatrix_.m[1][1], worldMatrix_.m[1][2] }),
        Dot(normal, { worldMatrix_.m[2][0], worldMatrix_.m[2][1], worldMatrix_.m[2][2] })
    };
    const float radiusAlongNormal = model_->GetBoundsRadius() * Vector3Length(localNormal);
    return Dot(center - point, normal) >= radiusAlongNormal;
}

void Object3d::SetNormalMap(const std::string& filePath, float strength, bool flipY)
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

void Object3d::SetNormalMapStrength(float strength)
{
    if (materialData_ == nullptr) { return; }
    materialData_->normalMapStrength = std::clamp(strength, 0.0f, 2.0f);
}
bool Object3d::SetAlphaCutoff(float alphaCutoff) {
    if (!materialData_ || !std::isfinite(alphaCutoff) || alphaCutoff < 0 || alphaCutoff > 1) { return false; }
    materialData_->alphaCutoff = alphaCutoff;
    ResetMotionHistory();
    return true;
}
