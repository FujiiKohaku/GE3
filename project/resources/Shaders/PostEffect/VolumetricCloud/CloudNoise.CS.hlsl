RWTexture3D<float4> cloudNoise : register(u0);

// Wrap lattice indices before hashing so all octaves tile on the same boundary.
float3 CellRandom(int3 cell, int period)
{
    uint3 value = uint3((cell + period) % period);
    value = value * 1664525u + 1013904223u;
    value.x += value.y * value.z;
    value.y += value.z * value.x;
    value.z += value.x * value.y;
    value ^= value >> 16;
    value.x += value.y * value.z;
    value.y += value.z * value.x;
    value.z += value.x * value.y;
    return float3(value >> 8) * (1.0f / 16777216.0f);
}

float Perlin(float3 uv, int period)
{
    float3 position = uv * period;
    int3 cell = int3(floor(position));
    float3 local = frac(position);
    float3 blend = local * local * local * (local * (local * 6.0f - 15.0f) + 10.0f);
    float value = 0.0f;
    [unroll]
    for (int index = 0; index < 8; ++index) {
        int3 corner = int3(index & 1, (index >> 1) & 1, index >> 2);
        float3 gradient = CellRandom(cell + corner, period) * 2.0f - 1.0f;
        gradient *= rsqrt(max(dot(gradient, gradient), 0.0001f));
        float3 weight = lerp(1.0f - blend, blend, float3(corner));
        value += dot(gradient, local - corner) * weight.x * weight.y * weight.z;
    }
    return value;
}

float Worley(float3 uv, int period)
{
    float3 position = uv * period;
    int3 cell = int3(floor(position));
    float3 local = frac(position);
    float closestSquared = 1.0f;
    [loop]
    for (int index = 0; index < 27; ++index) {
        int3 offset = int3(index % 3, (index / 3) % 3, index / 9) - 1;
        float3 delta = offset + CellRandom(cell + offset, period) - local;
        closestSquared = min(closestSquared, dot(delta, delta));
    }
    return 1.0f - sqrt(closestSquared);
}

[numthreads(4, 4, 4)]
void main(uint3 pixel : SV_DispatchThreadID)
{
    uint width, height, depth;
    cloudNoise.GetDimensions(width, height, depth);
    float3 uv = (float3(pixel) + 0.5f) / float3(width, height, depth);
    float base = 0.5f + Perlin(uv, 4) + 0.5f * Perlin(uv, 8) + 0.25f * Perlin(uv, 16);
    cloudNoise[pixel] = float4(base, Worley(uv, 8), Worley(uv, 16), Worley(uv, 32));
}
