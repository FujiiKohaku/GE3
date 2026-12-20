#include "../Common/ParticleRenderCommon.hlsli"

VertexShaderOutput main(VertexShaderInput input, uint instanceId : SV_InstanceID)
{
    ParticleCS particle = gParticles[instanceId];
    VertexShaderOutput output = (VertexShaderOutput)0;
    if (particle.color.a <= 0.0f || particle.scale.x <= 0.0f) { return output; }

    float age = saturate(particle.currentTime / max(particle.lifeTime, 0.001f));
    float3 local = input.position.xyz * 2.0f;
    float3 offset;
    if (particle.padding.y < 0.5f) {
        float remaining = 1.0f - age;
        float radius = 0.375f + 7.275f * (1.0f - remaining * remaining * remaining);
        float ripple = sin(dot(local, float3(4.1f, 6.7f, 3.5f)) + particle.rotation + age * 3.0f);
        offset = local * radius * (1.0f + 0.12f * ripple);
    } else {
        // Stretch the mesh along the actual 3D velocity, tapering towards its tail.
        float3 axis = normalize(particle.velocity);
        float3 reference = float3(0, 1, 0);
        if (abs(axis.y) > 0.98f) { reference = float3(1, 0, 0); }
        float3 right = normalize(cross(reference, axis));
        float3 up = cross(axis, right);
        float width = particle.scale.x * (0.19f + 0.11f * local.y);
        float halfLength = particle.scale.x * (1.35f + 0.032f * length(particle.velocity));
        offset = (right * local.x + up * local.z) * width + axis * local.y * halfLength;
    }
    output.normal = local;
    output.worldPosition = particle.translate + offset;
    output.position = mul(float4(output.worldPosition, 1), gPerView.viewProjection);
    float3 toCamera = gPerView.cameraPosition - output.worldPosition;
    output.viewDistance = length(toCamera);
    output.texcoord = float2(age, particle.padding.y);
    output.color = particle.color;
    if (particle.padding.y < 0.5f) {
        output.color.a = dot(local, toCamera / max(output.viewDistance, 0.001f));
    }
    return output;
}
