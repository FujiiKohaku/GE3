#include "../Fullscreen.hlsli"

cbuffer CloudFrame : register(b0)
{
    row_major float4x4 inverseViewProjection;
    float4 cameraAndDistance;
    float4 layerAndDensity;
    float4 sunDirectionAndCloudZ;
    float4 sunColor; // rgb includes intensity, w: low cloud center Y
    float4 shapeControls; // noise scale, detail scale, base variation, base softness
    float4 samplingControls; // view samples, light samples, light absorption, wake radius
    float4 entryPlane; // xyz: forward normal, w: distance from camera (zero disables clipping)
    float4 wake[4];
    float4 bulletTrails[16]; // pairs: start.xyz + strength, end.xyz + radius
    float4 interaction; // low density scale, any trails, upper trails, reserved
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

float WakeDensity(float3 position, float density)
{
    float radius = samplingControls.w;
    if (radius <= 0 || wake[0].w <= 0 || density <= 0.001f) { return density; }
    float removed = 0;
    [unroll]
    for (int index = 0; index < 3; ++index) {
        float4 start = wake[index];
        float4 segment = wake[index + 1] - start;
        float3 offset = position - start.xyz;
        float fraction = saturate(dot(offset, segment.xyz) / max(dot(segment.xyz, segment.xyz), 0.0001f));
        float3 delta = offset - segment.xyz * fraction;
        float radial = dot(delta, delta) / (radius * radius);
        float strength = smoothstep(0, 0.85f, start.w + segment.w * fraction);
        removed = max(removed, strength * (1 - smoothstep(0.12f, 1, radial)));
    }
    return density * (1 - removed);
}

float BulletDensity(float3 position, float density)
{
    if (density <= 0.001f) { return 0; }
    float removed = 0;
    [loop]
    for (int index = 0; index < 8; ++index) {
        float4 start = bulletTrails[2 * index];
        if (start.w <= 0) { continue; }
        float4 end = bulletTrails[2 * index + 1];
        float3 path = end.xyz - start.xyz;
        float3 offset = position - start.xyz;
        float t = saturate(dot(offset, path) / max(dot(path, path), 0.000001f));
        float3 delta = offset - path * t;
        // Feather the whole cross-section and let the wake widen behind the projectile.
        float3 behindTip = path * (1 - t);
        float opening = smoothstep(0, 9 * end.w * end.w, dot(behindTip, behindTip));
        float radius = end.w * lerp(0.45f, 1.0f, opening);
        float edge = saturate(1 - dot(delta, delta) / max(radius * radius, 0.00001f));
        float strength = smoothstep(0, 0.95f, start.w);
        removed = max(removed, edge * edge * strength);
    }
    return density * (1 - removed);
}

static const float3 kLowRadii = float3(65, 34, 60);

float Puff(float3 local, float3 center, float3 radii)
{
    float3 delta = (local - center) / radii;
    return 1 - dot(delta, delta);
}

float LowDensity(float3 local)
{
    float radial = dot(local, local);
    if (radial >= 1) { return 0; }
    float body = Puff(local, float3(0, 0, 0), float3(0.76f, 0.48f, 0.77f));
    body = max(body, Puff(local, float3(-0.39f, 0.22f, -0.16f), float3(0.42f, 0.47f, 0.43f)));
    body = max(body, Puff(local, float3(0.04f, 0.35f, 0.05f), float3(0.41f, 0.54f, 0.48f)));
    body = max(body, Puff(local, float3(0.46f, 0.13f, 0), float3(0.39f, 0.44f, 0.5f)));
    body = max(body, Puff(local, float3(0.2f, 0.08f, -0.46f), float3(0.32f, 0.41f, 0.33f)));
    body = max(body, Puff(local, float3(-0.35f, -0.1f, -0.52f), float3(0.26f, 0.35f, 0.29f)));
    body = max(body, Puff(local, float3(0.04f, -0.12f, -0.62f), float3(0.23f, 0.32f, 0.26f)));
    body = max(body, Puff(local, float3(-0.14f, 0.32f, -0.48f), float3(0.25f, 0.34f, 0.32f)));
    float3 uv = local * float3(0.78f, 0.41f, 0.72f) * shapeControls.x + 0.5f;
    float4 shape = cloudNoise.SampleLevel(wrapSampler, uv, 0);
    float noise = dot(shape, float4(0.28f, 0.48f, 0.18f, 0.06f));
    float surface = body + (noise - 0.49f) * 1.85f + (layerAndDensity.w - 0.5f);
    return smoothstep(-0.12f, 0.36f, surface) * (1 - smoothstep(0.8f, 1, radial));
}

float4 LowCloud(float3 origin, float3 ray, float nearLimit, float limit)
{
    if (sunDirectionAndCloudZ.w < 0) { return 0; }
    float3 center = float3(0, sunColor.w, sunDirectionAndCloudZ.w);
    float3 local = (origin - center) / kLowRadii;
    float3 direction = ray / kLowRadii;
    float a = dot(direction, direction);
    float b = dot(local, direction);
    float discriminant = b * b - a * (dot(local, local) - 1);
    if (discriminant <= 0) { return 0; }
    float root = sqrt(discriminant);
    float start = max(nearLimit, (-b - root) / a);
    float end = min(limit, (-b + root) / a);
    if (end <= start) { return 0; }

    const int kSteps = 12;
    float stepLength = (end - start) / kSteps;
    float4 cloud = 0;
    [loop]
    for (int index = 0; index < kSteps; ++index) {
        float distance = start + (index + 0.5f) * stepLength;
        float3 sampleLocal = local + direction * distance;
        float3 position = origin + ray * distance;
        float density = WakeDensity(position, LowDensity(sampleLocal));
        if (interaction.y > 0) { density = BulletDensity(position, density); }
        if (density <= 0.001f) { continue; }
        float opacity = 1 - exp(-density * layerAndDensity.z * stepLength * interaction.x);
        float shade = LowDensity(sampleLocal + sunDirectionAndCloudZ.xyz * 9 / kLowRadii);
        float brightness = saturate(0.68f + sampleLocal.y * 0.42f + (density - shade) * 0.72f - shade * 0.4f);
        float3 light = lerp(float3(0.34f, 0.53f, 0.75f), float3(1.12f, 1.11f, 1.08f), brightness);
        cloud += (1 - cloud.a) * opacity * float4(light, 1);
        if (cloud.a >= 0.99f) { break; }
    }
    return cloud;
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
    float nearLimit = 0;
    if (entryPlane.w > 0.0f) {
        float forwardRate = dot(ray, entryPlane.xyz);
        if (forwardRate <= 0.0f) { return 0.0f; }
        nearLimit = entryPlane.w / forwardRate;
    }
    float4 foreground = LowCloud(origin, ray, nearLimit, limit);
    // Detect contact before carving the wake, including when the camera trails outside the cloud.
    if (wake[0].w > 0 && entryPlane.w <= 0) {
        float3 player = wake[0].xyz;
        float contact = Density(player);
        if (sunDirectionAndCloudZ.w >= 0 && interaction.x > 0) {
            float3 center = float3(0, sunColor.w, sunDirectionAndCloudZ.w);
            contact = max(contact, LowDensity((player - center) / kLowRadii));
        }
        float mist = 0.22f * smoothstep(0, 0.85f, contact) * saturate(layerAndDensity.z * 50);
        foreground = lerp(foreground, float4(0.88f, 0.95f, 1, 1), mist);
    }
    float startDistance = nearLimit;
    float endDistance = limit;
    if (abs(ray.y) < 0.00001f) {
        if (origin.y < layerAndDensity.x || origin.y > layerAndDensity.y) { return foreground; }
    } else {
        float2 intersections = (layerAndDensity.xy - origin.y) / ray.y;
        startDistance = max(nearLimit, min(intersections.x, intersections.y));
        endDistance = min(limit, max(intersections.x, intersections.y));
    }
    if (endDistance <= startDistance) { return foreground; }

    int sampleCount = int(samplingControls.x);
    float stepLength = (endDistance - startDistance) / sampleCount;
    // Each 4x4 block covers all sixteen offsets, even with temporal filtering disabled.
    const uint kBayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    uint2 tile = uint2(input.position.xy) & 3u;
    float jitter = (kBayer[tile.x + 4 * tile.y] + 0.5f) / 16.0f;
    float3 toSun = normalize(sunDirectionAndCloudZ.xyz + float3(0, 0.0001f, 0));
    float forwardGlow = pow(saturate(dot(ray, toSun)), 12.0f);
    float3 sunlight = sunColor.rgb * (1.05f + 0.55f * forwardGlow);
    float highestWake = max(max(wake[0].y, wake[1].y), max(wake[2].y, wake[3].y));
    bool hasUpperWake = wake[0].w > 0 && highestWake + samplingControls.w >= layerAndDensity.x;
    float transmittance = 1.0f;
    float3 scattered = 0.0f;
    [loop]
    for (int index = 0; index < sampleCount; ++index) {
        float distance = startDistance + (index + jitter) * stepLength;
        float3 position = origin + ray * distance;
        float density = Density(position);
        if (interaction.z > 0) { density = BulletDensity(position, density); }
        if (hasUpperWake) {
            density = WakeDensity(position, density);
        }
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
    return foreground + (1 - foreground.a) * float4(scattered, 1.0f - transmittance);
}
