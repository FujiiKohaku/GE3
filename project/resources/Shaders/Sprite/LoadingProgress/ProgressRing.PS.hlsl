#include "../Common/SpritePixelCommon.hlsli"

static const float2 kCenter = float2(640.0f, 335.0f);
static const float kRadius = 115.0f;
static const float kHalfStroke = 2.55f;
static const float kHaloWidth = 14.0f;
static const float kTurnRadians = 6.28318530718f;
static const float3 kRingTrack = float3(0.022f, 0.073f, 0.118f);
static const float3 kRingAmber = float3(1.0f, 0.590f, 0.226f);

float4 main(SpriteVertexOutput input) : SV_Target0
{
    float3 color = gTexture.Sample(gSampler, input.texcoord).rgb;
    float2 offset = input.texcoord * gEffect.spriteSize - kCenter;
    float distanceFromRing = abs(length(offset) - kRadius);
    if (distanceFromRing > kHaloWidth) {
        return float4(color, 1.0f);
    }

    float progress = saturate(gEffect.threshold);
    float stroke = 1.0f - smoothstep(kHalfStroke - 0.55f, kHalfStroke + 0.55f, distanceFromRing);
    float filled = 0.0f;
    if (progress >= 1.0f) {
        filled = 1.0f;
    } else if (progress > 0.0f) {
        // Twelve o'clock is zero; the angle increases clockwise in screen space.
        float turn = frac(atan2(offset.x, -offset.y) / kTurnRadians + 1.0f);
        filled = 1.0f - smoothstep(progress - 0.0007f, progress + 0.0007f, turn);
    }
    color = lerp(color, lerp(kRingTrack, kRingAmber, filled), stroke);
    float halo = 1.0f - smoothstep(kHalfStroke, kHaloWidth, distanceFromRing);
    color += kRingAmber * (halo * halo * filled * 0.065f);

    if (progress > 0.0f && progress < 1.0f) {
        float angle = progress * kTurnRadians;
        float2 tip = kRadius * float2(sin(angle), -cos(angle));
        float tipDistance = length(offset - tip);
        float tipGlow = 1.0f - smoothstep(4.0f, kHaloWidth, tipDistance);
        float tipCore = 1.0f - smoothstep(5.25f, 6.35f, tipDistance);
        color += kRingAmber * (tipGlow * tipGlow * 0.12f);
        color = lerp(color, kRingAmber, tipCore);
    }
    return float4(color, 1.0f);
}
