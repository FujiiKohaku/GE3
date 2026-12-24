#include "App/Game/Config/PlayerConfigLoader.h"
#include "App/Game/Config/JsonReadHelper.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr const char* kCoreSettingsPath = "resources/SettingsJson/Player/Core/Core.json";
constexpr const char* kMovementSettingsPath = "resources/SettingsJson/Player/Movement/Movement.json";
constexpr const char* kAimSettingsPath = "resources/SettingsJson/Player/Aim/Aim.json";
constexpr const char* kWeaponsSettingsPath = "resources/SettingsJson/Player/Weapons/Weapons.json";
constexpr const char* kShieldSettingsPath = "resources/SettingsJson/Player/Shield/Shield.json";
constexpr const char* kWingPodSettingsPath = "resources/SettingsJson/Player/WingPods/WingPods.json";
constexpr const char* kVisualSettingsPath = "resources/SettingsJson/Player/Visual/Visual.json";
constexpr const char* kHudSettingsPath = "resources/SettingsJson/Player/Hud/Hud.json";

constexpr float kDegreesToRadians = MathUtility::kDegreesToRadians;

bool LoadJsonObject(const char* path, nlohmann::json& outRoot) { return JsonReadHelper::LoadJsonObject(path, outRoot, "PlayerSettingsConfig"); }
float ReadFloat(const nlohmann::json& j, const char* key, float fallback) { return JsonReadHelper::GetFloat(j, key, fallback); }
double ReadDouble(const nlohmann::json& j, const char* key, double fallback) { return JsonReadHelper::GetDouble(j, key, fallback); }
int ReadInt(const nlohmann::json& j, const char* key, int fallback) { return JsonReadHelper::GetInt(j, key, fallback); }
Vector2 ReadVector2(const nlohmann::json& j, const char* key, const Vector2& fallback) { return JsonReadHelper::GetVector2(j, key, fallback); }
Vector3 ReadVector3(const nlohmann::json& j, const char* key, const Vector3& fallback) { return JsonReadHelper::GetVector3(j, key, fallback); }
Vector4 ReadVector4(const nlohmann::json& j, const char* key, const Vector4& fallback) { return JsonReadHelper::GetVector4(j, key, fallback); }
void ReadNonEmptyString(const nlohmann::json& j, const char* key, std::string& out)
{
    std::string value;
    JsonReadHelper::ReadString(j, key, value);
    if (!value.empty()) { out = std::move(value); }
}

void ReadStringArray(const nlohmann::json& j, const char* key, std::vector<std::string>& out)
{
    if (!j.is_object() || !j.contains(key) || !j[key].is_array()) { return; }
    std::vector<std::string> parsed;
    for (const auto& item : j[key]) {
        if (item.is_string() && !item.get<std::string>().empty()) {
            parsed.push_back(item.get<std::string>());
        }
    }
    if (!parsed.empty()) {
        out = std::move(parsed);
    }
}

void LoadCoreSettings(PlayerCoreSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kCoreSettingsPath, j)) { return; }
    out.maxHp = (std::max)(1, ReadInt(j, "MaxHp", out.maxHp));
    out.invincibleDurationSeconds = (std::max)(0.0f, ReadFloat(j, "InvincibleDurationSeconds", out.invincibleDurationSeconds));
    out.invincibilityBlinkStepsPerSecond = (std::max)(0.1f, ReadFloat(j, "InvincibilityBlinkStepsPerSecond", out.invincibilityBlinkStepsPerSecond));
    out.initialPosition = ReadVector3(j, "InitialPosition", out.initialPosition);
    out.initialScale = ReadVector3(j, "InitialScale", out.initialScale);
    out.initialRotation = ReadVector3(j, "InitialRotation", out.initialRotation);
    out.exhaustLocalPosition = ReadVector3(j, "ExhaustLocalPosition", out.exhaustLocalPosition);
    ReadNonEmptyString(j, "DamageSoundName", out.damageSoundName);
    ReadNonEmptyString(j, "HealSoundName", out.healSoundName);
    ReadNonEmptyString(j, "JetEffectName", out.jetEffectName);
    ReadNonEmptyString(j, "JetSparkEffectName", out.jetSparkEffectName);
    ReadStringArray(j, "DeathExplosionEffects", out.deathExplosionEffects);
    out.jetSpeed = ReadFloat(j, "JetSpeed", out.jetSpeed);
    out.jetSparkSpeed = ReadFloat(j, "JetSparkSpeed", out.jetSparkSpeed);
    out.aimRailResponse = ReadFloat(j, "AimRailResponse", out.aimRailResponse);
    out.maxVisualBankRadians = ReadFloat(j, "MaxVisualBankRadians", out.maxVisualBankRadians);
    out.forwardLeanRadians = ReadFloat(j, "ForwardLeanDegrees", out.forwardLeanRadians / kDegreesToRadians) * kDegreesToRadians;
    out.verticalVisualPitchRatio = ReadFloat(j, "VerticalVisualPitchRatio", out.verticalVisualPitchRatio);
    out.maxVerticalVisualPitchRadians = ReadFloat(j, "MaxVerticalVisualPitchDegrees", out.maxVerticalVisualPitchRadians / kDegreesToRadians) * kDegreesToRadians;
    out.flightVisualScale = (std::max)(0.01f, ReadFloat(j, "FlightVisualScale", out.flightVisualScale));
    out.cruiseHipHeight = ReadFloat(j, "CruiseHipHeight", out.cruiseHipHeight);
    out.levelingBlend = std::clamp(ReadFloat(j, "LevelingBlend", out.levelingBlend), 0.0f, 1.0f);
    out.closingSweepRatio = std::clamp(ReadFloat(j, "ClosingSweepRatio", out.closingSweepRatio), 0.0f, 1.0f);
    out.overheatFlashDurationSeconds = (std::max)(0.01f, ReadFloat(j, "OverheatFlashDurationSeconds", out.overheatFlashDurationSeconds));
    out.deathFallDurationSeconds = (std::max)(0.05f, ReadFloat(j, "DeathFallDurationSeconds", out.deathFallDurationSeconds));
    out.deathForwardSpeedRetention = ReadFloat(j, "DeathForwardSpeedRetention", out.deathForwardSpeedRetention);
    out.deathMinimumForwardSpeedPerSecond = ReadFloat(j, "DeathMinimumForwardSpeedPerSecond", out.deathMinimumForwardSpeedPerSecond);
    out.deathInitialFallSpeedPerSecond = ReadFloat(j, "DeathInitialFallSpeedPerSecond", out.deathInitialFallSpeedPerSecond);
    out.deathFallAccelerationPerSecondSquared = ReadFloat(j, "DeathFallAccelerationPerSecondSquared", out.deathFallAccelerationPerSecondSquared);
    out.deathFinalForwardSpeedRatio = ReadFloat(j, "DeathFinalForwardSpeedRatio", out.deathFinalForwardSpeedRatio);
    out.deathPitchBlendSeconds = (std::max)(0.01f, ReadFloat(j, "DeathPitchBlendSeconds", out.deathPitchBlendSeconds));
    out.deathDivePitchRadians = ReadFloat(j, "DeathDivePitchDegrees", out.deathDivePitchRadians / kDegreesToRadians) * kDegreesToRadians;
}

void LoadMovementSettings(PlayerMovementSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kMovementSettingsPath, j)) { return; }
    out.cruiseSpeed = ReadFloat(j, "CruiseSpeed", out.cruiseSpeed);
    out.railSteeringSpeed = ReadFloat(j, "RailSteeringSpeed", out.railSteeringSpeed);
    out.yawSpeedRadiansPerSecond = ReadFloat(j, "YawSpeedRadiansPerSecond", out.yawSpeedRadiansPerSecond);
    out.pitchSpeed = ReadFloat(j, "PitchSpeed", out.pitchSpeed);
    out.maxPitch = ReadFloat(j, "MaxPitch", out.maxPitch);
    out.deadZone = std::clamp(ReadFloat(j, "DeadZone", out.deadZone), 0.0f, 0.99f);
    out.returnStartInset = ReadFloat(j, "ReturnStartInset", out.returnStartInset);
    out.returnEndInset = ReadFloat(j, "ReturnEndInset", out.returnEndInset);
    out.returnYawRadiansPerSecond = ReadFloat(j, "ReturnYawRadiansPerSecond", out.returnYawRadiansPerSecond);
    out.heightCorrectionBand = (std::max)(0.01f, ReadFloat(j, "HeightCorrectionBand", out.heightCorrectionBand));
    out.heightCorrectionPitchRadians = ReadFloat(j, "HeightCorrectionPitchRadians", out.heightCorrectionPitchRadians);
    out.heightCorrectionResponsePerSecond = ReadFloat(j, "HeightCorrectionResponsePerSecond", out.heightCorrectionResponsePerSecond);
    out.minMouseSensitivity = ReadFloat(j, "MinMouseSensitivity", out.minMouseSensitivity);
    out.maxMouseSensitivity = (std::max)(out.minMouseSensitivity, ReadFloat(j, "MaxMouseSensitivity", out.maxMouseSensitivity));
    out.defaultMouseSensitivity = std::clamp(
        ReadFloat(j, "DefaultMouseSensitivity", out.defaultMouseSensitivity),
        out.minMouseSensitivity, out.maxMouseSensitivity);
    out.mouseFlightResponsePerSecond = ReadFloat(j, "MouseFlightResponsePerSecond", out.mouseFlightResponsePerSecond);
    out.railMoveLimitX = (std::max)(0.0f, ReadFloat(j, "RailMoveLimitX", out.railMoveLimitX));
    out.railMoveLimitY = (std::max)(0.0f, ReadFloat(j, "RailMoveLimitY", out.railMoveLimitY));
    out.clampMarginX = (std::max)(0.0f, ReadFloat(j, "ClampMarginX", out.clampMarginX));
    out.clampMarginY = (std::max)(0.0f, ReadFloat(j, "ClampMarginY", out.clampMarginY));
    out.boundsHalfWidth = (std::max)(0.0f, ReadFloat(j, "BoundsHalfWidth", out.boundsHalfWidth));
    out.boundsHalfHeight = (std::max)(0.0f, ReadFloat(j, "BoundsHalfHeight", out.boundsHalfHeight));
    out.autopilotCenterRatePerSecond = (std::max)(0.01f, ReadFloat(j, "AutopilotCenterRatePerSecond", out.autopilotCenterRatePerSecond));
}

void LoadAimSettings(PlayerAimSettings& out)
{
    nlohmann::json j;
    if (LoadJsonObject(kAimSettingsPath, j)) {
        out.reticleSizeUi = ReadVector2(j, "ReticleSizeUi", out.reticleSizeUi);
        out.directAimYawRadians = ReadFloat(j, "DirectAimYawRadians", out.directAimYawRadians);
        out.directAimPitchRadians = ReadFloat(j, "DirectAimPitchRadians", out.directAimPitchRadians);
        out.aimConvergenceDistance = (std::max)(1.0f, ReadFloat(j, "AimConvergenceDistance", out.aimConvergenceDistance));
        JsonReadHelper::ReadBool(j, "ConeRayEnabled", out.isConeRayEnabled);
        out.coneRayHalfAngleDegrees = std::clamp(ReadFloat(j, "ConeRayHalfAngleDegrees", out.coneRayHalfAngleDegrees), 0.0f, 30.0f);
        out.coneRayBlendWidthDegrees = std::clamp(ReadFloat(j, "ConeRayBlendWidthDegrees",
            out.coneRayBlendWidthDegrees), 0.0f, out.coneRayHalfAngleDegrees);
        out.coneRayMaxDistance = std::clamp(ReadFloat(j, "ConeRayMaxDistance", out.coneRayMaxDistance), 0.0f, 2000.0f);
        out.coneRayLeadRatio = std::clamp(ReadFloat(j, "ConeRayLeadRatio", out.coneRayLeadRatio), 0.0f, 1.0f);
        out.defaultGamepadAimSensitivity = ReadFloat(j, "DefaultGamepadAimSensitivity", out.defaultGamepadAimSensitivity);
        out.minGamepadAimSensitivity = ReadFloat(j, "MinGamepadAimSensitivity", out.minGamepadAimSensitivity);
        out.maxGamepadAimSensitivity = (std::max)(out.minGamepadAimSensitivity, ReadFloat(j, "MaxGamepadAimSensitivity", out.maxGamepadAimSensitivity));
        out.minStickResponse = ReadFloat(j, "MinStickResponse", out.minStickResponse);
        out.directAimFollowSpeedPerSecond = ReadFloat(j, "DirectAimFollowSpeedPerSecond", out.directAimFollowSpeedPerSecond);
        out.directAimReturnHalfLifeSeconds = (std::max)(0.001f, ReadFloat(j, "DirectAimReturnHalfLifeSeconds", out.directAimReturnHalfLifeSeconds));
        out.nearAimDistance = (std::max)(0.1f, ReadFloat(j, "NearAimDistance", out.nearAimDistance));
        out.nearAimMaxDistanceRatio = std::clamp(ReadFloat(j, "NearAimMaxDistanceRatio", out.nearAimMaxDistanceRatio), 0.0f, 1.0f);
    }
    out.halfReticleSizeUi = { out.reticleSizeUi.x * 0.5f, out.reticleSizeUi.y * 0.5f };
    out.directAimReturnSpeedPerSecond = std::numbers::ln2_v<float> / out.directAimReturnHalfLifeSeconds;
}

void LoadWeaponsSettings(PlayerWeaponsSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kWeaponsSettingsPath, j)) { return; }
    ReadNonEmptyString(j, "BulletModelPath", out.bulletModelPath);
    if (j.contains("Assault") && j["Assault"].is_object()) {
        const auto& a = j["Assault"];
        auto& dst = out.assault;
        dst.fireIntervalSeconds = (std::max)(0.001f, ReadFloat(a, "FireIntervalSeconds", dst.fireIntervalSeconds));
        dst.bulletSpeed = ReadFloat(a, "BulletSpeed", dst.bulletSpeed);
        dst.baseDamage = (std::max)(0, ReadInt(a, "BaseDamage", dst.baseDamage));
        dst.hitDamageMultiplier = (std::max)(0.0f, ReadFloat(a, "HitDamageMultiplier", dst.hitDamageMultiplier));
        dst.shotHeat = (std::max)(0.0f, ReadFloat(a, "ShotHeat", dst.shotHeat));
        dst.coolingPerSecond = (std::max)(0.0f, ReadFloat(a, "CoolingPerSecond", dst.coolingPerSecond));
        dst.graceDurationSeconds = (std::max)(0.0f, ReadFloat(a, "GraceDurationSeconds", dst.graceDurationSeconds));
        dst.overheatDamageMultiplier = (std::max)(0.0f, ReadFloat(a, "OverheatDamageMultiplier", dst.overheatDamageMultiplier));
        dst.maxForwardDistance = (std::max)(1.0f, ReadFloat(a, "MaxForwardDistance", dst.maxForwardDistance));
        dst.bulletSpawnOffsetY = ReadFloat(a, "BulletSpawnOffsetY", dst.bulletSpawnOffsetY);
        dst.bulletSpawnOffsetZ = ReadFloat(a, "BulletSpawnOffsetZ", dst.bulletSpawnOffsetZ);
        dst.muzzleLateralOffset = ReadFloat(a, "MuzzleLateralOffset", dst.muzzleLateralOffset);
        dst.coldBulletColor = ReadVector4(a, "ColdBulletColor", dst.coldBulletColor);
        dst.hotBulletColor = ReadVector4(a, "HotBulletColor", dst.hotBulletColor);
        dst.tracerColor = ReadVector4(a, "TracerColor", dst.tracerColor);
        dst.tracerScale = ReadVector3(a, "TracerScale", dst.tracerScale);
        dst.vibrationLeftBase = std::clamp(ReadFloat(a, "VibrationLeftBase", dst.vibrationLeftBase), 0.0f, 1.0f);
        dst.vibrationLeftHeatScale = std::clamp(ReadFloat(a, "VibrationLeftHeatScale", dst.vibrationLeftHeatScale), 0.0f, 1.0f);
        dst.vibrationRightBase = std::clamp(ReadFloat(a, "VibrationRightBase", dst.vibrationRightBase), 0.0f, 1.0f);
        dst.vibrationRightHeatScale = std::clamp(ReadFloat(a, "VibrationRightHeatScale", dst.vibrationRightHeatScale), 0.0f, 1.0f);
        ReadNonEmptyString(a, "ShotSoundName", dst.shotSoundName);
    }
    if (j.contains("Homing") && j["Homing"].is_object()) {
        const auto& h = j["Homing"];
        auto& dst = out.homing;
        dst.maxLockCount = static_cast<size_t>((std::max)(1, ReadInt(h, "MaxLockCount", static_cast<int>(dst.maxLockCount))));
        dst.fireIntervalSeconds = (std::max)(0.01f, ReadFloat(h, "FireIntervalSeconds", dst.fireIntervalSeconds));
        dst.lockRadiusPixels = (std::max)(1.0f, ReadFloat(h, "LockRadiusPixels", dst.lockRadiusPixels));
        dst.damage = (std::max)(0, ReadInt(h, "Damage", dst.damage));
        dst.speed = (std::max)(0.1f, ReadFloat(h, "Speed", dst.speed));
        dst.scale = (std::max)(0.01f, ReadFloat(h, "Scale", dst.scale));
        dst.homingStrength = ReadFloat(h, "HomingStrength", dst.homingStrength);
        dst.closeHomingDistance = (std::max)(0.0f, ReadFloat(h, "CloseHomingDistance", dst.closeHomingDistance));
        dst.closeHomingStrength = ReadFloat(h, "CloseHomingStrength", dst.closeHomingStrength);
        dst.targetSnapDistance = (std::max)(0.0f, ReadFloat(h, "TargetSnapDistance", dst.targetSnapDistance));
        dst.maxTargetPassCount = (std::max)(1, ReadInt(h, "MaxTargetPassCount", dst.maxTargetPassCount));
        dst.trailOffset = ReadFloat(h, "TrailOffset", dst.trailOffset);
        dst.tracerColor = ReadVector4(h, "TracerColor", dst.tracerColor);
        ReadNonEmptyString(h, "ShotSoundName", dst.shotSoundName);
    }
}

void LoadShieldSettings(PlayerShieldSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kShieldSettingsPath, j)) { return; }
    out.maxHits = (std::max)(1, ReadInt(j, "MaxHits", out.maxHits));
    out.radius = (std::max)(0.1f, ReadFloat(j, "Radius", out.radius));
    out.contactHitIntervalSeconds = (std::max)(0.01f, ReadFloat(j, "ContactHitIntervalSeconds", out.contactHitIntervalSeconds));
    out.normalRecoveryDelaySeconds = (std::max)(0.0, ReadDouble(j, "NormalRecoveryDelaySeconds", out.normalRecoveryDelaySeconds));
    out.brokenRecoveryDelaySeconds = (std::max)(0.0, ReadDouble(j, "BrokenRecoveryDelaySeconds", out.brokenRecoveryDelaySeconds));
    out.recoverySecondsPerHit = (std::max)(0.01, ReadDouble(j, "RecoverySecondsPerHit", out.recoverySecondsPerHit));
    out.lowDurabilityHits = (std::max)(0, ReadInt(j, "LowDurabilityHits", out.lowDurabilityHits));
    out.lowDurabilityBrightness = ReadFloat(j, "LowDurabilityBrightness", out.lowDurabilityBrightness);
    out.lowDurabilityPulseAmplitude = ReadFloat(j, "LowDurabilityPulseAmplitude", out.lowDurabilityPulseAmplitude);
    out.lowDurabilityPulseRadiansPerSecond = ReadFloat(j, "LowDurabilityPulseRadiansPerSecond", out.lowDurabilityPulseRadiansPerSecond);
    out.activationBrightnessBoost = ReadFloat(j, "ActivationBrightnessBoost", out.activationBrightnessBoost);
    out.activationFlashSeconds = (std::max)(0.001f, ReadFloat(j, "ActivationFlashSeconds", out.activationFlashSeconds));
    out.fadeDurationSeconds = (std::max)(0.001f, ReadFloat(j, "FadeDurationSeconds", out.fadeDurationSeconds));
    out.breakDurationSeconds = (std::max)(0.01f, ReadFloat(j, "BreakDurationSeconds", out.breakDurationSeconds));
    out.breakFlashSeconds = (std::max)(0.001f, ReadFloat(j, "BreakFlashSeconds", out.breakFlashSeconds));
    out.shardFadeStartSeconds = (std::max)(0.0f, ReadFloat(j, "ShardFadeStartSeconds", out.shardFadeStartSeconds));
    out.impactDurationSeconds = (std::max)(0.001f, ReadFloat(j, "ImpactDurationSeconds", out.impactDurationSeconds));
    out.minShardSpeed = ReadFloat(j, "MinShardSpeed", out.minShardSpeed);
    out.maxShardSpeed = (std::max)(out.minShardSpeed, ReadFloat(j, "MaxShardSpeed", out.maxShardSpeed));
    out.maxShardSpin = ReadFloat(j, "MaxShardSpin", out.maxShardSpin);
    out.minShardLifetimeSeconds = (std::max)(0.01f, ReadFloat(j, "MinShardLifetimeSeconds", out.minShardLifetimeSeconds));
    out.patternColor = ReadVector3(j, "PatternColor", out.patternColor);
    out.shardColor = ReadVector3(j, "ShardColor", out.shardColor);
    out.heavyDeflectImpactDurationMultiplier = (std::max)(0.01f, ReadFloat(j, "HeavyDeflectImpactDurationMultiplier", out.heavyDeflectImpactDurationMultiplier));
    out.heavyDeflectSecondaryImpactOffset = ReadVector3(j, "HeavyDeflectSecondaryImpactOffset", out.heavyDeflectSecondaryImpactOffset);
    ReadNonEmptyString(j, "ShellModelPath", out.shellModelPath);
    ReadNonEmptyString(j, "ShellMaterialPath", out.shellMaterialPath);
    ReadNonEmptyString(j, "ShellVertexShaderPath", out.shellVertexShaderPath);
    ReadNonEmptyString(j, "ShardModelPath", out.shardModelPath);
    ReadNonEmptyString(j, "ShardPixelShaderPath", out.shardPixelShaderPath);
    ReadNonEmptyString(j, "DeflectSoundName", out.deflectSoundName);
}

void LoadWingPodSettings(PlayerWingPodSettings& out)
{
    nlohmann::json settings;
    if (!LoadJsonObject(kWingPodSettingsPath, settings)) { return; }
    ReadNonEmptyString(settings, "ModelPath", out.modelPath);
    out.muzzleOffset = ReadVector3(settings, "MuzzleOffset", out.muzzleOffset);
    out.scale = (std::max)(0.01f, ReadFloat(settings, "Scale", out.scale));
    out.pitchRadians = ReadFloat(settings, "PitchDegrees", out.pitchRadians / kDegreesToRadians) * kDegreesToRadians;
    out.rollRadians = ReadFloat(settings, "RollDegrees", out.rollRadians / kDegreesToRadians) * kDegreesToRadians;
    out.hoverRateRadiansPerSecond = ReadFloat(settings, "HoverRateRadiansPerSecond", out.hoverRateRadiansPerSecond);
    out.phaseDifferenceRadians = ReadFloat(settings, "PhaseDifferenceDegrees", out.phaseDifferenceRadians / kDegreesToRadians) * kDegreesToRadians;
    out.hoverRollRadians = ReadFloat(settings, "HoverRollDegrees", out.hoverRollRadians / kDegreesToRadians) * kDegreesToRadians;
    out.hoverPitchRadians = ReadFloat(settings, "HoverPitchDegrees", out.hoverPitchRadians / kDegreesToRadians) * kDegreesToRadians;
    out.recoilRadians = ReadFloat(settings, "RecoilDegrees", out.recoilRadians / kDegreesToRadians) * kDegreesToRadians;
    out.recoilDecayPerSecond = (std::max)(0.01f, ReadFloat(settings, "RecoilDecayPerSecond", out.recoilDecayPerSecond));
    const float aimLimitDegrees = ReadFloat(settings, "AimLimitDegrees", std::acos(out.minAimDot) / kDegreesToRadians);
    out.minAimDot = std::cos(std::clamp(aimLimitDegrees, 0.0f, 89.0f) * kDegreesToRadians);
}

void LoadVisualSettings(PlayerVisualSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kVisualSettingsPath, j)) { return; }
    ReadNonEmptyString(j, "BodyMaterialPath", out.bodyMaterialPath);
    ReadNonEmptyString(j, "BodyNormalMapPath", out.bodyNormalMapPath);
    out.normalMapStrength = std::clamp(ReadFloat(j, "NormalMapStrength", out.normalMapStrength), 0.0f, 2.0f);
    out.bodyRoughness = std::clamp(ReadFloat(j, "BodyRoughness", out.bodyRoughness), 0.0f, 1.0f);
    out.bodyMetallic = std::clamp(ReadFloat(j, "BodyMetallic", out.bodyMetallic), 0.0f, 1.0f);
    out.bodySpecularStrength = std::clamp(ReadFloat(j, "BodySpecularStrength", out.bodySpecularStrength), 0.0f, 2.0f);
    out.flightModelAlphaCutoff = std::clamp(ReadFloat(j, "FlightModelAlphaCutoff", out.flightModelAlphaCutoff), 0.0f, 1.0f);
    out.recoveryFlashDurationSeconds = (std::max)(0.01f, ReadFloat(j, "RecoveryFlashDurationSeconds", out.recoveryFlashDurationSeconds));
    out.heatWarningStartRatio = std::clamp(ReadFloat(j, "HeatWarningStartRatio", out.heatWarningStartRatio), 0.0f, 0.99f);
    out.heatEdgeRiseRate = (std::max)(0.01f, ReadFloat(j, "HeatEdgeRiseRate", out.heatEdgeRiseRate));
    out.heatEdgeFadeRate = (std::max)(0.01f, ReadFloat(j, "HeatEdgeFadeRate", out.heatEdgeFadeRate));
    out.directMovementResponse = ReadFloat(j, "DirectMovementResponse", out.directMovementResponse);
    out.visualBankResponse = (std::max)(0.01f, ReadFloat(j, "VisualBankResponse", out.visualBankResponse));
    out.wingFinResponse = (std::max)(0.01f, ReadFloat(j, "WingFinResponse", out.wingFinResponse));
    out.limbResponse = (std::max)(0.01f, ReadFloat(j, "LimbResponse", out.limbResponse));
    out.maxAimYaw = (std::max)(0.0f, ReadFloat(j, "MaxAimYaw", out.maxAimYaw));
    out.maxAimPitch = (std::max)(0.0f, ReadFloat(j, "MaxAimPitch", out.maxAimPitch));
    out.wingFlapMaxDegrees = (std::max)(0.0f, ReadFloat(j, "WingFlapMaxDegrees", out.wingFlapMaxDegrees));
    out.wingTipMaxDegrees = (std::max)(0.0f, ReadFloat(j, "WingTipMaxDegrees", out.wingTipMaxDegrees));
    out.wingFinSteeringScaleWithWingbeat = std::clamp(ReadFloat(j, "WingFinSteeringScaleWithWingbeat", out.wingFinSteeringScaleWithWingbeat), 0.0f, 1.0f);
    out.wingbeatClipWeight = std::clamp(ReadFloat(j, "WingbeatClipWeight", out.wingbeatClipWeight), 0.0f, 1.0f);
    out.cruisePoseClipMaxWeight = std::clamp(ReadFloat(j, "CruisePoseClipMaxWeight", out.cruisePoseClipMaxWeight), 0.0f, 1.0f);
    out.cruiseClipEngageResponse = (std::max)(0.01f, ReadFloat(j, "CruiseClipEngageResponse", out.cruiseClipEngageResponse));
    out.cruiseClipReturnResponse = (std::max)(0.01f, ReadFloat(j, "CruiseClipReturnResponse", out.cruiseClipReturnResponse));
    out.hitReactFadeInSeconds = (std::max)(0.001f, ReadFloat(j, "HitReactFadeInSeconds", out.hitReactFadeInSeconds));
    out.hitReactFadeOutSeconds = (std::max)(0.001f, ReadFloat(j, "HitReactFadeOutSeconds", out.hitReactFadeOutSeconds));
    out.deathFallFadeInProgress = std::clamp(ReadFloat(j, "DeathFallFadeInProgress", out.deathFallFadeInProgress), 0.001f, 1.0f);
    out.overheatEdgeMinIntensity = std::clamp(ReadFloat(j, "OverheatEdgeMinIntensity", out.overheatEdgeMinIntensity), 0.0f, 1.0f);
    out.cruiseClipInputThreshold = std::clamp(ReadFloat(j, "CruiseClipInputThreshold", out.cruiseClipInputThreshold), 0.0f, 1.0f);
    out.settingsPoseBlendEndProgress = std::clamp(ReadFloat(j, "SettingsPoseBlendEndProgress", out.settingsPoseBlendEndProgress), 0.001f, 1.0f);
    out.settingsTransformBlendEndProgress = std::clamp(ReadFloat(j, "SettingsTransformBlendEndProgress", out.settingsTransformBlendEndProgress), 0.001f, 1.0f);
    out.victoryCameraSmoothRadiusFrames = (std::max)(0, ReadInt(j, "VictoryCameraSmoothRadiusFrames", out.victoryCameraSmoothRadiusFrames));
    out.victoryCameraSmoothSigmaFrames = (std::max)(0.01f, ReadFloat(j, "VictoryCameraSmoothSigmaFrames", out.victoryCameraSmoothSigmaFrames));
    ReadNonEmptyString(j, "SettingsOpenAnimationPath", out.settingsOpenAnimationPath);
    ReadNonEmptyString(j, "WhiteWingActionsPath", out.whiteWingActionsPath);
    if (j.contains("LimbResponses") && j["LimbResponses"].is_array()) {
        std::vector<PlayerLimbResponseSettings> parsed;
        for (const auto& item : j["LimbResponses"]) {
            if (!item.is_object()) { continue; }
            PlayerLimbResponseSettings entry {};
            JsonReadHelper::ReadString(item, "Joint", entry.joint);
            if (entry.joint.empty()) { continue; }
            entry.axis = ReadVector3(item, "Axis", entry.axis);
            entry.lateralDegrees = ReadFloat(item, "LateralDegrees", entry.lateralDegrees);
            entry.verticalDegrees = ReadFloat(item, "VerticalDegrees", entry.verticalDegrees);
            parsed.push_back(std::move(entry));
        }
        if (!parsed.empty()) {
            out.limbResponses = std::move(parsed);
        }
    }
}

void LoadHudSettings(PlayerHudSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kHudSettingsPath, j)) { return; }
    if (j.contains("Sizes") && j["Sizes"].is_object()) {
        const auto& s = j["Sizes"];
        out.playerGaugeSizeUi = ReadVector2(s, "PlayerGaugeSize", out.playerGaugeSizeUi);
        out.playerShieldGaugeCanvasSizeUi = ReadVector2(s, "PlayerShieldGaugeCanvasSize", out.playerShieldGaugeCanvasSizeUi);
        out.nearReticleSizeUi = ReadVector2(s, "NearReticleSize", out.nearReticleSizeUi);
        out.overheatGaugeSizeUi = ReadVector2(s, "OverheatGaugeSize", out.overheatGaugeSizeUi);
        out.lockMarkerSizeUi = ReadVector2(s, "LockMarkerSize", out.lockMarkerSizeUi);
    }
    if (j.contains("WeaponPanel") && j["WeaponPanel"].is_object()) {
        const auto& wp = j["WeaponPanel"];
        out.weaponHudFramePositionUi = ReadVector2(wp, "FramePosition", out.weaponHudFramePositionUi);
        out.weaponHudBackgroundSizeUi = ReadVector2(wp, "BackgroundSize", out.weaponHudBackgroundSizeUi);
        out.weaponLabelFontSize = (std::max)(1.0f, ReadFloat(wp, "LabelFontSize", out.weaponLabelFontSize));
        out.weaponLabelLetterSpacing = ReadFloat(wp, "LabelLetterSpacing", out.weaponLabelLetterSpacing);
        out.weaponNameFontSize = (std::max)(1.0f, ReadFloat(wp, "NameFontSize", out.weaponNameFontSize));
        out.weaponNameMinFontSize = (std::max)(1.0f, ReadFloat(wp, "NameMinFontSize", out.weaponNameMinFontSize));
        out.weaponNameSingleLineMaxWidth = (std::max)(1.0f, ReadFloat(wp, "NameSingleLineMaxWidth", out.weaponNameSingleLineMaxWidth));
        out.weaponNameOutlineWidth = (std::max)(0.0f, ReadFloat(wp, "NameOutlineWidth", out.weaponNameOutlineWidth));
        out.weaponNameColor = ReadVector4(wp, "NameColor", out.weaponNameColor);
        out.persistentWeaponIconSizeUi = ReadVector2(wp, "IconSize", out.persistentWeaponIconSizeUi);
        out.persistentWeaponIconInsetUi = ReadVector2(wp, "IconInset", out.persistentWeaponIconInsetUi);
        out.weaponHudLabelTextOffset = ReadVector2(wp, "LabelTextOffset", out.weaponHudLabelTextOffset);
        out.weaponHudNameTextOffset = ReadVector2(wp, "NameTextOffset", out.weaponHudNameTextOffset);
        out.weaponLabelDarkColor = ReadVector4(wp, "LabelDarkColor", out.weaponLabelDarkColor);
    }
    if (j.contains("WeaponSwitch") && j["WeaponSwitch"].is_object()) {
        const auto& ws = j["WeaponSwitch"];
        out.weaponSwitchIconSizeUi = (std::max)(1.0f, ReadFloat(ws, "IconSize", out.weaponSwitchIconSizeUi));
        out.weaponSwitchIconHeightAbovePlayer = ReadFloat(ws, "HeightAbovePlayer", out.weaponSwitchIconHeightAbovePlayer);
        out.weaponSwitchHorizontalMargin = ReadFloat(ws, "HorizontalMargin", out.weaponSwitchHorizontalMargin);
        out.weaponSwitchTopMargin = ReadFloat(ws, "TopMargin", out.weaponSwitchTopMargin);
        out.weaponSwitchBottomMargin = ReadFloat(ws, "BottomMargin", out.weaponSwitchBottomMargin);
        out.weaponSwitchAimClearanceX = ReadFloat(ws, "AimClearanceX", out.weaponSwitchAimClearanceX);
        out.weaponSwitchAimClearanceY = ReadFloat(ws, "AimClearanceY", out.weaponSwitchAimClearanceY);
        out.weaponSwitchAimOffset = ReadFloat(ws, "AimOffset", out.weaponSwitchAimOffset);
        out.weaponSwitchPopScale = ReadFloat(ws, "PopScale", out.weaponSwitchPopScale);
        out.weaponSwitchDisplaySeconds = (std::max)(0.01f, ReadFloat(ws, "DisplaySeconds", out.weaponSwitchDisplaySeconds));
        out.weaponSwitchFadeDurationSeconds = (std::max)(0.001f, ReadFloat(ws, "FadeDurationSeconds", out.weaponSwitchFadeDurationSeconds));
        out.weaponSwitchPopDurationSeconds = (std::max)(0.001f, ReadFloat(ws, "PopDurationSeconds", out.weaponSwitchPopDurationSeconds));
        out.weaponSwitchReticlePulseSeconds = (std::max)(0.01f, ReadFloat(ws, "ReticlePulseSeconds", out.weaponSwitchReticlePulseSeconds));
        out.weaponSwitchCrosshairTurnSeconds = (std::max)(0.01f, ReadFloat(ws, "CrosshairTurnSeconds", out.weaponSwitchCrosshairTurnSeconds));
        out.weaponSwitchNameOffsetY = ReadFloat(ws, "NameOffsetY", out.weaponSwitchNameOffsetY);
        out.weaponSwitchNameFontSize = (std::max)(1.0f, ReadFloat(ws, "NameFontSize", out.weaponSwitchNameFontSize));
        out.weaponSwitchNameOutlineWidth = (std::max)(0.0f, ReadFloat(ws, "NameOutlineWidth", out.weaponSwitchNameOutlineWidth));
        out.weaponSwitchNameColor = ReadVector3(ws, "NameColor", out.weaponSwitchNameColor);
        out.weaponSwitchShadowOpacity = std::clamp(ReadFloat(ws, "ShadowOpacity", out.weaponSwitchShadowOpacity), 0.0f, 1.0f);
    }
    if (j.contains("ShieldGauge") && j["ShieldGauge"].is_object()) {
        const auto& sg = j["ShieldGauge"];
        out.normalShieldFlashDurationSeconds = (std::max)(0.001f, ReadFloat(sg, "NormalFlashDurationSeconds", out.normalShieldFlashDurationSeconds));
        out.qteShieldFlashDurationSeconds = (std::max)(0.001f, ReadFloat(sg, "QteFlashDurationSeconds", out.qteShieldFlashDurationSeconds));
        out.qteShieldDamageHoldDurationSeconds = (std::max)(0.0f, ReadFloat(sg, "QteDamageHoldDurationSeconds", out.qteShieldDamageHoldDurationSeconds));
        out.qteShieldDamageTrailDropSpeed = (std::max)(0.01f, ReadFloat(sg, "QteDamageTrailDropSpeed", out.qteShieldDamageTrailDropSpeed));
        out.qteHitPopScaleGain = (std::max)(0.0f, ReadFloat(sg, "QteHitPopScaleGain", out.qteHitPopScaleGain));
        out.qteHitPopExponent = (std::max)(0.01f, ReadFloat(sg, "QteHitPopExponent", out.qteHitPopExponent));
        out.qteHighlightPopScaleGain = (std::max)(0.0f, ReadFloat(sg, "QteHighlightPopScaleGain", out.qteHighlightPopScaleGain));
        out.qteShakeStartRatio = std::clamp(ReadFloat(sg, "QteShakeStartRatio", out.qteShakeStartRatio), 0.0f, 0.99f);
        out.qteShakeRangeRatio = (std::max)(0.01f, ReadFloat(sg, "QteShakeRangeRatio", out.qteShakeRangeRatio));
        out.qteShakeFrequencyX = (std::max)(0.0f, ReadFloat(sg, "QteShakeFrequencyX", out.qteShakeFrequencyX));
        out.qteShakeAmplitudeX = (std::max)(0.0f, ReadFloat(sg, "QteShakeAmplitudeX", out.qteShakeAmplitudeX));
        out.qteShakeFrequencyY = (std::max)(0.0f, ReadFloat(sg, "QteShakeFrequencyY", out.qteShakeFrequencyY));
        out.qteShakeAmplitudeY = (std::max)(0.0f, ReadFloat(sg, "QteShakeAmplitudeY", out.qteShakeAmplitudeY));
        out.shieldHighlightLerpFactor = std::clamp(ReadFloat(sg, "HighlightLerpFactor", out.shieldHighlightLerpFactor), 0.0f, 1.0f);
        out.activeShieldPipColor = ReadVector4(sg, "ActivePipColor", out.activeShieldPipColor);
        out.shieldHighlightColor = ReadVector4(sg, "HighlightColor", out.shieldHighlightColor);
    }
    if (j.contains("ReticleFlash") && j["ReticleFlash"].is_object()) {
        const auto& rf = j["ReticleFlash"];
        out.missileReadyFlashDurationSeconds = (std::max)(0.001f, ReadFloat(rf, "MissileReadyFlashDurationSeconds", out.missileReadyFlashDurationSeconds));
        out.overheatReadyFlashDurationSeconds = (std::max)(0.001f, ReadFloat(rf, "OverheatReadyFlashDurationSeconds", out.overheatReadyFlashDurationSeconds));
    }
    if (j.contains("HitMarker") && j["HitMarker"].is_object()) {
        const auto& hm = j["HitMarker"];
        out.normalHitMarkerDurationSeconds = (std::max)(0.001f, ReadFloat(hm, "NormalDurationSeconds", out.normalHitMarkerDurationSeconds));
        out.killHitMarkerDurationSeconds = (std::max)(0.001f, ReadFloat(hm, "KillDurationSeconds", out.killHitMarkerDurationSeconds));
        auto readHitVisual = [&](const char* key, PlayerHitMarkerVisualSettings& dst) {
            if (hm.contains(key) && hm[key].is_object()) {
                const auto& v = hm[key];
                dst.startRadius = (std::max)(0.0f, ReadFloat(v, "StartRadius", dst.startRadius));
                dst.endRadius = (std::max)(0.0f, ReadFloat(v, "EndRadius", dst.endRadius));
                dst.tickLength = (std::max)(0.1f, ReadFloat(v, "TickLength", dst.tickLength));
                dst.tickThickness = (std::max)(0.1f, ReadFloat(v, "TickThickness", dst.tickThickness));
                dst.color = ReadVector3(v, "Color", dst.color);
            }
        };
        readHitVisual("Normal", out.normalHitMarker);
        readHitVisual("Kill", out.killHitMarker);
        readHitVisual("Guarded", out.guardedHitMarker);
        out.hitMarkerOutlinePadding = (std::max)(0.0f, ReadFloat(hm, "OutlinePadding", out.hitMarkerOutlinePadding));
        out.hitMarkerOutlineColorRgb = ReadVector3(hm, "OutlineColorRgb", out.hitMarkerOutlineColorRgb);
        out.hitMarkerOutlineAlphaScale = std::clamp(ReadFloat(hm, "OutlineAlphaScale", out.hitMarkerOutlineAlphaScale), 0.0f, 1.0f);
    }
    if (j.contains("ColorsAndThresholds") && j["ColorsAndThresholds"].is_object()) {
        const auto& ct = j["ColorsAndThresholds"];
        out.assaultWeaponColor = ReadVector3(ct, "AssaultWeaponColor", out.assaultWeaponColor);
        out.homingWeaponColor = ReadVector3(ct, "HomingWeaponColor", out.homingWeaponColor);
        out.lockMarkerColor = ReadVector4(ct, "LockMarkerColor", out.lockMarkerColor);
        out.hpGreenColor = ReadVector4(ct, "HpGreen", out.hpGreenColor);
        out.hpCautionColor = ReadVector4(ct, "HpCaution", out.hpCautionColor);
        out.hpDangerColor = ReadVector4(ct, "HpDanger", out.hpDangerColor);
        out.hpCautionRatioThreshold = std::clamp(ReadFloat(ct, "HpCautionRatio", out.hpCautionRatioThreshold), 0.0f, 1.0f);
        out.lowHpWarningThreshold = (std::max)(0, ReadInt(ct, "LowHpWarningThreshold", out.lowHpWarningThreshold));
    }
}

PlayerSettingsConfig LoadAllPlayerSettings()
{
    PlayerSettingsConfig config {};
    LoadCoreSettings(config.core);
    LoadMovementSettings(config.movement);
    LoadAimSettings(config.aim);
    LoadWeaponsSettings(config.weapons);
    LoadShieldSettings(config.shield);
    LoadWingPodSettings(config.wingPods);
    LoadVisualSettings(config.visual);
    LoadHudSettings(config.hud);
    return config;
}

PlayerSettingsConfig& MutablePlayerSettings()
{
    static PlayerSettingsConfig config = LoadAllPlayerSettings();
    return config;
}
}

const PlayerSettingsConfig& GetPlayerSettingsConfig()
{
    return MutablePlayerSettings();
}

void ReloadPlayerSettingsConfig()
{
    MutablePlayerSettings() = LoadAllPlayerSettings();
}
