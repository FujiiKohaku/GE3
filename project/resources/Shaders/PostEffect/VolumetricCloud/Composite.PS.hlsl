#include "../Fullscreen.hlsli"

Texture2D<float> sceneDepth : register(t1);
Texture2D<float4> sceneColor : register(t2);
Texture2D<float4> cloudLayer : register(t3);
SamplerState clampSampler : register(s1);

float4 main(VertexShaderOutput input) : SV_Target0
{
    int2 pixel = int2(input.position.xy);
    float4 scene = sceneColor.Load(int3(pixel, 0));
    float4 cloud;
    // Use the conservative depth-tested sample on geometry to avoid sky bleeding into silhouettes.
    if (sceneDepth.Load(int3(pixel, 0)) < 1.0f) {
        cloud = cloudLayer.Load(int3(pixel / 2, 0));
    } else {
        uint width, height;
        cloudLayer.GetDimensions(width, height);
        // A sliding four-texel box cancels the complete Bayer period.
        // Pair adjacent weights using the hardware bilinear sampler.
        float2 size = float2(width, height);
        float2 position = input.texcoord * size;
        float2 center = floor(position) + 0.5f;
        float2 fraction = frac(position);
        float2 left = 2.0f - fraction;
        float2 right = 1.0f + fraction;
        float2 offsets[3] = { -2.0f + rcp(left), float2(0, 0), 2.0f - rcp(right) };
        float2 weights[3] = { left, float2(1, 1), right };
        cloud = 0.0f;
        [unroll]
        for (int y = 0; y < 3; ++y) {
            [unroll]
            for (int x = 0; x < 3; ++x) {
                float2 uv = (center + float2(offsets[x].x, offsets[y].y)) / size;
                cloud += cloudLayer.SampleLevel(clampSampler, uv, 0) * weights[x].x * weights[y].y;
            }
        }
        cloud *= 0.0625f;
    }
    return float4(scene.rgb * (1.0f - cloud.a) + cloud.rgb, scene.a);
}
