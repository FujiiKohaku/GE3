Texture2D<float4> noiseTexture : register(t0);
SamplerState noiseSampler : register(s0);

struct AuraFragment
{
    float4 position : SV_Position;
    float ageSeconds : TEXCOORD0;
    float4 aura : COLOR0;
};

float4 main(AuraFragment input) : SV_Target0
{
    float2 local = input.aura.xy;
    float radius = length(local);
    float phase = input.aura.z;
    float timeSeconds = input.ageSeconds;
    float2 drift = float2(0.09f, -0.16f) * timeSeconds;
    float coarse = noiseTexture.Sample(noiseSampler, local * 0.42f + drift + phase).r;
    float fine = noiseTexture.Sample(noiseSampler, local * 0.87f - drift.yx + phase * 3.7f).r;
    float wisps = smoothstep(0.22f, 0.68f, coarse * 0.65f + fine * 0.35f);
    float glow = exp2(-9.0f * radius * radius);
    float mist = 1.0f - smoothstep(0.20f, 0.65f + 0.35f * wisps, radius);
    float pulse = 1.0f + 0.06f * sin(timeSeconds * 5.0f + phase * 6.283185f);
    float opacity = (0.85f * glow + mist * wisps * wisps) * pulse * (1.0f - smoothstep(0.85f, 1.0f, radius));
    float3 tint = lerp(float3(1.65f, 0.048f, 0.012f), float3(0.94f, 0.12f, 1.8f), input.aura.w);
    return float4(tint, saturate(opacity));
}
