// 通常敵の戦闘バランス・落下演出パラメータを SettingsJson/Enemy/ から読み込む設定ローダー。
#include "App/Game/Config/EnemyConfigLoader.h"
#include "App/Game/Config/JsonReadHelper.h"

namespace {
using namespace JsonReadHelper;
constexpr const char* kCommonPath = "resources/SettingsJson/Enemy/Common.json";
constexpr const char* kEnemyTypesPath = "resources/SettingsJson/Enemy/EnemyTypes.json";
constexpr const char* kEnemyAppearancesPath = "resources/SettingsJson/Enemy/EnemyAppearances.json";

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
    ReadFloat(root, "ShootingRange", dst.shootingRange, 1.0f);
    if (const auto it = root.find("FallOut"); it != root.end() && it->is_object()) {
        const auto& f = *it;
        ReadFloat(f, "Gravity", dst.fallOut.gravity, 0.0f);
        ReadFloat(f, "MaxDurationSeconds", dst.fallOut.maxDurationSeconds, 0.1f);
        ReadFloat(f, "SmokeIntervalSeconds", dst.fallOut.smokeIntervalSeconds, 0.01f);
        ReadFloat(f, "OffscreenMarginPixels", dst.fallOut.offscreenMarginPixels, 0.0f);
        ReadVec3(f, "InitialVelocity", dst.fallOut.initialVelocity);
        ReadVec3(f, "InitialAngularVelocity", dst.fallOut.initialAngularVelocity);
    }
    if (const auto it = root.find("Bullet"); it != root.end() && it->is_object()) {
        const auto& b = *it;
        ReadFloat(b, "CullDistanceBehindPlayer", dst.bullet.cullDistanceBehindPlayer, 1.0f);
        ReadFloat(b, "ApproachWarningSeconds", dst.bullet.approachWarningSeconds, 0.01f);
        ReadFloat(b, "ApproachFlashLeadSeconds", dst.bullet.approachFlashLeadSeconds, 0.0f);
        ReadFloat(b, "ApproachFlashDurationSeconds", dst.bullet.approachFlashDurationSeconds, 0.01f);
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
        ReadFloat(a, "BodyHover", dst.bodyHover, 0.0f);
        ReadFloat(a, "RecoilDurationSeconds", dst.recoilDurationSeconds, 0.01f);
        ReadFloat(a, "GazeGain", dst.gazeGain, 0.0f);
        ReadFloat(a, "SidePartWaveFrequency", dst.sidePartWaveFrequency, 0.0f);
        ReadFloat(a, "SidePartOffsetX", dst.sidePartOffsetX, 0.0f);
        ReadFloat(a, "SidePartOffsetY", dst.sidePartOffsetY, 0.0f);
        ReadFloat(a, "TailOffsetY", dst.tailOffsetY, 0.0f);
        ReadFloat(a, "TailWaveFrequency", dst.tailWaveFrequency, 0.0f);
        ReadFloat(a, "CannonRecoilOffsetZ", dst.cannonRecoilOffsetZ, 0.0f);
        ReadFloat(a, "TankOffsetY", dst.tankOffsetY, 0.0f);
        ReadFloat(a, "TankWaveFrequency", dst.tankWaveFrequency, 0.0f);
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
        ReadIntMin(n, "RadialBulletCount", dst.normal.radialBulletCount, 1);
        ReadFloat(n, "RadialSpreadAngleDegrees", dst.normal.radialSpreadAngleDegrees, 0.0f);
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
        ReadFloat(m, "SineWaveForwardSpeedMultiplier", dst.move.sineWaveForwardSpeedMultiplier, 0.0f);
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
        ReadFloat(s, "AttackIntervalSlotStepSeconds", dst.swarm.attackIntervalSlotStepSeconds, 0.0f);
        ReadFloat(s, "InitialAttackDelayBaseSeconds", dst.swarm.initialAttackDelayBaseSeconds, 0.0f);
        ReadFloat(s, "InitialAttackDelaySlotStepSeconds", dst.swarm.initialAttackDelaySlotStepSeconds, 0.0f);
        ReadIntMin(s, "MaximumShots", dst.swarm.maximumShots, 0);
        ReadFloat(s, "PredictionRatio", dst.swarm.predictionRatio, 0.0f);
        ReadFloat(s, "Stage01FirstShotDelaySeconds", dst.swarm.stage01FirstShotDelaySeconds, 0.0f);
        ReadFloat(s, "Stage01ShotSpacingSeconds", dst.swarm.stage01ShotSpacingSeconds, 0.0f);
        ReadFloat(s, "RollSwingFreq", dst.swarm.rollSwingFreq, 0.0f);
        ReadFloat(s, "RollSwingAmpRadians", dst.swarm.rollSwingAmpRadians, 0.0f);
        ReadFloat(s, "RollSwingSlotPhaseStep", dst.swarm.rollSwingSlotPhaseStep, 0.0f);
        ReadFloat(s, "BulletWavePhaseStep", dst.swarm.bulletWavePhaseStep, 0.0f);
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
            ReadFloat(f, "GlyphWaveFreqY", fm.glyphWaveFreqY, 0.0f);
            ReadFloat(f, "GlyphWavePhaseStepY", fm.glyphWavePhaseStepY);
            ReadFloat(f, "GlyphWaveAmpY", fm.glyphWaveAmpY, 0.0f);
            ReadFloat(f, "GlyphWaveFreqZ", fm.glyphWaveFreqZ, 0.0f);
            ReadFloat(f, "GlyphWavePhaseStepZ", fm.glyphWavePhaseStepZ);
            ReadFloat(f, "GlyphWaveAmpZ", fm.glyphWaveAmpZ, 0.0f);
            ReadFloat(f, "DiamondSpacingX", fm.diamondSpacingX, 0.0f);
            ReadFloat(f, "DiamondTopY", fm.diamondTopY);
            ReadFloat(f, "DiamondSpacingY", fm.diamondSpacingY, 0.0f);
            ReadFloat(f, "DiamondWaveFreqZ", fm.diamondWaveFreqZ, 0.0f);
            ReadFloat(f, "DiamondWaveRowPhaseStepZ", fm.diamondWaveRowPhaseStepZ);
            ReadFloat(f, "DiamondWaveAmpZ", fm.diamondWaveAmpZ, 0.0f);
            ReadFloat(f, "WaveTimeSpeed", fm.waveTimeSpeed);
            ReadFloat(f, "WaveSpacingX", fm.waveSpacingX, 0.0f);
            ReadFloat(f, "WaveAmpY", fm.waveAmpY, 0.0f);
            ReadFloat(f, "WaveAmpZ", fm.waveAmpZ, 0.0f);
            ReadFloat(f, "WaveSlotPhaseStep", fm.waveSlotPhaseStep);
            ReadFloat(f, "ArrowBaseOffsetX", fm.arrowBaseOffsetX);
            ReadFloat(f, "ArrowSpanX", fm.arrowSpanX, 0.0f);
            ReadFloat(f, "ArrowHalfHeightY", fm.arrowHalfHeightY, 0.0f);
            ReadFloat(f, "ArrowWaveFreqY", fm.arrowWaveFreqY, 0.0f);
            ReadFloat(f, "ArrowWavePhaseStepY", fm.arrowWavePhaseStepY);
            ReadFloat(f, "ArrowWaveAmpY", fm.arrowWaveAmpY, 0.0f);
            ReadFloat(f, "ArrowWaveFreqZ", fm.arrowWaveFreqZ, 0.0f);
            ReadFloat(f, "ArrowWavePhaseStepZ", fm.arrowWavePhaseStepZ);
            ReadFloat(f, "ArrowWaveAmpZ", fm.arrowWaveAmpZ, 0.0f);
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
        ReadFloat(d, "PassBehindFinishDistance", dst.dash.passBehindFinishDistance);
        ReadFloat(d, "ActivationMaxVerticalOffset", dst.dash.activationMaxVerticalOffset, 0.0f);
        ReadFloat(d, "ActivationMaxHorizontalOffset", dst.dash.activationMaxHorizontalOffset, 0.0f);
        ReadFloat(d, "StagingHorizontalOffsetLimit", dst.dash.stagingHorizontalOffsetLimit, 0.0f);
        ReadFloat(d, "StagingVerticalOffsetLimit", dst.dash.stagingVerticalOffsetLimit, 0.0f);
        ReadFloat(d, "EntrySideOffsetDistance", dst.dash.entrySideOffsetDistance, 0.0f);
        ReadFloat(d, "ExitSpeed", dst.dash.exitSpeed, 0.0f);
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
        auto& out = dst.turret;
        ReadFloat(t, "PassedDistance", out.passedDistance, 0.0f);
        ReadFloat(t, "AimToleranceCosine", out.aimToleranceCosine, -1.0f);
        ReadFloat(t, "DisplayScale", out.displayScale, 0.1f);
        ReadFloat(t, "TurnSpeedRadiansPerSecond", out.turnSpeedRadiansPerSecond, 0.01f);
        ReadFloat(t, "MinimumPitchRadians", out.minimumPitchRadians);
        ReadFloat(t, "MaximumPitchRadians", out.maximumPitchRadians);
        ReadVec3(t, "YawPivotOffset", out.yawPivotOffset);
        ReadVec3(t, "BarrelPivotOffset", out.barrelPivotOffset);
        ReadVec3(t, "AimPivotOffset", out.aimPivotOffset);
        ReadVec3(t, "MuzzleLocalOffset", out.muzzleLocalOffset);
        ReadFloat(t, "PartRoughness", out.partRoughness, 0.0f);
        ReadFloat(t, "PartMetallic", out.partMetallic, 0.0f);
        ReadFloat(t, "PartSpecularStrength", out.partSpecularStrength, 0.0f);
        ReadFloat(t, "MuzzleFlashMinScale", out.muzzleFlashMinScale, 0.0f);
        ReadFloat(t, "MuzzleFlashScaleGain", out.muzzleFlashScaleGain, 0.0f);
        ReadVec3(t, "MuzzleFlashColorRgb", out.muzzleFlashColorRgb);
        ReadFloat(t, "FlashDurationSeconds", out.flashDurationSeconds, 0.001f);
        ReadFloat(t, "RecoilKickSeconds", out.recoilKickSeconds, 0.001f);
        ReadFloat(t, "RecoilDurationSeconds", out.recoilDurationSeconds, 0.002f);
        ReadFloat(t, "RecoilDistance", out.recoilDistance, 0.0f);
        ReadFloat(t, "InitialShotDelaySeconds", out.initialShotDelaySeconds, 0.0f);
    }
    if (const auto it = root.find("TutorialTarget"); it != root.end() && it->is_object()) {
        const auto& tt = *it;
        auto& out = dst.tutorialTarget;
        ReadVec4(tt, "GlowColor", out.glowColor);
        ReadFloat(tt, "TargetRadius", out.targetRadius, 0.1f);
        ReadFloat(tt, "ForwardOffset", out.forwardOffset);
        ReadFloat(tt, "TargetSpacing", out.targetSpacing, 0.0f);
        ReadFloat(tt, "SwayFrequency", out.swayFrequency, 0.0f);
        ReadFloat(tt, "SwayAmplitude", out.swayAmplitude, 0.0f);
    }
    if (const auto it = root.find("NormalEnemyBullet"); it != root.end() && it->is_object()) {
        const auto& nb = *it;
        auto& out = dst.normalBullet;
        ReadVec4(nb, "Color", out.color);
        ReadVec3(nb, "Scale", out.scale);
        ReadFloat(nb, "MaxLifeTimeSeconds", out.maxLifeTimeSeconds, 0.1f);
        ReadFloat(nb, "CollisionRadius", out.collisionRadius, 0.05f);
    }
    if (const auto it = root.find("PaintBullet"); it != root.end() && it->is_object()) {
        const auto& pb = *it;
        auto& out = dst.paintBullet;
        ReadVec4(pb, "Color", out.color);
        ReadVec3(pb, "Scale", out.scale);
        ReadFloat(pb, "MaxLifeTimeSeconds", out.maxLifeTimeSeconds, 0.1f);
    }
    if (const auto it = root.find("TurretEnemyBullet"); it != root.end() && it->is_object()) {
        const auto& tb = *it;
        auto& out = dst.turretBullet;
        ReadFloat(tb, "DisplayScale", out.displayScale, 0.05f);
        ReadFloat(tb, "CollisionRadius", out.collisionRadius, 0.05f);
        ReadFloat(tb, "SpeedMultiplier", out.speedMultiplier, 0.05f);
        ReadFloat(tb, "MaxLifeTimeSeconds", out.maxLifeTimeSeconds, 0.1f);
        ReadVec4(tb, "Color", out.color);
        ReadVec4(tb, "TrailColor", out.trailColor);
        ReadFloat(tb, "TrailMaxLength", out.trailMaxLength, 0.1f);
        ReadFloat(tb, "TrailWidth", out.trailWidth, 0.01f);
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
void LoadEnemyAppearances(EnemyAppearancesConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kEnemyAppearancesPath, root)) {
        return;
    }
    if (const auto it = root.find("StageModels"); it != root.end() && it->is_array()) {
        std::vector<EnemyAppearanceModelConfig> parsed;
        for (const auto& item : *it) {
            if (!item.is_object()) { continue; }
            EnemyAppearanceModelConfig entry {};
            ReadString(item, "Stage", entry.stage);
            ReadString(item, "Appearance", entry.appearance);
            ReadString(item, "Model", entry.model);
            if (!entry.stage.empty() && !entry.appearance.empty() && !entry.model.empty()) {
                parsed.push_back(std::move(entry));
            }
        }
        if (!parsed.empty()) {
            dst.stageModels = std::move(parsed);
        }
    }
    if (const auto it = root.find("Parts"); it != root.end() && it->is_array()) {
        std::vector<EnemyAppearancePartConfig> parsed;
        for (const auto& item : *it) {
            if (!item.is_object()) { continue; }
            EnemyAppearancePartConfig entry {};
            ReadString(item, "Appearance", entry.appearance);
            ReadString(item, "Model", entry.model);
            ReadString(item, "Motion", entry.motion);
            if (!entry.appearance.empty() && !entry.model.empty() && !entry.motion.empty()) {
                parsed.push_back(std::move(entry));
            }
        }
        if (!parsed.empty()) {
            dst.parts = std::move(parsed);
        }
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
    LoadEnemyAppearances(loaded.appearances);
    gEnemySettings = std::move(loaded);
    gIsEnemySettingsLoaded = true;
}
