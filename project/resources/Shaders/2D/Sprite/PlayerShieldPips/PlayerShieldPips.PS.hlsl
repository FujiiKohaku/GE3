#include "../Common/SpritePixelCommon.hlsli"

float HexDistance(float2 p)
{
    float2 q = abs(p);
    return max(q.y, dot(q, float2(0.8660254f, 0.5f)));
}

float4 main(SpriteVertexOutput input) : SV_Target0
{
    const float pipCount = 4.0f;
    // 元のピップ寸法（outer=8.5, inner=6.5, spacing=25, bottomY=37.5, centerX=-49/-57）を維持しつつ、
    // QTE時のポップ拡大とショックリング演出だけスケーリングする。
    const float scale = min(gEffect.spriteSize.x, gEffect.spriteSize.y) / 192.0f;
    const float pipSpacing = 25.0f * scale;
    const float bottomPipY = 37.5f * scale;
    const float outerRadius = 8.5f * scale;
    const float innerRadius = 6.5f * scale;
    const float inkRadius = 10.2f * scale;

    const float2 position = (input.texcoord - 0.5f) * gEffect.spriteSize;
    const float burstT = saturate(gEffect.strength);
    const float qteHighlight = saturate(gEffect.phase);
    const bool isQteMode = gEffect.speed > 0.5f;
    const float pulse = 0.5f + 0.5f * sin(gFrame.elapsedTime * 14.0f);

    float3 outColor = float3(0.0f, 0.0f, 0.0f);
    float outAlpha = 0.0f;

    [unroll]
    for (int i = 0; i < 4; ++i) {
        const float index = (float)i;
        // 下から数える。中央2つだけ少し左へ寄せて緩い弧を作る。
        const float centerX = ((i == 0 || i == 3) ? -49.0f : -57.0f) * scale;
        const float centerY = bottomPipY - index * pipSpacing;
        const float2 local = position - float2(centerX, centerY);

        const float hexDist = HexDistance(local);
        const float edge = max(fwidth(hexDist), 0.5f);

        const float fill = saturate(gEffect.threshold * pipCount - index);
        const float trailFill = saturate(gEffect.amplitude * pipCount - index);
        const float pipMidpoint = (index + 0.5f) / pipCount;
        const bool isRecentlyLost = (pipMidpoint >= gEffect.direction.x && pipMidpoint < gEffect.direction.y && burstT > 0.001f);
        const bool isEmptySlot = (fill < 0.999f);

        // 通常プレイ時：元のシンプルな六角ピップ描画
        if (!isQteMode) {
            const float coverage = 1.0f - smoothstep(outerRadius - edge, outerRadius + edge, hexDist);
            if (coverage <= 0.001f) { continue; }
            const float interior = 1.0f - smoothstep(innerRadius - edge, innerRadius + edge, hexDist);
            const float fillY = lerp(7.0f * scale, -7.0f * scale, fill);
            const float waterline = smoothstep(fillY - 0.7f, fillY + 0.7f, local.y);
            const float filled = fill >= 1.0f ? 1.0f : waterline * step(0.0001f, fill);
            const float3 cyan = gMaterial.color.rgb;
            const float3 fillColor = fill >= 1.0f ? cyan : cyan * 0.60f;
            float3 color = lerp(float3(0.035f, 0.075f, 0.13f), fillColor, interior * filled);
            if (isRecentlyLost) {
                color = lerp(color, float3(0.88f, 0.98f, 1.0f), interior * burstT);
            }
            outColor = lerp(outColor, color, coverage);
            outAlpha = max(outAlpha, coverage);
            continue;
        }

        // --- QTE時のみ：消費ピップのショックリング＋赤いダメージ残像＋警告リム強調 ---
        if (isRecentlyLost) {
            const float ringAge = 1.0f - burstT;
            const float easeOut = 1.0f - (1.0f - ringAge) * (1.0f - ringAge);
            const float shockR = lerp(outerRadius * 1.05f, outerRadius * 2.65f, easeOut);
            const float shockWidth = lerp(2.6f, 0.9f, ringAge) * scale;
            const float shockDist = abs(hexDist - shockR) - shockWidth;
            const float shockMask = (1.0f - smoothstep(-edge, edge, shockDist)) * (1.0f - ringAge) * 0.96f;
            const float3 shockCol = lerp(float3(1.0f, 0.28f, 0.14f), float3(1.0f, 0.95f, 0.80f), saturate(burstT * 1.4f - 0.35f));
            outColor = lerp(outColor, shockCol, shockMask);
            outAlpha = max(outAlpha, shockMask);
        }

        const float inkMask = 1.0f - smoothstep(inkRadius - edge, inkRadius + edge, hexDist);
        if (inkMask <= 0.001f) { continue; }

        const float outerMask = 1.0f - smoothstep(outerRadius - edge, outerRadius + edge, hexDist);
        const float innerMask = 1.0f - smoothstep(innerRadius - edge, innerRadius + edge, hexDist);
        const float rimMask = saturate(outerMask - innerMask);

        const float fillY = lerp(innerRadius, -innerRadius, fill);
        const float waterline = smoothstep(fillY - 0.7f, fillY + 0.7f, local.y);
        const float filledMask = fill >= 0.999f ? 1.0f : waterline * step(0.0001f, fill);

        const float trailY = lerp(innerRadius, -innerRadius, trailFill);
        const float trailWaterline = smoothstep(trailY - 0.7f, trailY + 0.7f, local.y);
        const float trailFilled = trailFill >= 0.999f ? 1.0f : trailWaterline * step(0.0001f, trailFill);
        const float lostBandMask = saturate(trailFilled - filledMask);

        const float sheen = smoothstep(-innerRadius, innerRadius, -local.y + local.x * 0.35f) * 0.22f;
        const float3 activeCol = gMaterial.color.rgb;
        const float3 filledColor = (fill >= 0.999f ? activeCol : activeCol * 0.68f) + sheen * float3(0.75f, 0.95f, 1.0f);

        const float3 emptyBg = float3(0.032f, 0.050f, 0.088f);
        const float warnStrength = isEmptySlot ? max(isRecentlyLost ? burstT : 0.0f, qteHighlight * (0.55f + 0.45f * pulse)) : 0.0f;
        const float3 emptyTint = lerp(emptyBg, float3(0.34f, 0.06f, 0.05f), warnStrength * 0.88f);

        const float hotFlash = isRecentlyLost ? smoothstep(0.65f, 1.0f, burstT) : 0.0f;
        const float3 damageColor = lerp(float3(1.0f, 0.26f, 0.14f), float3(1.0f, 0.96f, 0.82f), hotFlash);

        float3 rimColor = isEmptySlot
            ? lerp(float3(0.45f, 0.24f, 0.26f), float3(1.0f, 0.34f, 0.20f), saturate(0.45f + warnStrength * 0.55f))
            : lerp(activeCol, float3(1.0f, 1.0f, 1.0f), 0.32f);
        if (isRecentlyLost) {
            rimColor = lerp(rimColor, float3(1.0f, 0.95f, 0.80f), hotFlash);
        }

        float3 pipColor = float3(0.012f, 0.025f, 0.052f);
        pipColor = lerp(pipColor, rimColor, outerMask);

        float3 interiorColor = emptyTint;
        interiorColor = lerp(interiorColor, damageColor, lostBandMask);
        interiorColor = lerp(interiorColor, filledColor, filledMask);
        if (isRecentlyLost && lostBandMask < 0.01f && fill < 0.999f) {
            interiorColor = lerp(interiorColor, float3(1.0f, 0.30f, 0.16f), burstT * 0.45f);
        }
        pipColor = lerp(pipColor, interiorColor, innerMask);
        pipColor = lerp(pipColor, rimColor, rimMask * 0.35f);

        outColor = lerp(outColor, pipColor, inkMask);
        outAlpha = max(outAlpha, inkMask);
    }

    if (outAlpha <= 0.001f) { discard; }
    return float4(outColor, saturate(outAlpha) * gMaterial.color.a);
}
