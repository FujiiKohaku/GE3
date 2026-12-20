#pragma once
#include "Engine/Math/MathStruct.h"
#include <array>

struct CloudBulletTrail {
    Vector3 start {};
    float strength = 0.0f;
    Vector3 end {};
    float radius = 0.0f;
};

struct CloudWake {
    std::array<Vector4, 4> player {}; // xyz: world position, w: remaining lifetime fraction
    std::array<CloudBulletTrail, 8> bullets {};
};

struct VolumetricCloudSettings {
    bool isEnabled = true;
    float bottomHeight = 125.0f;
    float topHeight = 360.0f;
    float maxDistance = 4200.0f;
    float density = 0.021f;
    float coverage = 0.5f;
    float noiseScale = 1.0f;
    float detailScale = 3.9f;
    float baseVariation = 0.36f;
    float baseSoftness = 0.24f;
    float lightAbsorption = 2.5f;
    float wakeRadius = 9.0f;
    float recoverySeconds = 2.0f;
    float lowCloudCenterZ = 650.0f;
    float lowCloudDensityScale = 2.4f;
    float bulletHoleRadius = 5.0f;
    float bulletRecoverySeconds = 1.4f;
    int sampleCount = 32;
    int lightSampleCount = 3;
};
