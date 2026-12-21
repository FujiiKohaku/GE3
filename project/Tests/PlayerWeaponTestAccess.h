#pragma once

#include "App/Game/Player/Player.h"
#include <utility>

// 描画や実機入力がないテストで、射撃の各段階を個別に進める。
class PlayerWeaponTestAccess {
public:
    explicit PlayerWeaponTestAccess(PlayerWeaponController& controller) : controller_(controller) {}

    int GetRequestedShotCount(bool isHeld, bool isTriggered, float deltaTimeSeconds)
    {
        return controller_.GetRequestedShotCount(isHeld, isTriggered, deltaTimeSeconds);
    }
    bool IsWeaponReady() const { return controller_.IsWeaponReady(); }
    void StartCooldown() { controller_.StartCooldown(); }
    void UpdateCooldowns(float deltaTimeSeconds) { controller_.UpdateCooldowns(deltaTimeSeconds); }
    void AddShotHeat() { controller_.AddShotHeat(); }
    void UpdateAssaultHeat(float deltaTimeSeconds, bool isHeld)
    {
        controller_.UpdateAssaultHeat(deltaTimeSeconds, isHeld);
    }
    int GetShotDamage(int damage) const { return controller_.GetShotDamage(damage); }
    auto ResolveConeRay() const
    {
        return controller_.FindConeRayPoint({{0, 0, 0}, 1.0f}, 6.0f, {}, {0, 0, 220});
    }

    void PrepareReset(std::unique_ptr<PlayerBullet> bullet, uint64_t shotsFired)
    {
        controller_.bullets_.push_back(std::move(bullet));
        controller_.shotsFired_ = shotsFired;
    }
    void ResetCombatState() { controller_.ResetCombatState(); }
    bool IsFireBlocked() const { return controller_.isFireBlocked_; }
    bool HasCamera(const Camera& camera) const { return controller_.camera_ == &camera; }
    void SetBulletModel(Model& model) { controller_.bulletModel_ = &model; }
    void SelectRightMuzzle() { controller_.isNextAssaultShotLeft_ = false; }
    bool IsNextShotLeft() const { return controller_.isNextAssaultShotLeft_; }
    Vector3 GetMuzzlePosition() const { return controller_.CalculateShotMuzzlePosition(); }

    std::shared_ptr<const std::vector<CombatTarget*>> GetHomingTargets() const
    {
        return controller_.homingTargets_;
    }
    void UpdateHomingInput(bool isHeld) { controller_.UpdateHomingInput(isHeld); }
    bool UpdateHomingTrigger(bool isHeld, Camera* camera)
    {
        return controller_.UpdateHomingFireInput(isHeld, true, camera, {}, {}, {});
    }
    void HoldHomingFire() { controller_.wasHomingFireHeld_ = true; }
    void HoldLock(CombatTarget& target)
    {
        HoldHomingFire();
        controller_.lockedTargets_.push_back({ &target });
    }
    void AimAt(Camera& camera, const Vector3& forward, const Vector2& aimPosition)
    {
        controller_.UpdateHomingTargets(true, &camera, {}, forward, aimPosition);
    }
    bool HasLocks() const { return !controller_.lockedTargets_.empty(); }
    bool HasOnlyLockedPart(int partIndex) const
    {
        return controller_.lockedTargets_.size() == 1 &&
            controller_.lockedTargets_.front().partIndex == partIndex;
    }

private:
    PlayerWeaponController& controller_;
};
