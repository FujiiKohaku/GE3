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
    if (const auto it = root.find("Surface"); it != root.end() && it->is_object()) {
        const auto& s = *it;
        ReadFloat(s, "DefaultNormalMapStrength", dst.defaultNormalMapStrength, 0.0f);
        ReadFloat(s, "DefaultRoughness", dst.defaultRoughness, 0.0f);
        ReadFloat(s, "DefaultMetallic", dst.defaultMetallic, 0.0f);
        ReadFloat(s, "DefaultSpecularStrength", dst.defaultSpecularStrength, 0.0f);
        ReadFloat(s, "AppearanceRoughness", dst.appearanceRoughness, 0.0f);
        ReadFloat(s, "AppearanceMetallic", dst.appearanceMetallic, 0.0f);
        ReadFloat(s, "AppearanceSpecularStrength", dst.appearanceSpecularStrength, 0.0f);
    }
    if (const auto it = root.find("Appearance"); it != root.end() && it->is_object()) {
        const auto& a = *it;
        ReadFloat(a, "EyeTravelRadiusRatioX", dst.eyeTravelRadiusRatioX, 0.0f);
        ReadFloat(a, "EyeTravelMaxX", dst.eyeTravelMaxX, 0.0f);
        ReadFloat(a, "EyeTravelRadiusRatioY", dst.eyeTravelRadiusRatioY, 0.0f);
        ReadFloat(a, "EyeTravelMaxY", dst.eyeTravelMaxY, 0.0f);
        ReadFloat(a, "EyeSmoothingRate", dst.eyeSmoothingRate, 0.1f);
    }
    if (const auto it = root.find("BulletTrail"); it != root.end() && it->is_object()) {
        const auto& t = *it;
        ReadFloat(t, "WidthScale", dst.bulletTrailWidthScale, 0.05f);
        ReadFloat(t, "Opacity", dst.bulletTrailOpacity, 0.0f);
        ReadFloat(t, "AuraRadiusScale", dst.bulletAuraRadiusScale, 0.1f);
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
        ReadFloat(s, "PredictionRatio", dst.swarm.predictionRatio, 0.0f);
        ReadFloat(s, "Stage01FirstShotDelaySeconds", dst.swarm.stage01FirstShotDelaySeconds, 0.0f);
        ReadFloat(s, "Stage01ShotSpacingSeconds", dst.swarm.stage01ShotSpacingSeconds, 0.0f);
        ReadFloat(s, "RollSwingFreq", dst.swarm.rollSwingFreq, 0.0f);
        ReadFloat(s, "RollSwingAmpRadians", dst.swarm.rollSwingAmpRadians, 0.0f);
        if (const auto fit = s.find("Formations"); fit != s.end() && fit->is_object()) {
            const auto& f = *fit;
            auto& fm = dst.swarm.formation;
            ReadFloat(f, "SpiralSpinSpeed", fm.spiralSpinSpeed);
            ReadFloat(f, "SpiralRadiusX", fm.spiralRadiusX, 0.0f);
            ReadFloat(f, "SpiralRadiusY", fm.spiralRadiusY, 0.0f);
            ReadFloat(f, "SpiralDepthZ", fm.spiralDepthZ, 0.0f);
            ReadFloat(f, "WallSpacingX", fm.wallSpacingX, 0.0f);
            ReadFloat(f, "WallSpacingY", fm.wallSpacingY, 0.0f);
            ReadFloat(f, "WallWaveFreqZ", fm.wallWaveFreqZ, 0.0f);
            ReadFloat(f, "WallWaveAmpZ", fm.wallWaveAmpZ, 0.0f);
            ReadFloat(f, "GlyphHalfWidth", fm.glyphHalfWidth, 0.0f);
            ReadFloat(f, "GlyphTopY", fm.glyphTopY);
            ReadFloat(f, "GlyphBottomY", fm.glyphBottomY);
            ReadFloat(f, "GlyphHeightSpan", fm.glyphHeightSpan, 0.0f);
            ReadFloat(f, "DiamondSpacingX", fm.diamondSpacingX, 0.0f);
            ReadFloat(f, "DiamondTopY", fm.diamondTopY);
            ReadFloat(f, "DiamondSpacingY", fm.diamondSpacingY, 0.0f);
            ReadFloat(f, "WaveTimeSpeed", fm.waveTimeSpeed);
            ReadFloat(f, "WaveSpacingX", fm.waveSpacingX, 0.0f);
            ReadFloat(f, "WaveAmpY", fm.waveAmpY, 0.0f);
            ReadFloat(f, "WaveAmpZ", fm.waveAmpZ, 0.0f);
            ReadFloat(f, "ArrowBaseOffsetX", fm.arrowBaseOffsetX);
            ReadFloat(f, "ArrowSpanX", fm.arrowSpanX, 0.0f);
            ReadFloat(f, "ArrowHalfHeightY", fm.arrowHalfHeightY, 0.0f);
        }
        if (const auto cit = s.find("Colors"); cit != s.end() && cit->is_object()) {
            const auto& c = *cit;
            auto& fm = dst.swarm.formation;
            ReadVec4(c, "GlyphArrow", fm.glyphArrowColor);
            ReadVec4(c, "Diamond", fm.diamondColor);
            ReadVec4(c, "Wave", fm.waveColor);
            ReadVec4(c, "Default", fm.defaultColor);
        }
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
        ReadFloat(d, "WarningSideLateralOffset", dst.dash.warningSideLateralOffset, 0.0f);
        ReadFloat(d, "WarningCenterLineWidth", dst.dash.warningCenterLineWidth, 0.01f);
        ReadFloat(d, "WarningSideLineWidth", dst.dash.warningSideLineWidth, 0.01f);
        ReadFloat(d, "WarningLockedAlpha", dst.dash.warningLockedAlpha, 0.0f);
        ReadFloat(d, "WarningIdleAlpha", dst.dash.warningIdleAlpha, 0.0f);
        ReadFloat(d, "WarningSideAlpha", dst.dash.warningSideAlpha, 0.0f);
        ReadVec3(d, "WarningColorRgb", dst.dash.warningColorRgb);
        ReadFloat(d, "DashTrailMaxLength", dst.dash.dashTrailMaxLength, 0.1f);
        ReadFloat(d, "DashTrailWidth", dst.dash.dashTrailWidth, 0.01f);
        ReadFloat(d, "DashTrailAlpha", dst.dash.dashTrailAlpha, 0.0f);
        ReadVec3(d, "DashTrailColorRgb", dst.dash.dashTrailColorRgb);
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
    if (const auto it = root.find("TrackingEnemyBullet"); it != root.end() && it->is_object()) {
        const auto& tb = *it;
        auto& out = dst.trackingBullet;
        ReadFloat(tb, "LaunchDurationSeconds", out.launchDurationSeconds, 0.01f);
        ReadFloat(tb, "LaunchUpSpeed", out.launchUpSpeed, 0.0f);
        ReadFloat(tb, "MissileStartSpeed", out.missileStartSpeed, 0.01f);
        ReadFloat(tb, "MissileMaxSpeed", out.missileMaxSpeed, 0.01f);
        ReadFloat(tb, "AccelDurationSeconds", out.accelDurationSeconds, 0.01f);
        ReadFloat(tb, "TrackingRate", out.trackingRate, 0.0f);
        ReadFloat(tb, "TrackingDurationSeconds", out.trackingDurationSeconds, 0.01f);
        ReadFloat(tb, "PassCheckDelaySeconds", out.passCheckDelaySeconds, 0.0f);
        ReadFloat(tb, "MaximumLeadSeconds", out.maximumLeadSeconds, 0.0f);
        ReadVec3(tb, "Scale", out.scale);
        ReadFloat(tb, "MaxLifeTimeSeconds", out.maxLifeTimeSeconds, 0.1f);
        ReadFloat(tb, "CollisionRadius", out.collisionRadius, 0.05f);
        ReadIntMin(tb, "Damage", out.damage, 0);
    }
    if (const auto it = root.find("SwarmPulseBullet"); it != root.end() && it->is_object()) {
        const auto& sp = *it;
        auto& out = dst.swarmPulseBullet;
        ReadVec3(sp, "Scale", out.scale);
        ReadFloat(sp, "MaxLifeTimeSeconds", out.maxLifeTimeSeconds, 0.1f);
        ReadFloat(sp, "CollisionRadius", out.collisionRadius, 0.05f);
        ReadIntMin(sp, "Damage", out.damage, 0);
        ReadVec4(sp, "Color", out.color);
        ReadFloat(sp, "VerticalWaveRatio", out.verticalWaveRatio, 0.0f);
        ReadFloat(sp, "SpinSpeedRadiansPerSecond", out.spinSpeedRadiansPerSecond);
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
