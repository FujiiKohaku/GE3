#include "../../Shaders/Common/Particle.hlsli"

ConstantBuffer<EmitterSphere> emitter : register(b0);
ConstantBuffer<PerFrame> frame : register(b1);
ConstantBuffer<EffectSettings> settings : register(b2);
RWStructuredBuffer<ParticleCS> particles : register(u0);
RWStructuredBuffer<int> freeListIndex : register(u1);
RWStructuredBuffer<uint> freeList : register(u2);

[numthreads(256, 1, 1)]
void main(uint3 dispatchId : SV_DispatchThreadID)
{
    uint count = min(emitter.count, emitter.maxParticles);
    uint index = dispatchId.x;
    if (emitter.emit == 0 || index >= count) { return; }

    int slot;
    InterlockedAdd(freeListIndex[0], -1, slot);
    if (slot < 0 || slot >= int(emitter.maxParticles)) {
        InterlockedAdd(freeListIndex[0], 1, slot);
        return;
    }

    ParticleCS particle = (ParticleCS)0;
    particle.translate = emitter.translate;
    particle.color = settings.startColor;
    particle.padding.x = 1.0f;
    particle.lifeTime = settings.lifeTime * 0.62f;
    float phase = frac(dot(emitter.translate, float3(0.113f, 0.271f, 0.087f)) + frame.time * 0.73f);
    particle.rotation = phase * 6.2831853f;

    // Slot zero marks the expanding shell. The remaining particles cover a Fibonacci sphere.
    if (index > 0) {
        float seed = frac(sin(float(index) * 17.23f + phase) * 43758.5453f);
        float elevation = 1.0f - 2.0f * (float(index) - 0.5f) / float(count - 1);
        float radius = sqrt(saturate(1.0f - elevation * elevation));
        float angle = particle.rotation + float(index) * 2.3999632f + seed * 0.36f;
        float3 direction = float3(cos(angle) * radius, elevation, sin(angle) * radius);
        particle.translate += direction * emitter.radius;
        particle.velocity = direction * lerp(51.0f, 114.0f, seed) + settings.velocity;
        particle.lifeTime = settings.lifeTime * lerp(0.68f, 1.18f, frac(seed * 7.1f));
        particle.padding.x = lerp(0.6f, 1.2f, frac(seed * 3.3f));
        particle.padding.y = 1.0f;
    }
    particles[freeList[slot]] = particle;
}
