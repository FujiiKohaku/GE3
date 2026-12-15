#pragma once
#include "Engine/math/ValueValidation.h"
#include "Engine/MotionVector/MotionVectorRenderer.h"
#include "../3D/SkinCluster.h"
#include "../Animation/PlayAnimation.h"
#include "Engine/Camera/Camera.h"
#include "Engine/TextureManager/TextureManager.h"
#include "Engine/math/MatrixMath.h"
#include "Engine/math/Object3DStruct.h"
#include "Model.h"
#include "Engine/Raytracing/DxrSceneBounds.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <d3d12.h>
#include <limits>
#include <string>
#include <vector>
#include <wrl.h>
class SkinningObject3dManager;
class Model;
class DxrRenderer;
class SkinningObject3d {
public:
    // ===============================
    // メンバ関数
    // ===============================
    void Initialize(SkinningObject3dManager* skinningObject3DManager);
    void Update();
    void Draw();
    void SubmitRaytracing(DxrRenderer& renderer) const;
    bool IsVisible(const Camera& camera) const;
    void SetFrustumCullingEnabled(bool isEnabled) { shouldUseFrustumCulling_ = isEnabled; }
    void SetRaytracingEnabled(bool isEnabled) { isRaytracingEnabled_ = isEnabled; }
    // Bounds must enclose the current deformed vertices, in model-local space.
    bool SetRaytracingBounds(const DxrSceneBounds& localBounds);
    void QueueMotionVectors();
    void ResetMotionHistory() { motionHistory_.Reset(); }
    void SetCastShadow(bool isEnabled) { shouldCastShadow_ = isEnabled; }
    void SetReceiveShadow(bool isEnabled) { shouldReceiveShadow_ = isEnabled; }
    bool GetCastShadow() const { return shouldCastShadow_; }
    bool GetReceiveShadow() const { return shouldReceiveShadow_; }
    void SetNormalMap(const std::string& filePath, float strength = 0.3f, bool flipY = false);
    void SetNormalMapStrength(float strength);
    void SetMetallicRoughnessMap(const std::string& filePath);
    bool SetAlphaCutoff(float alphaCutoff);
    ~SkinningObject3d();
    // setter
    void SetModel(Model* model) { model_ = model; }

    void SetCamera(Camera* camera) { camera_ = camera; }
    // === setter ===
    void SetScale(const Vector3& scale)
    {
        baseTransform_.scale = scale;
    }

    void SetRotate(const Vector3& rotate)
    {
        baseTransform_.rotate = rotate;
    }

    void SetTranslate(const Vector3& translate)
    {
        baseTransform_.translate = translate;
    }

    // === getter ===
    const Vector3& GetScale() const
    {
        return baseTransform_.scale;
    }

    const Vector3& GetRotate() const
    {
        return baseTransform_.rotate;
    }

    const Vector3& GetTranslate() const
    {
        return baseTransform_.translate;
    }

    // DirectionalLight* GetLight() { return directionalLightData; }
    bool SetRoughness(float value) { if (!materialData_ || !std::isfinite(value) || value < 0 || value > 1.0f) return false; materialData_->roughness = value; return true; }
    bool SetMetallic(float value) { if (!materialData_ || !std::isfinite(value) || value < 0 || value > 1.0f) return false; materialData_->metallic = value; return true; }
    bool SetSpecularStrength(float value) { if (!materialData_ || !std::isfinite(value) || value < 0 || value > 2.0f) return false; materialData_->specularStrength = value; return true; }
    bool SetOpacity(float value) { if (!materialData_ || !std::isfinite(value) || value < 0 || value > 1) return false; materialData_->color.w = value; return true; }
    bool SetUvTransformElement(uint32_t row, uint32_t column, float value) { if (!materialData_ || row >= 4 || column >= 4 || !std::isfinite(value)) return false; materialData_->uvTransform.m[row][column] = value; return true; }
    const Material* GetMaterial() const { return materialData_; }
    bool SetShininess(float value) { if (!materialData_ || !std::isfinite(value) || value < 0.0f) return false; materialData_->shininess = value; return true; }
    bool SetUvTransform(const Matrix4x4& value) { if (!materialData_ || !ValueValidation::IsFinite(value)) return false; materialData_->uvTransform = value; return true; }
    size_t GetSkinVertexCount() const { return skinClusterData_.mappedInfluence.size(); }
    bool SetVertexInfluence(size_t vertex, const SkinCluster::VertexInfluence& influence) {
        if (vertex >= GetSkinVertexCount()) return false;
        float total = 0.0f;
        for (size_t i = 0; i < influence.weights.size(); ++i) {
            if (!std::isfinite(influence.weights[i]) || influence.weights[i] < 0 || influence.weights[i] > 1) return false;
            if (influence.weights[i] > 0 && (influence.jointIndices[i] < 0 ||
                static_cast<size_t>(influence.jointIndices[i]) >= skinClusterData_.inverseBindPoseMatrices.size())) return false;
            total += influence.weights[i];
        }
        if (total > 1.0001f) return false;
        skinClusterData_.mappedInfluence[vertex] = influence;
        ResetMotionHistory();
        return true;
    }
    void SetAnimation(PlayAnimation* animation)
    {
        playAnimation_ = animation;
    }

    PlayAnimation* GetAnimation() const
    {
        return playAnimation_;
    }
    const Node& GetRootNode() const
    {
        assert(model_);
        return model_->GetModelData().rootNode;
    }
    // ----------------
    // Material 操作
    // ----------------
    void SetColor(const Vector4& color)
    {
        if (materialData_) {
            materialData_->color = color;
        }
    }

    void SetEnableLighting(bool enable);
    void SetShadingMode(MaterialShadingMode mode);
    void SetMaterial(const std::string& materialFolderPath);
    void SetPixelShaderPath(const std::string& pixelShaderPath)
    {
        pixelShaderPath_ = pixelShaderPath;
    }
    const std::string& GetPixelShaderPath() const { return pixelShaderPath_; }

    const Matrix4x4& GetWorldMatrix() const
    {
        return worldMatrix_;
    }
    void SetEnableEnvironmentMap(bool enable)
    {
        if (materialData_) {
            materialData_->enableEnvironmentMap = enable;
        }
    }

    void SetEnvironmentMapStrength(float strength)
    {
        if (materialData_) {
            if (std::isfinite(strength) && strength >= 0.0f) { materialData_->environmentCoefficient = strength; }
        }
    }

private:
    bool IsRaytracingEligible() const;
    bool isRaytracingEnabled_ = true;
    bool shouldUseFrustumCulling_ = false;
    DxrSceneBounds raytracingBounds_;
    bool shouldCastShadow_ = false;
    bool shouldReceiveShadow_ = false;
    uint64_t skinnedGeometryRevision_ = 0;
    std::vector<SkinCluster::WellForGPU> previousDxrPalette_;
    MotionVectorHistory motionHistory_;
    Microsoft::WRL::ComPtr<ID3D12Resource> previousSkinnedVertexResource_;
    // ===============================
    // メンバ変数
    // ===============================
    SkinningObject3dManager* skinningObject3dManager_ = nullptr;

    Model* model_ = nullptr;
    // バッファ系
    /*  Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;*/
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource;
    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource;

    /*   D3D12_VERTEX_BUFFER_VIEW vertexBufferView {};*/
    /*   Material* materialData = nullptr;*/
    TransformationMatrix* transformationMatrixData = nullptr;
    //  DirectionalLight* directionalLightData = nullptr;
    Material* materialData_ = nullptr;
    // Transform
    EulerTransform cameraTransform;
    EulerTransform baseTransform_;
    EulerTransform animTransform_;
    // カメラ
    Camera* camera_ = nullptr;
    // モデル
    // ModelData modelData;
    PlayAnimation* animation_ = nullptr;

    // World
    Matrix4x4 worldMatrix_;

    // SkinCluster skinCluster_;
    SkinCluster::SkinClusterData skinClusterData_;
    PlayAnimation* playAnimation_ = nullptr;
    std::string pixelShaderPath_ =
        "resources/Shaders/3D/Object3D/Unlit/Render.PS.hlsl";
    // D3D12_GPU_DESCRIPTOR_HANDLE environmentTextureHandle_ {};

    // コンピュートシェーダー用のバッファとSRV/UAV
    Microsoft::WRL::ComPtr<ID3D12Resource> inputVertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> influenceResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> paletteResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> skinnedVertexResource_;

    D3D12_VERTEX_BUFFER_VIEW skinnedVertexBufferView_ {};

    static constexpr uint32_t kInvalidDescriptorIndex = (std::numeric_limits<uint32_t>::max)();
    uint32_t inputVertexSrvIndex_ = kInvalidDescriptorIndex;
    uint32_t influenceSrvIndex_ = kInvalidDescriptorIndex;
    uint32_t paletteSrvIndex_ = kInvalidDescriptorIndex;
    uint32_t skinnedVertexUavIndex_ = kInvalidDescriptorIndex;
    D3D12_RESOURCE_STATES skinnedVertexState_ = D3D12_RESOURCE_STATE_COMMON;
    struct SkinningInformation {
        uint32_t numVertices;
        uint32_t numJoints;
    };

    Microsoft::WRL::ComPtr<ID3D12Resource> skinningInformationResource_;
    SkinningInformation* skinningInformationData_ = nullptr;
    void CreateSkinningResources();
    void DispatchSkinning();
    std::vector<D3D12_VERTEX_BUFFER_VIEW> skinnedPrimitiveVertexBufferViews_;
    std::string normalMapTextureKey_;
    std::string metallicRoughnessTextureKey_;
};
