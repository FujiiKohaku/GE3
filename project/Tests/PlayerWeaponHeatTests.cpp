#include "App/Game/Player/Player.h"
#include "Tests/PlayerWeaponTestAccess.h"
#include "Tests/PlayerWeaponResetTests.h"
#include "Tests/PlayerWeaponPolymorphismTests.h"
#include <cassert>
#include <cmath>
#include <string_view>
#include <cstdio>

struct PlayerWeaponHeatTestAccess {
    Player player;
    PlayerWeaponController controller{player};
    PlayerWeaponTestAccess access{controller};
    void Update(float deltaTimeSeconds, bool isHeld) { access.UpdateAssaultHeat(deltaTimeSeconds, isHeld); }
    void AddShotHeat() { access.AddShotHeat(); }
    float GetHeatRatio() const { return controller.GetHeatRatio(); }
    bool IsOverheated() const { return controller.IsOverheated(); }
    int GetShotDamage(int damage) const { return access.GetShotDamage(damage); }
};
namespace {
class TestAssaultSight final : public IAssaultSight {
public:
    bool isCenterBlocked_ = false;
    bool IsAssaultPathBlocked(const Sphere& bullet, const Vector3& movement) override
    {
        return isCenterBlocked_ && bullet.radius > 0 && movement.x < 2;
    }
};

bool TestConeRay()
{
    TestAssaultSight sight;
    BaseEnemy center;
    BaseEnemy side;
    BaseEnemy outside;
    BaseEnemy farEnemy;
    BaseEnemy behind;
    center.SetPosition({1, 0, 130});
    side.SetPosition({5, 0, 100});
    outside.SetPosition({8, 0, 100});
    farEnemy.SetPosition({0, 0, 251});
    behind.SetPosition({0, 0, -10});
    PlayerWeaponHeatTestAccess test;
    test.controller.SetAssaultSight(&sight);
    test.controller.SetHomingTargets({&outside, &farEnemy, &behind});
    if (test.access.ResolveConeRay()) { return false; }
    test.controller.SetHomingTargets({&side, &center, &farEnemy});
    auto point = test.access.ResolveConeRay();
    if (!point || point->point.x != 1 || point->weight != 1.0f) { return false; }
    sight.isCenterBlocked_ = true;
    point = test.access.ResolveConeRay();
    if (!point || point->point.x != 5 || point->weight >= 0.05f) { return false; }
    sight.isCenterBlocked_ = false;
    center.SetDead(true);
    point = test.access.ResolveConeRay();
    if (!point || point->point.x != 5) { return false; }
    // 3度の外縁を往復しても同じ補正量になり、中央では全補正になる。
    constexpr float kRadiansPerDegree = 0.01745329252f;
    for (float angle : {3.01f, 2.99f, 2.25f, 1.0f, 2.25f, 2.99f, 3.01f}) {
        side.SetPosition({100.0f * std::tan(angle * kRadiansPerDegree), 0, 100});
        point = test.access.ResolveConeRay();
        if (angle > 3.0f) {
            if (point) { return false; }
            continue;
        }
        if (!point) { return false; }
        if (angle > 2.9f && point->weight > 0.001f) { return false; }
        if (angle == 2.25f && std::abs(point->weight - 0.5f) > 0.001f) { return false; }
        if (angle < 1.5f && point->weight != 1.0f) { return false; }
    }
    side.SetDead(true);
    return !test.access.ResolveConeRay();
}

void FillHeat(PlayerWeaponHeatTestAccess& heat)
{
    constexpr int kMaxShots = 1000;
    for (int shotIndex = 0; shotIndex < kMaxShots && heat.GetHeatRatio() < 1.0f; ++shotIndex) {
        heat.AddShotHeat();
    }
    assert(heat.GetHeatRatio() == 1.0f);
}

void TestGraceAndCompleteRecovery()
{
    PlayerWeaponHeatTestAccess heat;
    FillHeat(heat);
    assert(!heat.IsOverheated());
    heat.Update(0.25f, true);
    heat.AddShotHeat();
    heat.Update(0.24f, true);
    assert(!heat.IsOverheated());
    assert(heat.GetHeatRatio() == 1.0f);
    heat.Update(0.02f, true);
    assert(heat.IsOverheated());
    heat.Update(1.0f, true);
    assert(std::abs(heat.GetHeatRatio() - 0.65f) < 0.0001f);
    assert(heat.IsOverheated());
    heat.AddShotHeat();
    assert(std::abs(heat.GetHeatRatio() - 0.65f) < 0.0001f);
    heat.Update(1.8f, false);
    assert(heat.IsOverheated());
    heat.Update(0.1f, false);
    assert(heat.GetHeatRatio() == 0.0f);
    assert(!heat.IsOverheated());
    heat.AddShotHeat();
    assert(heat.GetHeatRatio() > 0.0f && heat.GetHeatRatio() < 1.0f);
}

void TestReleaseCancelsGrace()
{
    PlayerWeaponHeatTestAccess heat;
    FillHeat(heat);
    heat.Update(0.4f, true);
    heat.Update(0.1f, false);
    assert(!heat.IsOverheated());
    assert(heat.GetHeatRatio() < 1.0f);
    heat.AddShotHeat();
    FillHeat(heat);
    heat.Update(0.4f, true);
    assert(!heat.IsOverheated());
    heat.Update(0.11f, true);
    assert(heat.IsOverheated());
}

void TestPausedTimeAndShotHeat()
{
    PlayerWeaponHeatTestAccess heat;
    heat.AddShotHeat();
    assert(heat.GetHeatRatio() > 0.0f && heat.GetHeatRatio() < 1.0f);
    heat.Update(1.0f, false);
    assert(heat.GetHeatRatio() == 0.0f);
    FillHeat(heat);
    heat.Update(0.0f, true);
    heat.Update(-1.0f, false);
    assert(heat.GetHeatRatio() == 1.0f);
    heat.Update(0.49f, true);
    assert(!heat.IsOverheated());
    heat.Update(0.02f, true);
    assert(heat.IsOverheated());
}

void TestHeatDamageAndCooling()
{
    PlayerWeaponHeatTestAccess heat;
    assert(heat.GetShotDamage(3) == 3);
    assert(heat.GetShotDamage(1) == 1);
    int previousDamage = 3;
    constexpr int kMaxShots = 1000;
    for (int shot = 0; shot < kMaxShots && heat.GetHeatRatio() < 1.0f; ++shot) {
        heat.AddShotHeat();
        const int damage = heat.GetShotDamage(3);
        assert(damage >= previousDamage && damage <= 6);
        previousDamage = damage;
    }
    assert(heat.GetShotDamage(3) == 6);
    assert(heat.GetShotDamage(1) == 2);
    heat.Update(1.0f, false);
    const float firstHeatRatio = heat.GetHeatRatio();
    const int firstDamage = heat.GetShotDamage(3);
    assert(firstHeatRatio > 0.0f && firstHeatRatio < 1.0f);
    assert(firstDamage >= 3 && firstDamage <= 6);
    heat.Update(1.0f, false);
    assert(heat.GetHeatRatio() < firstHeatRatio);
    assert(heat.GetShotDamage(3) <= firstDamage);
    heat.Update(100.0f, false);
    assert(heat.GetShotDamage(3) == 3);
    assert(heat.GetShotDamage(1) == 1);
}

void TestAssaultSustainedFireCanOverheat()
{
    PlayerWeaponHeatTestAccess heat;
    for (int shot = 0; shot < 100; ++shot) {
        heat.Update(0.05f, true);
        if (!heat.IsOverheated()) heat.AddShotHeat();
        else break;
    }
    assert(heat.IsOverheated());
}

void TestFiringStopsCooling()
{
    for (int framesPerSecond : { 30, 60, 120 }) {
        PlayerWeaponHeatTestAccess heat;
        for (int shotIndex = 0; shotIndex < 10; ++shotIndex) { heat.AddShotHeat(); }
        const float heatBeforeHold = heat.GetHeatRatio();
        assert(heatBeforeHold > 0.0f && heatBeforeHold < 1.0f);
        const float deltaTimeSeconds = 1.0f / static_cast<float>(framesPerSecond);
        for (int frame = 0; frame < framesPerSecond; ++frame) {
            heat.Update(deltaTimeSeconds, true);
            assert(heat.GetHeatRatio() == heatBeforeHold);
        }
        heat.AddShotHeat();
        assert(heat.GetHeatRatio() > heatBeforeHold);
        const float heatBeforeRelease = heat.GetHeatRatio();
        heat.Update(deltaTimeSeconds, false);
        assert(heat.GetHeatRatio() < heatBeforeRelease);
        const float heatAfterRelease = heat.GetHeatRatio();
        heat.Update(1.0f, true);
        assert(heat.GetHeatRatio() == heatAfterRelease);
    }
}
}

int main(int argumentCount, char** arguments)
{
    Player player;
    PlayerWeaponController weapons(player);
    using WeaponType = PlayerWeaponController::WeaponType;
    assert(weapons.GetWeaponType() == WeaponType::Assault);
    weapons.SetWeaponType(WeaponType::HomingMissile);
    assert(weapons.IsHomingMissileSelected());
    weapons.SetWeaponType(WeaponType::Assault);
    assert(!weapons.IsHomingMissileSelected());
    if (!TestConeRay()) { std::puts("FAIL: assault cone targeting"); return 1; }
    if (argumentCount == 2 && std::string_view(arguments[1]) == "--cone-ray") {
        std::puts("PASS: cone, range, center priority, blocked muzzle and defeated targets");
        return 0;
    }
    assert(RunPlayerWeaponResetTests());
    assert(RunPlayerWeaponPolymorphismTests());
    TestGraceAndCompleteRecovery();
    TestReleaseCancelsGrace();
    TestPausedTimeAndShotHeat();
    TestHeatDamageAndCooling();
    TestAssaultSustainedFireCanOverheat();
    TestFiringStopsCooling();
}
