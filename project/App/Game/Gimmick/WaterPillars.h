#pragma once

#include "Engine/3D/WaterPillarRenderer.h"
#include "Engine/Effect/EffectManager.h"
#include <vector>

class Camera;
class Player;

class WaterPillars {
public:
    // 水柱のインスタンスを作る。
    explicit WaterPillars(Camera& camera);
    // 再生中の予告ループエフェクトを停止して破棄する。
    ~WaterPillars();
    // コピー構築を禁止する。
    WaterPillars(const WaterPillars&) = delete;
    // コピー代入を禁止する。
    WaterPillars& operator=(const WaterPillars&) = delete;

    // 水柱を追加する。
    void Add(const Vector3& position, float triggerDistance, float delaySeconds);
    // 水柱を更新し、プレイヤーのHPにダメージが入ったかを返す。
    bool Update(float railDistance, float deltaTimeSeconds, Player& player);
    // 水柱を描画する。
    void Draw();

private:
    // 水柱の高さテストを実行する。
    friend bool RunWaterPillarHeightTests();

    enum class State { Waiting, Warning, Rising, Active, Fading, Finished };

    struct Pillar {
        // 柱のインスタンスを作る。
        Pillar(const Vector3& position, float triggerDistance, float delaySeconds);

        // 出現距離に到達してから、予告・上昇・維持・消失の順に状態を進める。
        void Update(float railDistance, float deltaTimeSeconds);
        // 倍率を更新する。
        void UpdateScale();
        // 当たり判定を確認する。
        bool CheckCollision(const Vector3& playerPosition) const;
        // 柱を描画する。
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
