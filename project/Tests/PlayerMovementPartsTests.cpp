#include "Tests/PlayerTestAccess.h"
#include <cassert>
#include <cmath>
#include <numbers>

namespace {
bool IsNear(float actual, float expected)
{
    return std::abs(actual - expected) < 0.0001f;
}

void TestSteeringDeadZoneAndReset()
{
    Player steering;
    const Vector2 screenSizePixels{ 1280.0f, 720.0f };
    PlayerTestAccess::UpdateSteering(steering, { 650.0f, 360.0f }, screenSizePixels, false, 1.0f / 60.0f);
    assert(steering.GetSteeringInput().x == 0.0f);
    PlayerTestAccess::UpdateSteering(steering, { 1280.0f, 0.0f }, screenSizePixels, false, 1.0f / 60.0f);
    assert(IsNear(steering.GetSteeringInput().x, 1.0f));
    assert(IsNear(steering.GetSteeringInput().y, 1.0f));
    PlayerTestAccess::UpdateSteering(steering, { 640.0f, 360.0f }, { 0.0f, 720.0f }, false, 1.0f / 60.0f);
    assert(IsNear(steering.GetSteeringInput().x, 1.0f));
    PlayerTestAccess::ResetSteering(steering);
    assert(steering.GetSteeringInput().x == 0.0f);
    assert(steering.GetSteeringInput().y == 0.0f);
}

void TestAllRangeSteeringTimeStep()
{
    Player fullStep;
    Player halfStep;
    const Vector2 aimPosition{ 1280.0f, 360.0f };
    const Vector2 screenSizePixels{ 1280.0f, 720.0f };
    PlayerTestAccess::UpdateSteering(fullStep, aimPosition, screenSizePixels, true, 1.0f / 60.0f);
    PlayerTestAccess::UpdateSteering(halfStep, aimPosition, screenSizePixels, true, 1.0f / 120.0f);
    PlayerTestAccess::UpdateSteering(halfStep, aimPosition, screenSizePixels, true, 1.0f / 120.0f);
    assert(IsNear(fullStep.GetSteeringInput().x, halfStep.GetSteeringInput().x));
    const float previousInput = fullStep.GetSteeringInput().x;
    PlayerTestAccess::UpdateSteering(fullStep, aimPosition, screenSizePixels, true, 0.0f);
    assert(fullStep.GetSteeringInput().x == previousInput);
    fullStep.SetMouseSensitivity(0.0f);
    assert(fullStep.GetMouseSensitivity() == 0.5f);
    fullStep.SetMouseSensitivity(100.0f);
    assert(fullStep.GetMouseSensitivity() == 2.0f);
}

void TestGamepadSteeringIndependentOfMouse()
{
    const bool modes[] = { false, true };
    for (bool allRange : modes) {
        Player padLowMouse;
        Player padHighMouse;
        padLowMouse.SetMouseSensitivity(0.5f);
        padHighMouse.SetMouseSensitivity(2.0f);
        const Vector2 aim{ 1120.0f, 90.0f };
        const Vector2 size{ 1280.0f, 720.0f };
        PlayerTestAccess::UpdateSteering(padLowMouse, aim, size, allRange, 1.0f / 60.0f, true);
        PlayerTestAccess::UpdateSteering(padHighMouse, aim, size, allRange, 1.0f / 60.0f, true);
        assert(IsNear(padLowMouse.GetSteeringInput().x, 0.75f));
        assert(IsNear(padLowMouse.GetSteeringInput().y, 0.75f));
        assert(IsNear(padLowMouse.GetSteeringInput().x, padHighMouse.GetSteeringInput().x));
        assert(IsNear(padLowMouse.GetSteeringInput().y, padHighMouse.GetSteeringInput().y));
        PlayerTestAccess::ResetSteering(padLowMouse);
        PlayerTestAccess::UpdateSteering(padLowMouse, { 644.0f, 356.0f }, size, allRange, 1.0f / 60.0f, true);
        assert(padLowMouse.GetSteeringInput().x > 0.0f);
        assert(padLowMouse.GetSteeringInput().y > 0.0f);
    }
}

void TestGamepadImmediateFollowAndReversal()
{
    const bool modes[] = { false, true };
    const int frameRates[] = { 30, 60, 120 };
    for (bool allRange : modes) {
        for (int framesPerSecond : frameRates) {
            Player steering;
            const float dt = 1.0f / static_cast<float>(framesPerSecond);
            const Vector2 size{ 1280.0f, 720.0f };
            PlayerTestAccess::UpdateSteering(steering, { 1120.0f, 90.0f }, size, allRange, dt, true);
            assert(IsNear(steering.GetSteeringInput().x, 0.75f));
            assert(IsNear(steering.GetSteeringInput().y, 0.75f));
            PlayerTestAccess::UpdateSteering(steering, { 160.0f, 630.0f }, size, allRange, dt, true);
            assert(IsNear(steering.GetSteeringInput().x, -0.75f));
            assert(IsNear(steering.GetSteeringInput().y, -0.75f));
            PlayerTestAccess::UpdateSteering(steering, { 640.0f, 360.0f }, size, allRange, dt, true);
            assert(steering.GetSteeringInput().x == 0.0f);
            assert(steering.GetSteeringInput().y == 0.0f);
        }
    }
}

void TestClearFlightLevelsWithoutFlipping()
{
    constexpr float kFullTurnRadians = 2.0f * std::numbers::pi_v<float>;
    const Vector3 flightDirection { 0.05f, 0.0f, -1.0f };
    const float targetYaw = -std::atan2(flightDirection.x, flightDirection.z);
    for (int frameRate : { 30, 120 }) {
        Player player;
        player.SetRotate({ 0.55f, 3.1f, -0.65f });
        player.BeginClearFlight();
        const float deltaTimeSeconds = 1.0f / static_cast<float>(frameRate);
        player.UpdateClearFlight({}, flightDirection, deltaTimeSeconds);
        assert(player.GetRotate().y > 3.1f);
        for (int frameIndex = 1; frameIndex <= 2 * frameRate; ++frameIndex) {
            const float distance = 30.0f * frameIndex * deltaTimeSeconds;
            player.UpdateClearFlight({ 0.0f, 4.0f, -distance }, flightDirection, deltaTimeSeconds);
        }
        assert(IsNear(player.GetTranslate().z, -60.0f));
        assert(IsNear(player.GetRotate().x, 0.0f));
        assert(IsNear(player.GetRotate().z, 0.0f));
        assert(IsNear(std::remainder(player.GetRotate().y - targetYaw, kFullTurnRadians), 0.0f));
    }
}
}

int main()
{
    TestSteeringDeadZoneAndReset();
    TestAllRangeSteeringTimeStep();
    TestGamepadSteeringIndependentOfMouse();
    TestGamepadImmediateFollowAndReversal();
    TestClearFlightLevelsWithoutFlipping();
}
