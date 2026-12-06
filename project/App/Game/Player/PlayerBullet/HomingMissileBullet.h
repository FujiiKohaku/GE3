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
    void Initialize(Model* model) override;
    void Update() override;
    void SetTranslate(const Vector3& translate) override;
    void SetDead() override;
    void OnHitEnemy(const Vector3& position) override;
    float GetSpeed() const { return kSpeed; }
    // ロック対象と候補一覧を記録する。候補一覧は弱参照で保持し、寿命を引き延ばさない。
    void SetTarget(CombatTarget* target, const std::shared_ptr<const std::vector<CombatTarget*>>& activeTargets,
        int32_t partIndex = 0);

protected:
    // 対象の生存を確認して進行方向を曲げ、接近時の補正と通過回数によって追尾を制御する。
    void Move() override;

private:
    void CreateTrailEffect();
    void UpdateTrailPosition();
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
