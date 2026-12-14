struct VertexShaderOutput
{
    float4 position : SV_POSITION;
    float3 texcoord : TEXCOORD0;
};

struct VertexShaderInput
{
    float4 position : POSITION0;
};

struct TransformationMatrix
{
    float4x4 WVP;
    float4 cloudView;
    float4 skySettings;
};
