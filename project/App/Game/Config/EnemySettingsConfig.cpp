// 通常敵の戦闘バランス・落下演出パラメータを SettingsJson/Enemy/ から読み込む設定ローダー。
#include "App/Game/Config/EnemySettingsConfig.h"
#include "App/Game/Config/JsonReadHelper.h"

namespace {
using namespace JsonReadHelper;
constexpr const char* kCommonPath = "resources/SettingsJson/Enemy/Common.json";
constexpr const char* kEnemyTypesPath = "resources/SettingsJson/Enemy/EnemyTypes.json";

EnemySettingsConfig gEnemySettings;
bool gIsEnemySettingsLoaded = false;

void LoadCommon(EnemyCommonConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kCommonPath, root)) {
        return;
    }
    ReadVec3(root, "DefaultScale", dst.defaultScale);
    ReadFloat(root, "DefaultCollisionRadius", dst.defaultCollisionRadius, 0.1f);
    if (const auto it = root.find("FallOut"); it != root.end() && it->is_object()) {
        const auto& f = *it;
        ReadFloat(f, "Gravity", dst.fallOut.gravity, 0.0f);
        ReadFloat(f, "MaxDurationSeconds", dst.fallOut.maxDurationSeconds, 0.1f);
        ReadFloat(f, "SmokeIntervalSeconds", dst.fallOut.smokeIntervalSeconds, 0.01f);
        ReadFloat(f, "OffscreenMarginPixels", dst.fallOut.offscreenMarginPixels, 0.0f);
        ReadVec3(f, "InitialVelocity", dst.fallOut.initialVelocity);
        ReadVec3(f, "InitialAngularVelocity", dst.fallOut.initialAngularVelocity);
    }
}

void LoadEnemyTypes(EnemySettingsConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kEnemyTypesPath, root)) {
        return;
    }
    if (const auto it = root.find("NormalEnemy"); it != root.end() && it->is_object()) {
        const auto& n = *it;
        ReadFloat(n, "Hp", dst.normal.hp, 0.1f);
        ReadVec3(n, "Scale", dst.normal.scale);
        ReadFloat(n, "FireIntervalSeconds", dst.normal.fireIntervalSeconds, 0.05f);
        ReadFloat(n, "BulletSpeed", dst.normal.bulletSpeed, 0.01f);
        ReadBool(n, "RadialShotEnabled", dst.normal.radialShotEnabled);
        ReadFloat(n, "LeadPredictionRatio", dst.normal.leadPredictionRatio, 0.0f);
        ReadFloat(n, "MaxLeadDistanceRatio", dst.normal.maxLeadDistanceRatio, 0.0f);
    }
    if (const auto it = root.find("ArmoredEnemy"); it != root.end() && it->is_object()) {
        const auto& a = *it;
        ReadFloat(a, "Hp", dst.armored.hp, 0.1f);
        ReadVec3(a, "Scale", dst.armored.scale);
        ReadVec4(a, "Color", dst.armored.color);
        ReadIntMin(a, "FireIntervalFrames", dst.armored.fireIntervalFrames, 1);
        ReadFloat(a, "BulletSpeed", dst.armored.bulletSpeed, 0.01f);
        ReadBool(a, "RadialShotEnabled", dst.armored.radialShotEnabled);
    }
    if (const auto it = root.find("MoveEnemy"); it != root.end() && it->is_object()) {
        const auto& m = *it;
        ReadFloat(m, "Hp", dst.move.hp, 0.1f);
        ReadFloat(m, "MoveSpeed", dst.move.moveSpeed, 0.0f);
        ReadFloat(m, "Amplitude", dst.move.amplitude, 0.0f);
        ReadFloat(m, "Frequency", dst.move.frequency, 0.0f);
        ReadFloat(m, "FireIntervalSeconds", dst.move.fireIntervalSeconds, 0.05f);
        ReadFloat(m, "BulletSpeed", dst.move.bulletSpeed, 0.01f);
    }
    if (const auto it = root.find("SwarmEnemy"); it != root.end() && it->is_object()) {
        const auto& s = *it;
        ReadFloat(s, "Hp", dst.swarm.hp, 0.1f);
        ReadVec3(s, "Scale", dst.swarm.scale);
        ReadFloat(s, "CollisionRadius", dst.swarm.collisionRadius, 0.1f);
        ReadFloat(s, "ExitX", dst.swarm.exitX, 1.0f);
        ReadFloat(s, "StartX", dst.swarm.startX, 1.0f);
        ReadFloat(s, "BulletSpeed", dst.swarm.bulletSpeed, 0.01f);
        ReadFloat(s, "FadeOutDurationSeconds", dst.swarm.fadeOutDurationSeconds, 0.05f);
        ReadFloat(s, "AttackIntervalBaseSeconds", dst.swarm.attackIntervalBaseSeconds, 0.05f);
        ReadFloat(s, "InitialAttackDelayBaseSeconds", dst.swarm.initialAttackDelayBaseSeconds, 0.0f);
        ReadIntMin(s, "MaximumShots", dst.swarm.maximumShots, 0);
    }
    if (const auto it = root.find("PaintShooterEnemy"); it != root.end() && it->is_object()) {
        const auto& p = *it;
        ReadFloat(p, "Hp", dst.paintShooter.hp, 0.1f);
        ReadFloat(p, "FireIntervalSeconds", dst.paintShooter.fireIntervalSeconds, 0.05f);
        ReadFloat(p, "BulletSpeed", dst.paintShooter.bulletSpeed, 0.01f);
    }
    if (const auto it = root.find("DashEnemy"); it != root.end() && it->is_object()) {
        const auto& d = *it;
        ReadFloat(d, "TeleportDespawnDistance", dst.dash.teleportDespawnDistance, 10.0f);
        ReadVec4(d, "IdleColor", dst.dash.idleColor);
        ReadVec4(d, "LockedColor", dst.dash.lockedColor);
        ReadVec4(d, "DashColor", dst.dash.dashColor);
    }
    if (const auto it = root.find("StrafeEnemy"); it != root.end() && it->is_object()) {
        const auto& s = *it;
        ReadVec3(s, "Scale", dst.strafe.scale);
        ReadVec4(s, "Color", dst.strafe.color);
        ReadFloat(s, "PassedDistance", dst.strafe.passedDistance, 0.0f);
        ReadFloat(s, "TeleportDistance", dst.strafe.teleportDistance, 10.0f);
    }
    if (const auto it = root.find("LoopEnemy"); it != root.end() && it->is_object()) {
        const auto& l = *it;
        ReadVec3(l, "Scale", dst.loop.scale);
        ReadVec4(l, "Color", dst.loop.color);
        ReadFloat(l, "DefaultActivationDistance", dst.loop.defaultActivationDistance, 1.0f);
        ReadFloat(l, "PassedDistance", dst.loop.passedDistance, 0.0f);
        ReadFloat(l, "TeleportDistance", dst.loop.teleportDistance, 10.0f);
    }
    if (const auto it = root.find("PaceEnemy"); it != root.end() && it->is_object()) {
        const auto& p = *it;
        ReadFloat(p, "DisplayScale", dst.pace.displayScale, 0.1f);
        ReadFloat(p, "PassedDistance", dst.pace.passedDistance, 0.0f);
        ReadFloat(p, "TeleportDistance", dst.pace.teleportDistance, 10.0f);
    }
    if (const auto it = root.find("TurretEnemy"); it != root.end() && it->is_object()) {
        const auto& t = *it;
        ReadFloat(t, "PassedDistance", dst.turret.passedDistance, 0.0f);
        ReadFloat(t, "AimToleranceCosine", dst.turret.aimToleranceCosine, -1.0f);
    }
}
} // namespace

const EnemySettingsConfig& GetEnemySettingsConfig()
{
    if (!gIsEnemySettingsLoaded) {
        ReloadEnemySettingsConfig();
    }
    return gEnemySettings;
}

void ReloadEnemySettingsConfig()
{
    EnemySettingsConfig loaded {};
    LoadCommon(loaded.common);
    LoadEnemyTypes(loaded);
    gEnemySettings = loaded;
    gIsEnemySettingsLoaded = true;
}
