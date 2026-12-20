#include "../Common/ParticlePixelCommon.hlsli"
#include "../Common/ParticleFogCommon.hlsli"

PixelShaderOutput main(VertexShaderOutput input)
{
    float age = input.texcoord.x;
    float4 color = input.color;
    if (input.texcoord.y < 0.5f) {
        float3 direction = normalize(input.normal);
        float wave = sin(dot(direction, float3(13, 8, 6)) - age * 7.0f);
        float turbulence = sin(dot(direction, float3(-6, 17, 9)) + wave * 2.1f + age * 4.0f);
        float facing = saturate(color.a);
        float breakup = turbulence * 0.17f + wave * 0.14f;
        float fire = smoothstep(0.08f, 0.62f, facing + breakup - age * 0.58f);
        float core = smoothstep(0.52f, 0.94f, facing + breakup * 0.45f);
        float flash = 1.0f - smoothstep(0.12f, 0.53f, age);
        float fade = 1.0f - smoothstep(0.26f, 1.0f, age);
        color.a = smoothstep(0.0f, 0.32f, facing) * fade * (0.05f + fire * 0.82f);
        color.rgb *= float3(1.0f, 0.40f, 0.12f);
        color.rgb += float3(4.0f, 3.4f, 2.1f) * core * flash;
    } else {
        float heat = smoothstep(-0.7f, 0.7f, input.normal.y);
        color.rgb += float3(0.9f, 0.8f, 0.48f) * heat * (1.0f - age);
        color.a *= 0.50f * (0.35f + 0.65f * heat);
    }
    if (color.a < 0.01f) { discard; }
    return MakeParticlePixelOutput(ApplyParticleFog(color * gMaterial.color, input));
}
