#pragma once
#include "Engine/CollisionManager/CollisionManager.h"
#include <cstdint>
#include <vector>

// 敵とボスの部位を、球または箱の当たり判定で表す。
struct EnemyCollisionPart {
    Vector3 position = { 0.0f, 0.0f, 0.0f };
    float radius = 3.0f;
    int32_t partIndex = 0;
    bool isBox = false;
    OBB box {};
    // 球との交差を調べる。
    CollisionHit IntersectSphere(const Sphere& sphere) const;
    // 球の移動経路に沿って当たり判定を行う。
    SweepHit SweepSphere(const Sphere& sphere, const Vector3& movement) const;
    // 水面の距離を返す。
    float GetSurfaceDistance(const Vector3& point) const;
};

class CombatTarget {
public:
    // 戦闘対象のインスタンスを破棄する。
    virtual ~CombatTarget() = default;
    // 死亡状態かを返す。
    virtual bool IsDead() const = 0;
    // 現在位置を返す。
    virtual Vector3 GetPosition() const = 0;
    // 更新前後の位置から、このフレームのワールド速度を求める。
    void RecordMotion(const Vector3& startPosition, float deltaSeconds)
    {
        if (deltaSeconds <= 0.0f) { return; }
        velocityPerSecond_ = (GetPosition() - startPosition) * (1.0f / deltaSeconds);
    }
    // 固有の軌道を持つ敵は、この等速予測を上書きする。
    virtual Vector3 PredictDisplacement(float flightSeconds) const
    {
        return velocityPerSecond_ * flightSeconds;
    }
    // 通常の敵は本体を1件、部位を持つ敵は固定の部位番号で候補を返す。
    virtual int32_t GetHomingPartCount() const { return 1; }
    // 追尾の位置を試みる。
    virtual bool TryGetHomingPosition(int32_t partIndex, Vector3& position) const
    {
        if (partIndex != 0 || IsDead()) {
            return false;
        }
        position = GetPosition();
        return true;
    }
    // 当たり判定に使うパーツを出力先に追加する。
    virtual void GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const = 0;
    // 弾の移動経路上で最初に当たった位置を調べる。
    virtual SweepHit SweepBullet(const Sphere& bullet, const Vector3& movement, int32_t& partIndex) const = 0;
    // 弾が当たったときの処理を行う。
    virtual void OnBulletHit(int32_t partIndex, float damage, const Vector3& position) = 0;
    // レイキャストの対象を登録する。
    virtual void RegisterRaycastTargets(CollisionObjectId& nextObjectId) const = 0;
    // 当たり判定パーツ被弾可能の状態かを返す。
    virtual bool IsCollisionPartDamageable(int32_t partIndex) const = 0;
    // 弾が障害物に遮られるかを確認する必要があるかを返す。
    virtual bool RequiresBulletOcclusionCheck() const { return false; }

private:
    Vector3 velocityPerSecond_{};
};
