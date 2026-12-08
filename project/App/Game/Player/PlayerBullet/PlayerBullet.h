#pragma once

#include "App/Game/Common/Bullet/BaseBullet.h"

// PlayerBullet
// プレイヤー弾に共通する敵への命中処理を定義し、敵弾とは別の型として扱う。

class PlayerBullet : public BaseBullet {
public:
    // 自機弾のインスタンスを破棄する。
    virtual ~PlayerBullet() = default;
    // 衝突時の実ダメージ。整数の基本威力に対して小数倍率を適用できる。
    virtual float GetHitDamage() const { return static_cast<float>(GetDamage()); }
    // 弾種固有の命中演出を追加するための共通の呼び出し口。標準では何も行わない。
    virtual void OnHitEnemy(const Vector3& position);
};
