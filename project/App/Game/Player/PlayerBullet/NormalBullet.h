#pragma once

#include "PlayerBullet.h"

// NormalBullet
// プレイヤーの通常弾の描画設定と、敵への命中時のエフェクトを扱う。
class NormalBullet : public PlayerBullet {
public:
    // 両翼から交互に撃つアサルトの威力を従来の半分にする。
    float GetHitDamage() const override
    {
        constexpr float kAssaultHitDamageMultiplier = 0.5f;
        return PlayerBullet::GetHitDamage() * kAssaultHitDamageMultiplier;
    }
    // 通常弾の色・シェーダー・霧や影の設定を適用し、機体から見やすい弾にする。
    void Initialize(Model* model) override;
    // への飛行を揃える。
    void AlignToFlight(const Vector3& velocity);

    // 共通の移動と寿命処理を使い、通常弾を進める。
    void Update() override;

    // 通常弾の命中位置へヒットエフェクトを出す。
    void OnHitEnemy(const Vector3& position) override;
};
