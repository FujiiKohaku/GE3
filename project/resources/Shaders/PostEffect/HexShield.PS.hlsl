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

// ハッシュ関数（破片セルのランダムベクトル生成用）
float2 Hash22(float2 p)
{
    float3 p3 = frac(float3(p.xyx) * float3(0.1031f, 0.1030f, 0.0973f));
    p3 += dot(p3, p3.yzx + 33.33f);
    return frac((p3.xx + p3.yz) * p3.zy);
}

// 破砕シャード用のボロノイセル（返り値: xy=セルID, z=エッジ距離, w=セル乱数）
float4 ShatterVoronoi(float2 uv, float scale)
{
    float2 p = uv * scale;
    float2 cell = floor(p);
    float2 f = frac(p);

    float minDist1 = 8.0f;
    float minDist2 = 8.0f;
    float2 bestCell = float2(0.0f, 0.0f);

    [unroll]
    for (int y = -1; y <= 1; ++y)
    {
        [unroll]
        for (int x = -1; x <= 1; ++x)
        {
            float2 neighbor = float2(float(x), float(y));
            float2 jitter = Hash22(cell + neighbor);
            float2 diff = neighbor + jitter - f;
            float d = length(diff);
            if (d < minDist1)
            {
                minDist2 = minDist1;
                minDist1 = d;
                bestCell = cell + neighbor;
            }
            else if (d < minDist2)
            {
                minDist2 = d;
            }
        }
    }

    float edgeDist = minDist2 - minDist1;
    float randVal = Hash22(bestCell + float2(17.3f, 9.1f)).x;
    return float4(bestCell, edgeDist, randVal);
}

float4 main(VertexShaderOutput input) : SV_TARGET
{
    float2 uv = input.texcoord;

    // customParameter0: バイザー縁ハニカム強度（0〜1）
    // customParameter1: 弾き（デフレクト）波紋パルス（0〜1）
    // customParameter2: シールドブレイク破砕進行度（0=通常, 0.01〜1.0=割れて砕け散る）
    float shieldPower = (customParameter0 > 0.0001f) ? saturate(customParameter0) : saturate(vignetteStrength);
    float deflectPulse = saturate(customParameter1);
    float breakProgress = saturate(customParameter2);

    if (shieldPower <= 0.001f && deflectPulse <= 0.001f && breakProgress <= 0.001f)
    {
        return gTexture.Sample(gSampler, uv);
    }

    float2 centered = uv - float2(0.5f, 0.5f);
    float2 aspectCentered = centered * float2(16.0f / 9.0f, 1.0f);
    float2 ellipseCoord = centered * float2(2.05f, 1.65f);
    float radialDist = length(ellipseCoord);
    float2 dir = (radialDist > 0.0001f) ? normalize(centered) : float2(0.0f, 0.0f);

    float4 screenColor = gTexture.Sample(gSampler, uv);

    // -----------------------------------------------------------------
    // 1. シールドブレイク（パリンとひび割れて破片が飛び散るポストエフェクト）
    // -----------------------------------------------------------------
    if (breakProgress > 0.001f)
    {
        float fadeOut = 1.0f - smoothstep(0.45f, 1.0f, breakProgress);
        float flashPeak = (1.0f - smoothstep(0.0f, 0.28f, breakProgress));
        // 破砕が進むほど破片が外側へ飛び散る（イージングで最初速く飛び出す）
        float explodeEase = 1.0f - pow(1.0f - breakProgress, 2.6f);

        // 画面中央は視界を最低限残しつつ、外周〜中間まで大きく亀裂と破片が広がる
        float breakAreaMask = smoothstep(0.22f, 0.92f, radialDist);

        // 破片が外へ飛んだ位置から元のセルを逆サンプリング
        float2 shatterUV = aspectCentered - dir * (explodeEase * 0.24f);
        float4 shard = ShatterVoronoi(shatterUV, 7.5f);
        float2 cellId = shard.xy;
        float edgeDist = shard.z;
        float cellRand = shard.w;

        // 破片ごとに消えるタイミングと飛び方をバラつかせる
        float shardAlive = 1.0f - smoothstep(0.35f + cellRand * 0.45f, 0.65f + cellRand * 0.35f, breakProgress);
        float2 cellRandVec = Hash22(cellId + float2(3.7f, 11.4f)) - 0.5f;

        // 割れ目の鋭い亀裂ライン（太め主亀裂＋細かい副亀裂）
        float crackLine = smoothstep(0.055f, 0.004f, edgeDist);
        float4 fineShard = ShatterVoronoi(shatterUV + cellRandVec * 0.05f, 15.0f);
        float fineCrack = smoothstep(0.042f, 0.003f, fineShard.z) * 0.65f;

        // 破片の表面にも六角形ハニカムを乗せて「エネルギーシールドの破片」に見せる
        float4 shardHex = HexGrid(shatterUV + cellRandVec * (0.12f * explodeEase), 20.0f);
        float shardHexLine = shardHex.w;

        // 破片ごとの背景屈折（ガラス状のズレ）
        float2 shardRefract = (dir * 0.014f + cellRandVec * 0.022f) * (0.35f + explodeEase * 0.65f) * breakAreaMask * shardAlive * fadeOut;
        float4 refractedBg = gTexture.Sample(gSampler, uv + shardRefract);
        screenColor.rgb = lerp(screenColor.rgb, refractedBg.rgb, saturate(breakAreaMask * shardAlive * fadeOut * 0.85f));

        // シアン〜氷白の鋭い破砕発光（紫は使わない）
        float3 crackWhiteCyan = float3(0.95f, 0.99f, 1.00f);
        float3 shardCyan = float3(0.28f, 0.92f, 1.38f);
        float3 shardDeepBlue = float3(0.08f, 0.42f, 0.85f);

        float totalCrack = saturate((crackLine + fineCrack) * (0.35f + breakAreaMask * 0.65f));
        float3 breakGlow = float3(0.0f, 0.0f, 0.0f);
        // 割れた瞬間の亀裂フラッシュ
        breakGlow += crackWhiteCyan * totalCrack * (1.25f + flashPeak * 1.4f) * fadeOut;
        // 吹き飛ぶ破片面のハニカム輝き
        breakGlow += shardCyan * shardHexLine * breakAreaMask * shardAlive * (0.85f + flashPeak * 0.7f);
        // 破片プレートの淡い青いガラス光沢
        breakGlow += shardDeepBlue * breakAreaMask * shardAlive * (0.28f + 0.25f * cellRand) * fadeOut;
        // 割れた直後の縁フラッシュ
        breakGlow += shardCyan * smoothstep(0.62f, 1.25f, radialDist) * flashPeak * 0.65f;

        screenColor.rgb += breakGlow;
    }

    // -----------------------------------------------------------------
    // 2. 通常展開＆弾き（デフレクト）時のバイザー縁ハニカム
    // -----------------------------------------------------------------
    if (shieldPower > 0.001f || deflectPulse > 0.001f)
    {
        float edgeMask = smoothstep(0.68f, 1.18f, radialDist);

        // 弾き瞬間は縁が少しだけ内側へ波打って広がる
        float rippleWave = 0.0f;
        if (deflectPulse > 0.001f)
        {
            float waveRadius = lerp(1.18f, 0.58f, 1.0f - deflectPulse);
            rippleWave = smoothstep(0.16f, 0.0f, abs(radialDist - waveRadius)) * deflectPulse;
        }

        float combinedMask = saturate(edgeMask * shieldPower + rippleWave * 0.85f);
        if (combinedMask > 0.001f)
        {
            float pulse = sin(time * 5.0f - radialDist * 9.0f) * 0.5f + 0.5f;
            float4 hex = HexGrid(aspectCentered, 22.0f);
            float hexLine = hex.w;
            float hexFill = saturate(1.0f - hex.z);

            float3 edgeColor = float3(0.28f, 0.92f, 1.35f);
            float3 fillColor = float3(0.06f, 0.30f, 0.65f);
            edgeColor = lerp(edgeColor, float3(1.25f, 1.45f, 1.60f), rippleWave * 0.75f);

            float3 shieldColor = hexLine * edgeColor * (1.25f + rippleWave * 1.4f)
                + hexFill * fillColor * (0.22f + pulse * 0.18f + rippleWave * 0.35f);

            float2 refractionOffset = dir * (hexLine * 0.0045f + rippleWave * 0.006f) * combinedMask;
            float4 refracted = gTexture.Sample(gSampler, uv + refractionOffset);
            screenColor.rgb = lerp(screenColor.rgb, refracted.rgb, combinedMask * 0.5f);
            screenColor.rgb += shieldColor * combinedMask * 0.55f;
        }
    }

    return screenColor;
}
