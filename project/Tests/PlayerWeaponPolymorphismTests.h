#pragma once
#include "App/Game/Player/Player.h"
#include "Tests/PlayerWeaponTestAccess.h"
#include <cstring>

// アサルトの連射数とホーミングミサイルの待ち時間を検証する。
inline bool RunPlayerWeaponPolymorphismTests()
{
    Player player;
    PlayerWeaponController controller(player);
    PlayerWeaponTestAccess access(controller);
    if (std::strcmp(controller.GetCurrentWeaponName(), "アサルト") != 0) { return false; }
    int shots = access.GetRequestedShotCount(true, true, 0.0f);
    shots += access.GetRequestedShotCount(true, false, 0.5f);
    if (shots != 11) { return false; }
    if (access.GetRequestedShotCount(false, false, 1.0f) != 0) { return false; }
    if (access.GetRequestedShotCount(true, true, 0.1f) != 3) { return false; }
    controller.SetWeaponType(PlayerWeaponController::WeaponType::HomingMissile);
    if (!access.IsWeaponReady()) { return false; }
    access.StartCooldown();
    if (access.IsWeaponReady()) { return false; }
    access.UpdateCooldowns(1.0f);
    if (controller.GetMissileReloadRatio() != 0.25f || access.IsWeaponReady()) { return false; }
    access.UpdateCooldowns(3.0f);
    if (!access.IsWeaponReady()) { return false; }
    for (int framesPerSecond : { 30, 60, 120 }) {
        PlayerWeaponController timedController(player);
        PlayerWeaponTestAccess timedAccess(timedController);
        timedController.SetWeaponType(PlayerWeaponController::WeaponType::HomingMissile);
        if (!timedAccess.IsWeaponReady()) { return false; }
        timedAccess.StartCooldown();
        const float deltaTimeSeconds = 1.0f / static_cast<float>(framesPerSecond);
        for (int frame = 0; frame < framesPerSecond * 4; ++frame) {
            timedAccess.UpdateCooldowns(deltaTimeSeconds);
        }
        if (!timedAccess.IsWeaponReady()) { return false; }
    }
    return true;
}
