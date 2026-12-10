#include "../Common/SpritePixelCommon.hlsli"
#include "../Common/ReticleStyle.hlsli"

static const float kPi = 3.14159265359f;
static const float kDotCount = 24.0f;
static const float kOutlineWidthPixels = kReticleOutlineWidthPixels;
static const float3 kLowHeatColor = float3(1.0f, 0.62f, 0.02f);
static const float3 kMidHeatColor = float3(1.0f, 0.32f, 0.02f);
static const float3 kOverheatColor = float3(1.0f, 0.08f, 0.04f);
static const float3 kAssaultSwitchColor = float3(1.0f, 0.38f, 0.06f);

float4 main(SpriteVertexOutput input) : SV_Target0
{
    float switchPulse = saturate(gEffect.amplitude);
    float2 position = (input.texcoord - 0.5f) * gEffect.spriteSize / (1.0f + 0.20f * switchPulse);
    switchPulse *= 2.0f - switchPulse;
    float radius = length(position);
    float angle = atan2(position.x, -position.y);
    float progress = frac(angle / (2.0f * kPi) + 1.0f);
    float heatRatio = saturate(gEffect.threshold);
    bool isOverheated = gEffect.strength > 0.5f;
    float readyFlash = saturate(gEffect.phase);
    float dotIndex = floor(progress * kDotCount + 0.5f);
    float dotAngle = dotIndex * (2.0f * kPi / kDotCount);
    float2 dotPosition = float2(sin(dotAngle), -cos(dotAngle)) * 40.0f;
    float dotDistance = length(position - dotPosition);
    float lineDistance = abs(radius - 34.0f) - (1.1f + 0.9f * switchPulse);
    float dotMask = 1.0f - smoothstep(1.5f, 2.3f, dotDistance);
    float lineMask = ReticleStrokeMask(lineDistance);
    float dotOutlineMask = 1.0f - smoothstep(
        1.5f + kOutlineWidthPixels, 2.3f + kOutlineWidthPixels, dotDistance);
    float lineOutlineMask = ReticleOutlineMask(lineDistance);
    float activeDotCount = ceil(heatRatio * kDotCount);
    float isDotActive = 0.0f;
    if (heatRatio > 0.0f && fmod(dotIndex, kDotCount) < activeDotCount) {
        isDotActive = 1.0f;
    }
    float isLineActive = 0.0f;
    if (heatRatio > 0.0f && progress <= heatRatio) {
        isLineActive = 1.0f;
    }
    float3 heatColor = lerp(kLowHeatColor,
        kMidHeatColor, saturate(heatRatio * 2.0f));
    if (heatRatio > 0.5f) {
        heatColor = lerp(kMidHeatColor,
            kOverheatColor, (heatRatio - 0.5f) * 2.0f);
    }
    float pulse = 1.0f;
    if (isOverheated) {
        heatColor = kOverheatColor;
        pulse = 0.65f + 0.35f * sin(gFrame.elapsedTime * 12.0f);
    }
    float activeMask = max(dotMask * isDotActive, lineMask * isLineActive);
    float trackMask = max(dotMask * 0.80f, lineMask * 0.85f);
    float alpha = max(lerp(trackMask, max(dotMask, lineMask), switchPulse), activeMask * pulse);
    alpha = max(alpha, max(dotMask, lineMask) * readyFlash);
    float3 color = lerp(float3(1.0f, 1.0f, 1.0f), kAssaultSwitchColor, switchPulse);
    if (activeMask > 0.0f) {
        color = lerp(heatColor, color, switchPulse);
    }
    float centerMask = ReticleStrokeMask(radius - 0.5f);
    float2 aimPosition = RotateReticleAim(position, gEffect.speed);
    if (isOverheated) {
        // Rotate only the center sight; the heat gauge keeps its position.
        aimPosition = float2(aimPosition.x + aimPosition.y, aimPosition.y - aimPosition.x) * 0.70710678f;
    }
    float2 absolutePosition = abs(aimPosition);
    float2 innerMask = smoothstep(6.0f, 7.0f, absolutePosition);
    float2 innerOutlineMask = smoothstep(
        6.0f - kOutlineWidthPixels, 7.0f - kOutlineWidthPixels, absolutePosition);
    if (isOverheated) {
        innerMask = float2(1.0f, 1.0f);
        innerOutlineMask = float2(1.0f, 1.0f);
    }
    float horizontalMask = ReticleStrokeMask(absolutePosition.y) *
        innerMask.x *
        (1.0f - smoothstep(14.0f, 15.0f, absolutePosition.x));
    float verticalMask = ReticleStrokeMask(absolutePosition.x) *
        innerMask.y *
        (1.0f - smoothstep(14.0f, 15.0f, absolutePosition.y));
    float aimMask = max(centerMask, max(horizontalMask, verticalMask));
    float frameAlpha = alpha * (1.0f - aimMask);
    alpha = aimMask + frameAlpha;
    if (alpha > 0.0f) {
        color = (float3(1.0f, 1.0f, 1.0f) * aimMask + color * frameAlpha) / alpha;
    }
    float centerOutlineMask = ReticleOutlineMask(radius - 0.5f);
    float horizontalOutlineMask = ReticleOutlineMask(absolutePosition.y) *
        innerOutlineMask.x *
        (1.0f - smoothstep(14.0f + kOutlineWidthPixels, 15.0f + kOutlineWidthPixels, absolutePosition.x));
    float verticalOutlineMask = ReticleOutlineMask(absolutePosition.x) *
        innerOutlineMask.y *
        (1.0f - smoothstep(14.0f + kOutlineWidthPixels, 15.0f + kOutlineWidthPixels, absolutePosition.y));
    float outlineMask = max(max(dotOutlineMask, lineOutlineMask),
        max(centerOutlineMask, max(horizontalOutlineMask, verticalOutlineMask)));
    // Composite the visible strokes over a black outline using straight alpha.
    return ComposeReticleColor(color, alpha, outlineMask);
}
