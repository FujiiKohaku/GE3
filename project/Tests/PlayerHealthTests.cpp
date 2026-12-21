#include "Tests/PlayerTestAccess.h"
#include "Engine/audio/SoundManager.h"
#include <cassert>
#include <cmath>
#include <numbers>

namespace {
void TestCinematicTransitions()
{
    Player player;
    PlayerTestAccess::UpdateEntry(player);
    player.SetCinematicPose({}, {}, 0.5f, true);
    assert(player.IsCinematic());
    player.EndCinematic();
    assert(player.GetState() == Player::State::Battle);
    player.BeginClearFlight();
    player.EndCinematic();
    player.SetCinematicPose({}, {}, 0.5f, false);
    assert(player.IsClearing());

    Player defeated;
    assert(defeated.ApplyDamage(100));
    defeated.EndCinematic();
    defeated.BeginClearFlight();
    defeated.SetCinematicPose({}, {}, 0.5f, false);
    assert(defeated.IsDead());
}

void TestShieldReleaseAfterBreak()
{
    Player player;
    PlayerTestAccess::UpdateShield(player, true, 1.0f / 60.0f);
    const int hits = player.GetShieldRemainingHits();
    for (int hit = 0; hit < hits; ++hit) {
        player.OnShieldBulletHit({}, {});
    }
    assert(player.IsShieldBroken() && !player.IsShieldActive());
    PlayerTestAccess::UpdateShield(player, true, 15.0f);
    PlayerTestAccess::UpdateShield(player, true, 1.0f / 60.0f);
    assert(!player.IsShieldBroken() && !player.IsShieldActive());
    PlayerTestAccess::UpdateShield(player, false, 1.0f / 60.0f);
    PlayerTestAccess::UpdateShield(player, true, 1.0f / 60.0f);
    assert(player.IsShieldActive());
}

void TestEntryBattleAndDeathTransitions()
{
    Player player;
    assert(PlayerTestAccess::IsEntry(player));
    assert(PlayerTestAccess::IsAlive(player));
    PlayerTestAccess::UpdateEntry(player);
    assert(PlayerTestAccess::IsBattle(player));

    EulerTransform transform{};
    assert(player.ApplyDamage(100));
    assert(!PlayerTestAccess::IsBattle(player));
    assert(!PlayerTestAccess::IsAlive(player));
    assert(PlayerTestAccess::IsFalling(player));

    PlayerTestAccess::UpdateDeathAnimation(player, transform, 0.6f);
    // 死亡後の追加被弾で、落下タイマーが最初に戻らない。
    assert(!player.ApplyDamage(100));
    PlayerTestAccess::UpdateDeathAnimation(player, transform, 0.6f);
    assert(player.IsDeathExplosionReady());
}

void TestDamageAndInvincibility()
{
    Player health;
    assert(health.GetMaxHp() == 10);
    assert(health.GetCurrentHp() == 10);
    assert(!health.ApplyDamage(0));
    assert(health.ApplyDamage(3));
    assert(health.GetCurrentHp() == 7);
    assert(!health.ApplyDamage(3));
    for (int frameIndex = 0; frameIndex < 59; ++frameIndex) {
        PlayerTestAccess::UpdateInvincibility(health);
    }
    assert(!health.ApplyDamage(3));
    PlayerTestAccess::UpdateInvincibility(health);
    assert(health.ApplyDamage(3));
    assert(health.GetCurrentHp() == 4);
}

void TestHealingAndDeath()
{
    Player health;
    assert(!health.Heal(1));
    assert(health.ApplyDamage(3));
    assert(!health.Heal(0));
    assert(health.Heal(100));
    assert(health.GetCurrentHp() == health.GetMaxHp());
    for (int frameIndex = 0; frameIndex < 60; ++frameIndex) {
        PlayerTestAccess::UpdateInvincibility(health);
    }
    assert(health.ApplyDamage(100));
    assert(health.GetCurrentHp() == 0);
    assert(health.IsDead());
    assert(PlayerTestAccess::IsFalling(health));
    assert(PlayerTestAccess::ShouldDraw(health));
    assert(!health.Heal(20));
    assert(!health.ApplyDamage(1));
    EulerTransform transform{};
    PlayerTestAccess::UpdateDeathAnimation(health, transform, 0.6f);
    assert(transform.translate.y < 0.0f);
    assert(!health.IsDeathExplosionReady());
    PlayerTestAccess::UpdateDeathAnimation(health, transform, 0.6f);
    assert(health.IsDeathExplosionReady());
    assert(!PlayerTestAccess::ShouldDraw(health));
    const float finalHeight = transform.translate.y;
    PlayerTestAccess::UpdateDeathAnimation(health, transform, 1.0f);
    assert(transform.translate.y == finalHeight);
}

void TestDeathGlide()
{
    Player player;
    EulerTransform& transform = PlayerTestAccess::Transform(player);
    transform.rotate = { 0.1f, -std::numbers::pi_v<float> / 2.0f, 0.2f };
    const Vector3 initialRotation = transform.rotate;
    assert(player.ApplyDamage(100));

    PlayerTestAccess::UpdateDeathAnimation(player, transform, 0.15f);
    const float intermediatePitch = transform.rotate.x;
    const Vector3 intermediatePosition = transform.translate;
    assert(intermediatePitch > initialRotation.x);
    assert(intermediatePosition.x > 0.0f);
    assert(intermediatePosition.y < 0.0f);
    assert(std::abs(intermediatePosition.z) < 0.0001f);

    PlayerTestAccess::UpdateDeathAnimation(player, transform, 0.15f);
    assert(transform.rotate.x > intermediatePitch);
    assert(transform.rotate.y == initialRotation.y);
    assert(transform.rotate.z == initialRotation.z);
    assert(transform.translate.x - intermediatePosition.x < intermediatePosition.x);
    assert(transform.translate.y - intermediatePosition.y < intermediatePosition.y);
}

void TestShieldBlocksDamage()
{
    Player player;
    PlayerTestAccess::UpdateShield(player, true, 1.0f / 60.0f);
    assert(player.IsShieldActive());
    assert(!player.ApplyDamage(3));
    assert(player.GetCurrentHp() == player.GetMaxHp());
    assert(player.GetShieldRatio() == 0.75f);

    PlayerTestAccess::UpdateShield(player, false, 1.0f / 60.0f);
    assert(player.ApplyDamage(3));
    assert(player.GetCurrentHp() == player.GetMaxHp() - 3);
}

void TestShieldDurabilityRecovery()
{
    Player player;
    PlayerTestAccess::UpdateShield(player, true, 0.5f);
    assert(player.GetShieldRatio() == 1.0f);

    for (int hit = 0; hit < 3; ++hit) {
        player.OnShieldBulletHit({}, {});
    }
    assert(player.IsShieldActive() && player.GetShieldRatio() == 0.25f);
    PlayerTestAccess::UpdateShield(player, false, 1.0f);
    PlayerTestAccess::UpdateShield(player, false, 1.5f);
    assert(player.GetShieldRatio() == 0.25f);
    assert(player.GetShieldDisplayRatio() == 0.4375f);
    PlayerTestAccess::UpdateShield(player, false, 0.5f);
    assert(player.GetShieldRatio() == 0.5f);

    PlayerTestAccess::UpdateShield(player, true, 0.5f);
    player.OnShieldBulletHit({}, {});
    player.OnShieldBulletHit({}, {});
    assert(!player.IsShieldActive() && player.GetShieldRatio() == 0.0f);
    assert(player.GetCurrentHp() == player.GetMaxHp());
    PlayerTestAccess::UpdateShield(player, false, 4.0f);
    PlayerTestAccess::UpdateShield(player, false, 1.5f);
    assert(player.GetShieldRatio() == 0.0f);
    assert(player.GetShieldDisplayRatio() == 0.1875f);
    PlayerTestAccess::UpdateShield(player, false, 0.5f);
    assert(player.GetShieldRatio() == 0.25f);

    PlayerTestAccess::UpdateShield(player, true, 8.0f);
    assert(player.IsShieldActive() && player.GetShieldRatio() == 0.25f);
    PlayerTestAccess::UpdateShield(player, false, 0.5f);
    assert(!player.IsShieldActive() && player.GetShieldRatio() == 0.25f);
}

#if defined(ENABLE_DEVELOPMENT_TOOLS)
void TestDevelopmentInvincibility()
{
    Player health;
    health.SetInvincibleMode(true);
    assert(health.IsInvincibleMode());
    assert(!health.ApplyDamage(100));
    assert(!health.IsDead());
    health.SetInvincibleMode(false);
    assert(health.ApplyDamage(100));
}
#endif
}

int main()
{
    // 更新頻度が変わっても、被弾後の無敵時間は1秒になる。
    const int frameRates[] = { 30, 120 };
    for (int framesPerSecond : frameRates) {
        Player health;
        assert(health.ApplyDamage(1));
        const float deltaTimeSeconds = 1.0f / static_cast<float>(framesPerSecond);
        for (int frameIndex = 0; frameIndex < framesPerSecond - 1; ++frameIndex) {
            PlayerTestAccess::UpdateInvincibility(health, deltaTimeSeconds);
        }
        assert(!health.ApplyDamage(1));
        PlayerTestAccess::UpdateInvincibility(health, deltaTimeSeconds);
        assert(health.ApplyDamage(1));
    }
    TestEntryBattleAndDeathTransitions();
    TestCinematicTransitions();
    TestShieldReleaseAfterBreak();
    TestDamageAndInvincibility();
    TestHealingAndDeath();
    TestDeathGlide();
    TestShieldBlocksDamage();
    TestShieldDurabilityRecovery();
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    TestDevelopmentInvincibility();
#endif
    SoundManager::GetInstance()->Finalize();
}
