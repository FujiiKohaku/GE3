#include "Skybox.hlsli"
#include "../../Rendering/Atmosphere/SkyLighting.hlsli"
ConstantBuffer<TransformationMatrix> gTransformationMatrix : register(b0);
cbuffer SkySun : register(b1) { float4 sunColor; float3 sunDirectionVector; float sunIntensity; };
cbuffer SkyAtmosphere : register(b5) {
    float4 ambientColor; float4 ambientSky; float4 ambientGround;
    float4 environmentSettings; float4 atmosphereSettings;
};

TextureCube<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

float Hash21(float2 value)
{
    value = frac(value * float2(123.34f, 456.21f));
    value += dot(value, value + 45.32f);
    return frac(value.x * value.y);
}

float ValueNoise(float2 value)
{
    float2 cell = floor(value);
    float2 local = frac(value);
    local = local * local * (3.0f - 2.0f * local);

    float bottom = lerp(Hash21(cell), Hash21(cell + float2(1.0f, 0.0f)), local.x);
    float top = lerp(Hash21(cell + float2(0.0f, 1.0f)), Hash21(cell + float2(1.0f, 1.0f)), local.x);
    return lerp(bottom, top, local.y);
}

float FractalNoise(float2 value)
{
    float result = ValueNoise(value) * 0.58f;
    result += ValueNoise(value * 2.07f + 17.3f) * 0.28f;
    result += ValueNoise(value * 4.13f + 31.7f) * 0.14f;
    return result;
}

float Hash31(float3 p)
{
    p = frac(p * float3(0.1031f, 0.1030f, 0.0973f));
    p += dot(p, p.yxz + 33.33f);
    return frac((p.x + p.y) * p.z);
}

float ValueNoise3D(float3 p)
{
    float3 cell = floor(p);
    float3 f = frac(p);
    f = f * f * (3.0f - 2.0f * f);

    float n000 = Hash31(cell + float3(0.0f, 0.0f, 0.0f));
    float n100 = Hash31(cell + float3(1.0f, 0.0f, 0.0f));
    float n010 = Hash31(cell + float3(0.0f, 1.0f, 0.0f));
    float n110 = Hash31(cell + float3(1.0f, 1.0f, 0.0f));
    float n001 = Hash31(cell + float3(0.0f, 0.0f, 1.0f));
    float n101 = Hash31(cell + float3(1.0f, 0.0f, 1.0f));
    float n011 = Hash31(cell + float3(0.0f, 1.0f, 1.0f));
    float n111 = Hash31(cell + float3(1.0f, 1.0f, 1.0f));

    float nx00 = lerp(n000, n100, f.x);
    float nx10 = lerp(n010, n110, f.x);
    float nx01 = lerp(n001, n101, f.x);
    float nx11 = lerp(n011, n111, f.x);
    float nxy0 = lerp(nx00, nx10, f.y);
    float nxy1 = lerp(nx01, nx11, f.y);
    return lerp(nxy0, nxy1, f.z);
}

float FractalNoise3D(float3 p)
{
    float result = ValueNoise3D(p) * 0.56f;
    result += ValueNoise3D(p * 2.05f + float3(13.7f, 7.1f, 19.3f)) * 0.29f;
    result += ValueNoise3D(p * 4.11f + float3(29.4f, 15.8f, 37.2f)) * 0.15f;
    return result;
}

float2 Rotate2D(float2 v, float angle)
{
    float s = sin(angle);
    float c = cos(angle);
    return float2(v.x * c - v.y * s, v.x * s + v.y * c);
}

float MoonCraterLayer(float2 uv, float scale, float2 sunDir2D, out float rimHighlight)
{
    float2 scaled = uv * scale;
    float2 baseCell = floor(scaled);
    float2 local = frac(scaled);

    float bowl = 0.0f;
    float rim = 0.0f;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float2 cell = baseCell + float2(x, y);
            float h1 = Hash21(cell + 11.3f);
            float h2 = Hash21(cell + 37.9f);
            float h3 = Hash21(cell + 73.1f);
            if (h3 < 0.42f) { continue; }

            float2 center = float2(x, y) + float2(0.18f + 0.64f * h1, 0.18f + 0.64f * h2);
            float radius = lerp(0.16f, 0.36f, Hash21(cell + 91.7f));
            float2 delta = local - center;
            float dist = length(delta) / radius;
            if (dist >= 1.35f) { continue; }

            float pit = 1.0f - smoothstep(0.35f, 0.92f, dist);
            float wall = smoothstep(0.55f, 0.92f, dist) * (1.0f - smoothstep(0.92f, 1.28f, dist));
            float sunSide = dot(normalize(delta + 1e-4f), sunDir2D);
            bowl = max(bowl, pit * (0.65f - 0.35f * sunSide));
            rim = max(rim, wall * saturate(0.45f + 0.55f * sunSide));
        }
    }
    rimHighlight = rim;
    return bowl;
}

// 遠景の地球の月は視線の方向だけで描き、機体の前進による視差を付けない。
float3 DrawEarthMoon(float3 sky, float3 direction, float3 lightDirection)
{
    const float3 moonDirection = normalize(float3(0.20f, 0.165f, 0.966f));
    const float depth = dot(direction, moonDirection);
    if (depth < 0.96f) { return sky; }

    const float3 right = normalize(cross(float3(0.0f, 1.0f, 0.0f), moonDirection));
    const float3 up = cross(moonDirection, right);
    const float angularRadius = 0.064f;
    float2 plane = float2(dot(direction, right), dot(direction, up)) / (depth * angularRadius);
    float radiusSquared = dot(plane, plane);
    if (radiusSquared > 1.15f) { return sky; }

    float edge = max(fwidth(radiusSquared), 0.004f);
    float discMask = 1.0f - smoothstep(1.0f - edge, 1.0f + edge, radiusSquared);
    float normalDepth = sqrt(saturate(1.0f - radiusSquared));

    // 球面上の法線と太陽による満ち欠け。
    float3 normal = normalize(plane.x * right + plane.y * up - normalDepth * moonDirection);
    float ndotl = dot(normal, lightDirection);

    // 球面歪みを軽く入れた月の表側座標（ウサギ／海の模様を配置）。
    float2 sphereUv = plane * (0.82f + 0.18f * (1.0f - normalDepth));
    float2 warp = float2(
        FractalNoise(sphereUv * 3.1f + float2(4.2f, 1.7f)),
        FractalNoise(sphereUv * 3.1f + float2(9.6f, 6.3f))) - 0.5f;
    float2 mareUv = sphereUv + warp * 0.22f;

    float mare = 0.0f;
    mare = max(mare, 1.0f - smoothstep(0.16f, 0.39f, length((mareUv - float2(-0.22f, 0.28f)) * float2(1.0f, 1.08f))));  // 雨の海
    mare = max(mare, 1.0f - smoothstep(0.16f, 0.42f, length((mareUv - float2(-0.46f, -0.02f)) * float2(1.15f, 0.85f)))); // 嵐の大洋
    mare = max(mare, 1.0f - smoothstep(0.12f, 0.28f, length(mareUv - float2(0.14f, 0.27f))));                           // 晴れの海
    mare = max(mare, 1.0f - smoothstep(0.12f, 0.30f, length((mareUv - float2(0.28f, 0.03f)) * float2(0.95f, 1.12f))));  // 静かの海
    mare = max(mare, 1.0f - smoothstep(0.10f, 0.24f, length(mareUv - float2(0.41f, -0.15f))));                          // 豊かの海
    mare = max(mare, 1.0f - smoothstep(0.06f, 0.15f, length(mareUv - float2(0.55f, 0.17f))));                           // 危機の海
    mare = max(mare, 1.0f - smoothstep(0.10f, 0.25f, length(mareUv - float2(-0.18f, -0.25f))) * 0.82f);                 // 雲の海

    float surfaceGrain = FractalNoise(sphereUv * 6.5f + float2(2.3f, 8.1f));
    float fineGrain = FractalNoise(sphereUv * 15.0f - float2(5.4f, 3.2f));
    mare = saturate(mare * (0.78f + 0.42f * surfaceGrain));

    // クレーターの陰影（中規模・小規模の2層）と南側の明るい光条クレーター。
    float2 sunDir2D = normalize(float2(dot(lightDirection, right), dot(lightDirection, up)) + 1e-4f);
    float rimLarge = 0.0f;
    float pitLarge = MoonCraterLayer(sphereUv + 0.15f, 4.2f, sunDir2D, rimLarge);
    float rimSmall = 0.0f;
    float pitSmall = MoonCraterLayer(sphereUv - 0.31f, 9.5f, sunDir2D, rimSmall);
    float craterShadow = saturate(pitLarge * 0.55f + pitSmall * 0.35f);
    float craterRim = saturate(rimLarge * 0.55f + rimSmall * 0.35f);

    float2 tychoDelta = sphereUv - float2(-0.08f, -0.54f);
    float tychoDist = length(tychoDelta);
    float tychoAngle = atan2(tychoDelta.y, tychoDelta.x);
    float tychoRays = pow(saturate(0.5f + 0.5f * sin(tychoAngle * 9.0f + surfaceGrain * 3.0f)), 3.0f) *
        (1.0f - smoothstep(0.05f, 0.45f, tychoDist)) * 0.14f;
    float tychoCore = (1.0f - smoothstep(0.03f, 0.08f, tychoDist)) * 0.22f;

    float3 highlandAlbedo = float3(0.87f, 0.87f, 0.84f) * (0.90f + 0.16f * fineGrain);
    float3 mareAlbedo = float3(0.46f, 0.49f, 0.54f) * (0.88f + 0.20f * surfaceGrain);
    float3 albedo = lerp(highlandAlbedo, mareAlbedo, mare);
    albedo *= 1.0f - craterShadow * 0.28f;
    albedo += (craterRim * 0.10f + tychoRays + tychoCore);

    // 月のレゴリス特有の柔らかい反射（昼空では影側が空の青さに溶け込む）。
    float phaseMask = smoothstep(-0.08f, 0.22f, ndotl);
    float diffuse = 0.74f + 0.26f * saturate(ndotl);
    float3 moonRadiance = albedo * float3(1.04f, 1.02f, 0.98f) * diffuse;

    // 地球の大気越しに見える昼の月：影側は青空に馴染み、昼側は白銀に浮かぶ。
    float3 daytimeMoon = lerp(sky * 0.86f, moonRadiance, 0.86f);
    float3 litResult = lerp(sky * 0.98f, daytimeMoon, phaseMask);
    // 縁のごく薄い大気グロウで空に自然に馴染ませる。
    float halo = (1.0f - smoothstep(0.95f, 1.15f, radiusSquared)) * phaseMask * 0.05f;
    float3 result = sky + float3(0.45f, 0.65f, 0.85f) * halo;
    return lerp(result, litResult, discMask);
}

float3 OceanSky(float3 direction, float3 lightDirection, float4 cloudView, float cloudOpacity)
{
    // 地球の昼間の空：水平線は淡く霞み、天頂へ向かって澄んだ青へ抜けるグラデーション。
    const float3 belowHorizonColor = float3(0.28f, 0.56f, 0.78f);
    const float3 horizonColor = float3(0.42f, 0.68f, 0.88f);
    const float3 midSkyColor = float3(0.085f, 0.34f, 0.78f);
    const float3 zenithColor = float3(0.022f, 0.135f, 0.52f);

    float aboveHorizon = smoothstep(-0.035f, 0.02f, direction.y);
    float lowToMid = smoothstep(0.0f, 0.28f, direction.y);
    float midToZenith = smoothstep(0.18f, 0.80f, direction.y);

    float3 sky = lerp(horizonColor, midSkyColor, lowToMid);
    sky = lerp(sky, zenithColor, midToZenith);
    sky = lerp(belowHorizonColor, sky, aboveHorizon);

    // 地平線付近の薄い大気霞で青の単調さを和らげる。
    float horizonHaze = pow(1.0f - saturate(abs(direction.y) * 3.8f), 3.0f) * aboveHorizon;
    sky = lerp(sky, float3(0.56f, 0.78f, 0.92f), horizonHaze * 0.38f);

    // 太陽周辺の澄んだ大気散乱（白飛びさせない控えめな光）。
    float sunAngle = saturate(dot(direction, lightDirection));
    float sunGlow = pow(sunAngle, 16.0f);
    sky += float3(0.16f, 0.14f, 0.10f) * sunGlow;
    sky += float3(0.025f, 0.050f, 0.085f) * pow(sunAngle, 4.0f);

    sky = DrawEarthMoon(sky, direction, lightDirection);

    float sunVisibility = 1.0f;
    float enabledClouds = saturate(cloudOpacity);
    // 頭上（天井）は抜けた青空のまま残し、ドーム側面の地平線帯だけに立体的な動的雲を浮かべる。
    if (enabledClouds > 0.001f && direction.y > -0.01f && direction.y < 0.165f) {
        float time = cloudView.w;
        float2 horizDir = normalize(direction.xz + float2(1e-5f, 0.0f));
        float3 sunStep = float3(lightDirection.x * 0.22f, lightDirection.y * 0.18f, lightDirection.z * 0.22f);

        // 1層目：遠景の地平線をぐるっと囲む入道雲・積雲帯（継ぎ目のない360°球面リング）。
        float2 backDir = Rotate2D(horizDir, -time * 0.009f);
        float backCluster = FractalNoise3D(float3(backDir.x * 4.2f, 0.35f, backDir.y * 4.2f));
        float backTurret = FractalNoise3D(float3(backDir.x * 9.5f, 1.2f + time * 0.012f, backDir.y * 9.5f));
        float backTop = lerp(0.018f, 0.115f, smoothstep(0.28f, 0.78f, backCluster * 0.68f + backTurret * 0.32f));
        float backH01 = saturate((direction.y - 0.004f) / max(backTop - 0.004f, 0.01f));
        float3 backSamplePos = float3(backDir.x * 6.8f, direction.y * 34.0f - time * 0.035f, backDir.y * 6.8f);
        float backPuff = FractalNoise3D(backSamplePos);
        float backDensity = (1.0f - backH01) * 0.62f + backPuff * 0.58f - 0.38f;
        float backBaseFade = smoothstep(-0.002f, 0.016f, direction.y);
        float backCeilingCut = 1.0f - smoothstep(0.105f, 0.155f, direction.y);
        float backCover = smoothstep(0.08f, 0.26f, backDensity) * backBaseFade * backCeilingCut * enabledClouds;
        if (backCover > 0.001f) {
            float backSunSample = FractalNoise3D(backSamplePos + sunStep);
            float backLit = saturate(0.45f + backH01 * 0.55f + (backPuff - backSunSample) * 1.4f);
            float3 backShadow = lerp(float3(0.52f, 0.71f, 0.87f), float3(0.46f, 0.62f, 0.79f), backH01);
            float3 backLight = float3(0.99f, 1.00f, 1.00f);
            float3 backCloud = lerp(backShadow, backLight, backLit);
            backCloud = lerp(float3(0.56f, 0.76f, 0.90f), backCloud, smoothstep(0.0f, 0.042f, direction.y));
            backCloud += float3(0.18f, 0.14f, 0.08f) * sunGlow * backLit;
            sky = lerp(sky, backCloud, backCover * 0.86f);
            sunVisibility *= (1.0f - backCover * 0.75f);
        }

        // 2層目：少し手前を流れる軽やかな積雲（風速差で奥行きを出しつつ、上空手前で完全に消える）。
        float2 frontDir = Rotate2D(horizDir, -time * 0.016f);
        float3 frontPos = float3(frontDir.x * 7.8f, direction.y * 42.0f - time * 0.045f, frontDir.y * 7.8f);
        float frontShape = FractalNoise3D(frontPos);
        float frontDetail = ValueNoise3D(frontPos * 2.4f + float3(5.2f, -time * 0.08f, 3.7f));
        float frontBand = smoothstep(0.012f, 0.034f, direction.y) *
            (1.0f - smoothstep(0.075f, 0.135f, direction.y));
        float frontCover = smoothstep(0.54f, 0.69f, frontShape + (frontDetail - 0.5f) * 0.18f) *
            frontBand * enabledClouds;
        if (frontCover > 0.001f) {
            float frontSunSample = FractalNoise3D(frontPos + sunStep * 1.15f);
            float frontLit = saturate(0.48f + (frontShape - frontSunSample) * 2.2f +
                smoothstep(0.02f, 0.09f, direction.y) * 0.35f);
            float3 frontShadow = float3(0.48f, 0.65f, 0.82f);
            float3 frontLight = float3(1.02f, 1.03f, 1.03f);
            float3 frontCloud = lerp(frontShadow, frontLight, frontLit);
            frontCloud += float3(0.20f, 0.15f, 0.08f) * sunGlow * frontLit;
            sky = lerp(sky, frontCloud, frontCover * 0.90f);
            sunVisibility *= (1.0f - frontCover * 0.85f);
        }
    }

    float disc = smoothstep(0.99974f, 0.99983f, sunAngle);
    return sky + float3(1.15f, 0.97f, 0.72f) * disc * saturate(sunIntensity) * sunVisibility;
}

float4 main(VertexShaderOutput input) : SV_TARGET
{
    float3 direction = normalize(input.texcoord);
    if (gTransformationMatrix.cloudView.w >= 0.0f) {
        return float4(OceanSky(direction, normalize(-sunDirectionVector),
            gTransformationMatrix.cloudView, gTransformationMatrix.skySettings.x), 1.0f);
    }
    if (environmentSettings.z > 0.5f) {
        float3 lightDirection = normalize(-sunDirectionVector);
        float3 radiance = SkyLightingRadiance(direction, lightDirection, sunColor.rgb, sunIntensity,
            atmosphereSettings, ambientSky.rgb, ambientGround.rgb, environmentSettings.w);
        // 0.27 degree solar radius. Keep the disk HDR and separate from IBL.
        float disk = smoothstep(0.999985f, 0.999991f, dot(direction, lightDirection));
        radiance += disk * sunColor.rgb * max(sunIntensity, 0.0f)
            * smoothstep(-0.12f, 0.10f, lightDirection.y);
        return float4(radiance, 1.0f);
    }
    float height = saturate(direction.y * 0.5f + 0.5f);

    const float3 horizonColor = float3(0.56f, 0.84f, 1.0f);
    const float3 upperColor = float3(0.08f, 0.36f, 0.72f);
    float3 skyColor = lerp(horizonColor, upperColor, smoothstep(0.30f, 0.92f, height));

    // Static graphic cloud masses. Their hard light edge and blue underside
    // read like painted animation backgrounds instead of an HDR photograph.
    float longitude = atan2(direction.z, direction.x) * 0.15915494f;
    float latitude = asin(clamp(direction.y, -1.0f, 1.0f)) * 0.31830989f;
    float2 cloudUv = float2(longitude * 7.0f, latitude * 4.2f);
    float cloudNoise = FractalNoise(cloudUv);
    float cloudRegion = smoothstep(-0.10f, 0.08f, direction.y) *
        (1.0f - smoothstep(0.62f, 0.82f, direction.y));
    float cloudMask = smoothstep(0.54f, 0.61f, cloudNoise) * cloudRegion;
    float cloudCore = smoothstep(0.66f, 0.76f, cloudNoise) * cloudRegion;
    float3 cloudShadow = float3(0.44f, 0.68f, 0.88f);
    float3 cloudLight = float3(0.96f, 0.985f, 1.0f);
    skyColor = lerp(skyColor, cloudShadow, cloudMask * 0.88f);
    skyColor = lerp(skyColor, cloudLight, cloudCore);

    float3 sunDirection = normalize(-sunDirectionVector);
    if (atmosphereSettings.x > 0.5f) {
        float3 scattering = AtmosphereRadiance(direction, sunDirection, sunColor.rgb, sunIntensity, atmosphereSettings.w);
        skyColor = lerp(skyColor, scattering, saturate(atmosphereSettings.z));
    }
    float sunDisk = smoothstep(0.996f, 0.9992f, dot(direction, sunDirection));
    float sunGlow = pow(saturate(dot(direction, sunDirection)), 48.0f);
    float visibleSun = saturate(sunIntensity) * smoothstep(-0.12f, 0.10f, sunDirection.y);
    skyColor += float3(1.0f, 0.83f, 0.48f) * sunGlow * 0.12f * visibleSun;
    skyColor = lerp(skyColor, float3(1.0f, 0.93f, 0.68f), sunDisk * visibleSun);

    return float4(max(skyColor, 0.0f), 1.0f);
}
