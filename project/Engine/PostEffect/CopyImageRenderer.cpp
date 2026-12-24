#include <cstring>
#include "CopyImageRenderer.h"
#include "Engine/DirectXCommon/DirectXCommon.h"
#include "Engine/TextureManager/TextureManager.h"
#include <cassert>
#include <stdexcept>

namespace {
constexpr Vector4 kDefaultSsaoSettings { 0.25f, 6.0f, 0.08f, 1.0f };
constexpr float kDefaultToneExposure = 1.05f;
constexpr float kDefaultToneContrast = 1.02f;
constexpr float kDefaultToneSaturation = 1.03f;
constexpr float kDefaultFxaaSubpixel = 0.65f;
constexpr float kDefaultFxaaEdgeThreshold = 0.125f;
constexpr float kDefaultFxaaEdgeThresholdMin = 0.0312f;
constexpr float kDefaultOutlineScale = 1000.0f;
constexpr float kDefaultOutlineNearClip = 0.1f;
constexpr float kDefaultOutlineFarClip = 1000.0f;
constexpr float kDefaultOutlineThreshold = 0.012f;
constexpr float kDefaultOutlineSoftness = 0.016f;
constexpr float kDefaultOutlineNormalThreshold = 0.08f;
constexpr float kDefaultOutlineNormalSoftness = 0.14f;
constexpr float kDefaultOutlineNormalStrength = 0.60f;
constexpr int kDefaultRadialBlurSampleCount = 32;
constexpr float kDefaultRadialBlurWidth = 0.08f;
constexpr float kDefaultDissolveEdgeWidth = 0.05f;
constexpr float kDefaultPixelSize = 8.0f;
constexpr float kDefaultColorBrightness = 0.03f;
constexpr float kDefaultColorContrast = 1.15f;
constexpr float kDefaultColorSaturation = 1.25f;
constexpr float kDefaultFocusDepth = 0.99f;
constexpr float kDefaultFocusRange = 0.01f;
constexpr float kDefaultDepthOfFieldRadius = 8.0f;
constexpr float kDefaultMotionBlurStrength = 0.025f;
constexpr Vector2 kDefaultMotionBlurDirection { 1.0f, 0.2f };
constexpr int kDefaultMotionBlurSampleCount = 12;
constexpr float kDefaultChromaticAberrationStrength = 0.008f;
constexpr float kDefaultLensDistortionStrength = 0.2f;
constexpr float kDefaultFilmGrainStrength = 0.08f;
constexpr float kDefaultCameraShakeStrength = 0.008f;
constexpr float kDefaultBokehRadius = 10.0f;
constexpr int kDefaultBokehSides = 6;
constexpr float kDefaultFisheyeStrength = 1.2f;
constexpr float kDefaultLightThreshold = 0.65f;
constexpr float kDefaultLightRadius = 0.2f;
constexpr float kDefaultBlackHoleRadius = 0.16f;

constexpr int kMaxRadialBlurSampleCount = 128;
constexpr int kMaxMotionBlurSampleCount = 64;
constexpr int kMinBokehSides = 3;
constexpr int kMaxBokehSides = 32;
constexpr int kMaxPaintPatternType = 3;
}

void CopyImageRenderer::Initialize(DirectXCommon* dxCommon)
{
    dxCommon_ = dxCommon;
    CreateRootSignature();
    CreatePostEffectParameterResource();

#if 0
    maskTextureHandle_ = TextureManager::GetInstance()->GetSrvHandleGPU("resources/Textures/noise0.png");

    pipelineStates_[PostEffectType::Copy] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Fullscreen.PS.hlsl");

    pipelineStates_[PostEffectType::GrayScale] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/GrayScale.PS.hlsl");

    pipelineStates_[PostEffectType::Vignette] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Vignette.PS.hlsl");

#if 0
    pipelineStates_[PostEffectType::DepthOfField] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/DepthOfField.PS.hlsl");
    pipelineStates_[PostEffectType::MotionBlur] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/MotionBlur.PS.hlsl");
    pipelineStates_[PostEffectType::ChromaticAberration] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/ChromaticAberration.PS.hlsl");
    pipelineStates_[PostEffectType::LensDistortion] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/LensDistortion.PS.hlsl");
    pipelineStates_[PostEffectType::FilmGrain] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/FilmGrain.PS.hlsl");
    pipelineStates_[PostEffectType::LensDirt] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/LensDirt.PS.hlsl");
    pipelineStates_[PostEffectType::CameraShake] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/CameraShake.PS.hlsl");
    pipelineStates_[PostEffectType::BokehShape] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/BokehShape.PS.hlsl");
    pipelineStates_[PostEffectType::Fisheye] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Fisheye.PS.hlsl");

    pipelineStates_[PostEffectType::Pixelate] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Pixelate.PS.hlsl");

    pipelineStates_[PostEffectType::ColorAdjust] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/ColorAdjust.PS.hlsl");

    pipelineStates_[PostEffectType::smoothing] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/BoxFilter.PS.hlsl");

    pipelineStates_[PostEffectType::GaussianFilter] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/GaussianFilter.PS.hlsl");
    pipelineStates_[PostEffectType::LuminanceBasedOutline] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/LuminanceBasedOutline.PS.hlsl");
    pipelineStates_[PostEffectType::Bloom] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Fullscreen.PS.hlsl");
    pipelineStates_[PostEffectType::LensFlare] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/LensFlare.PS.hlsl");
    pipelineStates_[PostEffectType::Glare] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Glare.PS.hlsl");
    pipelineStates_[PostEffectType::LightShafts] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/LightShafts.PS.hlsl");
    pipelineStates_[PostEffectType::VolumetricLight] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/VolumetricLight.PS.hlsl");
    pipelineStates_[PostEffectType::AnamorphicFlare] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/AnamorphicFlare.PS.hlsl");
    pipelineStates_[PostEffectType::Halo] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Halo.PS.hlsl");
    pipelineStates_[PostEffectType::LightStreak] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/LightStreak.PS.hlsl");
    pipelineStates_[PostEffectType::NeonGlow] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/NeonGlow.PS.hlsl");
    pipelineStates_[PostEffectType::GhostImage] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/GhostImage.PS.hlsl");

    pipelineStates_[PostEffectType::DepthOutline] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/DepthBasedOutline.PS.hlsl");
    pipelineStates_[PostEffectType::Outline] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/DepthBasedOutline.PS.hlsl");

    pipelineStates_[PostEffectType::RadialBlur] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/RadialBlur.PS.hlsl");
    pipelineStates_[PostEffectType::FocusLine] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/FocusLine.PS.hlsl");

    pipelineStates_[PostEffectType::Dissolve] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Dissolve.PS.hlsl");

    pipelineStates_[PostEffectType::Random] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Random.PS.hlsl");
    pipelineStates_[PostEffectType::Paint] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Paint.PS.hlsl");
    pipelineStates_[PostEffectType::GlassCrack] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/GlassCrack.PS.hlsl");
    pipelineStates_[PostEffectType::Shockwave] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/Shockwave.PS.hlsl");
    pipelineStates_[PostEffectType::HeatHaze] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/HeatHaze.PS.hlsl");
    pipelineStates_[PostEffectType::SonicBoom] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/SonicBoom.PS.hlsl");
    pipelineStates_[PostEffectType::BoostSparks] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/BoostSparks.PS.hlsl");
    pipelineStates_[PostEffectType::RainDrops] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/RainDrops.PS.hlsl");
    pipelineStates_[PostEffectType::CyberScanline] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/CyberScanline.PS.hlsl");
    pipelineStates_[PostEffectType::HexShield] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/HexShield.PS.hlsl");
    pipelineStates_[PostEffectType::ChromaticAberration] = CreateGraphicsPipeline(L"resources/Shaders/PostEffect/ChromaticAberration.PS.hlsl");
#endif
#endif

    TextureManager::GetInstance()->LoadTexture("resources/Textures/noise0.png");
    maskTextureHandle_ =
        TextureManager::GetInstance()->GetSrvHandleGPU("resources/Textures/noise0.png");
    GetOrCreateGraphicsPipeline(PostEffectType::Copy, outputFormat_);
}

void CopyImageRenderer::CreateRootSignature()
{
    ID3D12Device* device = DirectXCommon::GetInstance()->GetDevice();

    D3D12_DESCRIPTOR_RANGE descriptorRange[6] = {};

    descriptorRange[0].BaseShaderRegister = 0;
    descriptorRange[0].NumDescriptors = 1;
    descriptorRange[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    descriptorRange[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    descriptorRange[1].BaseShaderRegister = 1;
    descriptorRange[1].NumDescriptors = 1;
    descriptorRange[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    descriptorRange[1].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    descriptorRange[2].BaseShaderRegister = 2;
    descriptorRange[2].NumDescriptors = 1;
    descriptorRange[2].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    descriptorRange[2].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_ROOT_PARAMETER rootParameter[8] = {};

    rootParameter[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameter[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameter[0].DescriptorTable.pDescriptorRanges = &descriptorRange[0];
    rootParameter[0].DescriptorTable.NumDescriptorRanges = 1;

    rootParameter[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameter[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameter[1].DescriptorTable.pDescriptorRanges = &descriptorRange[1];
    rootParameter[1].DescriptorTable.NumDescriptorRanges = 1;

    rootParameter[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameter[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameter[2].DescriptorTable.pDescriptorRanges = &descriptorRange[2];
    rootParameter[2].DescriptorTable.NumDescriptorRanges = 1;

    rootParameter[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameter[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameter[3].Descriptor.ShaderRegister = 0;
    descriptorRange[3] = descriptorRange[2];
    descriptorRange[3].BaseShaderRegister = 3;
    rootParameter[4] = rootParameter[2];
    rootParameter[4].DescriptorTable.pDescriptorRanges = &descriptorRange[3];
    descriptorRange[4] = descriptorRange[3];
    descriptorRange[4].BaseShaderRegister = 4;
    rootParameter[5] = rootParameter[4];
    rootParameter[5].DescriptorTable.pDescriptorRanges = &descriptorRange[4];
    descriptorRange[5] = descriptorRange[4];
    descriptorRange[5].BaseShaderRegister = 5;
    rootParameter[6] = rootParameter[5];
    rootParameter[6].DescriptorTable.pDescriptorRanges = &descriptorRange[5];
    rootParameter[7].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    rootParameter[7].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameter[7].Constants = { 1, 0, 1 };
    D3D12_STATIC_SAMPLER_DESC staticSampler = {};
    staticSampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    staticSampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    staticSampler.MaxLOD = D3D12_FLOAT32_MAX;
    staticSampler.ShaderRegister = 0;
    staticSampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
    rootSignatureDesc.pParameters = rootParameter;
    rootSignatureDesc.NumParameters = _countof(rootParameter);
    rootSignatureDesc.pStaticSamplers = &staticSampler;
    rootSignatureDesc.NumStaticSamplers = 1;
    rootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;

    HRESULT hr = D3D12SerializeRootSignature(
        &rootSignatureDesc,
        D3D_ROOT_SIGNATURE_VERSION_1,
        &signatureBlob,
        &errorBlob);

    assert(SUCCEEDED(hr));

    hr = device->CreateRootSignature(
        0,
        signatureBlob->GetBufferPointer(),
        signatureBlob->GetBufferSize(),
        IID_PPV_ARGS(&rootSignature_));

    assert(SUCCEEDED(hr));
}

void CopyImageRenderer::WarmUpPipeline(PostEffectType type, DXGI_FORMAT outputFormat)
{
    GetOrCreateGraphicsPipeline(type, outputFormat);
}

Microsoft::WRL::ComPtr<ID3D12PipelineState> CopyImageRenderer::CreateGraphicsPipeline(
    const std::wstring& pixelShaderPath, DXGI_FORMAT outputFormat)
{
    ID3D12Device* device = DirectXCommon::GetInstance()->GetDevice();

    Microsoft::WRL::ComPtr<IDxcBlob> vertexShaderBlob = dxCommon_->LoadCompiledShader(L"resources/Shaders/PostEffect/Fullscreen.VS.hlsl");

    Microsoft::WRL::ComPtr<IDxcBlob> pixelShaderBlob = dxCommon_->LoadCompiledShader(pixelShaderPath);

    D3D12_RASTERIZER_DESC rasterizerDesc {};
    rasterizerDesc.CullMode = D3D12_CULL_MODE_BACK;
    rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;

    D3D12_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    blendDesc.RenderTarget[0].BlendEnable = FALSE;

    D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc = {};
    pipelineStateDesc.pRootSignature = rootSignature_.Get();

    pipelineStateDesc.VS.pShaderBytecode = vertexShaderBlob->GetBufferPointer();
    pipelineStateDesc.VS.BytecodeLength = vertexShaderBlob->GetBufferSize();

    pipelineStateDesc.PS.pShaderBytecode = pixelShaderBlob->GetBufferPointer();
    pipelineStateDesc.PS.BytecodeLength = pixelShaderBlob->GetBufferSize();

    pipelineStateDesc.BlendState = blendDesc;
    pipelineStateDesc.RasterizerState = rasterizerDesc;

    pipelineStateDesc.InputLayout.pInputElementDescs = nullptr;
    pipelineStateDesc.InputLayout.NumElements = 0;

    pipelineStateDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

    pipelineStateDesc.NumRenderTargets = 1;
    pipelineStateDesc.RTVFormats[0] = outputFormat;
    pipelineStateDesc.SampleDesc.Count = 1;
    pipelineStateDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

    D3D12_DEPTH_STENCIL_DESC depthStencilDesc = {};
    depthStencilDesc.DepthEnable = false;
    depthStencilDesc.StencilEnable = false;

    pipelineStateDesc.DepthStencilState = depthStencilDesc;
    pipelineStateDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState;

    HRESULT hr = device->CreateGraphicsPipelineState(&pipelineStateDesc, IID_PPV_ARGS(&graphicsPipelineState));

    if (FAILED(hr)) { throw std::runtime_error("Post effect pipeline is incompatible with the current shader bindings. HRESULT:" + std::to_string(static_cast<unsigned long>(hr))); }

    return graphicsPipelineState;
}

Microsoft::WRL::ComPtr<ID3D12PipelineState>
CopyImageRenderer::GetOrCreateGraphicsPipeline(PostEffectType type, DXGI_FORMAT outputFormat)
{
    const uint64_t key = (uint64_t(outputFormat) << 32) | uint64_t(type);
    auto iterator = pipelineStates_.find(key);
    if (iterator != pipelineStates_.end()) {
        return iterator->second;
    }

    const wchar_t* pixelShaderPath = GetPixelShaderPath(type);
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState =
        CreateGraphicsPipeline(pixelShaderPath, outputFormat);
    pipelineStates_[key] = pipelineState;
    return pipelineState;
}

const wchar_t* CopyImageRenderer::GetPixelShaderPath(PostEffectType type) const
{
    switch (type) {
    case PostEffectType::ScreenLighting:
        return L"resources/Shaders/PostEffect/ScreenLighting.PS.hlsl";
    case PostEffectType::ArchiveAtmosphere:
        return L"resources/Shaders/PostEffect/ArchiveAtmosphere.PS.hlsl";
    case PostEffectType::Copy:
        [[fallthrough]];
    case PostEffectType::Bloom:
        [[fallthrough]];
    case PostEffectType::Fog:
        return L"resources/Shaders/PostEffect/Fullscreen.PS.hlsl";
    case PostEffectType::GrayScale:
        return L"resources/Shaders/PostEffect/GrayScale.PS.hlsl";
    case PostEffectType::Vignette:
        return L"resources/Shaders/PostEffect/Vignette.PS.hlsl";
    case PostEffectType::DepthOfField:
        return L"resources/Shaders/PostEffect/DepthOfField.PS.hlsl";
    case PostEffectType::MotionBlur:
        return L"resources/Shaders/PostEffect/MotionBlur.PS.hlsl";
    case PostEffectType::ChromaticAberration:
        return L"resources/Shaders/PostEffect/ChromaticAberration.PS.hlsl";
    case PostEffectType::LensDistortion:
        return L"resources/Shaders/PostEffect/LensDistortion.PS.hlsl";
    case PostEffectType::FilmGrain:
        return L"resources/Shaders/PostEffect/FilmGrain.PS.hlsl";
    case PostEffectType::LensDirt:
        return L"resources/Shaders/PostEffect/LensDirt.PS.hlsl";
    case PostEffectType::CameraShake:
        return L"resources/Shaders/PostEffect/CameraShake.PS.hlsl";
    case PostEffectType::BokehShape:
        return L"resources/Shaders/PostEffect/BokehShape.PS.hlsl";
    case PostEffectType::Fisheye:
        return L"resources/Shaders/PostEffect/Fisheye.PS.hlsl";
    case PostEffectType::Pixelate:
        return L"resources/Shaders/PostEffect/Pixelate.PS.hlsl";
    case PostEffectType::ToneMap:
        return L"resources/Shaders/PostEffect/ToneMap.PS.hlsl";
    case PostEffectType::FXAA:
        return L"resources/Shaders/PostEffect/FXAA.PS.hlsl";
    case PostEffectType::ColorAdjust:
        return L"resources/Shaders/PostEffect/ColorAdjust.PS.hlsl";
    case PostEffectType::smoothing:
        return L"resources/Shaders/PostEffect/BoxFilter.PS.hlsl";
    case PostEffectType::GaussianFilter:
        return L"resources/Shaders/PostEffect/GaussianFilter.PS.hlsl";
    case PostEffectType::LuminanceBasedOutline:
        return L"resources/Shaders/PostEffect/LuminanceBasedOutline.PS.hlsl";
    case PostEffectType::DepthOutline:
        [[fallthrough]];
    case PostEffectType::Outline:
        return L"resources/Shaders/PostEffect/DepthBasedOutline.PS.hlsl";
    case PostEffectType::RadialBlur:
        return L"resources/Shaders/PostEffect/RadialBlur.PS.hlsl";
    case PostEffectType::Dissolve:
        return L"resources/Shaders/PostEffect/Dissolve.PS.hlsl";
    case PostEffectType::Random:
        return L"resources/Shaders/PostEffect/Random.PS.hlsl";
    case PostEffectType::LensFlare:
        return L"resources/Shaders/PostEffect/LensFlare.PS.hlsl";
    case PostEffectType::Glare:
        return L"resources/Shaders/PostEffect/Glare.PS.hlsl";
    case PostEffectType::LightShafts:
        return L"resources/Shaders/PostEffect/LightShafts.PS.hlsl";
    case PostEffectType::VolumetricLight:
        return L"resources/Shaders/PostEffect/VolumetricLight.PS.hlsl";
    case PostEffectType::AnamorphicFlare:
        return L"resources/Shaders/PostEffect/AnamorphicFlare.PS.hlsl";
    case PostEffectType::Halo:
        return L"resources/Shaders/PostEffect/Halo.PS.hlsl";
    case PostEffectType::LightStreak:
        return L"resources/Shaders/PostEffect/LightStreak.PS.hlsl";
    case PostEffectType::NeonGlow:
        return L"resources/Shaders/PostEffect/NeonGlow.PS.hlsl";
    case PostEffectType::GhostImage:
        return L"resources/Shaders/PostEffect/GhostImage.PS.hlsl";
    case PostEffectType::FocusLine:
        return L"resources/Shaders/PostEffect/FocusLine.PS.hlsl";
    case PostEffectType::Paint:
        return L"resources/Shaders/PostEffect/Paint.PS.hlsl";
    case PostEffectType::GlassCrack:
        return L"resources/Shaders/PostEffect/GlassCrack.PS.hlsl";
    case PostEffectType::Shockwave:
        return L"resources/Shaders/PostEffect/Shockwave.PS.hlsl";
    case PostEffectType::HeatHaze:
        return L"resources/Shaders/PostEffect/HeatHaze.PS.hlsl";
    case PostEffectType::SonicBoom:
        return L"resources/Shaders/PostEffect/SonicBoom.PS.hlsl";
    case PostEffectType::BoostSparks:
        return L"resources/Shaders/PostEffect/BoostSparks.PS.hlsl";
    case PostEffectType::ElectricGateShock:
        return L"resources/Shaders/PostEffect/ElectricGateShock.PS.hlsl";
    case PostEffectType::RainDrops:
        return L"resources/Shaders/PostEffect/RainDrops.PS.hlsl";
    case PostEffectType::CyberScanline:
        return L"resources/Shaders/PostEffect/CyberScanline.PS.hlsl";
    case PostEffectType::HexShield:
        return L"resources/Shaders/PostEffect/HexShield.PS.hlsl";
    case PostEffectType::BlackHoleDistortion:
        return L"resources/Shaders/PostEffect/BlackHoleDistortion.PS.hlsl";
    }

    return L"resources/Shaders/PostEffect/Fullscreen.PS.hlsl";
}

void CopyImageRenderer::Draw(
    D3D12_GPU_DESCRIPTOR_HANDLE textureHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE depthTextureHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE normalTextureHandle)
{
    ID3D12GraphicsCommandList* commandList = DirectXCommon::GetInstance()->GetCommandList();

    commandList->SetGraphicsRootSignature(rootSignature_.Get());

    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState =
        GetOrCreateGraphicsPipeline(currentPostEffectType_, outputFormat_);

    commandList->SetPipelineState(pipelineState.Get());
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    D3D12_GPU_DESCRIPTOR_HANDLE secondTextureHandle = depthTextureHandle;

    if (currentPostEffectType_ == PostEffectType::Dissolve ||
        currentPostEffectType_ == PostEffectType::RainDrops) {
        secondTextureHandle = maskTextureHandle_;
    }

    commandList->SetGraphicsRootDescriptorTable(0, textureHandle);
    commandList->SetGraphicsRootDescriptorTable(1, secondTextureHandle);
    if (normalTextureHandle.ptr == 0) { normalTextureHandle = maskTextureHandle_; }
    commandList->SetGraphicsRootDescriptorTable(2, normalTextureHandle);

    D3D12_GPU_DESCRIPTOR_HANDLE indirectHandle = indirectTextureHandle_;
    if (indirectHandle.ptr == 0) { indirectHandle = maskTextureHandle_; }
    commandList->SetGraphicsRootDescriptorTable(4, indirectHandle);
    D3D12_GPU_DESCRIPTOR_HANDLE exposureHandle = exposureTextureHandle_;
    if (exposureHandle.ptr == 0) { exposureHandle = maskTextureHandle_; }
    commandList->SetGraphicsRootDescriptorTable(5, exposureHandle);
    commandList->SetGraphicsRootDescriptorTable(6, objectFogMaskHandle_.ptr != 0 ? objectFogMaskHandle_ : maskTextureHandle_);
    commandList->SetGraphicsRoot32BitConstant(7, objectFogMaskHandle_.ptr != 0 ? 1u : 0u, 0);

    size_t parameterIndex = static_cast<size_t>(currentPostEffectType_);
    if (parameterIndex >= kDrawParameterCount) { parameterIndex = 0; }
    const size_t parameterOffset = kDrawParameterStride * parameterIndex;
    memcpy(drawParameterData_ + parameterOffset, postEffectParameterData_, sizeof(PostEffectParameter));
    commandList->SetGraphicsRootConstantBufferView(
        3,
        drawParameterResource_->GetGPUVirtualAddress() + parameterOffset);

    commandList->DrawInstanced(3, 1, 0, 0);
}
void CopyImageRenderer::SetPostEffectType(PostEffectType postEffectType)
{
    currentPostEffectType_ = postEffectType;
}
void CopyImageRenderer::CreatePostEffectParameterResource()
{
    postEffectParameterResource_ = dxCommon_->CreateBufferResource(sizeof(PostEffectParameter));

    postEffectParameterResource_->Map(0,nullptr,reinterpret_cast<void**>(&postEffectParameterData_));
    drawParameterResource_ = dxCommon_->CreateBufferResource(kDrawParameterStride * kDrawParameterCount);
    drawParameterResource_->Map(0, nullptr, reinterpret_cast<void**>(&drawParameterData_));

    *postEffectParameterData_ = {};
    postEffectParameterData_->ssaoSettings = kDefaultSsaoSettings;
    postEffectParameterData_->grayScaleStrength = 1.0f;
    postEffectParameterData_->toneMapEnabled = 1;
    postEffectParameterData_->toneExposure = kDefaultToneExposure;
    postEffectParameterData_->toneContrast = kDefaultToneContrast;
    postEffectParameterData_->toneSaturation = kDefaultToneSaturation;
    postEffectParameterData_->fxaaStrength = 1.0f;
    postEffectParameterData_->fxaaSubpixel = kDefaultFxaaSubpixel;
    postEffectParameterData_->fxaaEdgeThreshold = kDefaultFxaaEdgeThreshold;
    postEffectParameterData_->fxaaEdgeThresholdMin = kDefaultFxaaEdgeThresholdMin;
    postEffectParameterData_->vignetteStrength = 1.0f;
    postEffectParameterData_->outlineScale = kDefaultOutlineScale;
    postEffectParameterData_->outlineNearClip = kDefaultOutlineNearClip;
    postEffectParameterData_->outlineFarClip = kDefaultOutlineFarClip;
    postEffectParameterData_->outlineThreshold = kDefaultOutlineThreshold;
    postEffectParameterData_->outlineSoftness = kDefaultOutlineSoftness;
    postEffectParameterData_->outlineNormalThreshold = kDefaultOutlineNormalThreshold;
    postEffectParameterData_->outlineNormalSoftness = kDefaultOutlineNormalSoftness;
    postEffectParameterData_->outlineNormalStrength = kDefaultOutlineNormalStrength;
    postEffectParameterData_->outlineNormalPadding = 0.0f;
    postEffectParameterData_->time = 0.0f;

    postEffectParameterData_->radialBlurCenter = { 0.5f, 0.5f };
    postEffectParameterData_->radialBlurSampleCount = kDefaultRadialBlurSampleCount;
    postEffectParameterData_->radialBlurWidth = kDefaultRadialBlurWidth;

    postEffectParameterData_->dissolveThreshold = 0.5f;
    postEffectParameterData_->dissolveEdgeWidth = kDefaultDissolveEdgeWidth;
    postEffectParameterData_->dissolveEdgeStrength = 2.0f;
    postEffectParameterData_->dissolvePadding = 0.0f;
    postEffectParameterData_->radialBlurImpulseStrength = 0.0f;
    postEffectParameterData_->pixelSize = kDefaultPixelSize;
    postEffectParameterData_->colorBrightness = kDefaultColorBrightness;
    postEffectParameterData_->colorContrast = kDefaultColorContrast;
    postEffectParameterData_->colorSaturation = kDefaultColorSaturation;
    postEffectParameterData_->customParameter0 = 0.0f;
    postEffectParameterData_->customParameter1 = 0.0f;
    postEffectParameterData_->customParameter2 = 0.0f;
    postEffectParameterData_->focusDepth = kDefaultFocusDepth;
    postEffectParameterData_->focusRange = kDefaultFocusRange;
    postEffectParameterData_->depthOfFieldRadius = kDefaultDepthOfFieldRadius;
    postEffectParameterData_->motionBlurStrength = kDefaultMotionBlurStrength;
    postEffectParameterData_->motionBlurDirection = kDefaultMotionBlurDirection;
    postEffectParameterData_->motionBlurSampleCount = kDefaultMotionBlurSampleCount;
    postEffectParameterData_->chromaticAberrationStrength = kDefaultChromaticAberrationStrength;
    postEffectParameterData_->lensDistortionStrength = kDefaultLensDistortionStrength;
    postEffectParameterData_->filmGrainStrength = kDefaultFilmGrainStrength;
    postEffectParameterData_->lensDirtStrength = 1.0f;
    postEffectParameterData_->cameraShakeStrength = kDefaultCameraShakeStrength;
    postEffectParameterData_->bokehRadius = kDefaultBokehRadius;
    postEffectParameterData_->bokehSides = kDefaultBokehSides;
    postEffectParameterData_->fisheyeStrength = kDefaultFisheyeStrength;
    postEffectParameterData_->animationEnabled = 1;
    postEffectParameterData_->lightThreshold = kDefaultLightThreshold;
    postEffectParameterData_->lightStrength = 1.0f;
    postEffectParameterData_->lightRadius = kDefaultLightRadius;
    postEffectParameterData_->lightAngle = 0.0f;
    postEffectParameterData_->blackHoleCenter = { 0.5f, 0.5f };
    postEffectParameterData_->blackHoleRadius = kDefaultBlackHoleRadius;
    postEffectParameterData_->blackHoleStrength = 1.0f;
    postEffectParameterData_->waterEffectIntensity = 0.0f;
    postEffectParameterData_->paddingWaterEffect = {};
}
const CopyImageRenderer::PostEffectParameter& CopyImageRenderer::GetPostEffectParameter() const
{
    return *postEffectParameterData_;
}
void CopyImageRenderer::SetMaskTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle)
{
    maskTextureHandle_ = handle;
}


bool CopyImageRenderer::IsValidParameter(const PostEffectParameter& value)
{
    return (ValueValidation::IsFinite(value.grayScaleStrength)) &&
        (ValueValidation::IsFinite(value.vignetteStrength)) &&
        (ValueValidation::IsFinite(value.outlineScale)) &&
        (ValueValidation::IsFinite(value.time)) &&
        (ValueValidation::IsFinite(value.radialBlurCenter)) &&
        (ValueValidation::IsFinite(value.radialBlurWidth)) &&
        (ValueValidation::IsFinite(value.dissolveThreshold)) &&
        (ValueValidation::IsFinite(value.dissolveEdgeWidth)) &&
        (ValueValidation::IsFinite(value.dissolveEdgeStrength)) &&
        (ValueValidation::IsFinite(value.dissolvePadding)) &&
        (ValueValidation::IsFinite(value.radialBlurImpulseStrength)) &&
        (ValueValidation::IsFinite(value.pixelSize)) &&
        (ValueValidation::IsFinite(value.colorBrightness)) &&
        (ValueValidation::IsFinite(value.colorContrast)) &&
        (ValueValidation::IsFinite(value.colorSaturation)) &&
        (ValueValidation::IsFinite(value.customParameter0)) &&
        (ValueValidation::IsFinite(value.customParameter1)) &&
        (ValueValidation::IsFinite(value.customParameter2)) &&
        (ValueValidation::IsFinite(value.focusDepth)) &&
        (ValueValidation::IsFinite(value.focusRange)) &&
        (ValueValidation::IsFinite(value.depthOfFieldRadius)) &&
        (ValueValidation::IsFinite(value.motionBlurStrength)) &&
        (ValueValidation::IsFinite(value.motionBlurDirection)) &&
        (ValueValidation::IsFinite(value.chromaticAberrationStrength)) &&
        (ValueValidation::IsFinite(value.lensDistortionStrength)) &&
        (ValueValidation::IsFinite(value.filmGrainStrength)) &&
        (ValueValidation::IsFinite(value.lensDirtStrength)) &&
        (ValueValidation::IsFinite(value.cameraShakeStrength)) &&
        (ValueValidation::IsFinite(value.bokehRadius)) &&
        (ValueValidation::IsFinite(value.fisheyeStrength)) &&
        (ValueValidation::IsFinite(value.lightThreshold)) &&
        (ValueValidation::IsFinite(value.lightStrength)) &&
        (ValueValidation::IsFinite(value.lightRadius)) &&
        (ValueValidation::IsFinite(value.lightAngle)) &&
        (ValueValidation::IsFinite(value.paintProgress)) &&
        (ValueValidation::IsFinite(value.paintIntensity)) &&
        (ValueValidation::IsFinite(value.paintSeed)) &&
        (ValueValidation::IsFinite(value.paintColor)) &&
        (ValueValidation::IsFinite(value.sonicBoomProgress)) &&
        (ValueValidation::IsFinite(value.sonicBoomCenter)) &&
        (ValueValidation::IsFinite(value.boostSparkIntensity)) &&
        (ValueValidation::IsFinite(value.boostSparkElapsedSeconds)) &&
        (ValueValidation::IsFinite(value.blackHoleCenter)) &&
        (ValueValidation::IsFinite(value.blackHoleRadius)) &&
        (ValueValidation::IsFinite(value.blackHoleStrength)) &&
        (ValueValidation::IsFinite(value.waterEffectIntensity)) &&
        (ValueValidation::IsFinite(value.paddingWaterEffect)) &&
        (ValueValidation::IsFinite(value.outlineNearClip)) &&
        (ValueValidation::IsFinite(value.outlineFarClip)) &&
        (ValueValidation::IsFinite(value.outlineThreshold)) &&
        (ValueValidation::IsFinite(value.outlineSoftness)) &&
        (ValueValidation::IsFinite(value.outlineNormalThreshold)) &&
        (ValueValidation::IsFinite(value.outlineNormalSoftness)) &&
        (ValueValidation::IsFinite(value.outlineNormalStrength)) &&
        (ValueValidation::IsFinite(value.outlineNormalPadding)) &&
        (ValueValidation::IsFinite(value.fxaaStrength)) &&
        (ValueValidation::IsFinite(value.fxaaSubpixel)) &&
        (ValueValidation::IsFinite(value.fxaaEdgeThreshold)) &&
        (ValueValidation::IsFinite(value.fxaaEdgeThresholdMin)) &&
        (ValueValidation::IsFinite(value.toneExposure)) &&
        (ValueValidation::IsFinite(value.toneContrast)) &&
        (ValueValidation::IsFinite(value.toneSaturation)) &&
        (ValueValidation::IsFinite(value.screenInverseProjection)) &&
        (ValueValidation::IsFinite(value.screenCameraRotation)) &&
        (ValueValidation::IsFinite(value.ssaoSettings)) &&
        (ValueValidation::IsFinite(value.screenCameraSettings)) &&
        (ValueValidation::IsFinite(value.atmosphereSettings)) &&
        (ValueValidation::IsFinite(value.screenSunDirection)) &&
        (ValueValidation::IsFinite(value.screenSunColor)) &&
        (ValueValidation::IsFinite(value.colorFinishSettings)) &&
        (value.grayScaleStrength >= 0) &&
        (value.vignetteStrength >= 0) &&
        (value.outlineScale >= 0) &&
        (value.time >= 0) &&
        (value.radialBlurWidth >= 0) &&
        (value.dissolveEdgeWidth >= 0) &&
        (value.dissolveEdgeStrength >= 0) &&
        (value.radialBlurImpulseStrength >= 0) &&
        (value.colorContrast >= 0) &&
        (value.colorSaturation >= 0) &&
        (value.depthOfFieldRadius >= 0) &&
        (value.motionBlurStrength >= 0) &&
        (value.chromaticAberrationStrength >= 0) &&
        (value.filmGrainStrength >= 0) &&
        (value.lensDirtStrength >= 0) &&
        (value.cameraShakeStrength >= 0) &&
        (value.bokehRadius >= 0) &&
        (value.lightThreshold >= 0) &&
        (value.lightStrength >= 0) &&
        (value.lightRadius >= 0) &&
        (value.paintIntensity >= 0) &&
        (value.boostSparkIntensity >= 0) &&
        (value.boostSparkElapsedSeconds >= 0) &&
        (value.blackHoleRadius >= 0) &&
        (value.blackHoleStrength >= 0) &&
        (value.waterEffectIntensity >= 0) &&
        (value.outlineThreshold >= 0) &&
        (value.outlineSoftness >= 0) &&
        (value.outlineNormalThreshold >= 0) &&
        (value.outlineNormalSoftness >= 0) &&
        (value.outlineNormalStrength >= 0) &&
        (value.fxaaStrength >= 0) &&
        (value.fxaaSubpixel >= 0) &&
        (value.fxaaEdgeThreshold >= 0) &&
        (value.fxaaEdgeThresholdMin >= 0) &&
        (value.toneContrast >= 0) &&
        (value.toneSaturation >= 0) &&
        (value.pixelSize >= 1) &&
        (value.focusRange > 0) &&
        (value.toneExposure > 0) &&
        (value.outlineNearClip > 0) &&
        (value.outlineFarClip > value.outlineNearClip) &&
        (value.radialBlurSampleCount >= 1) &&
        (value.radialBlurSampleCount <= kMaxRadialBlurSampleCount) &&
        (value.motionBlurSampleCount >= 1) &&
        (value.motionBlurSampleCount <= kMaxMotionBlurSampleCount) &&
        (value.bokehSides >= kMinBokehSides) &&
        (value.bokehSides <= kMaxBokehSides) &&
        (value.paintPatternType >= 0) &&
        (value.paintPatternType <= kMaxPaintPatternType) &&
        (value.ssaoSettings.x >= 0) &&
        (value.ssaoSettings.y > 0) &&
        (value.ssaoSettings.z >= 0) &&
        (value.ssaoSettings.z <= value.ssaoSettings.y) &&
        (value.dissolveThreshold >= 0) &&
        (value.dissolveThreshold <= 1) &&
        (value.focusDepth >= 0) &&
        (value.focusDepth <= 1) &&
        (value.paintProgress >= 0) &&
        (value.paintProgress <= 1) &&
        (value.sonicBoomProgress >= 0) &&
        (value.sonicBoomProgress <= 1) &&
        (value.animationEnabled == 0 || value.animationEnabled == 1) &&
        (value.toneMapEnabled == 0 || value.toneMapEnabled == 1);
}
bool CopyImageRenderer::SetPostEffectParameter(const PostEffectParameter& value)
{
    if (!postEffectParameterData_ || !IsValidParameter(value)) return false;
    *postEffectParameterData_ = value;
    return true;
}
SettingsEdit<CopyImageRenderer::PostEffectParameter> CopyImageRenderer::BeginParameterEdit()
{
    const PostEffectParameter snapshot = postEffectParameterData_ ? *postEffectParameterData_ : PostEffectParameter{};
    return SettingsEdit<PostEffectParameter>(snapshot, [this](const PostEffectParameter& original, const PostEffectParameter& edited) {
        if (!postEffectParameterData_) return false;
        auto value = *postEffectParameterData_;
        if (std::memcmp(&original.grayScaleStrength, &edited.grayScaleStrength, sizeof(value.grayScaleStrength)) != 0) value.grayScaleStrength = edited.grayScaleStrength;
        if (std::memcmp(&original.vignetteStrength, &edited.vignetteStrength, sizeof(value.vignetteStrength)) != 0) value.vignetteStrength = edited.vignetteStrength;
        if (std::memcmp(&original.outlineScale, &edited.outlineScale, sizeof(value.outlineScale)) != 0) value.outlineScale = edited.outlineScale;
        if (std::memcmp(&original.time, &edited.time, sizeof(value.time)) != 0) value.time = edited.time;
        if (std::memcmp(&original.radialBlurCenter, &edited.radialBlurCenter, sizeof(value.radialBlurCenter)) != 0) value.radialBlurCenter = edited.radialBlurCenter;
        if (std::memcmp(&original.radialBlurSampleCount, &edited.radialBlurSampleCount, sizeof(value.radialBlurSampleCount)) != 0) value.radialBlurSampleCount = edited.radialBlurSampleCount;
        if (std::memcmp(&original.radialBlurWidth, &edited.radialBlurWidth, sizeof(value.radialBlurWidth)) != 0) value.radialBlurWidth = edited.radialBlurWidth;
        if (std::memcmp(&original.dissolveThreshold, &edited.dissolveThreshold, sizeof(value.dissolveThreshold)) != 0) value.dissolveThreshold = edited.dissolveThreshold;
        if (std::memcmp(&original.dissolveEdgeWidth, &edited.dissolveEdgeWidth, sizeof(value.dissolveEdgeWidth)) != 0) value.dissolveEdgeWidth = edited.dissolveEdgeWidth;
        if (std::memcmp(&original.dissolveEdgeStrength, &edited.dissolveEdgeStrength, sizeof(value.dissolveEdgeStrength)) != 0) value.dissolveEdgeStrength = edited.dissolveEdgeStrength;
        if (std::memcmp(&original.dissolvePadding, &edited.dissolvePadding, sizeof(value.dissolvePadding)) != 0) value.dissolvePadding = edited.dissolvePadding;
        if (std::memcmp(&original.radialBlurImpulseStrength, &edited.radialBlurImpulseStrength, sizeof(value.radialBlurImpulseStrength)) != 0) value.radialBlurImpulseStrength = edited.radialBlurImpulseStrength;
        if (std::memcmp(&original.pixelSize, &edited.pixelSize, sizeof(value.pixelSize)) != 0) value.pixelSize = edited.pixelSize;
        if (std::memcmp(&original.colorBrightness, &edited.colorBrightness, sizeof(value.colorBrightness)) != 0) value.colorBrightness = edited.colorBrightness;
        if (std::memcmp(&original.colorContrast, &edited.colorContrast, sizeof(value.colorContrast)) != 0) value.colorContrast = edited.colorContrast;
        if (std::memcmp(&original.colorSaturation, &edited.colorSaturation, sizeof(value.colorSaturation)) != 0) value.colorSaturation = edited.colorSaturation;
        if (std::memcmp(&original.customParameter0, &edited.customParameter0, sizeof(value.customParameter0)) != 0) value.customParameter0 = edited.customParameter0;
        if (std::memcmp(&original.customParameter1, &edited.customParameter1, sizeof(value.customParameter1)) != 0) value.customParameter1 = edited.customParameter1;
        if (std::memcmp(&original.customParameter2, &edited.customParameter2, sizeof(value.customParameter2)) != 0) value.customParameter2 = edited.customParameter2;
        if (std::memcmp(&original.focusDepth, &edited.focusDepth, sizeof(value.focusDepth)) != 0) value.focusDepth = edited.focusDepth;
        if (std::memcmp(&original.focusRange, &edited.focusRange, sizeof(value.focusRange)) != 0) value.focusRange = edited.focusRange;
        if (std::memcmp(&original.depthOfFieldRadius, &edited.depthOfFieldRadius, sizeof(value.depthOfFieldRadius)) != 0) value.depthOfFieldRadius = edited.depthOfFieldRadius;
        if (std::memcmp(&original.motionBlurStrength, &edited.motionBlurStrength, sizeof(value.motionBlurStrength)) != 0) value.motionBlurStrength = edited.motionBlurStrength;
        if (std::memcmp(&original.motionBlurDirection, &edited.motionBlurDirection, sizeof(value.motionBlurDirection)) != 0) value.motionBlurDirection = edited.motionBlurDirection;
        if (std::memcmp(&original.motionBlurSampleCount, &edited.motionBlurSampleCount, sizeof(value.motionBlurSampleCount)) != 0) value.motionBlurSampleCount = edited.motionBlurSampleCount;
        if (std::memcmp(&original.chromaticAberrationStrength, &edited.chromaticAberrationStrength, sizeof(value.chromaticAberrationStrength)) != 0) value.chromaticAberrationStrength = edited.chromaticAberrationStrength;
        if (std::memcmp(&original.lensDistortionStrength, &edited.lensDistortionStrength, sizeof(value.lensDistortionStrength)) != 0) value.lensDistortionStrength = edited.lensDistortionStrength;
        if (std::memcmp(&original.filmGrainStrength, &edited.filmGrainStrength, sizeof(value.filmGrainStrength)) != 0) value.filmGrainStrength = edited.filmGrainStrength;
        if (std::memcmp(&original.lensDirtStrength, &edited.lensDirtStrength, sizeof(value.lensDirtStrength)) != 0) value.lensDirtStrength = edited.lensDirtStrength;
        if (std::memcmp(&original.cameraShakeStrength, &edited.cameraShakeStrength, sizeof(value.cameraShakeStrength)) != 0) value.cameraShakeStrength = edited.cameraShakeStrength;
        if (std::memcmp(&original.bokehRadius, &edited.bokehRadius, sizeof(value.bokehRadius)) != 0) value.bokehRadius = edited.bokehRadius;
        if (std::memcmp(&original.bokehSides, &edited.bokehSides, sizeof(value.bokehSides)) != 0) value.bokehSides = edited.bokehSides;
        if (std::memcmp(&original.fisheyeStrength, &edited.fisheyeStrength, sizeof(value.fisheyeStrength)) != 0) value.fisheyeStrength = edited.fisheyeStrength;
        if (std::memcmp(&original.animationEnabled, &edited.animationEnabled, sizeof(value.animationEnabled)) != 0) value.animationEnabled = edited.animationEnabled;
        if (std::memcmp(&original.lightThreshold, &edited.lightThreshold, sizeof(value.lightThreshold)) != 0) value.lightThreshold = edited.lightThreshold;
        if (std::memcmp(&original.lightStrength, &edited.lightStrength, sizeof(value.lightStrength)) != 0) value.lightStrength = edited.lightStrength;
        if (std::memcmp(&original.lightRadius, &edited.lightRadius, sizeof(value.lightRadius)) != 0) value.lightRadius = edited.lightRadius;
        if (std::memcmp(&original.lightAngle, &edited.lightAngle, sizeof(value.lightAngle)) != 0) value.lightAngle = edited.lightAngle;
        if (std::memcmp(&original.paintProgress, &edited.paintProgress, sizeof(value.paintProgress)) != 0) value.paintProgress = edited.paintProgress;
        if (std::memcmp(&original.paintIntensity, &edited.paintIntensity, sizeof(value.paintIntensity)) != 0) value.paintIntensity = edited.paintIntensity;
        if (std::memcmp(&original.paintSeed, &edited.paintSeed, sizeof(value.paintSeed)) != 0) value.paintSeed = edited.paintSeed;
        if (std::memcmp(&original.paintPatternType, &edited.paintPatternType, sizeof(value.paintPatternType)) != 0) value.paintPatternType = edited.paintPatternType;
        if (std::memcmp(&original.paintColor, &edited.paintColor, sizeof(value.paintColor)) != 0) value.paintColor = edited.paintColor;
        if (std::memcmp(&original.sonicBoomProgress, &edited.sonicBoomProgress, sizeof(value.sonicBoomProgress)) != 0) value.sonicBoomProgress = edited.sonicBoomProgress;
        if (std::memcmp(&original.sonicBoomCenter, &edited.sonicBoomCenter, sizeof(value.sonicBoomCenter)) != 0) value.sonicBoomCenter = edited.sonicBoomCenter;
        if (std::memcmp(&original.boostSparkIntensity, &edited.boostSparkIntensity, sizeof(value.boostSparkIntensity)) != 0) value.boostSparkIntensity = edited.boostSparkIntensity;
        if (std::memcmp(&original.boostSparkElapsedSeconds, &edited.boostSparkElapsedSeconds, sizeof(value.boostSparkElapsedSeconds)) != 0) value.boostSparkElapsedSeconds = edited.boostSparkElapsedSeconds;
        if (std::memcmp(&original.blackHoleCenter, &edited.blackHoleCenter, sizeof(value.blackHoleCenter)) != 0) value.blackHoleCenter = edited.blackHoleCenter;
        if (std::memcmp(&original.blackHoleRadius, &edited.blackHoleRadius, sizeof(value.blackHoleRadius)) != 0) value.blackHoleRadius = edited.blackHoleRadius;
        if (std::memcmp(&original.blackHoleStrength, &edited.blackHoleStrength, sizeof(value.blackHoleStrength)) != 0) value.blackHoleStrength = edited.blackHoleStrength;
        if (std::memcmp(&original.waterEffectIntensity, &edited.waterEffectIntensity, sizeof(value.waterEffectIntensity)) != 0) value.waterEffectIntensity = edited.waterEffectIntensity;
        if (std::memcmp(&original.paddingWaterEffect, &edited.paddingWaterEffect, sizeof(value.paddingWaterEffect)) != 0) value.paddingWaterEffect = edited.paddingWaterEffect;
        if (std::memcmp(&original.outlineNearClip, &edited.outlineNearClip, sizeof(value.outlineNearClip)) != 0) value.outlineNearClip = edited.outlineNearClip;
        if (std::memcmp(&original.outlineFarClip, &edited.outlineFarClip, sizeof(value.outlineFarClip)) != 0) value.outlineFarClip = edited.outlineFarClip;
        if (std::memcmp(&original.outlineThreshold, &edited.outlineThreshold, sizeof(value.outlineThreshold)) != 0) value.outlineThreshold = edited.outlineThreshold;
        if (std::memcmp(&original.outlineSoftness, &edited.outlineSoftness, sizeof(value.outlineSoftness)) != 0) value.outlineSoftness = edited.outlineSoftness;
        if (std::memcmp(&original.outlineNormalThreshold, &edited.outlineNormalThreshold, sizeof(value.outlineNormalThreshold)) != 0) value.outlineNormalThreshold = edited.outlineNormalThreshold;
        if (std::memcmp(&original.outlineNormalSoftness, &edited.outlineNormalSoftness, sizeof(value.outlineNormalSoftness)) != 0) value.outlineNormalSoftness = edited.outlineNormalSoftness;
        if (std::memcmp(&original.outlineNormalStrength, &edited.outlineNormalStrength, sizeof(value.outlineNormalStrength)) != 0) value.outlineNormalStrength = edited.outlineNormalStrength;
        if (std::memcmp(&original.outlineNormalPadding, &edited.outlineNormalPadding, sizeof(value.outlineNormalPadding)) != 0) value.outlineNormalPadding = edited.outlineNormalPadding;
        if (std::memcmp(&original.fxaaStrength, &edited.fxaaStrength, sizeof(value.fxaaStrength)) != 0) value.fxaaStrength = edited.fxaaStrength;
        if (std::memcmp(&original.fxaaSubpixel, &edited.fxaaSubpixel, sizeof(value.fxaaSubpixel)) != 0) value.fxaaSubpixel = edited.fxaaSubpixel;
        if (std::memcmp(&original.fxaaEdgeThreshold, &edited.fxaaEdgeThreshold, sizeof(value.fxaaEdgeThreshold)) != 0) value.fxaaEdgeThreshold = edited.fxaaEdgeThreshold;
        if (std::memcmp(&original.fxaaEdgeThresholdMin, &edited.fxaaEdgeThresholdMin, sizeof(value.fxaaEdgeThresholdMin)) != 0) value.fxaaEdgeThresholdMin = edited.fxaaEdgeThresholdMin;
        if (std::memcmp(&original.toneMapEnabled, &edited.toneMapEnabled, sizeof(value.toneMapEnabled)) != 0) value.toneMapEnabled = edited.toneMapEnabled;
        if (std::memcmp(&original.toneExposure, &edited.toneExposure, sizeof(value.toneExposure)) != 0) value.toneExposure = edited.toneExposure;
        if (std::memcmp(&original.toneContrast, &edited.toneContrast, sizeof(value.toneContrast)) != 0) value.toneContrast = edited.toneContrast;
        if (std::memcmp(&original.toneSaturation, &edited.toneSaturation, sizeof(value.toneSaturation)) != 0) value.toneSaturation = edited.toneSaturation;
        if (std::memcmp(&original.screenInverseProjection, &edited.screenInverseProjection, sizeof(value.screenInverseProjection)) != 0) value.screenInverseProjection = edited.screenInverseProjection;
        if (std::memcmp(&original.screenCameraRotation, &edited.screenCameraRotation, sizeof(value.screenCameraRotation)) != 0) value.screenCameraRotation = edited.screenCameraRotation;
        if (std::memcmp(&original.ssaoSettings, &edited.ssaoSettings, sizeof(value.ssaoSettings)) != 0) value.ssaoSettings = edited.ssaoSettings;
        if (std::memcmp(&original.screenCameraSettings, &edited.screenCameraSettings, sizeof(value.screenCameraSettings)) != 0) value.screenCameraSettings = edited.screenCameraSettings;
        if (std::memcmp(&original.atmosphereSettings, &edited.atmosphereSettings, sizeof(value.atmosphereSettings)) != 0) value.atmosphereSettings = edited.atmosphereSettings;
        if (std::memcmp(&original.screenSunDirection, &edited.screenSunDirection, sizeof(value.screenSunDirection)) != 0) value.screenSunDirection = edited.screenSunDirection;
        if (std::memcmp(&original.screenSunColor, &edited.screenSunColor, sizeof(value.screenSunColor)) != 0) value.screenSunColor = edited.screenSunColor;
        if (std::memcmp(&original.colorFinishSettings, &edited.colorFinishSettings, sizeof(value.colorFinishSettings)) != 0) value.colorFinishSettings = edited.colorFinishSettings;
        return SetPostEffectParameter(value);
    });
}
