#include "../Fullscreen.hlsli"

cbuffer CloudFrame : register(b0)
{
    row_major float4x4 inverseViewProjection;
    float4 cameraAndDistance;
    float4 layerAndDensity;
    float4 sunAndIntensity;
    float4 sunColor;
    float4 shapeControls; // noise scale, detail scale, base variation, base softness
    float4 samplingControls; // view samples, light samples, light absorption
    float4 entryPlane; // xyz: forward normal, w: distance from camera (zero disables clipping)
};
Texture3D<float4> cloudNoise : register(t0);
Texture2D<float> sceneDepth : register(t1);
SamplerState wrapSampler : register(s0);

float Density(float3 position)
{
    float altitude = (position.y - layerAndDensity.x) / (layerAndDensity.y - layerAndDensity.x);
    if (altitude <= 0.0f || altitude >= 1.0f) { return 0.0f; }
    float3 uv = position * float3(0.00040f, 0.00037f, 0.00040f) * shapeControls.x + float3(0.18f, 0.25f, 0.61f);
    float4 shape = cloudNoise.SampleLevel(wrapSampler, uv, 0);
    float cells = dot(shape.gba, float3(0.71f, 0.20f, 0.09f));
    // Keep the lower tips at cell centers and lift the gaps between them.
    float lobes = dot(shape.gba, float3(0.24f, 0.58f, 0.18f));
    float baseHeight = saturate(0.86f - lobes) * shapeControls.z;
    float baseProfile = smoothstep(baseHeight, baseHeight + shapeControls.w, altitude);
    float profile = baseProfile * (1.0f - smoothstep(0.46f, 1.0f, altitude));
    float threshold = 0.66f + (0.5f - layerAndDensity.w) * 1.32f;
    float volume = shape.r * 0.54f + cells * 0.78f - threshold - (1.0f - profile) * 0.32f;
    if (volume <= 0.0f) { return 0.0f; }
    float4 erosion = cloudNoise.SampleLevel(wrapSampler, uv * shapeControls.y, 0);
    float detail = dot(erosion.rgb, float3(0.52f, 0.31f, 0.17f));
    return saturate((volume - (0.5f - detail) * 0.24f - 0.032f) * 6.5f) * profile;
}

float SunVisibility(float3 position, float3 toSun)
{
    int lightSampleCount = int(samplingControls.y);
    float opticalDepth = 0.0f;
    if (lightSampleCount == 3) {
        // Preserve the original three intervals for the default preset.
        opticalDepth = 18.0f * Density(position + toSun * 9.0f);
        opticalDepth += 44.0f * Density(position + toSun * 40.0f);
        opticalDepth += 96.0f * Density(position + toSun * 110.0f);
    } else {
        const float kLightDistance = 158.0f;
        float start = 0.0f;
        [loop]
        for (int index = 1; index <= lightSampleCount; ++index) {
            float fraction = float(index) / lightSampleCount;
            float end = kLightDistance * fraction * fraction;
            opticalDepth += (end - start) * Density(position + toSun * ((start + end) * 0.5f));
            start = end;
        }
    }
    return exp(-opticalDepth * layerAndDensity.z * samplingControls.z);
}

float4 main(VertexShaderOutput input) : SV_Target0
{
    uint width, height;
    sceneDepth.GetDimensions(width, height);
    int2 pixel = int2(input.position.xy) * 2;
    float depth = 1.0f;
    [unroll]
    for (int index = 0; index < 4; ++index) {
        int2 address = min(pixel + int2(index & 1, index >> 1), int2(width, height) - 1);
        depth = min(depth, sceneDepth.Load(int3(address, 0)));
    }
    float2 ndc = input.texcoord * float2(2, -2) + float2(-1, 1);
    float4 relative = mul(float4(ndc, depth, 1), inverseViewProjection);
    float3 ray = normalize(relative.xyz);
    float limit = cameraAndDistance.w;
    if (depth < 1.0f) { limit = min(limit, length(relative.xyz) / max(relative.w, 0.000001f)); }

    float3 origin = cameraAndDistance.xyz;
    float startDistance = 0.0f;
    float endDistance = limit;
    if (abs(ray.y) < 0.00001f) {
        if (origin.y < layerAndDensity.x || origin.y > layerAndDensity.y) { return 0.0f; }
    } else {
        float2 intersections = (layerAndDensity.xy - origin.y) / ray.y;
        startDistance = max(0.0f, min(intersections.x, intersections.y));
        endDistance = min(limit, max(intersections.x, intersections.y));
    }
    if (entryPlane.w > 0.0f) {
        float forwardRate = dot(ray, entryPlane.xyz);
        if (forwardRate <= 0.0f) { return 0.0f; }
        startDistance = max(startDistance, entryPlane.w / forwardRate);
    }
    if (endDistance <= startDistance) { return 0.0f; }

    int sampleCount = int(samplingControls.x);
    float stepLength = (endDistance - startDistance) / sampleCount;
    // Each 4x4 block covers all sixteen offsets, even with temporal filtering disabled.
    const uint kBayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    uint2 tile = uint2(input.position.xy) & 3u;
    float jitter = (kBayer[tile.x + 4 * tile.y] + 0.5f) / 16.0f;
    float3 toSun = normalize(sunAndIntensity.xyz + float3(0, 0.0001f, 0));
    float forwardGlow = pow(saturate(dot(ray, toSun)), 12.0f);
    float3 sunlight = sunColor.rgb * clamp(sunAndIntensity.w, 0.0f, 1.5f) * (1.05f + 0.55f * forwardGlow);
    float transmittance = 1.0f;
    float3 scattered = 0.0f;
    [loop]
    for (int index = 0; index < sampleCount; ++index) {
        float distance = startDistance + (index + jitter) * stepLength;
        float3 position = origin + ray * distance;
        float density = Density(position);
        if (density <= 0.001f) { continue; }
        float altitude = saturate((position.y - layerAndDensity.x) / (layerAndDensity.y - layerAndDensity.x));
        float3 skyLight = lerp(float3(0.10f, 0.20f, 0.38f), float3(0.49f, 0.68f, 0.91f), altitude);
        float3 light = skyLight + sunlight * SunVisibility(position, toSun);
        float haze = smoothstep(min(1300.0f, cameraAndDistance.w * 0.5f), cameraAndDistance.w, distance);
        light = lerp(light, float3(0.55f, 0.76f, 0.93f), haze * 0.78f);
        float extinction = density * layerAndDensity.z * (1.0f - haze * haze);
        float opacity = 1.0f - exp(-extinction * stepLength);
        scattered += transmittance * opacity * light;
        transmittance *= 1.0f - opacity;
        if (transmittance < 0.015f) { break; }
    }
    return float4(scattered, 1.0f - transmittance);
}
