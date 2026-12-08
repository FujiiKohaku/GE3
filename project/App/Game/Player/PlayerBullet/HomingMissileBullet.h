#pragma once

#include "PlayerBullet.h"
#include "Engine/Effect/EffectManager.h"
#include <cstdint>
#include <memory>
#include <vector>

// HomingMissileBullet
// 生存しているロック対象へ進行方向を曲げ、目標を通り過ぎた回数も管理するミサイル。

class CombatTarget;

class HomingMissileBullet : public PlayerBullet {
public:
    // ミサイルの見た目と威力を設定し、追従する航跡エフェクトを開始する。
    void Initialize(Model* model) override;
    // 移動と寿命を更新し、航跡を追従させる。消滅した場合は航跡を停止する。
    void Update() override;
    // 位置を設定する。
    void SetTranslate(const Vector3& translate) override;
    // 弾を消滅扱いにし、その場に航跡だけが残り続けないよう停止する。
    void SetDead() override;
    // ヒット敵を受けたときの処理を行う。
    void OnHitEnemy(const Vector3& position) override;
    // 速度を返す。
    float GetSpeed() const { return kSpeed; }
    // ロック対象と候補一覧を記録する。候補一覧は弱参照で保持し、寿命を引き延ばさない。
    void SetTarget(CombatTarget* target, const std::shared_ptr<const std::vector<CombatTarget*>>& activeTargets,
        int32_t partIndex = 0);

protected:
    // 対象の生存を確認して進行方向を曲げ、接近時の補正と通過回数によって追尾を制御する。
    void Move() override;

private:
    // ミサイルの位置を追いかけるループエフェクトを生成する。
    void CreateTrailEffect();
    // 弾の位置に航跡の発生位置を追従させる。
    void UpdateTrailPosition();
    // 再生中の航跡を停止し、エフェクトのハンドルを無効化する。
    void StopTrailEffect();

    static constexpr float kSpeed = 180.0f;
    static constexpr float kScale = 2.0f;
    EffectHandle trailEffectHandle_ = kInvalidEffectHandle;
    std::shared_ptr<Vector3> trailPosition_;

    CombatTarget* target_ = nullptr;
    int32_t targetPartIndex_ = 0;
    std::weak_ptr<const std::vector<CombatTarget*>> activeTargets_;
    static constexpr float kHomingStrength = 0.08f;
    int targetPassCount_ = 0;

    static constexpr float kCloseHomingDistance = 50.0f;
    static constexpr float kCloseHomingStrength = 0.32f;
    static constexpr float kTargetSnapDistance = 10.0f;
    static constexpr int kMaxTargetPassCount = 2;
};
