#pragma once
#include "Engine/Math/MathStruct.h"
#include <algorithm>
#include <cmath>

namespace OceanSurfaceMath {
#define OCEAN_WAKE_VECTOR Vector3
#define OCEAN_WAKE_MAKE(x, y, z) Vector3{x, y, z}
#define OCEAN_WAKE_EXP(x) std::exp(x)
#define OCEAN_WAKE_SQRT(x) std::sqrt(x)
#define OCEAN_WAKE_ABS(x) std::abs(x)
#define OCEAN_WAKE_CLAMP(x, a, b) std::clamp(x, a, b)
#define OCEAN_WAKE_INLINE inline
#include "../../resources/Shaders/Game/Ocean/OceanWakeShape.hlsli"

#define OCEAN_WAVE_VECTOR Vector3
#define OCEAN_WAVE_MAKE(x, y, z) Vector3{x, y, z}
#define OCEAN_WAVE_FLOOR(value) std::floor(value)
#define OCEAN_WAVE_SQRT(value) std::sqrt(value)
#define OCEAN_WAVE_SIN(value) std::sin(value)
#define OCEAN_WAVE_COS(value) std::cos(value)
#define OCEAN_WAVE_INLINE inline
#include "../../resources/Shaders/Game/Ocean/OceanWaveShape.hlsli"
#undef OCEAN_WAVE_VECTOR
#undef OCEAN_WAVE_MAKE
#undef OCEAN_WAVE_FLOOR
#undef OCEAN_WAVE_SQRT
#undef OCEAN_WAVE_SIN
#undef OCEAN_WAVE_COS
#undef OCEAN_WAVE_INLINE

inline Vector3 Displacement(float x, float z, float time, float amplitude, float frequency,
    const Vector3* focus = nullptr, const Vector4* waveView = nullptr) {
    Vector3 result{};
    if (waveView) {
        const float motion = OceanWaveMotion(x - waveView->x, z - waveView->y, waveView->z, waveView->w).x;
        if (motion <= 0.0f) { return result; }
        amplitude *= motion;
    }
    float detailWeight = 1.0f;
    if (focus) { detailWeight = OceanWaveDetail(x - focus->x, z - focus->z).x; }
#define OCEAN_WAVE(dx, dz, f, a, speed, steepness, phase, isDetail) \
    if (!isDetail || detailWeight > 0.0f) { \
        float layerAmplitude = amplitude; \
        if (isDetail) { layerAmplitude *= detailWeight; } \
        const auto wave = EvaluateOceanWave(x, z, time, layerAmplitude, frequency, dx, dz, f, a, speed, steepness, phase); \
        result.x += wave.displacement.x; \
        result.y += wave.displacement.y; \
        result.z += wave.displacement.z; \
    }
#include "../../resources/Shaders/Game/Ocean/OceanWaveLayers.hlsli"
#undef OCEAN_WAVE
    return result;
}
inline float Height(float worldX, float worldZ, float time, float baseHeight, float amplitude, float frequency,
    const Vector3* focus = nullptr, const Vector4* waveView = nullptr) {
    // Gerstner waves also move vertices horizontally. Invert that displacement before sampling Y.
    float x = worldX, z = worldZ;
    for (int i = 0; i < 6; ++i) {
        const auto wave = Displacement(x, z, time, amplitude, frequency, focus, waveView);
        x = worldX - wave.x; z = worldZ - wave.z;
    }
    return baseHeight + Displacement(x, z, time, amplitude, frequency, focus, waveView).y;
}
}
