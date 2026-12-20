#pragma once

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
    int sampleCount = 32;
    int lightSampleCount = 3;
};
