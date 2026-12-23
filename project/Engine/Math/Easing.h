#pragma once
#include <algorithm>

namespace Easing {
inline float Clamp01(float value)
{
    return std::clamp(value, 0.0f, 1.0f);
}

inline float InverseLerp(float start, float end, float value)
{
    const float span = end - start;
    if (span <= 0.0001f && span >= -0.0001f) {
        return value >= end ? 1.0f : 0.0f;
    }
    return Clamp01((value - start) / span);
}

inline float SmoothStep(float value)
{
    const float clamped = Clamp01(value);
    return clamped * clamped * (3.0f - 2.0f * clamped);
}

inline float SmootherStep(float value)
{
    const float clamped = Clamp01(value);
    return clamped * clamped * clamped * (10.0f + clamped * (-15.0f + 6.0f * clamped));
}

inline float EaseOutQuad(float value)
{
    const float inv = 1.0f - Clamp01(value);
    return 1.0f - inv * inv;
}

inline float EaseOutBack(float value)
{
    const float clamped = Clamp01(value);
    constexpr float kC1 = 1.702f;
    constexpr float kC3 = kC1 + 1.0f;
    const float shifted = clamped - 1.0f;
    return 1.0f + kC3 * shifted * shifted * shifted +
        kC1 * shifted * shifted;
}
inline float EaseInQuart(float time)
{
    time = std::clamp(time, 0.0f, 1.0f);
    return time * time * time * time;
}

inline float EaseInCubic(float time)
{
    time = std::clamp(time, 0.0f, 1.0f);
    return time * time * time;
}

inline float EaseOutCubic(float value)
{
    const float clamped = Clamp01(value);
    const float inv = 1.0f - clamped;
    return 1.0f - inv * inv * inv;
}

inline float EaseInOutCubic(float value)
{
    const float clamped = Clamp01(value);
    if (clamped < 0.5f) {
        return 4.0f * clamped * clamped * clamped;
    }
    const float inv = -2.0f * clamped + 2.0f;
    return 1.0f - (inv * inv * inv) * 0.5f;
}

inline float EaseOutQuart(float value)
{
    const float clamped = Clamp01(value);
    const float inv = 1.0f - clamped;
    return 1.0f - inv * inv * inv * inv;
}

inline float EaseOutQuint(float value)
{
    const float clamped = Clamp01(value);
    const float inv = 1.0f - clamped;
    return 1.0f - inv * inv * inv * inv * inv;
}

}
