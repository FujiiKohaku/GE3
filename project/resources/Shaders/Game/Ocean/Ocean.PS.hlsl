#include "Ocean.hlsli"
#include "../../3D/Object3D/ShadowSampling.hlsli"

float HashNoise(float2 p)
{
    float2 cell = floor(p);
    float2 fraction = frac(p);
    fraction = fraction * fraction * (3.0f - 2.0f * fraction);
    float a = frac(sin(dot(cell, float2(127.1f, 311.7f))) * 43758.5453f);
    float b = frac(sin(dot(cell + float2(1.0f, 0.0f), float2(127.1f, 311.7f))) * 43758.5453f);
    float c = frac(sin(dot(cell + float2(0.0f, 1.0f), float2(127.1f, 311.7f))) * 43758.5453f);
    float d = frac(sin(dot(cell + 1.0f, float2(127.1f, 311.7f))) * 43758.5453f);
    return lerp(lerp(a, b, fraction.x), lerp(c, d, fraction.x), fraction.y);
}

float Fbm(float2 p, float fineOctaveWeight = 1.0f)
{
    static const int kBaseOctaves = 3;
    static const int kFineOctaves = 2;
    static const float kOctaveAttenuation = 0.49f;
    static const float kMeanNoise = 0.5f;
    float value = 0.0f;
    float weight = 0.52f;
    float2x2 rotation = float2x2(0.80f, -0.60f, 0.60f, 0.80f);
    [unroll]
    for (int octave = 0; octave < kBaseOctaves; ++octave)
    {
        value += HashNoise(p) * weight;
        p = mul(p, rotation) * 2.07f + float2(13.7f, 7.9f);
        weight *= kOctaveAttenuation;
    }

    [branch]
    if (fineOctaveWeight > 0.0f)
    {
        [unroll]
        for (int octave = 0; octave < kFineOctaves; ++octave)
        {
            value += lerp(kMeanNoise, HashNoise(p), fineOctaveWeight) * weight;
            p = mul(p, rotation) * 2.07f + float2(13.7f, 7.9f);
            weight *= kOctaveAttenuation;
        }
    }
    else
    {
        // Preserve the mean tint when the last two octaves are skipped.
        value += kMeanNoise * weight * (1.0f + kOctaveAttenuation);
    }
    return value;
}

// Use the actual displaced crest, avoiding a second per-pixel loop over wake stamps.
float SampleCrestFoam(float2 position, float2 wakeData, float time)
{
    float crest = smoothstep(0.06f, 0.32f, wakeData.x);
    crest *= 1.0f - smoothstep(0.5f, 1.4f, wakeData.y) * 0.4f;
    float2 drift = float2(time * 0.14f, -time * 0.10f);
    float patches = HashNoise(position * 0.85f + drift) * 0.65f
        + HashNoise(position * 2.4f - drift * 0.7f) * 0.35f;
    float antialias = max(fwidth(patches) * 0.75f, 0.035f);
    float brokenCoverage = smoothstep(0.42f - antialias, 0.60f + antialias, patches);
    float holes = 1.0f - smoothstep(0.62f, 0.82f, HashNoise(position * 4.0f + drift)) * 0.45f;
    return crest * brokenCoverage * holes * 0.50f;
}

// Sparse world-anchored foam provides a near-surface reference for forward speed.
float SampleFoamStreaks(float2 position, float cameraDistance)
{
    const float2 cellSize = float2(14.0f, 40.0f);
    float2 cell = floor(position / cellSize);
    float4 seed = frac(sin(float4(dot(cell, float2(127.1f, 311.7f)),
        dot(cell, float2(269.5f, 183.3f)), dot(cell, float2(419.2f, 371.9f)),
        dot(cell, float2(93.7f, 247.1f)))) * 43758.5453f);
    float2 local = position - cell * cellSize;
    float2 center = float2(2.0f + seed.x * 10.0f, 14.0f + seed.y * 12.0f);
    float along = (local.y - center.y) / (6.0f + seed.z * 6.0f);
    float bend = sin((local.y - center.y) * 0.18f + seed.w * 6.283185f) * 0.30f;
    float across = local.x - center.x - bend;
    float width = 0.10f + seed.z * 0.17f;
    float footprint = max(fwidth(across), 0.025f);
    float strand = (1.0f - smoothstep(width, width + footprint, abs(across)))
        * saturate(width * 2.0f / footprint);
    float tips = 1.0f - smoothstep(0.45f, 1.0f, abs(along));
    float grain = HashNoise(position * float2(2.1f, 0.85f));
    float breakup = smoothstep(0.27f, 0.60f, grain);
    float sparse = smoothstep(0.55f, 0.78f, seed.w);
    float nearFade = 1.0f - smoothstep(80.0f, 170.0f, cameraDistance);
    return strand * tips * breakup * sparse * nearFade * 0.18f;
}

float GetFineWaveWeight(float2 pixelPosition, float cameraDistance)
{
    const float2 inverseViewportSize = gOcean.waveParameters.zw;
    if (inverseViewportSize.x == 0.0f) { return 1.0f; }

    static const float kDistanceFadeStart = 200.0f;
    static const float kDistanceFadeEnd = 280.0f;
    static const float kEdgeFadeStart = 0.78f;
    static const float kEdgeFadeEnd = 0.98f;
    static const float kEdgeDistanceStart = 115.0f;
    static const float kEdgeDistanceEnd = 190.0f;
    float2 centeredScreen = abs(pixelPosition * inverseViewportSize * 2.0f - 1.0f);
    float edgeWeight = smoothstep(kEdgeFadeStart, kEdgeFadeEnd, max(centeredScreen.x, centeredScreen.y));
    float edgeDistanceWeight = smoothstep(kEdgeDistanceStart, kEdgeDistanceEnd, cameraDistance);
    float distanceWeight = 1.0f - smoothstep(kDistanceFadeStart, kDistanceFadeEnd, cameraDistance);
    return distanceWeight * (1.0f - edgeWeight * edgeDistanceWeight);
}

// Each unit direction gives h = A sin(k (dot(d, xz) - c t) + phase), h_tt = c^2 Laplacian(h).
// Filter the analytic slopes for shading only; the mesh and water-height queries stay unchanged.
float2 TravelingRippleGradient(float2 worldXZ, float time, float2 pixelSpan)
{
    static const float2 kDirectionA = float2(-0.60f, -0.80f);
    static const float2 kDirectionB = float2(0.28f, -0.96f);
    static const float kSpeed = 1.60f;
    static const float2 kAmplitude = float2(0.020f, 0.008f);
    static const float2 kInvWavelength = 1.0f / float2(5.4f, 3.7f);
    static const float2 kWaveNumber = 6.2831853f * kInvWavelength;
    float2 along = float2(dot(kDirectionA, worldXZ), dot(kDirectionB, worldXZ));
    float2 phase = (along - kSpeed * time) * kWaveNumber + float2(0.0f, 1.7f);
    float2 cyclesPerPixel = float2(dot(abs(kDirectionA), pixelSpan),
        dot(abs(kDirectionB), pixelSpan)) * kInvWavelength;
    float2 resolved = 1.0f - smoothstep(0.125f, 0.375f, cyclesPerPixel);
    float2 slope = kAmplitude * kWaveNumber * cos(phase) * resolved;
    return kDirectionA * slope.x + kDirectionB * slope.y;
}

float WaterFresnel(float cosine)
{
    // Reflectance at normal incidence for an air/water interface.
    static const float kWaterReflectance = 0.0204f;
    float grazing = 1.0f - saturate(cosine);
    float grazingSquared = grazing * grazing;
    return lerp(kWaterReflectance, 1.0f, grazingSquared * grazingSquared * grazing);
}

float3 ReflectedSky(float3 direction, float3 lightDirection, float3 sunColor, float sunIntensity)
{
    // Match the broad palette of the ocean sky without drawing its clouds a second time.
    static const float3 kHorizonColor = float3(0.42f, 0.68f, 0.88f);
    static const float3 kMidSkyColor = float3(0.085f, 0.34f, 0.78f);
    static const float3 kZenithColor = float3(0.022f, 0.135f, 0.52f);
    float3 sky = lerp(kHorizonColor, kMidSkyColor, smoothstep(0.0f, 0.45f, direction.y));
    sky = lerp(sky, kZenithColor, smoothstep(0.35f, 1.0f, direction.y));
    float sunward = saturate(dot(direction, lightDirection));
    float haze = sunward * sunward * (1.0f - smoothstep(0.0f, 0.38f, direction.y));
    float3 sunHaze = sunColor * (0.14f * haze * sunIntensity);
    return sky * lerp(0.25f, 1.0f, saturate(sunIntensity)) + sunHaze;
}

float SunSpecular(float3 normal, float3 viewDirection, float3 lightDirection, float roughnessSquared)
{
    float normalView = saturate(dot(normal, viewDirection));
    float normalLight = saturate(dot(normal, lightDirection));
    float3 halfVector = viewDirection + lightDirection;
    float3 halfDirection = halfVector * rsqrt(max(dot(halfVector, halfVector), 0.0001f));
    float normalHalf = saturate(dot(normal, halfDirection));

    // GGX distribution with correlated Smith visibility. The light cosine is included here.
    static const float kInversePi = 0.3183099f;
    float distributionBase = 1.0f - normalHalf * normalHalf * (1.0f - roughnessSquared);
    float distribution = kInversePi * roughnessSquared / (distributionBase * distributionBase);
    float viewMask = normalLight * sqrt(lerp(roughnessSquared, 1.0f, normalView * normalView));
    float lightMask = normalView * sqrt(lerp(roughnessSquared, 1.0f, normalLight * normalLight));
    float visibility = 0.5f / max(viewMask + lightMask, 0.0001f);
    return distribution * visibility * WaterFresnel(dot(viewDirection, halfDirection)) * normalLight;
}

float4 main(OceanVertexOutput input) : SV_TARGET
{
    float3 N = normalize(input.normal);
    float time = gOcean.cameraPositionAndTime.w;
    static const bool kEnableInteractionFoam = true;
    float wakeFoam = 0.0f;
    if (kEnableInteractionFoam) {
        wakeFoam = SampleCrestFoam(input.worldPosition.xz, input.wakeData, time);
    }

    float cameraDistance = length(input.worldPosition.xz - gOcean.cameraPositionAndTime.xz);
    float fineWaveWeight = GetFineWaveWeight(input.position.xy, cameraDistance);
    // Take quad derivatives before the distance-dependent branch.
    float2 pixelSpan = fwidth(input.worldPosition.xz);
    [branch]
    if (fineWaveWeight > 0.0f)
    {
        float2 finePosition = input.worldPosition.xz * 0.16f + time * float2(0.025f, 0.052f);
        // Keep the broad warp, trading its two finest octaves for traveling ripples.
        float2 fineWarp = float2(Fbm(finePosition * 0.41f + 8.3f, 0.0f),
            Fbm(finePosition * 0.37f - 12.6f, 0.0f)) - 0.5f;
        finePosition += fineWarp * 1.7f;
        static const float kFineStep = 0.18f;
        float fineCenter = Fbm(finePosition);
        float2 fineGradient = float2(
            Fbm(finePosition + float2(kFineStep, 0.0f)) - fineCenter,
            Fbm(finePosition + float2(0.0f, kFineStep)) - fineCenter) * 0.48f;
        float rippleWeight = 1.0f - smoothstep(80.0f, 170.0f, cameraDistance);
        fineGradient += TravelingRippleGradient(input.worldPosition.xz, time, pixelSpan) * rippleWeight;
        fineGradient *= fineWaveWeight;
        N = normalize(N + float3(-fineGradient.x, 0.0f, -fineGradient.y));
    }

    float3 V = normalize(gOcean.cameraPositionAndTime.xyz - input.worldPosition);
    float height01 = saturate(input.waveData.x * 0.5f + 0.5f);

    // Mix broad surface variation into the height tint so trough/crest colors
    // form patches rather than contour-like stripes.
    static const float kColorNoiseFadeStart = 120.0f;
    static const float kColorNoiseFadeEnd = 220.0f;
    float fineColorWeight = 1.0f - smoothstep(kColorNoiseFadeStart, kColorNoiseFadeEnd, cameraDistance);
    float colorNoise = Fbm(
        input.worldPosition.xz * 0.012f + float2(time * 0.011f, -time * 0.008f), fineColorWeight);
    float heightTint = smoothstep(0.05f, 0.95f, height01);
    float colorBlend = saturate(heightTint * 0.48f + colorNoise * 0.52f);
    float3 lightDirection = gOcean.sunDirectionAndIntensity.xyz;
    float sunIntensity = max(gOcean.sunDirectionAndIntensity.w, 0.0f);
    float3 sunColor = gOcean.sunColor.rgb;
    float visibility = ShadowDirectFactor(SampleShadowVisibility(input.worldPosition, input.normal));
    if (gOcean.cloudShadow.x > 0.0f)
    {
        float2 cloudUv = (input.worldPosition.xz - gOcean.cloudOffset.xy) * gOcean.cloudShadow.y;
        float coverage = HashNoise(cloudUv * 3.0f + float2(2.3f, 4.7f)) * 0.75f
            + HashNoise(cloudUv * 8.0f + float2(7.1f, 1.5f)) * 0.25f;
        float halfWidth = gOcean.cloudShadow.z * 0.5f;
        float cloud = smoothstep(0.5f - halfWidth, 0.5f + halfWidth, coverage);
        visibility *= 1.0f - cloud * gOcean.cloudShadow.x;
    }
    float3 waterBody = lerp(gOcean.deepColor.rgb, gOcean.crestColor.rgb, colorBlend);
    waterBody *= lerp(0.55f, 1.0f, visibility);
    float3 reflectedSky = ReflectedSky(reflect(-V, N), lightDirection, sunColor, sunIntensity);
    float3 water = lerp(waterBody, reflectedSky, WaterFresnel(dot(N, V)));

    // Widen the highlight when wave normals change rapidly across a pixel.
    float3 normalDx = ddx(N);
    float3 normalDy = ddy(N);
    float normalVariance = max(dot(normalDx, normalDx), dot(normalDy, normalDy));
    float roughnessSquared = clamp(0.0081f + normalVariance * 0.45f, 0.0081f, 0.065f);
    float sunGlint = SunSpecular(N, V, lightDirection, roughnessSquared);
    sunGlint *= 2.4f * smoothstep(0.0f, 0.10f, lightDirection.y) * sunIntensity * visibility;
    water += sunColor * (sunGlint / (1.0f + sunGlint * 0.4f));

    float3 crestFoamColor = lerp(float3(0.50f, 0.68f, 0.73f), float3(0.86f, 0.95f, 0.96f), visibility);
    // Nonnegative FBM gives a minimum crest threshold of 0.44. Below the fleck
    // onset, the steepness term alone cannot exceed the foam threshold (0.24).
    static const float kFleckHeightStart = 0.42f;
    [branch]
    if (height01 > kFleckHeightStart)
    {
        // Advected, domain-warped FBM breaks crest lines into unrelated patches.
        // Large noise controls groups of foam while smaller noise cuts holes and
        // ragged edges into those groups.
        float2 foamPosition = input.worldPosition.xz + time * float2(2.3f, 5.3f);
        float2 largePosition = foamPosition * 0.018f;
        float2 domainWarp = float2(
            Fbm(largePosition * 0.73f + 31.4f),
            Fbm(largePosition * 0.81f - 19.7f)) - 0.5f;
        float largePatch = Fbm(largePosition + domainWarp * 2.8f);

        float2 detailPosition = foamPosition * 0.072f + domainWarp * 1.3f;
        float detailPatch = Fbm(detailPosition, fineColorWeight);
        float holes = Fbm(detailPosition * 1.91f + time * float2(-0.012f, 0.008f), fineColorWeight);

        float brokenCoverage = smoothstep(0.43f, 0.70f, largePatch * 0.64f + detailPatch * 0.36f);
        brokenCoverage *= 1.0f - smoothstep(0.70f, 0.88f, holes);

        float randomCrestThreshold = 0.63f + (largePatch - 0.5f) * 0.25f + (detailPatch - 0.5f) * 0.13f;
        float crest = smoothstep(randomCrestThreshold, randomCrestThreshold + 0.19f, height01);
        float steep = smoothstep(0.055f, 0.17f, input.waveData.y);
        float isolatedFlecks = smoothstep(0.72f, 0.91f, detailPatch) *
            smoothstep(kFleckHeightStart, 0.74f, height01);
        // Only broken, locally steep crests whiten; height alone must not draw stripes.
        float foamSignal = crest * brokenCoverage * (0.35f + steep * 0.65f) +
            steep * brokenCoverage * 0.24f + isolatedFlecks * 0.18f;
        float foam = smoothstep(0.24f, 0.68f, foamSignal);
        water = lerp(water, crestFoamColor, foam * 0.92f);
    }

    water = lerp(water, crestFoamColor, wakeFoam);
    float streakFoam = SampleFoamStreaks(input.worldPosition.xz, cameraDistance);
    water = lerp(water, crestFoamColor, streakFoam);
    [loop]
    for (uint index = 0; index < (uint)gOcean.cloudOffset.z; ++index)
    {
        OceanLight light = gOcean.effectLights[index];
        float3 offset = light.positionRadius.xyz - input.worldPosition;
        float radius = light.positionRadius.w;
        float distanceSquared = dot(offset, offset);
        if (distanceSquared >= radius * radius) { continue; }
        float distanceToLight = sqrt(max(distanceSquared, 0.0001f));
        float3 direction = offset / distanceToLight;
        float attenuation = pow(saturate(1.0f - distanceToLight / radius), max(light.radianceDecay.w, 0.01f));
        float diffuse = saturate(dot(N, direction));
        float glint = pow(saturate(dot(reflect(-direction, N), V)), 32.0f);
        water += light.radianceDecay.rgb * attenuation * (0.12f * diffuse + 0.5f * glint);
    }
    return float4(water, 1.0f);
}
