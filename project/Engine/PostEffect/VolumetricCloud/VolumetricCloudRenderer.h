#pragma once
#include "CloudNoiseGenerator.h"
#include "VolumetricCloudSettings.h"
#include "Engine/Math/MathStruct.h"

class Camera;

class VolumetricCloudRenderer {
public:
    void Initialize(DirectXCommon& graphics);
    void ResizeSceneTargets();
    void Generate(const Camera& camera, float seaLevel, const VolumetricCloudSettings& settings,
        const Vector4& entryPlane, D3D12_GPU_DESCRIPTOR_HANDLE depth);
    void Composite(D3D12_GPU_DESCRIPTOR_HANDLE sceneColor);

private:
    struct FrameInputs {
        Matrix4x4 inverseViewProjection;
        Vector4 cameraAndDistance;
        Vector4 layerAndDensity;
        Vector4 sunAndIntensity;
        Vector4 sunColor;
        Vector4 shapeControls;
        Vector4 samplingControls;
        Vector4 entryPlane;
    };
    void Draw(ID3D12PipelineState* pipeline, D3D12_GPU_DESCRIPTOR_HANDLE source);
    Microsoft::WRL::ComPtr<ID3D12PipelineState> CreatePipeline(const wchar_t* path);

    DirectXCommon* graphics_ = nullptr;
    CloudNoiseGenerator noise_;
    FrameInputs frame_ {};
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> raymarchPipeline_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> compositePipeline_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> targetHeap_;
    Microsoft::WRL::ComPtr<ID3D12Resource> target_;
    uint32_t targetIndex_ = 0;
    D3D12_GPU_DESCRIPTOR_HANDLE depth_ {};
    D3D12_GPU_DESCRIPTOR_HANDLE noiseSrv_ {};
};
