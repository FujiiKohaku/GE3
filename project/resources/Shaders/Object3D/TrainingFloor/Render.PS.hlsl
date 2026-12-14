#include "../Object3d.hlsli"

ConstantBuffer<Material> floorMaterial : register(b0);

struct PixelOutput
{
    float4 color : SV_Target0;
    float4 encodedNormal : SV_Target1;
    float4 indirectColor : SV_Target2;
    float4 surfaceMaterial : SV_Target3;
};

float GridCoverage(float2 coordinates, float halfLineWidth)
{
    const float2 pixelFootprint = max(fwidth(coordinates), float2(0.0001f, 0.0001f));
    const float2 distanceToLine = abs(frac(coordinates + 0.5f) - 0.5f);
    const float2 coverage = saturate((halfLineWidth + 0.5f * pixelFootprint - distanceToLine) / pixelFootprint);
    // Fade each direction before adjacent lines become too close to resolve.
    const float2 resolved = 1.0f - smoothstep(0.10f, 0.42f, pixelFootprint);
    return max(coverage.x * resolved.x, coverage.y * resolved.y);
}

PixelOutput main(VertexShaderOutput input)
{
    const float majorGrid = GridCoverage(input.texcoord, 0.025f);
    const float minorGrid = GridCoverage(input.texcoord * 4.0f, 0.020f);
    float3 color = lerp(floorMaterial.color.rgb, float3(0.032f, 0.099f, 0.16f), minorGrid * 0.36f);
    color = lerp(color, float3(0.060f, 0.20f, 0.30f), majorGrid * 0.66f);

    PixelOutput output = (PixelOutput)0;
    output.color = float4(color, 1.0f);
    output.encodedNormal = float4(normalize(input.normal) * 0.5f + 0.5f, input.position.z);
    return output;
}
