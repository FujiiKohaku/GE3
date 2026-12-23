#include "App/Game/Config/PlayerSettingsConfig.h"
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
    out.maxHp = (std::max)(1, ReadInt(j, "max_hp", out.maxHp));
    out.invincibleDurationSeconds = (std::max)(0.0f, ReadFloat(j, "invincible_duration_seconds", out.invincibleDurationSeconds));
    out.invincibilityBlinkStepsPerSecond = (std::max)(0.1f, ReadFloat(j, "invincibility_blink_steps_per_second", out.invincibilityBlinkStepsPerSecond));
    out.initialPosition = ReadVector3(j, "initial_position", out.initialPosition);
    out.initialScale = ReadVector3(j, "initial_scale", out.initialScale);
    out.initialRotation = ReadVector3(j, "initial_rotation", out.initialRotation);
    out.exhaustLocalPosition = ReadVector3(j, "exhaust_local_position", out.exhaustLocalPosition);
    ReadNonEmptyString(j, "damage_sound_name", out.damageSoundName);
    ReadNonEmptyString(j, "heal_sound_name", out.healSoundName);
    ReadNonEmptyString(j, "jet_effect_name", out.jetEffectName);
    ReadNonEmptyString(j, "jet_spark_effect_name", out.jetSparkEffectName);
    ReadStringArray(j, "death_explosion_effects", out.deathExplosionEffects);
    out.jetSpeed = ReadFloat(j, "jet_speed", out.jetSpeed);
    out.jetSparkSpeed = ReadFloat(j, "jet_spark_speed", out.jetSparkSpeed);
    out.aimRailResponse = ReadFloat(j, "aim_rail_response", out.aimRailResponse);
    out.maxVisualBankRadians = ReadFloat(j, "max_visual_bank_radians", out.maxVisualBankRadians);
    out.forwardLeanRadians = ReadFloat(j, "forward_lean_degrees", out.forwardLeanRadians / kDegreesToRadians) * kDegreesToRadians;
    out.verticalVisualPitchRatio = ReadFloat(j, "vertical_visual_pitch_ratio", out.verticalVisualPitchRatio);
    out.maxVerticalVisualPitchRadians = ReadFloat(j, "max_vertical_visual_pitch_degrees", out.maxVerticalVisualPitchRadians / kDegreesToRadians) * kDegreesToRadians;
    out.flightVisualScale = (std::max)(0.01f, ReadFloat(j, "flight_visual_scale", out.flightVisualScale));
    out.cruiseHipHeight = ReadFloat(j, "cruise_hip_height", out.cruiseHipHeight);
    out.levelingBlend = std::clamp(ReadFloat(j, "leveling_blend", out.levelingBlend), 0.0f, 1.0f);
    out.closingSweepRatio = std::clamp(ReadFloat(j, "closing_sweep_ratio", out.closingSweepRatio), 0.0f, 1.0f);
    out.overheatFlashDurationSeconds = (std::max)(0.01f, ReadFloat(j, "overheat_flash_duration_seconds", out.overheatFlashDurationSeconds));
    out.deathFallDurationSeconds = (std::max)(0.05f, ReadFloat(j, "death_fall_duration_seconds", out.deathFallDurationSeconds));
    out.deathForwardSpeedRetention = ReadFloat(j, "death_forward_speed_retention", out.deathForwardSpeedRetention);
    out.deathMinimumForwardSpeedPerSecond = ReadFloat(j, "death_minimum_forward_speed_per_second", out.deathMinimumForwardSpeedPerSecond);
    out.deathInitialFallSpeedPerSecond = ReadFloat(j, "death_initial_fall_speed_per_second", out.deathInitialFallSpeedPerSecond);
    out.deathFallAccelerationPerSecondSquared = ReadFloat(j, "death_fall_acceleration_per_second_squared", out.deathFallAccelerationPerSecondSquared);
    out.deathFinalForwardSpeedRatio = ReadFloat(j, "death_final_forward_speed_ratio", out.deathFinalForwardSpeedRatio);
    out.deathPitchBlendSeconds = (std::max)(0.01f, ReadFloat(j, "death_pitch_blend_seconds", out.deathPitchBlendSeconds));
    out.deathDivePitchRadians = ReadFloat(j, "death_dive_pitch_degrees", out.deathDivePitchRadians / kDegreesToRadians) * kDegreesToRadians;
}

void LoadMovementSettings(PlayerMovementSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kMovementSettingsPath, j)) { return; }
    out.cruiseSpeed = ReadFloat(j, "cruise_speed", out.cruiseSpeed);
    out.railSteeringSpeed = ReadFloat(j, "rail_steering_speed", out.railSteeringSpeed);
    out.yawSpeedRadiansPerSecond = ReadFloat(j, "yaw_speed_radians_per_second", out.yawSpeedRadiansPerSecond);
    out.pitchSpeed = ReadFloat(j, "pitch_speed", out.pitchSpeed);
    out.maxPitch = ReadFloat(j, "max_pitch", out.maxPitch);
    out.deadZone = std::clamp(ReadFloat(j, "dead_zone", out.deadZone), 0.0f, 0.99f);
    out.returnStartInset = ReadFloat(j, "return_start_inset", out.returnStartInset);
    out.returnEndInset = ReadFloat(j, "return_end_inset", out.returnEndInset);
    out.returnYawRadiansPerSecond = ReadFloat(j, "return_yaw_radians_per_second", out.returnYawRadiansPerSecond);
    out.heightCorrectionBand = (std::max)(0.01f, ReadFloat(j, "height_correction_band", out.heightCorrectionBand));
    out.heightCorrectionPitchRadians = ReadFloat(j, "height_correction_pitch_radians", out.heightCorrectionPitchRadians);
    out.heightCorrectionResponsePerSecond = ReadFloat(j, "height_correction_response_per_second", out.heightCorrectionResponsePerSecond);
    out.minMouseSensitivity = ReadFloat(j, "min_mouse_sensitivity", out.minMouseSensitivity);
    out.maxMouseSensitivity = (std::max)(out.minMouseSensitivity, ReadFloat(j, "max_mouse_sensitivity", out.maxMouseSensitivity));
    out.defaultMouseSensitivity = std::clamp(
        ReadFloat(j, "default_mouse_sensitivity", out.defaultMouseSensitivity),
        out.minMouseSensitivity, out.maxMouseSensitivity);
    out.mouseFlightResponsePerSecond = ReadFloat(j, "mouse_flight_response_per_second", out.mouseFlightResponsePerSecond);
    out.railMoveLimitX = (std::max)(0.0f, ReadFloat(j, "rail_move_limit_x", out.railMoveLimitX));
    out.railMoveLimitY = (std::max)(0.0f, ReadFloat(j, "rail_move_limit_y", out.railMoveLimitY));
    out.clampMarginX = (std::max)(0.0f, ReadFloat(j, "clamp_margin_x", out.clampMarginX));
    out.clampMarginY = (std::max)(0.0f, ReadFloat(j, "clamp_margin_y", out.clampMarginY));
    out.boundsHalfWidth = (std::max)(0.0f, ReadFloat(j, "bounds_half_width", out.boundsHalfWidth));
    out.boundsHalfHeight = (std::max)(0.0f, ReadFloat(j, "bounds_half_height", out.boundsHalfHeight));
    out.autopilotCenterRatePerSecond = (std::max)(0.01f, ReadFloat(j, "autopilot_center_rate_per_second", out.autopilotCenterRatePerSecond));
}

void LoadAimSettings(PlayerAimSettings& out)
{
    nlohmann::json j;
    if (LoadJsonObject(kAimSettingsPath, j)) {
        out.reticleSizeUi = ReadVector2(j, "reticle_size_ui", out.reticleSizeUi);
        out.directAimYawRadians = ReadFloat(j, "direct_aim_yaw_radians", out.directAimYawRadians);
        out.directAimPitchRadians = ReadFloat(j, "direct_aim_pitch_radians", out.directAimPitchRadians);
        out.aimConvergenceDistance = (std::max)(1.0f, ReadFloat(j, "aim_convergence_distance", out.aimConvergenceDistance));
        JsonReadHelper::ReadBool(j, "cone_ray_enabled", out.isConeRayEnabled);
        out.coneRayHalfAngleDegrees = std::clamp(ReadFloat(j, "cone_ray_half_angle_degrees", out.coneRayHalfAngleDegrees), 0.0f, 30.0f);
        out.coneRayBlendWidthDegrees = std::clamp(ReadFloat(j, "cone_ray_blend_width_degrees",
            out.coneRayBlendWidthDegrees), 0.0f, out.coneRayHalfAngleDegrees);
        out.coneRayMaxDistance = std::clamp(ReadFloat(j, "cone_ray_max_distance", out.coneRayMaxDistance), 0.0f, 2000.0f);
        out.coneRayLeadRatio = std::clamp(ReadFloat(j, "cone_ray_lead_ratio", out.coneRayLeadRatio), 0.0f, 1.0f);
        out.defaultGamepadAimSensitivity = ReadFloat(j, "default_gamepad_aim_sensitivity", out.defaultGamepadAimSensitivity);
        out.minGamepadAimSensitivity = ReadFloat(j, "min_gamepad_aim_sensitivity", out.minGamepadAimSensitivity);
        out.maxGamepadAimSensitivity = (std::max)(out.minGamepadAimSensitivity, ReadFloat(j, "max_gamepad_aim_sensitivity", out.maxGamepadAimSensitivity));
        out.minStickResponse = ReadFloat(j, "min_stick_response", out.minStickResponse);
        out.directAimFollowSpeedPerSecond = ReadFloat(j, "direct_aim_follow_speed_per_second", out.directAimFollowSpeedPerSecond);
        out.directAimReturnHalfLifeSeconds = (std::max)(0.001f, ReadFloat(j, "direct_aim_return_half_life_seconds", out.directAimReturnHalfLifeSeconds));
        out.nearAimDistance = (std::max)(0.1f, ReadFloat(j, "near_aim_distance", out.nearAimDistance));
        out.nearAimMaxDistanceRatio = std::clamp(ReadFloat(j, "near_aim_max_distance_ratio", out.nearAimMaxDistanceRatio), 0.0f, 1.0f);
    }
    out.halfReticleSizeUi = { out.reticleSizeUi.x * 0.5f, out.reticleSizeUi.y * 0.5f };
    out.directAimReturnSpeedPerSecond = std::numbers::ln2_v<float> / out.directAimReturnHalfLifeSeconds;
}

void LoadWeaponsSettings(PlayerWeaponsSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kWeaponsSettingsPath, j)) { return; }
    ReadNonEmptyString(j, "bullet_model_path", out.bulletModelPath);
    if (j.contains("assault") && j["assault"].is_object()) {
        const auto& a = j["assault"];
        auto& dst = out.assault;
        dst.fireIntervalSeconds = (std::max)(0.001f, ReadFloat(a, "fire_interval_seconds", dst.fireIntervalSeconds));
        dst.bulletSpeed = ReadFloat(a, "bullet_speed", dst.bulletSpeed);
        dst.baseDamage = (std::max)(0, ReadInt(a, "base_damage", dst.baseDamage));
        dst.hitDamageMultiplier = (std::max)(0.0f, ReadFloat(a, "hit_damage_multiplier", dst.hitDamageMultiplier));
        dst.shotHeat = (std::max)(0.0f, ReadFloat(a, "shot_heat", dst.shotHeat));
        dst.coolingPerSecond = (std::max)(0.0f, ReadFloat(a, "cooling_per_second", dst.coolingPerSecond));
        dst.graceDurationSeconds = (std::max)(0.0f, ReadFloat(a, "grace_duration_seconds", dst.graceDurationSeconds));
        dst.overheatDamageMultiplier = (std::max)(0.0f, ReadFloat(a, "overheat_damage_multiplier", dst.overheatDamageMultiplier));
        dst.maxForwardDistance = (std::max)(1.0f, ReadFloat(a, "max_forward_distance", dst.maxForwardDistance));
        dst.bulletSpawnOffsetY = ReadFloat(a, "bullet_spawn_offset_y", dst.bulletSpawnOffsetY);
        dst.bulletSpawnOffsetZ = ReadFloat(a, "bullet_spawn_offset_z", dst.bulletSpawnOffsetZ);
        dst.muzzleLateralOffset = ReadFloat(a, "muzzle_lateral_offset", dst.muzzleLateralOffset);
        dst.coldBulletColor = ReadVector4(a, "cold_bullet_color", dst.coldBulletColor);
        dst.hotBulletColor = ReadVector4(a, "hot_bullet_color", dst.hotBulletColor);
        dst.tracerColor = ReadVector4(a, "tracer_color", dst.tracerColor);
        dst.tracerScale = ReadVector3(a, "tracer_scale", dst.tracerScale);
        dst.vibrationLeftBase = std::clamp(ReadFloat(a, "vibration_left_base", dst.vibrationLeftBase), 0.0f, 1.0f);
        dst.vibrationLeftHeatScale = std::clamp(ReadFloat(a, "vibration_left_heat_scale", dst.vibrationLeftHeatScale), 0.0f, 1.0f);
        dst.vibrationRightBase = std::clamp(ReadFloat(a, "vibration_right_base", dst.vibrationRightBase), 0.0f, 1.0f);
        dst.vibrationRightHeatScale = std::clamp(ReadFloat(a, "vibration_right_heat_scale", dst.vibrationRightHeatScale), 0.0f, 1.0f);
        ReadNonEmptyString(a, "shot_sound_name", dst.shotSoundName);
    }
    if (j.contains("homing") && j["homing"].is_object()) {
        const auto& h = j["homing"];
        auto& dst = out.homing;
        dst.maxLockCount = static_cast<size_t>((std::max)(1, ReadInt(h, "max_lock_count", static_cast<int>(dst.maxLockCount))));
        dst.fireIntervalSeconds = (std::max)(0.01f, ReadFloat(h, "fire_interval_seconds", dst.fireIntervalSeconds));
        dst.lockRadiusPixels = (std::max)(1.0f, ReadFloat(h, "lock_radius_pixels", dst.lockRadiusPixels));
        dst.damage = (std::max)(0, ReadInt(h, "damage", dst.damage));
        dst.speed = (std::max)(0.1f, ReadFloat(h, "speed", dst.speed));
        dst.scale = (std::max)(0.01f, ReadFloat(h, "scale", dst.scale));
        dst.homingStrength = ReadFloat(h, "homing_strength", dst.homingStrength);
        dst.closeHomingDistance = (std::max)(0.0f, ReadFloat(h, "close_homing_distance", dst.closeHomingDistance));
        dst.closeHomingStrength = ReadFloat(h, "close_homing_strength", dst.closeHomingStrength);
        dst.targetSnapDistance = (std::max)(0.0f, ReadFloat(h, "target_snap_distance", dst.targetSnapDistance));
        dst.maxTargetPassCount = (std::max)(1, ReadInt(h, "max_target_pass_count", dst.maxTargetPassCount));
        dst.trailOffset = ReadFloat(h, "trail_offset", dst.trailOffset);
        dst.tracerColor = ReadVector4(h, "tracer_color", dst.tracerColor);
        ReadNonEmptyString(h, "shot_sound_name", dst.shotSoundName);
    }
}

void LoadShieldSettings(PlayerShieldSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kShieldSettingsPath, j)) { return; }
    out.maxHits = (std::max)(1, ReadInt(j, "max_hits", out.maxHits));
    out.radius = (std::max)(0.1f, ReadFloat(j, "radius", out.radius));
    out.contactHitIntervalSeconds = (std::max)(0.01f, ReadFloat(j, "contact_hit_interval_seconds", out.contactHitIntervalSeconds));
    out.normalRecoveryDelaySeconds = (std::max)(0.0, ReadDouble(j, "normal_recovery_delay_seconds", out.normalRecoveryDelaySeconds));
    out.brokenRecoveryDelaySeconds = (std::max)(0.0, ReadDouble(j, "broken_recovery_delay_seconds", out.brokenRecoveryDelaySeconds));
    out.recoverySecondsPerHit = (std::max)(0.01, ReadDouble(j, "recovery_seconds_per_hit", out.recoverySecondsPerHit));
    out.lowDurabilityHits = (std::max)(0, ReadInt(j, "low_durability_hits", out.lowDurabilityHits));
    out.lowDurabilityBrightness = ReadFloat(j, "low_durability_brightness", out.lowDurabilityBrightness);
    out.lowDurabilityPulseAmplitude = ReadFloat(j, "low_durability_pulse_amplitude", out.lowDurabilityPulseAmplitude);
    out.lowDurabilityPulseRadiansPerSecond = ReadFloat(j, "low_durability_pulse_radians_per_second", out.lowDurabilityPulseRadiansPerSecond);
    out.activationBrightnessBoost = ReadFloat(j, "activation_brightness_boost", out.activationBrightnessBoost);
    out.activationFlashSeconds = (std::max)(0.001f, ReadFloat(j, "activation_flash_seconds", out.activationFlashSeconds));
    out.fadeDurationSeconds = (std::max)(0.001f, ReadFloat(j, "fade_duration_seconds", out.fadeDurationSeconds));
    out.breakDurationSeconds = (std::max)(0.01f, ReadFloat(j, "break_duration_seconds", out.breakDurationSeconds));
    out.breakFlashSeconds = (std::max)(0.001f, ReadFloat(j, "break_flash_seconds", out.breakFlashSeconds));
    out.shardFadeStartSeconds = (std::max)(0.0f, ReadFloat(j, "shard_fade_start_seconds", out.shardFadeStartSeconds));
    out.impactDurationSeconds = (std::max)(0.001f, ReadFloat(j, "impact_duration_seconds", out.impactDurationSeconds));
    out.minShardSpeed = ReadFloat(j, "min_shard_speed", out.minShardSpeed);
    out.maxShardSpeed = (std::max)(out.minShardSpeed, ReadFloat(j, "max_shard_speed", out.maxShardSpeed));
    out.maxShardSpin = ReadFloat(j, "max_shard_spin", out.maxShardSpin);
    out.minShardLifetimeSeconds = (std::max)(0.01f, ReadFloat(j, "min_shard_lifetime_seconds", out.minShardLifetimeSeconds));
    out.patternColor = ReadVector3(j, "pattern_color", out.patternColor);
    out.shardColor = ReadVector3(j, "shard_color", out.shardColor);
    out.heavyDeflectImpactDurationMultiplier = (std::max)(0.01f, ReadFloat(j, "heavy_deflect_impact_duration_multiplier", out.heavyDeflectImpactDurationMultiplier));
    out.heavyDeflectSecondaryImpactOffset = ReadVector3(j, "heavy_deflect_secondary_impact_offset", out.heavyDeflectSecondaryImpactOffset);
    ReadNonEmptyString(j, "shell_model_path", out.shellModelPath);
    ReadNonEmptyString(j, "shell_material_path", out.shellMaterialPath);
    ReadNonEmptyString(j, "shell_vertex_shader_path", out.shellVertexShaderPath);
    ReadNonEmptyString(j, "shard_model_path", out.shardModelPath);
    ReadNonEmptyString(j, "shard_pixel_shader_path", out.shardPixelShaderPath);
    ReadNonEmptyString(j, "deflect_sound_name", out.deflectSoundName);
}

void LoadWingPodSettings(PlayerWingPodSettings& out)
{
    nlohmann::json settings;
    if (!LoadJsonObject(kWingPodSettingsPath, settings)) { return; }
    ReadNonEmptyString(settings, "model_path", out.modelPath);
    out.muzzleOffset = ReadVector3(settings, "muzzle_offset", out.muzzleOffset);
    out.scale = (std::max)(0.01f, ReadFloat(settings, "scale", out.scale));
    out.pitchRadians = ReadFloat(settings, "pitch_degrees", out.pitchRadians / kDegreesToRadians) * kDegreesToRadians;
    out.rollRadians = ReadFloat(settings, "roll_degrees", out.rollRadians / kDegreesToRadians) * kDegreesToRadians;
    out.hoverRateRadiansPerSecond = ReadFloat(settings, "hover_rate_radians_per_second", out.hoverRateRadiansPerSecond);
    out.phaseDifferenceRadians = ReadFloat(settings, "phase_difference_degrees", out.phaseDifferenceRadians / kDegreesToRadians) * kDegreesToRadians;
    out.hoverRollRadians = ReadFloat(settings, "hover_roll_degrees", out.hoverRollRadians / kDegreesToRadians) * kDegreesToRadians;
    out.hoverPitchRadians = ReadFloat(settings, "hover_pitch_degrees", out.hoverPitchRadians / kDegreesToRadians) * kDegreesToRadians;
    out.recoilRadians = ReadFloat(settings, "recoil_degrees", out.recoilRadians / kDegreesToRadians) * kDegreesToRadians;
    out.recoilDecayPerSecond = (std::max)(0.01f, ReadFloat(settings, "recoil_decay_per_second", out.recoilDecayPerSecond));
    const float aimLimitDegrees = ReadFloat(settings, "aim_limit_degrees", std::acos(out.minAimDot) / kDegreesToRadians);
    out.minAimDot = std::cos(std::clamp(aimLimitDegrees, 0.0f, 89.0f) * kDegreesToRadians);
}

void LoadVisualSettings(PlayerVisualSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kVisualSettingsPath, j)) { return; }
    ReadNonEmptyString(j, "body_material_path", out.bodyMaterialPath);
    ReadNonEmptyString(j, "body_normal_map_path", out.bodyNormalMapPath);
    out.normalMapStrength = std::clamp(ReadFloat(j, "normal_map_strength", out.normalMapStrength), 0.0f, 2.0f);
    out.bodyRoughness = std::clamp(ReadFloat(j, "body_roughness", out.bodyRoughness), 0.0f, 1.0f);
    out.bodyMetallic = std::clamp(ReadFloat(j, "body_metallic", out.bodyMetallic), 0.0f, 1.0f);
    out.bodySpecularStrength = std::clamp(ReadFloat(j, "body_specular_strength", out.bodySpecularStrength), 0.0f, 2.0f);
    out.flightModelAlphaCutoff = std::clamp(ReadFloat(j, "flight_model_alpha_cutoff", out.flightModelAlphaCutoff), 0.0f, 1.0f);
    out.recoveryFlashDurationSeconds = (std::max)(0.01f, ReadFloat(j, "recovery_flash_duration_seconds", out.recoveryFlashDurationSeconds));
    out.heatWarningStartRatio = std::clamp(ReadFloat(j, "heat_warning_start_ratio", out.heatWarningStartRatio), 0.0f, 0.99f);
    out.heatEdgeRiseRate = (std::max)(0.01f, ReadFloat(j, "heat_edge_rise_rate", out.heatEdgeRiseRate));
    out.heatEdgeFadeRate = (std::max)(0.01f, ReadFloat(j, "heat_edge_fade_rate", out.heatEdgeFadeRate));
    out.directMovementResponse = ReadFloat(j, "direct_movement_response", out.directMovementResponse);
    out.visualBankResponse = (std::max)(0.01f, ReadFloat(j, "visual_bank_response", out.visualBankResponse));
    out.wingFinResponse = (std::max)(0.01f, ReadFloat(j, "wing_fin_response", out.wingFinResponse));
    out.limbResponse = (std::max)(0.01f, ReadFloat(j, "limb_response", out.limbResponse));
    out.maxAimYaw = (std::max)(0.0f, ReadFloat(j, "max_aim_yaw", out.maxAimYaw));
    out.maxAimPitch = (std::max)(0.0f, ReadFloat(j, "max_aim_pitch", out.maxAimPitch));
    out.wingFlapMaxDegrees = (std::max)(0.0f, ReadFloat(j, "wing_flap_max_degrees", out.wingFlapMaxDegrees));
    out.wingTipMaxDegrees = (std::max)(0.0f, ReadFloat(j, "wing_tip_max_degrees", out.wingTipMaxDegrees));
    out.wingFinSteeringScaleWithWingbeat = std::clamp(ReadFloat(j, "wing_fin_steering_scale_with_wingbeat", out.wingFinSteeringScaleWithWingbeat), 0.0f, 1.0f);
    out.wingbeatClipWeight = std::clamp(ReadFloat(j, "wingbeat_clip_weight", out.wingbeatClipWeight), 0.0f, 1.0f);
    out.cruisePoseClipMaxWeight = std::clamp(ReadFloat(j, "cruise_pose_clip_max_weight", out.cruisePoseClipMaxWeight), 0.0f, 1.0f);
    out.cruiseClipEngageResponse = (std::max)(0.01f, ReadFloat(j, "cruise_clip_engage_response", out.cruiseClipEngageResponse));
    out.cruiseClipReturnResponse = (std::max)(0.01f, ReadFloat(j, "cruise_clip_return_response", out.cruiseClipReturnResponse));
    out.hitReactFadeInSeconds = (std::max)(0.001f, ReadFloat(j, "hit_react_fade_in_seconds", out.hitReactFadeInSeconds));
    out.hitReactFadeOutSeconds = (std::max)(0.001f, ReadFloat(j, "hit_react_fade_out_seconds", out.hitReactFadeOutSeconds));
    out.deathFallFadeInProgress = std::clamp(ReadFloat(j, "death_fall_fade_in_progress", out.deathFallFadeInProgress), 0.001f, 1.0f);
    out.overheatEdgeMinIntensity = std::clamp(ReadFloat(j, "overheat_edge_min_intensity", out.overheatEdgeMinIntensity), 0.0f, 1.0f);
    out.cruiseClipInputThreshold = std::clamp(ReadFloat(j, "cruise_clip_input_threshold", out.cruiseClipInputThreshold), 0.0f, 1.0f);
    out.settingsPoseBlendEndProgress = std::clamp(ReadFloat(j, "settings_pose_blend_end_progress", out.settingsPoseBlendEndProgress), 0.001f, 1.0f);
    out.settingsTransformBlendEndProgress = std::clamp(ReadFloat(j, "settings_transform_blend_end_progress", out.settingsTransformBlendEndProgress), 0.001f, 1.0f);
    out.victoryCameraSmoothRadiusFrames = (std::max)(0, ReadInt(j, "victory_camera_smooth_radius_frames", out.victoryCameraSmoothRadiusFrames));
    out.victoryCameraSmoothSigmaFrames = (std::max)(0.01f, ReadFloat(j, "victory_camera_smooth_sigma_frames", out.victoryCameraSmoothSigmaFrames));
    ReadNonEmptyString(j, "settings_open_animation_path", out.settingsOpenAnimationPath);
    ReadNonEmptyString(j, "white_wing_actions_path", out.whiteWingActionsPath);
    if (j.contains("limb_responses") && j["limb_responses"].is_array()) {
        std::vector<PlayerLimbResponseSettings> parsed;
        for (const auto& item : j["limb_responses"]) {
            if (!item.is_object()) { continue; }
            PlayerLimbResponseSettings entry {};
            JsonReadHelper::ReadString(item, "joint", entry.joint);
            if (entry.joint.empty()) { continue; }
            entry.axis = ReadVector3(item, "axis", entry.axis);
            entry.lateralDegrees = ReadFloat(item, "lateral_degrees", entry.lateralDegrees);
            entry.verticalDegrees = ReadFloat(item, "vertical_degrees", entry.verticalDegrees);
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
    if (j.contains("sizes") && j["sizes"].is_object()) {
        const auto& s = j["sizes"];
        out.playerGaugeSizeUi = ReadVector2(s, "player_gauge_size", out.playerGaugeSizeUi);
        out.playerShieldGaugeCanvasSizeUi = ReadVector2(s, "player_shield_gauge_canvas_size", out.playerShieldGaugeCanvasSizeUi);
        out.nearReticleSizeUi = ReadVector2(s, "near_reticle_size", out.nearReticleSizeUi);
        out.overheatGaugeSizeUi = ReadVector2(s, "overheat_gauge_size", out.overheatGaugeSizeUi);
        out.lockMarkerSizeUi = ReadVector2(s, "lock_marker_size", out.lockMarkerSizeUi);
    }
    if (j.contains("weapon_panel") && j["weapon_panel"].is_object()) {
        const auto& wp = j["weapon_panel"];
        out.weaponHudFramePositionUi = ReadVector2(wp, "frame_position", out.weaponHudFramePositionUi);
        out.weaponHudBackgroundSizeUi = ReadVector2(wp, "background_size", out.weaponHudBackgroundSizeUi);
        out.weaponLabelFontSize = (std::max)(1.0f, ReadFloat(wp, "label_font_size", out.weaponLabelFontSize));
        out.weaponNameFontSize = (std::max)(1.0f, ReadFloat(wp, "name_font_size", out.weaponNameFontSize));
        out.weaponNameMinFontSize = (std::max)(1.0f, ReadFloat(wp, "name_min_font_size", out.weaponNameMinFontSize));
        out.weaponNameSingleLineMaxWidth = (std::max)(1.0f, ReadFloat(wp, "name_single_line_max_width", out.weaponNameSingleLineMaxWidth));
        out.weaponNameOutlineWidth = (std::max)(0.0f, ReadFloat(wp, "name_outline_width", out.weaponNameOutlineWidth));
        out.persistentWeaponIconSizeUi = ReadVector2(wp, "icon_size", out.persistentWeaponIconSizeUi);
        out.persistentWeaponIconInsetUi = ReadVector2(wp, "icon_inset", out.persistentWeaponIconInsetUi);
        out.weaponHudLabelTextOffset = ReadVector2(wp, "label_text_offset", out.weaponHudLabelTextOffset);
        out.weaponHudNameTextOffset = ReadVector2(wp, "name_text_offset", out.weaponHudNameTextOffset);
        out.weaponLabelDarkColor = ReadVector4(wp, "label_dark_color", out.weaponLabelDarkColor);
    }
    if (j.contains("weapon_switch") && j["weapon_switch"].is_object()) {
        const auto& ws = j["weapon_switch"];
        out.weaponSwitchIconSizeUi = (std::max)(1.0f, ReadFloat(ws, "icon_size", out.weaponSwitchIconSizeUi));
        out.weaponSwitchIconHeightAbovePlayer = ReadFloat(ws, "height_above_player", out.weaponSwitchIconHeightAbovePlayer);
        out.weaponSwitchHorizontalMargin = ReadFloat(ws, "horizontal_margin", out.weaponSwitchHorizontalMargin);
        out.weaponSwitchTopMargin = ReadFloat(ws, "top_margin", out.weaponSwitchTopMargin);
        out.weaponSwitchBottomMargin = ReadFloat(ws, "bottom_margin", out.weaponSwitchBottomMargin);
        out.weaponSwitchAimClearanceX = ReadFloat(ws, "aim_clearance_x", out.weaponSwitchAimClearanceX);
        out.weaponSwitchAimClearanceY = ReadFloat(ws, "aim_clearance_y", out.weaponSwitchAimClearanceY);
        out.weaponSwitchAimOffset = ReadFloat(ws, "aim_offset", out.weaponSwitchAimOffset);
        out.weaponSwitchPopScale = ReadFloat(ws, "pop_scale", out.weaponSwitchPopScale);
        out.weaponSwitchDisplaySeconds = (std::max)(0.01f, ReadFloat(ws, "display_seconds", out.weaponSwitchDisplaySeconds));
        out.weaponSwitchReticlePulseSeconds = (std::max)(0.01f, ReadFloat(ws, "reticle_pulse_seconds", out.weaponSwitchReticlePulseSeconds));
        out.weaponSwitchCrosshairTurnSeconds = (std::max)(0.01f, ReadFloat(ws, "crosshair_turn_seconds", out.weaponSwitchCrosshairTurnSeconds));
        out.weaponSwitchNameOffsetY = ReadFloat(ws, "name_offset_y", out.weaponSwitchNameOffsetY);
        out.weaponSwitchNameFontSize = (std::max)(1.0f, ReadFloat(ws, "name_font_size", out.weaponSwitchNameFontSize));
        out.weaponSwitchNameOutlineWidth = (std::max)(0.0f, ReadFloat(ws, "name_outline_width", out.weaponSwitchNameOutlineWidth));
        out.weaponSwitchNameColor = ReadVector3(ws, "name_color", out.weaponSwitchNameColor);
        out.weaponSwitchShadowOpacity = std::clamp(ReadFloat(ws, "shadow_opacity", out.weaponSwitchShadowOpacity), 0.0f, 1.0f);
    }
    if (j.contains("colors_and_thresholds") && j["colors_and_thresholds"].is_object()) {
        const auto& ct = j["colors_and_thresholds"];
        out.assaultWeaponColor = ReadVector3(ct, "assault_weapon_color", out.assaultWeaponColor);
        out.homingWeaponColor = ReadVector3(ct, "homing_weapon_color", out.homingWeaponColor);
        out.lockMarkerColor = ReadVector4(ct, "lock_marker_color", out.lockMarkerColor);
        out.hpGreenColor = ReadVector4(ct, "hp_green", out.hpGreenColor);
        out.hpCautionColor = ReadVector4(ct, "hp_caution", out.hpCautionColor);
        out.hpDangerColor = ReadVector4(ct, "hp_danger", out.hpDangerColor);
        out.hpCautionRatioThreshold = std::clamp(ReadFloat(ct, "hp_caution_ratio", out.hpCautionRatioThreshold), 0.0f, 1.0f);
        out.lowHpWarningThreshold = (std::max)(0, ReadInt(ct, "low_hp_warning_threshold", out.lowHpWarningThreshold));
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
