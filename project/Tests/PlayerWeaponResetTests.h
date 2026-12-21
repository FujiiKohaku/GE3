#pragma once

#include "App/Game/Player/Player.h"
#include "Tests/PlayerWeaponTestAccess.h"
#include "App/Game/Enemy/BaseEnemy.h"
#include "App/Game/Player/PlayerBullet/NormalBullet.h"
#include "App/Game/Player/PlayerBullet/HomingMissileBullet.h"
#include "Engine/Camera/Camera.h"
#include "Tests/PlayerWeaponPolymorphismTests.h"
#include <cassert>

class PlayerWeaponResetBulletProbe final : public PlayerBullet {
public:
    explicit PlayerWeaponResetBulletProbe(bool& stopped, bool& destroyed)
        : stopped_(stopped), destroyed_(destroyed) {}
    void SetDead() override { stopped_ = true; }
    ~PlayerWeaponResetBulletProbe() override { destroyed_ = true; }
private:
    bool& stopped_;
    bool& destroyed_;
};

inline bool RunPlayerWeaponResetTests()
{
    NormalBullet assaultBullet;
    assaultBullet.SetDamage(1);
    assert(assaultBullet.GetHitDamage() == 0.5f);
    assaultBullet.SetDamage(2);
    assert(assaultBullet.GetHitDamage() == 1.0f);
    HomingMissileBullet homingBullet;
    homingBullet.SetDamage(10);
    assert(homingBullet.GetHitDamage() == 10.0f);
    Player player;
    player.SetScale({ 1.0f, 1.0f, 1.0f });
    player.SetRotate({ 0.0f, 0.0f, 0.0f });
    player.SetTranslate({ 0.0f, 0.0f, 0.0f });
    PlayerWeaponController controller(player);
    PlayerWeaponTestAccess access(controller);
    Camera camera;
    controller.SetCamera(&camera);
    bool stopped = false;
    bool destroyed = false;
    access.PrepareReset(std::make_unique<PlayerWeaponResetBulletProbe>(stopped, destroyed), 100);
    controller.SetWeaponType(PlayerWeaponController::WeaponType::HomingMissile);
    assert(access.IsWeaponReady());
    access.StartCooldown();
    assert(controller.GetMissileReloadRatio() == 0.0f);
    constexpr int kMaxShots = 1000;
    for (int index = 0; index < kMaxShots && controller.GetHeatRatio() < 1.0f; ++index) {
        access.AddShotHeat();
    }
    access.UpdateAssaultHeat(1.0f, true);
    assert(controller.IsOverheated());
    controller.SetHomingTargets({ nullptr });
    const auto sharedTargets = access.GetHomingTargets();
    access.UpdateHomingTrigger(true, nullptr);

    // 非選択のアサルトに、連射間隔の途中の状態を作る。
    controller.SetWeaponType(PlayerWeaponController::WeaponType::Assault);
    const Vector3 leftMuzzle = access.GetMuzzlePosition();
    access.SelectRightMuzzle();
    const Vector3 rightMuzzle = access.GetMuzzlePosition();
    assert(leftMuzzle.x < rightMuzzle.x);
    assert(leftMuzzle.y == rightMuzzle.y && leftMuzzle.z == rightMuzzle.z);
    int shots = access.GetRequestedShotCount(true, false, 0.04f);
    assert(shots == 0);

    // メニュー操作後の入力禁止は、戦闘状態のリセットで解除する。
    controller.BlockFireUntilRelease();
    assert(access.IsFireBlocked());
    // 描画初期化なしで、Initializeと同じ戦闘状態リセットを検証する。
    access.ResetCombatState();
    assert(!access.IsFireBlocked());
    assert(stopped && destroyed && controller.GetBullets().empty());
    assert(controller.GetWeaponType() == PlayerWeaponController::WeaponType::Assault && controller.GetShotsFired() == 0);
    assert(access.IsNextShotLeft());
    assert(access.GetMuzzlePosition().x == leftMuzzle.x);
    assert(std::strcmp(controller.GetCurrentWeaponName(), "アサルト") == 0);
    assert(controller.GetHeatRatio() == 0.0f && !controller.IsOverheated());
    controller.SetWeaponType(PlayerWeaponController::WeaponType::HomingMissile);
    assert(controller.GetMissileReloadRatio() == 1.0f);
    assert(access.HasCamera(camera) && sharedTargets->empty());
    assert(!access.UpdateHomingTrigger(false, &camera));

    // ロックなしと発射前にロックを失った場合は、弾もクールダウンも発生しない。
    Model bulletModel;
    access.SetBulletModel(bulletModel);
    access.UpdateHomingInput(true);
    access.UpdateHomingInput(false);
    assert(!controller.FireBullet());
    assert(controller.GetBullets().empty() && controller.GetShotsFired() == 0);
    assert(controller.GetMissileReloadRatio() == 1.0f);

    BaseEnemy target;
    controller.SetHomingTargets({ &target });
    access.HoldLock(target);
    controller.SetHomingTargets({});
    access.UpdateHomingInput(false);
    assert(controller.GetBullets().empty() && controller.GetShotsFired() == 0);
    assert(controller.GetMissileReloadRatio() == 1.0f);

    controller.SetHomingTargets({ &target });
    access.HoldLock(target);
    assert(access.UpdateHomingTrigger(false, &camera));
    target.SetDead(true);
    access.HoldHomingFire();
    access.UpdateHomingInput(false);
    assert(!access.HasLocks());
    assert(controller.GetBullets().empty() && controller.GetShotsFired() == 0);
    assert(controller.GetMissileReloadRatio() == 1.0f);

    controller.SetWeaponType(PlayerWeaponController::WeaponType::Assault);
    shots = access.GetRequestedShotCount(true, false, 0.02f);
    assert(shots == 0);
    access.ResetCombatState(); // 繰り返しても安全。
    return true;
}
