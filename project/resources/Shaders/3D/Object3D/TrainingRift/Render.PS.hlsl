#include "../Object3d.hlsli"

ConstantBuffer<Material> wallMaterial : register(b0);

struct PixelInput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
    float3 worldPosition : POSITION0;
    nointerpolation float4 rift : TEXCOORD1;
};

struct PixelOutput
{
    float4 color : SV_Target0;
    float4 encodedNormal : SV_Target1;
    float4 indirectColor : SV_Target2;
    float4 surfaceMaterial : SV_Target3;
};

PixelOutput main(PixelInput input)
{
    const float progress = saturate(input.rift.x);
    float3 color = wallMaterial.color.rgb;
    if (progress > 0.0f) {
        const float kPi = 3.14159265f;
        const float kClipStartProgress = 0.14f;
        const float2 localPosition = (input.texcoord - 0.5f) * 2.0f * input.rift.zw;
        const float elapsedSeconds = input.rift.y;
        const float distortion = saturate(sin(kPi * progress));
        const float2 wave = float2(
            4.0f * sin(localPosition.y * 0.16f - elapsedSeconds * 12.0f) +
                1.2f * sin(localPosition.y * 0.35f + elapsedSeconds * 18.0f),
            2.8f * sin(localPosition.x * 0.17f + elapsedSeconds * 10.0f));

        // A nearly vertical seam stretches first, then tears open at the sides.
        const float2 radii = float2(
            lerp(0.7f, 66.0f, smoothstep(kClipStartProgress, 1.0f, progress)),
            lerp(5.0f, 49.0f, smoothstep(0.0f, 0.79f, progress)));
        const float2 scaledPosition = (localPosition + wave * distortion) / radii;
        const float angle = atan2(scaledPosition.y, scaledPosition.x + 0.0001f);
        const float jaggedRadius = 1.0f + 0.064f * sin(7.0f * angle + 0.7f)
            + 0.041f * sin(13.0f * angle + 2.1f)
            + 0.045f * distortion * sin(9.0f * angle - elapsedSeconds * 14.0f);
        const float edgeDistance = (length(scaledPosition) - jaggedRadius) * min(radii.x, radii.y);
        const float pixelWidth = max(0.35f, fwidth(edgeDistance));

        if (progress >= kClipStartProgress) {
            clip(edgeDistance);
        }

        const float distanceToEdge = abs(edgeDistance);
        const float core = 1.0f - smoothstep(0.0f, 2.2f + pixelWidth, distanceToEdge);
        const float halo = exp(-distanceToEdge * 0.18f);
        const float ripple = 0.5f + 0.5f * sin(distanceToEdge * 0.53f - elapsedSeconds * 21.0f + angle * 3.0f);
        const float ripples = ripple * ripple * exp(-distanceToEdge * 0.085f) * distortion;
        const float intensity = smoothstep(0.0f, kClipStartProgress, progress);
        color += intensity * (
            core * float3(0.92f, 2.35f, 3.8f) +
            halo * float3(0.10f, 0.57f, 1.08f) +
            ripples * float3(0.28f, 0.12f, 0.60f));
    }

    PixelOutput output = (PixelOutput)0;
    output.color = float4(color, 1.0f);
    output.encodedNormal = float4(normalize(input.normal) * 0.5f + 0.5f, input.position.z);
    return output;
}
