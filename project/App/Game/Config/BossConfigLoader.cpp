#include "App/Game/Config/BossConfigLoader.h"
#include "App/Game/Config/JsonReadHelper.h"
#include <algorithm>
#include <string>

namespace {
constexpr const char* kBossCommonPath = "resources/SettingsJson/Boss/Common.json";
constexpr const char* kFearWormCorePath = "resources/SettingsJson/Boss/FearWorm/Core.json";
constexpr const char* kFearWormAttacksPath = "resources/SettingsJson/Boss/FearWorm/Attacks.json";
constexpr const char* kIceJellyfishCorePath = "resources/SettingsJson/Boss/IceJellyfish/Core.json";
constexpr const char* kIceJellyfishPosePath = "resources/SettingsJson/Boss/IceJellyfish/Pose.json";
constexpr const char* kIceJellyfishCollisionPath = "resources/SettingsJson/Boss/IceJellyfish/Collision.json";
constexpr const char* kIceJellyfishAttacksPath = "resources/SettingsJson/Boss/IceJellyfish/Attacks.json";

bool LoadJsonObject(const char* path, nlohmann::json& outRoot) { return JsonReadHelper::LoadJsonObject(path, outRoot, "BossSettingsConfig"); }
float ReadFloat(const nlohmann::json& j, const char* key, float fallback) { return JsonReadHelper::GetFloat(j, key, fallback); }
int32_t ReadInt(const nlohmann::json& j, const char* key, int32_t fallback) { return JsonReadHelper::GetInt(j, key, fallback); }
Vector3 ReadVec3(const nlohmann::json& j, const char* key, const Vector3& fallback) { return JsonReadHelper::GetVector3(j, key, fallback); }
Vector4 ReadVec4(const nlohmann::json& j, const char* key, const Vector4& fallback) { return JsonReadHelper::GetVector4(j, key, fallback); }

std::array<float, 3> ReadFloatArray3(const nlohmann::json& j, const char* key, const std::array<float, 3>& fallback)
{
    if (!j.is_object() || !j.contains(key) || !j[key].is_array() || j[key].size() < 3) { return fallback; }
    const auto& a = j[key];
    if (!a[0].is_number() || !a[1].is_number() || !a[2].is_number()) { return fallback; }
    return { a[0].get<float>(), a[1].get<float>(), a[2].get<float>() };
}

std::array<float, 7> ReadFloatArray7(const nlohmann::json& j, const char* key, const std::array<float, 7>& fallback)
{
    if (!j.is_object() || !j.contains(key) || !j[key].is_array() || j[key].size() < 7) { return fallback; }
    const auto& a = j[key];
    std::array<float, 7> out = fallback;
    for (size_t i = 0; i < 7; ++i) {
        if (!a[i].is_number()) { return fallback; }
        out[i] = a[i].get<float>();
    }
    return out;
}

void LoadBossCommon(BossCommonSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kBossCommonPath, j)) { return; }
    out.partHitScaleDurationSeconds = (std::max)(0.01f, ReadFloat(j, "PartHitScaleDurationSeconds", out.partHitScaleDurationSeconds));
    out.partHitScaleIncrease = (std::max)(0.0f, ReadFloat(j, "PartHitScaleIncrease", out.partHitScaleIncrease));
}

void LoadFearWormCore(FearWormSettings& outSettings)
{
    nlohmann::json j;
    if (!LoadJsonObject(kFearWormCorePath, j)) { return; }
    auto& out = outSettings.core;
    out.headHp = (std::max)(1.0f, ReadFloat(j, "HeadHp", out.headHp));
    out.bodyHp = (std::max)(1.0f, ReadFloat(j, "BodyHp", out.bodyHp));
    out.segmentCount = (std::max)(2, ReadInt(j, "SegmentCount", out.segmentCount));
    out.baseMoveSpeed = (std::max)(0.001f, ReadFloat(j, "BaseMoveSpeed", out.baseMoveSpeed));
    out.maxMoveSpeedAdd = (std::max)(0.0f, ReadFloat(j, "MaxMoveSpeedAdd", out.maxMoveSpeedAdd));
    out.headScale = (std::max)(0.1f, ReadFloat(j, "HeadScale", out.headScale));
    out.bodyScale = (std::max)(0.1f, ReadFloat(j, "BodyScale", out.bodyScale));
    out.tailScale = (std::max)(0.1f, ReadFloat(j, "TailScale", out.tailScale));
    out.collisionRadiusScale = (std::max)(0.1f, ReadFloat(j, "CollisionRadiusScale", out.collisionRadiusScale));
    out.battleHeightOffset = ReadFloat(j, "BattleHeightOffset", out.battleHeightOffset);
    out.actionRecoverySeconds = (std::max)(0.0f, ReadFloat(j, "ActionRecoverySeconds", out.actionRecoverySeconds));
    out.movementTransitionSeconds = (std::max)(0.01f, ReadFloat(j, "MovementTransitionSeconds", out.movementTransitionSeconds));
    out.normalFireIntervalSeconds = (std::max)(0.01f, ReadFloat(j, "NormalFireIntervalSeconds", out.normalFireIntervalSeconds));
    out.missileAttackIntervalSeconds = (std::max)(0.1f, ReadFloat(j, "MissileAttackIntervalSeconds", out.missileAttackIntervalSeconds));
    out.headMuzzleOffset = ReadFloat(j, "HeadMuzzleOffset", out.headMuzzleOffset);
    out.deathFreezeDurationSeconds = (std::max)(0.0f, ReadFloat(j, "DeathFreezeDurationSeconds", out.deathFreezeDurationSeconds));
    out.deathBurstStartSeconds = (std::max)(0.0f, ReadFloat(j, "DeathBurstStartSeconds", out.deathBurstStartSeconds));
    out.deathDurationSeconds = (std::max)(0.1f, ReadFloat(j, "DeathDurationSeconds", out.deathDurationSeconds));

    if (j.contains("Movement") && j["Movement"].is_object()) {
        const auto& m = j["Movement"];
        auto& dst = outSettings.movement;
        dst.orbitAngularSpeed = ReadFloat(m, "OrbitAngularSpeed", dst.orbitAngularSpeed);
        dst.orbitRadiusX = ReadFloat(m, "OrbitRadiusX", dst.orbitRadiusX);
        dst.orbitRadiusY = ReadFloat(m, "OrbitRadiusY", dst.orbitRadiusY);
        dst.orbitHeight = ReadFloat(m, "OrbitHeight", dst.orbitHeight);
        dst.orbitLateralSwayFrequency = ReadFloat(m, "OrbitLateralSwayFrequency", dst.orbitLateralSwayFrequency);
        dst.orbitLateralSwayAmplitude = ReadFloat(m, "OrbitLateralSwayAmplitude", dst.orbitLateralSwayAmplitude);
        dst.orbitDepthSwayFrequency = ReadFloat(m, "OrbitDepthSwayFrequency", dst.orbitDepthSwayFrequency);
        dst.orbitDepthSwayAmplitude = ReadFloat(m, "OrbitDepthSwayAmplitude", dst.orbitDepthSwayAmplitude);
        dst.driftHorizontalFrequency = ReadFloat(m, "DriftHorizontalFrequency", dst.driftHorizontalFrequency);
        dst.driftHorizontalAmplitude = ReadFloat(m, "DriftHorizontalAmplitude", dst.driftHorizontalAmplitude);
        dst.driftHeight = ReadFloat(m, "DriftHeight", dst.driftHeight);
        dst.driftVerticalFrequency = ReadFloat(m, "DriftVerticalFrequency", dst.driftVerticalFrequency);
        dst.driftVerticalAmplitude = ReadFloat(m, "DriftVerticalAmplitude", dst.driftVerticalAmplitude);
        dst.driftDepthFrequency = ReadFloat(m, "DriftDepthFrequency", dst.driftDepthFrequency);
        dst.driftDepthAmplitude = ReadFloat(m, "DriftDepthAmplitude", dst.driftDepthAmplitude);
    }
    if (j.contains("Wait") && j["Wait"].is_object()) {
        const auto& w = j["Wait"];
        auto& dst = outSettings.wait;
        dst.activationLeadDistance = (std::max)(0.0f, ReadFloat(w, "ActivationLeadDistance", dst.activationLeadDistance));
        dst.fallbackMoveXFrequency = ReadFloat(w, "FallbackMoveXFrequency", dst.fallbackMoveXFrequency);
        dst.fallbackMoveXAmplitude = ReadFloat(w, "FallbackMoveXAmplitude", dst.fallbackMoveXAmplitude);
        dst.fallbackMoveYFrequency = ReadFloat(w, "FallbackMoveYFrequency", dst.fallbackMoveYFrequency);
        dst.fallbackMoveYAmplitude = ReadFloat(w, "FallbackMoveYAmplitude", dst.fallbackMoveYAmplitude);
        dst.fallbackMoveZFrequency = ReadFloat(w, "FallbackMoveZFrequency", dst.fallbackMoveZFrequency);
        dst.fallbackMoveZAmplitude = ReadFloat(w, "FallbackMoveZAmplitude", dst.fallbackMoveZAmplitude);
        dst.waitingOffsetX = ReadFloat(w, "WaitingOffsetX", dst.waitingOffsetX);
        dst.waitingOffsetY = ReadFloat(w, "WaitingOffsetY", dst.waitingOffsetY);
        dst.waitingExtraForwardOffset = ReadFloat(w, "WaitingExtraForwardOffset", dst.waitingExtraForwardOffset);
    }
    if (j.contains("Entry") && j["Entry"].is_object()) {
        const auto& e = j["Entry"];
        auto& dst = outSettings.entry;
        dst.shadowDurationSeconds = (std::max)(0.0f, ReadFloat(e, "ShadowDurationSeconds", dst.shadowDurationSeconds));
        dst.flightDurationSeconds = (std::max)(0.1f, ReadFloat(e, "FlightDurationSeconds", dst.flightDurationSeconds));
        dst.segmentDelaySeconds = (std::max)(0.0f, ReadFloat(e, "SegmentDelaySeconds", dst.segmentDelaySeconds));
        dst.headTurnSeconds = (std::max)(0.05f, ReadFloat(e, "HeadTurnSeconds", dst.headTurnSeconds));
        dst.turnRadius = (std::max)(1.0f, ReadFloat(e, "TurnRadius", dst.turnRadius));
        dst.gearJoinSeconds = (std::max)(0.05f, ReadFloat(e, "GearJoinSeconds", dst.gearJoinSeconds));
        dst.gearFillSeconds = (std::max)(0.05f, ReadFloat(e, "GearFillSeconds", dst.gearFillSeconds));
        dst.surfaceOffsetX = ReadFloat(e, "SurfaceOffsetX", dst.surfaceOffsetX);
        dst.surfaceOffsetZ = ReadFloat(e, "SurfaceOffsetZ", dst.surfaceOffsetZ);
        dst.turnLiftHeight = ReadFloat(e, "TurnLiftHeight", dst.turnLiftHeight);
        dst.submergeDepthY = ReadFloat(e, "SubmergeDepthY", dst.submergeDepthY);
        dst.arcExtraHeight = ReadFloat(e, "ArcExtraHeight", dst.arcExtraHeight);
        dst.arcMinHeight = ReadFloat(e, "ArcMinHeight", dst.arcMinHeight);
        dst.waveFrequency = ReadFloat(e, "WaveFrequency", dst.waveFrequency);
        dst.waveSegmentPhaseStep = ReadFloat(e, "WaveSegmentPhaseStep", dst.waveSegmentPhaseStep);
        dst.lateralWaveAmplitude = ReadFloat(e, "LateralWaveAmplitude", dst.lateralWaveAmplitude);
        dst.verticalWaveAmplitude = ReadFloat(e, "VerticalWaveAmplitude", dst.verticalWaveAmplitude);
        dst.forwardWaveAmplitude = ReadFloat(e, "ForwardWaveAmplitude", dst.forwardWaveAmplitude);
        dst.splashHeightOffset = ReadFloat(e, "SplashHeightOffset", dst.splashHeightOffset);
        dst.surfaceScale = ReadVec3(e, "SurfaceScale", dst.surfaceScale);
        dst.surfaceHeightOffset = ReadFloat(e, "SurfaceHeightOffset", dst.surfaceHeightOffset);
        dst.surfaceVisualOffsetZ = ReadFloat(e, "SurfaceVisualOffsetZ", dst.surfaceVisualOffsetZ);
    }
}

void LoadFearWormAttacks(FearWormAttacksSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kFearWormAttacksPath, j)) { return; }

    if (j.contains("Beam") && j["Beam"].is_object()) {
        const auto& b = j["Beam"];
        auto& dst = out.beam;
        dst.damage = (std::max)(0, ReadInt(b, "Damage", dst.damage));
        dst.playerCollisionRadius = (std::max)(0.05f, ReadFloat(b, "PlayerCollisionRadius", dst.playerCollisionRadius));
        dst.intimidationDurationSeconds = (std::max)(0.01f, ReadFloat(b, "IntimidationDurationSeconds", dst.intimidationDurationSeconds));
        dst.centeringDurationSeconds = (std::max)(0.01f, ReadFloat(b, "CenteringDurationSeconds", dst.centeringDurationSeconds));
        dst.chargeDurationSeconds = (std::max)(0.05f, ReadFloat(b, "ChargeDurationSeconds", dst.chargeDurationSeconds));
        dst.chargeLockLeadSeconds = std::clamp(ReadFloat(b, "ChargeLockLeadSeconds", dst.chargeLockLeadSeconds), 0.0f, dst.chargeDurationSeconds);
        dst.centerHeightOffset = ReadFloat(b, "CenterHeightOffset", dst.centerHeightOffset);
        dst.waitDurationSeconds = (std::max)(0.0f, ReadFloat(b, "WaitDurationSeconds", dst.waitDurationSeconds));
        dst.fireDurationSeconds = (std::max)(0.05f, ReadFloat(b, "FireDurationSeconds", dst.fireDurationSeconds));
        dst.fadeOutDurationSeconds = (std::max)(0.01f, ReadFloat(b, "FadeOutDurationSeconds", dst.fadeOutDurationSeconds));
        dst.maxLength = (std::max)(1.0f, ReadFloat(b, "MaxLength", dst.maxLength));
        dst.extendSpeedPerSecond = (std::max)(1.0f, ReadFloat(b, "ExtendSpeedPerSecond", dst.extendSpeedPerSecond));
        dst.fireWidth = (std::max)(0.1f, ReadFloat(b, "FireWidth", dst.fireWidth));
        dst.fadeOutShrinkSpeedPerSecond = (std::max)(0.1f, ReadFloat(b, "FadeOutShrinkSpeedPerSecond", dst.fadeOutShrinkSpeedPerSecond));
        dst.chargeAimFollowBlend = std::clamp(ReadFloat(b, "ChargeAimFollowBlend", dst.chargeAimFollowBlend), 0.0f, 1.0f);
        dst.fireAimFollowBlend = std::clamp(ReadFloat(b, "FireAimFollowBlend", dst.fireAimFollowBlend), 0.0f, 1.0f);
        dst.fadeOutAimFollowBlend = std::clamp(ReadFloat(b, "FadeOutAimFollowBlend", dst.fadeOutAimFollowBlend), 0.0f, 1.0f);
    }
    if (j.contains("CoilBarrage") && j["CoilBarrage"].is_object()) {
        const auto& c = j["CoilBarrage"];
        auto& dst = out.coilBarrage;
        dst.formationDurationSeconds = (std::max)(0.05f, ReadFloat(c, "FormationDurationSeconds", dst.formationDurationSeconds));
        dst.attackDurationSeconds = (std::max)(0.05f, ReadFloat(c, "AttackDurationSeconds", dst.attackDurationSeconds));
        dst.releaseDurationSeconds = (std::max)(0.05f, ReadFloat(c, "ReleaseDurationSeconds", dst.releaseDurationSeconds));
        dst.fireIntervalSeconds = (std::max)(0.02f, ReadFloat(c, "FireIntervalSeconds", dst.fireIntervalSeconds));
        dst.bulletCount = (std::max)(1, ReadInt(c, "BulletCount", dst.bulletCount));
        dst.spreadRatio = (std::max)(0.0f, ReadFloat(c, "SpreadRatio", dst.spreadRatio));
        dst.baseRadius = (std::max)(0.5f, ReadFloat(c, "BaseRadius", dst.baseRadius));
        dst.height = ReadFloat(c, "Height", dst.height);
        dst.coilAngleRate = ReadFloat(c, "CoilAngleRate", dst.coilAngleRate);
        dst.coilSegmentAngleRadians = ReadFloat(c, "CoilSegmentAngleRadians", dst.coilSegmentAngleRadians);
        dst.coilSegmentHeightRate = ReadFloat(c, "CoilSegmentHeightRate", dst.coilSegmentHeightRate);
        dst.barrageSegmentAngleRadians = ReadFloat(c, "BarrageSegmentAngleRadians", dst.barrageSegmentAngleRadians);
        dst.barrageAngularSpeedRadiansPerSecond = ReadFloat(c, "BarrageAngularSpeedRadiansPerSecond", dst.barrageAngularSpeedRadiansPerSecond);
    }
    if (j.contains("DriftBurst") && j["DriftBurst"].is_object()) {
        const auto& d = j["DriftBurst"];
        auto& dst = out.driftBurst;
        dst.shotCount = (std::max)(1, ReadInt(d, "ShotCount", dst.shotCount));
        dst.shotIntervalSeconds = (std::max)(0.01f, ReadFloat(d, "ShotIntervalSeconds", dst.shotIntervalSeconds));
    }
    if (j.contains("HeadCharge") && j["HeadCharge"].is_object()) {
        const auto& h = j["HeadCharge"];
        auto& dst = out.headCharge;
        dst.chargeDurationSeconds = (std::max)(0.05f, ReadFloat(h, "ChargeDurationSeconds", dst.chargeDurationSeconds));
        dst.shotIntervalSeconds = (std::max)(0.02f, ReadFloat(h, "ShotIntervalSeconds", dst.shotIntervalSeconds));
        dst.shotMax = (std::max)(1, ReadInt(h, "ShotMax", dst.shotMax));
        dst.bulletSpeed = (std::max)(0.05f, ReadFloat(h, "BulletSpeed", dst.bulletSpeed));
        dst.bulletScale = (std::max)(0.05f, ReadFloat(h, "BulletScale", dst.bulletScale));
        dst.bulletCollisionRadius = (std::max)(0.05f, ReadFloat(h, "BulletCollisionRadius", dst.bulletCollisionRadius));
        dst.bulletDamage = (std::max)(0, ReadInt(h, "BulletDamage", dst.bulletDamage));
        dst.bulletLifetimeSeconds = (std::max)(0.5f, ReadFloat(h, "BulletLifetimeSeconds", dst.bulletLifetimeSeconds));
        dst.headAimFollowRate = std::clamp(ReadFloat(h, "HeadAimFollowRate", dst.headAimFollowRate), 0.0f, 1.0f);
        dst.effectIntervalSeconds = (std::max)(0.01f, ReadFloat(h, "EffectIntervalSeconds", dst.effectIntervalSeconds));
        dst.chargedBulletColor = ReadVec4(h, "ChargedBulletColor", dst.chargedBulletColor);
        dst.chargingHeadColor = ReadVec4(h, "ChargingHeadColor", dst.chargingHeadColor);
        dst.firingHeadColor = ReadVec4(h, "FiringHeadColor", dst.firingHeadColor);
        dst.chargePulseAdd = ReadFloat(h, "ChargePulseAdd", dst.chargePulseAdd);
        dst.chargePulseFrequency = ReadFloat(h, "ChargePulseFrequency", dst.chargePulseFrequency);
        dst.chargePulseAmplitude = ReadFloat(h, "ChargePulseAmplitude", dst.chargePulseAmplitude);
    }
    if (j.contains("LineMissile") && j["LineMissile"].is_object()) {
        const auto& l = j["LineMissile"];
        auto& dst = out.lineMissile;
        dst.formationDurationSeconds = (std::max)(0.05f, ReadFloat(l, "FormationDurationSeconds", dst.formationDurationSeconds));
        dst.aimWaitDurationSeconds = (std::max)(0.0f, ReadFloat(l, "AimWaitDurationSeconds", dst.aimWaitDurationSeconds));
        dst.fireIntervalSeconds = (std::max)(0.02f, ReadFloat(l, "FireIntervalSeconds", dst.fireIntervalSeconds));
        dst.postFireCooldownSeconds = (std::max)(0.0f, ReadFloat(l, "PostFireCooldownSeconds", dst.postFireCooldownSeconds));
        dst.targetOffsetX = ReadFloat(l, "TargetOffsetX", dst.targetOffsetX);
        dst.attackHeight = ReadFloat(l, "AttackHeight", dst.attackHeight);
        dst.targetForwardOffset = ReadFloat(l, "TargetForwardOffset", dst.targetForwardOffset);
        dst.formationWaveScaleY = ReadFloat(l, "FormationWaveScaleY", dst.formationWaveScaleY);
        dst.formationWaveScaleZ = ReadFloat(l, "FormationWaveScaleZ", dst.formationWaveScaleZ);
        dst.formationWaveFrequency = ReadFloat(l, "FormationWaveFrequency", dst.formationWaveFrequency);
        dst.formationDepthFrequencyRate = ReadFloat(l, "FormationDepthFrequencyRate", dst.formationDepthFrequencyRate);
        dst.formationVerticalPhaseStepRadians = ReadFloat(l, "FormationVerticalPhaseStepRadians", dst.formationVerticalPhaseStepRadians);
        dst.formationDepthPhaseStepRadians = ReadFloat(l, "FormationDepthPhaseStepRadians", dst.formationDepthPhaseStepRadians);
    }
    if (j.contains("SpiralBarrage") && j["SpiralBarrage"].is_object()) {
        const auto& s = j["SpiralBarrage"];
        auto& dst = out.spiralBarrage;
        dst.threatDurationSeconds = (std::max)(0.0f, ReadFloat(s, "ThreatDurationSeconds", dst.threatDurationSeconds));
        dst.spiralDurationSeconds = (std::max)(0.1f, ReadFloat(s, "SpiralDurationSeconds", dst.spiralDurationSeconds));
        dst.fireIntervalSeconds = (std::max)(0.01f, ReadFloat(s, "FireIntervalSeconds", dst.fireIntervalSeconds));
        dst.maxShotsPerUpdate = (std::max)(1, ReadInt(s, "MaxShotsPerUpdate", dst.maxShotsPerUpdate));
        dst.forwardOffsetAdd = ReadFloat(s, "ForwardOffsetAdd", dst.forwardOffsetAdd);
        dst.height = ReadFloat(s, "Height", dst.height);
        dst.maxRadius = (std::max)(1.0f, ReadFloat(s, "MaxRadius", dst.maxRadius));
        dst.minHeight = ReadFloat(s, "MinHeight", dst.minHeight);
        dst.spiralAngleSpeed = ReadFloat(s, "SpiralAngleSpeed", dst.spiralAngleSpeed);
        dst.barrageAngleSpeed = ReadFloat(s, "BarrageAngleSpeed", dst.barrageAngleSpeed);
        dst.spreadWaveFrequency = ReadFloat(s, "SpreadWaveFrequency", dst.spreadWaveFrequency);
        dst.spreadHalfRange = (std::max)(0.0f, ReadFloat(s, "SpreadHalfRange", dst.spreadHalfRange));
    }
    if (j.contains("WeaveSpread") && j["WeaveSpread"].is_object()) {
        const auto& w = j["WeaveSpread"];
        auto& dst = out.weaveSpread;
        dst.angleRate = ReadFloat(w, "AngleRate", dst.angleRate);
        dst.width = ReadFloat(w, "Width", dst.width);
        dst.height = ReadFloat(w, "Height", dst.height);
        dst.verticalAmplitude = ReadFloat(w, "VerticalAmplitude", dst.verticalAmplitude);
        dst.spreadAngleRadians = (std::max)(0.0f, ReadFloat(w, "SpreadAngleRadians", dst.spreadAngleRadians));
        dst.verticalFrequency = ReadFloat(w, "VerticalFrequency", dst.verticalFrequency);
        dst.depthAmplitude = ReadFloat(w, "DepthAmplitude", dst.depthAmplitude);
    }
}

void LoadIceJellyfishCore(IceJellyfishCoreSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kIceJellyfishCorePath, j)) { return; }
    out.maxHp = (std::max)(1.0f, ReadFloat(j, "MaxHp", out.maxHp));
    out.segmentHp = (std::max)(1.0f, ReadFloat(j, "SegmentHp", out.segmentHp));
    out.madModeHealthThreshold = std::clamp(ReadFloat(j, "MadModeHealthThreshold", out.madModeHealthThreshold), 0.0f, 1.0f);
    out.coreDamageMultiplier = (std::max)(0.1f, ReadFloat(j, "CoreDamageMultiplier", out.coreDamageMultiplier));
    out.coreCollisionRadius = (std::max)(0.1f, ReadFloat(j, "CoreCollisionRadius", out.coreCollisionRadius));
    out.hitFlashSeconds = (std::max)(0.01f, ReadFloat(j, "HitFlashSeconds", out.hitFlashSeconds));
    out.hoverDistance = (std::max)(1.0f, ReadFloat(j, "HoverDistance", out.hoverDistance));
    out.hoverHorizontalFrequency = ReadFloat(j, "HoverHorizontalFrequency", out.hoverHorizontalFrequency);
    out.hoverHorizontalAmplitude = ReadFloat(j, "HoverHorizontalAmplitude", out.hoverHorizontalAmplitude);
    out.hoverVerticalFrequency = ReadFloat(j, "HoverVerticalFrequency", out.hoverVerticalFrequency);
    out.hoverVerticalAmplitude = ReadFloat(j, "HoverVerticalAmplitude", out.hoverVerticalAmplitude);
    out.attackIntervalSeconds = (std::max)(0.05f, ReadFloat(j, "AttackIntervalSeconds", out.attackIntervalSeconds));
    out.deadDurationSeconds = (std::max)(0.1f, ReadFloat(j, "DeadDurationSeconds", out.deadDurationSeconds));
    out.deadFallSpeedUnitsPerSecond = ReadFloat(j, "DeadFallSpeedUnitsPerSecond", out.deadFallSpeedUnitsPerSecond);
    out.deadForwardSpeedUnitsPerSecond = ReadFloat(j, "DeadForwardSpeedUnitsPerSecond", out.deadForwardSpeedUnitsPerSecond);
}

void LoadIceJellyfishPose(IceJellyfishPoseSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kIceJellyfishPosePath, j)) { return; }
    out.bodyAlpha = std::clamp(ReadFloat(j, "BodyAlpha", out.bodyAlpha), 0.0f, 1.0f);
    out.minimumWaveSpeed = (std::max)(0.01f, ReadFloat(j, "MinimumWaveSpeed", out.minimumWaveSpeed));
    out.maximumWaveSpeed = (std::max)(out.minimumWaveSpeed, ReadFloat(j, "MaximumWaveSpeed", out.maximumWaveSpeed));
    out.minimumWaveAmplitude = (std::max)(0.0f, ReadFloat(j, "MinimumWaveAmplitude", out.minimumWaveAmplitude));
    out.maximumWaveAmplitude = (std::max)(out.minimumWaveAmplitude, ReadFloat(j, "MaximumWaveAmplitude", out.maximumWaveAmplitude));
    out.maximumPoseDeltaSeconds = (std::max)(0.001f, ReadFloat(j, "MaximumPoseDeltaSeconds", out.maximumPoseDeltaSeconds));
    out.floatFrequency = ReadFloat(j, "FloatFrequency", out.floatFrequency);
    out.bellLiftAmplitude = ReadFloat(j, "BellLiftAmplitude", out.bellLiftAmplitude);
    out.radialContraction = ReadFloat(j, "RadialContraction", out.radialContraction);
    out.bellHeightContraction = ReadFloat(j, "BellHeightContraction", out.bellHeightContraction);
    out.shadowPaddingBase = (std::max)(0.0f, ReadFloat(j, "ShadowPaddingBase", out.shadowPaddingBase));
    out.shadowPaddingRadiusFactor = (std::max)(0.0f, ReadFloat(j, "ShadowPaddingRadiusFactor", out.shadowPaddingRadiusFactor));
    out.tentacleShadowPaddingBase = (std::max)(0.0f, ReadFloat(j, "TentacleShadowPaddingBase", out.tentacleShadowPaddingBase));
    out.tentacleShadowPaddingRadiusFactor = (std::max)(0.0f, ReadFloat(j, "TentacleShadowPaddingRadiusFactor", out.tentacleShadowPaddingRadiusFactor));
    out.tentacleAzimuthOffset = ReadFloat(j, "TentacleAzimuthOffset", out.tentacleAzimuthOffset);
    out.waveSpeedVariationWeight = ReadFloat(j, "WaveSpeedVariationWeight", out.waveSpeedVariationWeight);
    out.wavePhaseVariationWeight = ReadFloat(j, "WavePhaseVariationWeight", out.wavePhaseVariationWeight);
    out.tentacleRootRadius = (std::max)(0.0f, ReadFloat(j, "TentacleRootRadius", out.tentacleRootRadius));
    out.tentacleRootHeight = ReadFloat(j, "TentacleRootHeight", out.tentacleRootHeight);
    out.contractionFrequency = ReadFloat(j, "ContractionFrequency", out.contractionFrequency);
    out.rootBend = ReadFloat(j, "RootBend", out.rootBend);
    out.rootBendAmplitude = ReadFloat(j, "RootBendAmplitude", out.rootBendAmplitude);
    out.rootContractionBend = ReadFloat(j, "RootContractionBend", out.rootContractionBend);
    out.waveDelayPerSegment = ReadFloat(j, "WaveDelayPerSegment", out.waveDelayPerSegment);
    out.waveDelayAcceleration = ReadFloat(j, "WaveDelayAcceleration", out.waveDelayAcceleration);
    out.bendWaveFrequency = ReadFloat(j, "BendWaveFrequency", out.bendWaveFrequency);
    out.tipCurlFrequency = ReadFloat(j, "TipCurlFrequency", out.tipCurlFrequency);
    out.tipCurlDelay = ReadFloat(j, "TipCurlDelay", out.tipCurlDelay);
    out.tipCurlAmplitude = ReadFloat(j, "TipCurlAmplitude", out.tipCurlAmplitude);
    out.bendPerSegment = ReadFloat(j, "BendPerSegment", out.bendPerSegment);
    out.bendAzimuthPhaseWeight = ReadFloat(j, "BendAzimuthPhaseWeight", out.bendAzimuthPhaseWeight);
    out.bendWaveAmplitude = ReadFloat(j, "BendWaveAmplitude", out.bendWaveAmplitude);
    out.bendWaveAmplitudePerSegment = ReadFloat(j, "BendWaveAmplitudePerSegment", out.bendWaveAmplitudePerSegment);
    out.contractionBend = ReadFloat(j, "ContractionBend", out.contractionBend);
    out.contractionBendPerSegment = ReadFloat(j, "ContractionBendPerSegment", out.contractionBendPerSegment);
    out.swayFrequency = ReadFloat(j, "SwayFrequency", out.swayFrequency);
    out.swayDelayPerSegment = ReadFloat(j, "SwayDelayPerSegment", out.swayDelayPerSegment);
    out.swayAmplitude = ReadFloat(j, "SwayAmplitude", out.swayAmplitude);
    out.swayAmplitudePerSegment = ReadFloat(j, "SwayAmplitudePerSegment", out.swayAmplitudePerSegment);
    out.swayTipAmplitude = ReadFloat(j, "SwayTipAmplitude", out.swayTipAmplitude);
    out.rootFollowRate = (std::max)(0.01f, ReadFloat(j, "RootFollowRate", out.rootFollowRate));
    out.followRateTipReduction = ReadFloat(j, "FollowRateTipReduction", out.followRateTipReduction);
    out.segmentBaseLength = (std::max)(0.1f, ReadFloat(j, "SegmentBaseLength", out.segmentBaseLength));
    out.segmentLengthReduction = ReadFloat(j, "SegmentLengthReduction", out.segmentLengthReduction);
    out.segmentLengthScale = (std::max)(0.05f, ReadFloat(j, "SegmentLengthScale", out.segmentLengthScale));
    out.stretchAmplitude = ReadFloat(j, "StretchAmplitude", out.stretchAmplitude);
    out.stretchTipAmplitude = ReadFloat(j, "StretchTipAmplitude", out.stretchTipAmplitude);
    out.segmentBaseWidth = (std::max)(0.1f, ReadFloat(j, "SegmentBaseWidth", out.segmentBaseWidth));
    out.segmentWidthReduction = ReadFloat(j, "SegmentWidthReduction", out.segmentWidthReduction);
    out.tipEndRatio = (std::max)(0.001f, ReadFloat(j, "TipEndRatio", out.tipEndRatio));
    out.jointSpacingRatio = (std::max)(0.1f, ReadFloat(j, "JointSpacingRatio", out.jointSpacingRatio));
    out.pillarModelHeightOffset = ReadFloat(j, "PillarModelHeightOffset", out.pillarModelHeightOffset);
    out.pillarBaseHeightVariation = (std::max)(0.1f, ReadFloat(j, "PillarBaseHeightVariation", out.pillarBaseHeightVariation));
    out.pillarHeightVariationStep = ReadFloat(j, "PillarHeightVariationStep", out.pillarHeightVariationStep);
    out.pillarModelWidth = (std::max)(0.1f, ReadFloat(j, "PillarModelWidth", out.pillarModelWidth));
    out.pillarModelHeight = (std::max)(0.1f, ReadFloat(j, "PillarModelHeight", out.pillarModelHeight));
    out.pillarRotationCenterIndex = ReadFloat(j, "PillarRotationCenterIndex", out.pillarRotationCenterIndex);
    out.pillarRotationStep = ReadFloat(j, "PillarRotationStep", out.pillarRotationStep);
    out.bellColor = ReadVec4(j, "BellColor", out.bellColor);
    out.coreHitColor = ReadVec4(j, "CoreHitColor", out.coreHitColor);
    out.exposedCoreColor = ReadVec4(j, "ExposedCoreColor", out.exposedCoreColor);
    out.coreColor = ReadVec4(j, "CoreColor", out.coreColor);
    out.tentacleColor = ReadVec4(j, "TentacleColor", out.tentacleColor);
    out.coreOffset = ReadVec3(j, "CoreOffset", out.coreOffset);
    out.bellWaveAmplitude = (std::max)(0.0f, ReadFloat(j, "BellWaveAmplitude", out.bellWaveAmplitude));
    out.tentacleWaveAmplitude = (std::max)(0.0f, ReadFloat(j, "TentacleWaveAmplitude", out.tentacleWaveAmplitude));
}

void LoadIceJellyfishCollision(IceJellyfishCollisionSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kIceJellyfishCollisionPath, j)) { return; }
    out.bellRadius = (std::max)(0.1f, ReadFloat(j, "BellRadius", out.bellRadius));
    out.bellAnimationFrequency = ReadFloat(j, "BellAnimationFrequency", out.bellAnimationFrequency);
    out.primaryWaveXFrequency = ReadFloat(j, "PrimaryWaveXFrequency", out.primaryWaveXFrequency);
    out.primaryWaveZFrequency = ReadFloat(j, "PrimaryWaveZFrequency", out.primaryWaveZFrequency);
    out.primaryWaveWeight = ReadFloat(j, "PrimaryWaveWeight", out.primaryWaveWeight);
    out.secondaryWavePhaseOffset = ReadFloat(j, "SecondaryWavePhaseOffset", out.secondaryWavePhaseOffset);
    out.secondaryWaveXFrequency = ReadFloat(j, "SecondaryWaveXFrequency", out.secondaryWaveXFrequency);
    out.secondaryWaveZFrequency = ReadFloat(j, "SecondaryWaveZFrequency", out.secondaryWaveZFrequency);
    out.secondaryWaveWeight = ReadFloat(j, "SecondaryWaveWeight", out.secondaryWaveWeight);
    out.radialPulseAmplitudeScale = ReadFloat(j, "RadialPulseAmplitudeScale", out.radialPulseAmplitudeScale);
    out.legacyPulseRadialScale = ReadFloat(j, "LegacyPulseRadialScale", out.legacyPulseRadialScale);
    out.legacyPulseHeightScale = ReadFloat(j, "LegacyPulseHeightScale", out.legacyPulseHeightScale);
    out.bellSurfaceHeightOffset = ReadFloat(j, "BellSurfaceHeightOffset", out.bellSurfaceHeightOffset);
    out.panelWidthPadding = (std::max)(0.0f, ReadFloat(j, "PanelWidthPadding", out.panelWidthPadding));
    out.panelLengthPadding = (std::max)(0.0f, ReadFloat(j, "PanelLengthPadding", out.panelLengthPadding));
    out.panelThickness = (std::max)(0.05f, ReadFloat(j, "PanelThickness", out.panelThickness));
    out.rimToothRadius = (std::max)(0.1f, ReadFloat(j, "RimToothRadius", out.rimToothRadius));
    out.rimToothHeight = ReadFloat(j, "RimToothHeight", out.rimToothHeight);
    out.rimToothSize = ReadVec3(j, "RimToothSize", out.rimToothSize);
    out.domeRadii = ReadFloatArray7(j, "DomeRadii", out.domeRadii);
    out.domeHeights = ReadFloatArray7(j, "DomeHeights", out.domeHeights);
    out.domeSlices = (std::max)(4, ReadInt(j, "DomeSlices", out.domeSlices));
    out.rimToothCount = (std::max)(1, ReadInt(j, "RimToothCount", out.rimToothCount));
}

void LoadIceJellyfishAttacks(IceJellyfishAttacksSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kIceJellyfishAttacksPath, j)) { return; }

    if (j.contains("PulseBarrage") && j["PulseBarrage"].is_object()) {
        const auto& p = j["PulseBarrage"];
        auto& dst = out.pulseBarrage;
        dst.bulletDamage = (std::max)(0, ReadInt(p, "BulletDamage", dst.bulletDamage));
        dst.waveIntervalSeconds = (std::max)(0.02f, ReadFloat(p, "WaveIntervalSeconds", dst.waveIntervalSeconds));
        dst.firstWaveSpread = (std::max)(0.0f, ReadFloat(p, "FirstWaveSpread", dst.firstWaveSpread));
        dst.firstWaveSpeed = (std::max)(0.05f, ReadFloat(p, "FirstWaveSpeed", dst.firstWaveSpeed));
        dst.secondWaveSpread = (std::max)(0.0f, ReadFloat(p, "SecondWaveSpread", dst.secondWaveSpread));
        dst.secondWaveSpeed = (std::max)(0.05f, ReadFloat(p, "SecondWaveSpeed", dst.secondWaveSpeed));
        dst.finalWaveSpread = (std::max)(0.0f, ReadFloat(p, "FinalWaveSpread", dst.finalWaveSpread));
        dst.finalWaveSpeed = (std::max)(0.05f, ReadFloat(p, "FinalWaveSpeed", dst.finalWaveSpeed));
        dst.muzzleOffset = ReadVec3(p, "MuzzleOffset", dst.muzzleOffset);
        dst.bulletColor = ReadVec4(p, "BulletColor", dst.bulletColor);
        dst.centerBulletScale = ReadVec3(p, "CenterBulletScale", dst.centerBulletScale);
        dst.ringBulletScale = ReadVec3(p, "RingBulletScale", dst.ringBulletScale);
    }
    if (j.contains("IceSpear") && j["IceSpear"].is_object()) {
        const auto& s = j["IceSpear"];
        auto& dst = out.iceSpear;
        dst.spearCount = (std::max)(1, ReadInt(s, "SpearCount", dst.spearCount));
        dst.bulletBaseSpeed = (std::max)(0.05f, ReadFloat(s, "BulletBaseSpeed", dst.bulletBaseSpeed));
        dst.bulletSpeedPerVolley = ReadFloat(s, "BulletSpeedPerVolley", dst.bulletSpeedPerVolley);
        dst.bulletSpread = (std::max)(0.0f, ReadFloat(s, "BulletSpread", dst.bulletSpread));
        dst.bulletDamage = (std::max)(0, ReadInt(s, "BulletDamage", dst.bulletDamage));
        dst.centerBulletDamage = (std::max)(0, ReadInt(s, "CenterBulletDamage", dst.centerBulletDamage));
        dst.firstVolleyDelaySeconds = (std::max)(0.0f, ReadFloat(s, "FirstVolleyDelaySeconds", dst.firstVolleyDelaySeconds));
        dst.volleyIntervalSeconds = (std::max)(0.02f, ReadFloat(s, "VolleyIntervalSeconds", dst.volleyIntervalSeconds));
        dst.bulletColor = ReadVec4(s, "BulletColor", dst.bulletColor);
        dst.chargedColor = ReadVec4(s, "ChargedColor", dst.chargedColor);
        dst.bulletScale = ReadVec3(s, "BulletScale", dst.bulletScale);
        dst.centerBulletScale = ReadVec3(s, "CenterBulletScale", dst.centerBulletScale);
    }
    if (j.contains("IcePillar") && j["IcePillar"].is_object()) {
        const auto& p = j["IcePillar"];
        auto& dst = out.icePillar;
        dst.damage = (std::max)(0, ReadInt(p, "Damage", dst.damage));
        dst.aheadDistance = (std::max)(10.0f, ReadFloat(p, "AheadDistance", dst.aheadDistance));
        dst.revealSeconds = (std::max)(0.05f, ReadFloat(p, "RevealSeconds", dst.revealSeconds));
        dst.waveTimeoutSeconds = (std::max)(0.5f, ReadFloat(p, "WaveTimeoutSeconds", dst.waveTimeoutSeconds));
        dst.modelGrowthSeconds = (std::max)(0.01f, ReadFloat(p, "ModelGrowthSeconds", dst.modelGrowthSeconds));
        dst.collisionHalfWidth = (std::max)(0.5f, ReadFloat(p, "CollisionHalfWidth", dst.collisionHalfWidth));
        dst.collisionHalfDepth = (std::max)(0.5f, ReadFloat(p, "CollisionHalfDepth", dst.collisionHalfDepth));
        dst.collisionBottomOffset = ReadFloat(p, "CollisionBottomOffset", dst.collisionBottomOffset);
        dst.collisionTopOffset = (std::max)(1.0f, ReadFloat(p, "CollisionTopOffset", dst.collisionTopOffset));
        dst.floorOffsetBelowHover = ReadFloat(p, "FloorOffsetBelowHover", dst.floorOffsetBelowHover);
        dst.passedPillarDistance = (std::max)(0.0f, ReadFloat(p, "PassedPillarDistance", dst.passedPillarDistance));
        dst.laneOffsets = ReadFloatArray3(p, "LaneOffsets", dst.laneOffsets);
        dst.spikeOffsets = ReadFloatArray3(p, "SpikeOffsets", dst.spikeOffsets);
    }
}

BossSettingsConfig LoadAllBossSettings()
{
    BossSettingsConfig config {};
    LoadBossCommon(config.common);
    LoadFearWormCore(config.fearWorm);
    LoadFearWormAttacks(config.fearWorm.attacks);
    LoadIceJellyfishCore(config.iceJellyfish.core);
    LoadIceJellyfishPose(config.iceJellyfish.pose);
    LoadIceJellyfishCollision(config.iceJellyfish.collision);
    LoadIceJellyfishAttacks(config.iceJellyfish.attacks);
    return config;
}

BossSettingsConfig& MutableBossSettings()
{
    static BossSettingsConfig config = LoadAllBossSettings();
    return config;
}
}

const BossSettingsConfig& GetBossSettingsConfig()
{
    return MutableBossSettings();
}

void ReloadBossSettingsConfig()
{
    MutableBossSettings() = LoadAllBossSettings();
}
