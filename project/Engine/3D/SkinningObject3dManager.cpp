#include "SkinningObject3dManager.h"
#include "Object3dRootParameter.h"
#include "Engine/Light/LightManager.h"
#include "Object3dManager.h"
#include <cassert>
#include <filesystem>

namespace {
constexpr const char* kDefaultSkinningPixelShader =
    "resources/Shaders/3D/Object3D/Unlit/Render.PS.hlsl";

std::string MakeSkinningPipelineKey(const std::string& pixelShaderPath, BlendMode blendMode)
{
    return pixelShaderPath + "#" + std::to_string(static_cast<int>(blendMode));
}
}

// cpp
std::unique_ptr<SkinningObject3dManager> SkinningObject3dManager::instance_ = nullptr;

SkinningObject3dManager::SkinningObject3dManager(ConstructorKey) { }

SkinningObject3dManager* SkinningObject3dManager::GetInstance()
{
    if (!instance_) {
        instance_ = std::make_unique<SkinningObject3dManager>(ConstructorKey {});
    }
    return instance_.get();
}
#pragma region
void SkinningObject3dManager::Initialize(DirectXCommon* dxCommon)
{
    // DirectX・ｽ・ｽ・ｽﾊ包ｿｽ・ｽ・ｽ・ｽ・ｽｯ趣ｿｽ・ｽA・ｽﾛ托ｿｽ
    dxCommon_ = dxCommon;
    LightManager::GetInstance()->Initialize(dxCommon_);

    // ・ｽ・ｽ・ｽ[・ｽg・ｽV・ｽO・ｽl・ｽ`・ｽ・ｽ・ｽ・ｽ・ｬ
    CreateRootSignature();
    // ・ｽO・ｽ・ｽ・ｽt・ｽB・ｽb・ｽN・ｽX・ｽp・ｽC・ｽv・ｽ・ｽ・ｽC・ｽ・ｽ・ｽ・ｽ・ｬ
    CreateGraphicsPipeline();

    CreateComputeRootSignature();
    CreateComputePipeline();
}
#pragma endregion
#pragma region
void SkinningObject3dManager::PreDraw()
{
    ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->SetGraphicsRootSignature(rootSignature.Get());
    LightManager::GetInstance()->Bind(commandList);

    ID3D12DescriptorHeap* descriptorHeaps[] = {
        SrvManager::GetInstance()->GetDescriptorHeap()
    };
    commandList->SetDescriptorHeaps(1, descriptorHeaps);

    BindPipeline(kDefaultSkinningPixelShader);
}

void SkinningObject3dManager::BindPipeline(const std::string& pixelShaderPath)
{
    const BlendMode blendMode = static_cast<BlendMode>(currentBlendMode);
    const std::string key = MakeSkinningPipelineKey(pixelShaderPath, blendMode);
    auto found = materialPipelineCache_.find(key);
    if (found == materialPipelineCache_.end()) {
        auto pipeline = CreateMaterialPipeline(pixelShaderPath, blendMode);
        found = materialPipelineCache_.emplace(key, std::move(pipeline)).first;
    }
    dxCommon_->GetCommandList()->SetPipelineState(found->second.Get());
}
#pragma endregion
#pragma region
void SkinningObject3dManager::CreateRootSignature()
{
    HRESULT hr;

    D3D12_ROOT_PARAMETER rootParameters[
        RootParameterIndex(Object3dRootParameter::Count)] = {};

    // [0] Material・ｽiPS : b0・ｽj
    auto& materialParameter = rootParameters[
        RootParameterIndex(Object3dRootParameter::Material)];
    materialParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    materialParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    materialParameter.Descriptor.ShaderRegister = 0;

    // [1] Transform・ｽiVS : b0・ｽj
    auto& transformParameter = rootParameters[
        RootParameterIndex(Object3dRootParameter::TransformationMatrix)];
    transformParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    transformParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    transformParameter.Descriptor.ShaderRegister = 0;

    // [2] Texture・ｽiPS : t0・ｽj
    D3D12_DESCRIPTOR_RANGE textureRange {};
    textureRange.BaseShaderRegister = 0;
    textureRange.NumDescriptors = 1;
    textureRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    textureRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    auto& textureParameter = rootParameters[
        RootParameterIndex(Object3dRootParameter::Texture)];
    textureParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    textureParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    textureParameter.DescriptorTable.pDescriptorRanges = &textureRange;
    textureParameter.DescriptorTable.NumDescriptorRanges = 1;

    // [3] DirectionalLight・ｽiPS : b1・ｽj
    auto& directionalLightParameter = rootParameters[
        RootParameterIndex(Object3dRootParameter::DirectionalLight)];
    directionalLightParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    directionalLightParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    directionalLightParameter.Descriptor.ShaderRegister = 1;

    // [4] Camera・ｽiPS : b2・ｽj
    auto& cameraParameter = rootParameters[
        RootParameterIndex(Object3dRootParameter::Camera)];
    cameraParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    cameraParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    cameraParameter.Descriptor.ShaderRegister = 2;

    // [5] PointLight・ｽiPS : b3・ｽj
    auto& pointLightsParameter = rootParameters[
        RootParameterIndex(Object3dRootParameter::PointLights)];
    pointLightsParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    pointLightsParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    pointLightsParameter.Descriptor.ShaderRegister = 3;

    // [6] SpotLight・ｽiPS : b4・ｽj
    auto& spotLightsParameter = rootParameters[
        RootParameterIndex(Object3dRootParameter::SpotLights)];
    spotLightsParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    spotLightsParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    spotLightsParameter.Descriptor.ShaderRegister = 4;

    // [7] AmbientLight
    auto& ambientLightParameter = rootParameters[
        RootParameterIndex(Object3dRootParameter::AmbientLight)];
    ambientLightParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    ambientLightParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    ambientLightParameter.Descriptor.ShaderRegister = 5;

    // [8] EnvironmentTexture (PS : t1)
    D3D12_DESCRIPTOR_RANGE environmentTextureRange {};
    environmentTextureRange.BaseShaderRegister = 1;
    environmentTextureRange.NumDescriptors = 1;
    environmentTextureRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    environmentTextureRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    auto& environmentParameter = rootParameters[
        RootParameterIndex(Object3dRootParameter::EnvironmentTexture)];
    environmentParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    environmentParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    environmentParameter.DescriptorTable.pDescriptorRanges = &environmentTextureRange;
    environmentParameter.DescriptorTable.NumDescriptorRanges = 1;
    D3D12_DESCRIPTOR_RANGE normalRange {};
    normalRange.BaseShaderRegister = 3;
    normalRange.NumDescriptors = 1;
    normalRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    normalRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
    auto& normalParameter = rootParameters[RootParameterIndex(Object3dRootParameter::NormalTexture)];
    normalParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    normalParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    normalParameter.DescriptorTable = { 1, &normalRange };
    D3D12_DESCRIPTOR_RANGE metallicRoughnessRange {};
    metallicRoughnessRange.BaseShaderRegister = 5;
    metallicRoughnessRange.NumDescriptors = 1;
    metallicRoughnessRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    auto& metallicRoughnessParameter = rootParameters[RootParameterIndex(Object3dRootParameter::MetallicRoughnessTexture)];
    metallicRoughnessParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    metallicRoughnessParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    metallicRoughnessParameter.DescriptorTable = {1, &metallicRoughnessRange};

    // ===============================
    // Sampler
    // ===============================
    D3D12_STATIC_SAMPLER_DESC staticSampler {};
    staticSampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    staticSampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    staticSampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    staticSampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    staticSampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    staticSampler.MaxLOD = D3D12_FLOAT32_MAX;
    staticSampler.ShaderRegister = 0;
    staticSampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    // ===============================
    // RootSignatureDesc
    auto& rtLocalSettings = rootParameters[RootParameterIndex(Object3dRootParameter::RtLocalShadowSettings)];
    rtLocalSettings.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rtLocalSettings.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL; rtLocalSettings.Descriptor.ShaderRegister = 9;
    auto& rtLocalReceiver = rootParameters[RootParameterIndex(Object3dRootParameter::RtLocalShadowReceiver)];
    rtLocalReceiver.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    rtLocalReceiver.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL; rtLocalReceiver.Constants = {10, 0, 1};
    // ===============================
    D3D12_ROOT_SIGNATURE_DESC desc {};
    desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    desc.pParameters = rootParameters;
    desc.NumParameters = _countof(rootParameters);
    desc.pStaticSamplers = &staticSampler;
    desc.NumStaticSamplers = 1;

    // Serialize
    hr = D3D12SerializeRootSignature(
        &desc,
        D3D_ROOT_SIGNATURE_VERSION_1,
        &signatureBlob,
        &errorBlob);

    if (FAILED(hr)) {
        if (errorBlob) {
            Logger::Log(
                reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
        }
        assert(false);
    }

    // Create
    hr = dxCommon_->GetDevice()->CreateRootSignature(
        0,
        signatureBlob->GetBufferPointer(),
        signatureBlob->GetBufferSize(),
        IID_PPV_ARGS(&rootSignature));
    assert(SUCCEEDED(hr));
}
#pragma endregion
#pragma region
void SkinningObject3dManager::CreateGraphicsPipeline()
{
    std::array<D3D12_INPUT_ELEMENT_DESC, 3> inputElementDescs {};

    // ---------------------------------
    // Stream 0 : VertexData
    // ---------------------------------
    inputElementDescs[0].SemanticName = "POSITION";
    inputElementDescs[0].SemanticIndex = 0;
    inputElementDescs[0].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    inputElementDescs[0].InputSlot = 0;
    inputElementDescs[0].AlignedByteOffset = 0;
    inputElementDescs[0].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
    inputElementDescs[0].InstanceDataStepRate = 0;

    inputElementDescs[1].SemanticName = "TEXCOORD";
    inputElementDescs[1].SemanticIndex = 0;
    inputElementDescs[1].Format = DXGI_FORMAT_R32G32_FLOAT;
    inputElementDescs[1].InputSlot = 0;
    inputElementDescs[1].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
    inputElementDescs[1].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
    inputElementDescs[1].InstanceDataStepRate = 0;

    inputElementDescs[2].SemanticName = "NORMAL";
    inputElementDescs[2].SemanticIndex = 0;
    inputElementDescs[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    inputElementDescs[2].InputSlot = 0;
    inputElementDescs[2].AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
    inputElementDescs[2].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
    inputElementDescs[2].InstanceDataStepRate = 0;

    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc {};
    inputLayoutDesc.pInputElementDescs = inputElementDescs.data();
    inputLayoutDesc.NumElements = static_cast<UINT>(inputElementDescs.size());

    // ====== ・ｽ・ｽ・ｽX・ｽ^・ｽ・ｽ・ｽC・ｽU・ｽﾝ抵ｿｽ ======
    D3D12_RASTERIZER_DESC rasterizerDesc {};
    rasterizerDesc.CullMode = D3D12_CULL_MODE_BACK;
    rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;

    // ====== ・ｽf・ｽv・ｽX・ｽX・ｽe・ｽ・ｽ・ｽV・ｽ・ｽ・ｽﾝ抵ｿｽ ======
    D3D12_DEPTH_STENCIL_DESC depthStencilDesc {};
    depthStencilDesc.DepthEnable = TRUE;
    depthStencilDesc.StencilEnable = FALSE;
    depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;

    depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

    // ====== ・ｽV・ｽF・ｽ[・ｽ_・ｽ[・ｽﾌコ・ｽ・ｽ・ｽp・ｽC・ｽ・ｽ ======
    Microsoft::WRL::ComPtr<IDxcBlob> vertexShaderBlob = dxCommon_->LoadCompiledShader(L"resources/Shaders/3D/Object3D/Object3d.VS.hlsl");
    assert(vertexShaderBlob);

    // ====== PSO・ｽﾝ抵ｿｽ ======
    D3D12_GRAPHICS_PIPELINE_STATE_DESC baseDesc {};
    baseDesc.pRootSignature = rootSignature.Get();
    baseDesc.InputLayout = inputLayoutDesc;
    baseDesc.VS = { vertexShaderBlob->GetBufferPointer(), vertexShaderBlob->GetBufferSize() };
    baseDesc.RasterizerState = rasterizerDesc;
    baseDesc.DepthStencilState = depthStencilDesc;
    baseDesc.NumRenderTargets = 4;
    baseDesc.RTVFormats[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
    baseDesc.RTVFormats[1] = DXGI_FORMAT_R16G16B16A16_FLOAT;
    baseDesc.RTVFormats[2] = DXGI_FORMAT_R16G16B16A16_FLOAT;
    baseDesc.RTVFormats[3] = DXGI_FORMAT_R8G8B8A8_UNORM;
    baseDesc.DepthStencilState = depthStencilDesc;
    baseDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    baseDesc.SampleDesc.Count = 1;
    baseDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
    baseDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    // ・ｽu・ｽ・ｽ・ｽ・ｽ・ｽh・ｽﾝ抵ｿｽi・ｽﾆりあ・ｽ・ｽ・ｽ・ｽ・ｽﾈゑｿｽ・ｽﾅ擾ｿｽ・ｽ・ｽ・ｽ・ｽ・ｽj
    baseDesc.BlendState = CreateBlendDesc(kBlendModeNone);
    baseDesc.BlendState.IndependentBlendEnable = TRUE;
    baseDesc.BlendState.RenderTarget[2] = baseDesc.BlendState.RenderTarget[0];
    baseDesc.BlendState.RenderTarget[2].RenderTargetWriteMask = 0;
    baseDesc.BlendState.RenderTarget[3].RenderTargetWriteMask = 0;
    for (int i = 0; i < kCountOfBlendMode; ++i) {
        const auto blendMode = static_cast<BlendMode>(i);
        materialPipelineCache_.emplace(
            MakeSkinningPipelineKey(kDefaultSkinningPixelShader, blendMode),
            CreateMaterialPipeline(kDefaultSkinningPixelShader, blendMode));
    }
}
#pragma endregion

Microsoft::WRL::ComPtr<ID3D12PipelineState> SkinningObject3dManager::CreateMaterialPipeline(
    const std::string& pixelShaderPath, BlendMode blendMode)
{
    std::array<D3D12_INPUT_ELEMENT_DESC, 3> inputElementDescs {};
    inputElementDescs[0] = { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,
        D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
    inputElementDescs[1] = { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0,
        D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
    inputElementDescs[2] = { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0,
        D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };

    D3D12_RASTERIZER_DESC rasterizerDesc {};
    rasterizerDesc.CullMode = D3D12_CULL_MODE_BACK;
    rasterizerDesc.FillMode = D3D12_FILL_MODE_SOLID;

    D3D12_DEPTH_STENCIL_DESC depthStencilDesc {};
    depthStencilDesc.DepthEnable = TRUE;
    depthStencilDesc.StencilEnable = FALSE;
    depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

    const auto vertexShader = dxCommon_->LoadCompiledShader(
        L"resources/Shaders/3D/Object3D/Object3d.VS.hlsl");
    const auto pixelShader = dxCommon_->LoadCompiledShader(
        std::filesystem::path(pixelShaderPath).wstring());
    assert(vertexShader && pixelShader);

    D3D12_GRAPHICS_PIPELINE_STATE_DESC desc {};
    desc.pRootSignature = rootSignature.Get();
    desc.InputLayout = { inputElementDescs.data(), static_cast<UINT>(inputElementDescs.size()) };
    desc.VS = { vertexShader->GetBufferPointer(), vertexShader->GetBufferSize() };
    desc.PS = { pixelShader->GetBufferPointer(), pixelShader->GetBufferSize() };
    desc.RasterizerState = rasterizerDesc;
    desc.DepthStencilState = depthStencilDesc;
    desc.BlendState = CreateBlendDesc(blendMode);
    desc.BlendState.IndependentBlendEnable = TRUE;
    desc.BlendState.RenderTarget[2] = desc.BlendState.RenderTarget[0];
    desc.BlendState.RenderTarget[3] = desc.BlendState.RenderTarget[0];
    desc.BlendState.RenderTarget[3].BlendEnable = FALSE;
    desc.BlendState.RenderTarget[1] = desc.BlendState.RenderTarget[0];
    desc.BlendState.RenderTarget[1].BlendEnable = FALSE;
    desc.NumRenderTargets = 4;
    desc.RTVFormats[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
    desc.RTVFormats[1] = DXGI_FORMAT_R16G16B16A16_FLOAT;
    desc.RTVFormats[2] = DXGI_FORMAT_R16G16B16A16_FLOAT;
    desc.RTVFormats[3] = DXGI_FORMAT_R8G8B8A8_UNORM;
    if (pixelShaderPath.find("/Raytracing/") != std::string::npos) {
        desc.NumRenderTargets = 5;
        desc.RTVFormats[4] = DXGI_FORMAT_R32G32B32A32_FLOAT;
        if (pixelShaderPath.find("/Reflections") != std::string::npos || pixelShaderPath.find("/LocalShadows") != std::string::npos) {
            desc.NumRenderTargets = 7;
            desc.RTVFormats[5] = DXGI_FORMAT_R16G16B16A16_FLOAT;
            desc.RTVFormats[6] = DXGI_FORMAT_R32G32B32A32_FLOAT;
            for (uint32_t index = 5; index < 7; ++index) {
                desc.BlendState.RenderTarget[index].BlendEnable = FALSE;
                desc.BlendState.RenderTarget[index].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
            }
        }
        desc.BlendState.RenderTarget[4].BlendEnable = FALSE;
        desc.BlendState.RenderTarget[4].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    }
    if (pixelShaderPath.find("/LocalShadows") != std::string::npos) {
        desc.NumRenderTargets = 8; desc.RTVFormats[7] = DXGI_FORMAT_R16G16B16A16_FLOAT;
        desc.BlendState.RenderTarget[7].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    }
    desc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    desc.SampleDesc.Count = 1;
    desc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
    desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipeline;
    const HRESULT hr = dxCommon_->GetDevice()->CreateGraphicsPipelineState(
        &desc, IID_PPV_ARGS(&pipeline));
    assert(SUCCEEDED(hr));
    return pipeline;
}

void SkinningObject3dManager::CreateComputeRootSignature()
{
    HRESULT hr;

D3D12_ROOT_PARAMETER rootParameters[5] = {};

    // t0 : MatrixPalette
    D3D12_DESCRIPTOR_RANGE matrixPaletteRange = {};
    matrixPaletteRange.BaseShaderRegister = 0;
    matrixPaletteRange.NumDescriptors = 1;
    matrixPaletteRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    matrixPaletteRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    rootParameters[0].DescriptorTable.pDescriptorRanges = &matrixPaletteRange;
    rootParameters[0].DescriptorTable.NumDescriptorRanges = 1;

    // t1 : InputVertices
    D3D12_DESCRIPTOR_RANGE inputVertexRange = {};
    inputVertexRange.BaseShaderRegister = 1;
    inputVertexRange.NumDescriptors = 1;
    inputVertexRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    inputVertexRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    rootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    rootParameters[1].DescriptorTable.pDescriptorRanges = &inputVertexRange;
    rootParameters[1].DescriptorTable.NumDescriptorRanges = 1;

    // t2 : Influences
    D3D12_DESCRIPTOR_RANGE influenceRange = {};
    influenceRange.BaseShaderRegister = 2;
    influenceRange.NumDescriptors = 1;
    influenceRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    influenceRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    rootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    rootParameters[2].DescriptorTable.pDescriptorRanges = &influenceRange;
    rootParameters[2].DescriptorTable.NumDescriptorRanges = 1;

    // u0 : OutputVertices
    D3D12_DESCRIPTOR_RANGE outputVertexRange = {};
    outputVertexRange.BaseShaderRegister = 0;
    outputVertexRange.NumDescriptors = 1;
    outputVertexRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
    outputVertexRange.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    rootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    rootParameters[3].DescriptorTable.pDescriptorRanges = &outputVertexRange;
    rootParameters[3].DescriptorTable.NumDescriptorRanges = 1;

    // b0 : SkinningInformation
    rootParameters[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    rootParameters[4].Descriptor.ShaderRegister = 0;


    ///////////////////////////
    D3D12_ROOT_SIGNATURE_DESC desc = {};
    desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
    desc.pParameters = rootParameters;
    desc.NumParameters = _countof(rootParameters);

    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;

    hr = D3D12SerializeRootSignature(
        &desc,
        D3D_ROOT_SIGNATURE_VERSION_1,
        &signatureBlob,
        &errorBlob);

    if (FAILED(hr)) {
        if (errorBlob) {
            Logger::Log(reinterpret_cast<char*>(errorBlob->GetBufferPointer()));
        }
        assert(false);
    }

    hr = dxCommon_->GetDevice()->CreateRootSignature(
        0,
        signatureBlob->GetBufferPointer(),
        signatureBlob->GetBufferSize(),
        IID_PPV_ARGS(&computeRootSignature_));
    assert(SUCCEEDED(hr));
}

void SkinningObject3dManager::CreateComputePipeline()
{
    HRESULT hr;

    Microsoft::WRL::ComPtr<IDxcBlob> computeShaderBlob = dxCommon_->LoadCompiledShader(L"resources/Shaders/3D/Object3D/Skinning.CS.hlsl");
    assert(computeShaderBlob);

    D3D12_COMPUTE_PIPELINE_STATE_DESC desc = {};
    desc.pRootSignature = computeRootSignature_.Get();
    desc.CS.pShaderBytecode = computeShaderBlob->GetBufferPointer();
    desc.CS.BytecodeLength = computeShaderBlob->GetBufferSize();

    hr = dxCommon_->GetDevice()->CreateComputePipelineState(&desc,IID_PPV_ARGS(&computePipelineState_));assert(SUCCEEDED(hr));
}



void SkinningObject3dManager::Finalize()
{
    instance_.reset();
}
