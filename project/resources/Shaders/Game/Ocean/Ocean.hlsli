struct OceanWakePoint
{
    float4 positionTimeStrength; // world XZ, birth time, strength
    float4 directionSize; // forward XZ (radial: reveal delay, 0), width, kind (0: directional, 1: radial)
};

struct OceanLight
{
    float4 positionRadius;
    float4 radianceDecay;
};

struct OceanConstants
{
    float4x4 viewProjection;
    float4x4 world;
    float4 cameraPositionAndTime;
    float4 waveParameters;
    float4 deepColor;
    float4 crestColor;
    float4 wakeMeta; // count, mesh focus XZ, reserved
    float4 sunDirectionAndIntensity;
    float4 sunColor;
    OceanWakePoint wakes[48];
    float4 waveView; // camera XZ, horizontal camera direction XZ
    float4 cloudShadow; // strength, inverse scale, softness, reserved
    float4 cloudOffset; // xy: wind displacement, z: effect light count
    OceanLight effectLights[8];
};

struct OceanVertexOutput
{
    float4 position : SV_POSITION;
    float3 worldPosition : POSITION0;
    float3 normal : NORMAL0;
    float2 waveData : TEXCOORD0;
    float2 wakeData : TEXCOORD1; // signed interaction height, slope magnitude
};

ConstantBuffer<OceanConstants> gOcean : register(b0);
