#include "../Object3d.hlsli"

ConstantBuffer<TransformationMatrix> transformation : register(b0);
cbuffer RiftParameters : register(b1)
{
    float4 riftParameters; // Opening progress, elapsed seconds, wall half-width and half-height.
};

struct VertexInput
{
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};

struct VertexOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
    float3 worldPosition : POSITION0;
    nointerpolation float4 rift : TEXCOORD1;
};

VertexOutput main(VertexInput input)
{
    VertexOutput output;
    output.position = mul(input.position, transformation.WVP);
    output.texcoord = input.texcoord;
    output.normal = normalize(mul(input.normal, (float3x3)transformation.WorldInverseTranspose));
    // The shared fog-mask pixel shader expects the standard Object3d output.
    output.worldPosition = mul(input.position, transformation.World).xyz;
    output.rift = riftParameters;
    return output;
}
