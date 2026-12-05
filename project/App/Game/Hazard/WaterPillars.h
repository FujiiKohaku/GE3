#pragma once

#include "Engine/3D/WaterPillarRenderer.h"
#include "Engine/Effect/EffectManager.h"
#include <vector>

class Camera;
class Player;

class WaterPillars {
public:
    explicit WaterPillars(Camera& camera);
    WaterPillars(const WaterPillars&) = delete;
    WaterPillars& operator=(const WaterPillars&) = delete;

    void Add(const Vector3& position, float triggerDistance, float delaySeconds);
    // 水柱を更新し、プレイヤーのHPにダメージが入ったかを返す。
    bool Update(float railDistance, float deltaTimeSeconds, Player& player);
    void Draw();

private:
    friend bool RunWaterPillarHeightTests();

    enum class State { Waiting, Warning, Rising, Active, Fading, Finished };

    struct Pillar {
        Pillar(const Vector3& position, float triggerDistance, float delaySeconds);

        void Update(float railDistance, float deltaTimeSeconds);
        void UpdateScale();
        bool CheckCollision(const Vector3& playerPosition) const;
        void Draw(WaterPillarRenderer& renderer) const;

        Vector3 position_ {};
        float warningDistance_ = 0.0f;
        float delaySeconds_ = 0.0f;
        float elapsedSeconds_ = 0.0f;
        State state_ = State::Waiting;
        Vector3 scale_ {};
        EffectHandle warningEffect_ = kInvalidEffectHandle;
    };

    WaterPillarRenderer renderer_;
    std::vector<Pillar> pillars_;
};
