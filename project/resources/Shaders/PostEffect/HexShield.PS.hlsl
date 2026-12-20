#include "Fullscreen.hlsli"

Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

// 六角形距離関数
float HexDist(float2 p)
{
    p = abs(p);
    float c = dot(p, normalize(float2(1.0f, 1.7320508f)));
    return max(c, p.x);
}
//
float4 HexGrid(float2 uv, float scale)
{
    uv *= scale;
    float2 r = float2(1.0f, 1.7320508f);
    float2 h = r * 0.5f;

    float2 a = uv - r * floor(uv / r);
    float2 b = (uv - h) - r * floor((uv - h) / r);

    float2 gv = (length(a - h) < length(b - h)) ? a - h : b - h;

    float d = HexDist(gv);
    float edge = smoothstep(0.42f, 0.46f, d) - smoothstep(0.46f, 0.50f, d);

    return float4(gv, d, edge);
}

float4 main(VertexShaderOutput input) : SV_TARGET
{
    float2 uv = input.texcoord;

    // customParameter0: バイザー縁ハニカム強度（0〜1）
    // customParameter1: 弾き（デフレクト）波紋パルス（0〜1）
    // customParameter2: 耐久低下による警戒色ブレンド（0=シアン, 1=マゼンタ警戒）
    float shieldPower = (customParameter0 > 0.0001f) ? saturate(customParameter0) : saturate(vignetteStrength);
    float deflectPulse = saturate(customParameter1);
    float dangerBlend = saturate(customParameter2);

    if (shieldPower <= 0.001f && deflectPulse <= 0.001f)
    {
        return gTexture.Sample(gSampler, uv);
    }

    // 画面中央（自機・3Dシールド・照準エリア）をクリアに保ち、左右端と四隅のバイザー縁にのみ展開
    float2 centered = uv - float2(0.5f, 0.5f);
    float2 ellipseCoord = centered * float2(2.05f, 1.65f);
    float radialDist = length(ellipseCoord);
    float edgeMask = smoothstep(0.68f, 1.18f, radialDist);

    // 弾き瞬間は縁が少しだけ内側へ波打って広がる
    float rippleWave = 0.0f;
    if (deflectPulse > 0.001f)
    {
        float waveRadius = lerp(1.18f, 0.58f, 1.0f - deflectPulse);
        rippleWave = smoothstep(0.16f, 0.0f, abs(radialDist - waveRadius)) * deflectPulse;
    }

    float combinedMask = saturate(edgeMask * shieldPower + rippleWave * 0.85f);
    if (combinedMask <= 0.001f)
    {
        return gTexture.Sample(gSampler, uv);
    }

    // 時間経過によるエネルギーの穏やかな脈動
    float pulse = sin(time * 5.0f - radialDist * 9.0f) * 0.5f + 0.5f;

    // 六角形ハニカムグリッド
    float2 hexUV = centered * float2(16.0f / 9.0f, 1.0f);
    float4 hex = HexGrid(hexUV, 22.0f);

    float hexLine = hex.w;
    float hexFill = saturate(1.0f - hex.z);

    // シアン（通常）→ マゼンタ／アンバー（耐久低下）へシフト
    float3 normalEdgeGlow = float3(0.28f, 0.92f, 1.35f);
    float3 normalFillGlow = float3(0.06f, 0.30f, 0.65f);
    float3 dangerEdgeGlow = float3(1.35f, 0.35f, 0.62f);
    float3 dangerFillGlow = float3(0.55f, 0.10f, 0.24f);

    float3 edgeColor = lerp(normalEdgeGlow, dangerEdgeGlow, dangerBlend);
    float3 fillColor = lerp(normalFillGlow, dangerFillGlow, dangerBlend);
    // 弾き波紋の瞬間は白シアンに鋭くフラッシュ
    edgeColor = lerp(edgeColor, float3(1.25f, 1.45f, 1.60f), rippleWave * 0.75f);

    float3 shieldColor = hexLine * edgeColor * (1.25f + rippleWave * 1.4f)
        + hexFill * fillColor * (0.22f + pulse * 0.18f + rippleWave * 0.35f);

    // 縁のわずかな空間屈折（弾き時に少し強まる）
    float2 dir = (radialDist > 0.0001f) ? normalize(centered) : float2(0.0f, 0.0f);
    float2 refractionOffset = dir * (hexLine * 0.0045f + rippleWave * 0.006f) * combinedMask;
    float4 screenColor = gTexture.Sample(gSampler, uv + refractionOffset);

    screenColor.rgb += shieldColor * combinedMask * 0.55f;
    return screenColor;
}
