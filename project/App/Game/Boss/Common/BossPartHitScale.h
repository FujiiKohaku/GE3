#pragma once
#include "App/Game/Config/BossConfigLoader.h"
#include <algorithm>

class BossPartHitScale final {
public:
    // ボスのパーツ被弾時の拡縮を開始する。
    void Start() { remainingSeconds_ = BossConfigLoader::Get().common.partHitScaleDurationSeconds; }

    // ボスのパーツ被弾時の拡縮を更新する。
    float Update(float deltaTimeSeconds)
    {
        if (remainingSeconds_ <= 0.0f) { return 1.0f; }

        const auto& common = BossConfigLoader::Get().common;
        const float duration = (std::max)(0.01f, common.partHitScaleDurationSeconds);
        const float weight = remainingSeconds_ / duration;
        remainingSeconds_ = (std::max)(0.0f, remainingSeconds_ - (std::max)(0.0f, deltaTimeSeconds));
        return 1.0f + common.partHitScaleIncrease * weight * weight;
    }

private:
    float remainingSeconds_ = 0.0f;
};
