#include "../Object3d.hlsli"

ConstantBuffer<Material> materialParameters : register(b0);
ConstantBuffer<Camera> camera : register(b2);

struct PixelShaderOutput
{
    float4 color : SV_Target0;
    float4 encodedNormal : SV_Target1;
    float4 indirectColor : SV_Target2;
    float4 surfaceMaterial : SV_Target3;
};

PixelShaderOutput main(VertexShaderOutput input)
{
    float3 normal = normalize(input.normal);
    float3 viewDirection = normalize(camera.worldPosition - input.worldPosition);
    float facing = saturate(dot(normal, viewDirection));
    float radiusSquared = 1.0f - facing * facing;
    float approach = saturate(materialParameters.specularStrength);
    float flash = saturate(materialParameters.specularStrength - 1.0f);
    float3 body = lerp(materialParameters.color.rgb * 5.0f + float3(0.0f, 0.025f, 0.01f),
        float3(1.5f, 0.18f, 2.8f), approach);
    float3 heat = lerp(float3(2.2f, 0.52f, 0.12f), float3(1.4f, 0.8f, 2.0f), approach);
    float3 emission = body + heat * exp2(-5.0f * radiusSquared) + 5.0f * exp2(-17.0f * radiusSquared);
    float opacity = smoothstep(0.0f, 0.75f, facing) * saturate(materialParameters.color.a);

    PixelShaderOutput output = (PixelShaderOutput)0;
    output.color = float4(emission * (1.0f + flash * 0.6f), opacity);
    output.encodedNormal = float4(normal * 0.5f + 0.5f, input.position.z);
    return output;
}
