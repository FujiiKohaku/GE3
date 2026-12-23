#include "App/Game/Config/BossSettingsConfig.h"
#include "App/Game/Config/JsonReadHelper.h"
#include <algorithm>
#include <string>

namespace {
constexpr const char* kFearWormCorePath = "resources/SettingsJson/Boss/FearWorm/Core.json";
constexpr const char* kFearWormAttacksPath = "resources/SettingsJson/Boss/FearWorm/Attacks.json";
constexpr const char* kIceJellyfishCorePath = "resources/SettingsJson/Boss/IceJellyfish/Core.json";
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

void LoadFearWormCore(FearWormSettings& outSettings)
{
    nlohmann::json j;
    if (!LoadJsonObject(kFearWormCorePath, j)) { return; }
    auto& out = outSettings.core;
    out.headHp = (std::max)(1.0f, ReadFloat(j, "head_hp", out.headHp));
    out.bodyHp = (std::max)(1.0f, ReadFloat(j, "body_hp", out.bodyHp));
    out.segmentCount = (std::max)(2, ReadInt(j, "segment_count", out.segmentCount));
    out.baseMoveSpeed = (std::max)(0.001f, ReadFloat(j, "base_move_speed", out.baseMoveSpeed));
    out.maxMoveSpeedAdd = (std::max)(0.0f, ReadFloat(j, "max_move_speed_add", out.maxMoveSpeedAdd));
    out.headScale = (std::max)(0.1f, ReadFloat(j, "head_scale", out.headScale));
    out.bodyScale = (std::max)(0.1f, ReadFloat(j, "body_scale", out.bodyScale));
    out.tailScale = (std::max)(0.1f, ReadFloat(j, "tail_scale", out.tailScale));
    out.collisionRadiusScale = (std::max)(0.1f, ReadFloat(j, "collision_radius_scale", out.collisionRadiusScale));
    out.battleHeightOffset = ReadFloat(j, "battle_height_offset", out.battleHeightOffset);
    out.actionRecoverySeconds = (std::max)(0.0f, ReadFloat(j, "action_recovery_seconds", out.actionRecoverySeconds));
    out.movementTransitionSeconds = (std::max)(0.01f, ReadFloat(j, "movement_transition_seconds", out.movementTransitionSeconds));
    out.normalFireIntervalSeconds = (std::max)(0.01f, ReadFloat(j, "normal_fire_interval_seconds", out.normalFireIntervalSeconds));
    out.missileAttackIntervalSeconds = (std::max)(0.1f, ReadFloat(j, "missile_attack_interval_seconds", out.missileAttackIntervalSeconds));
    out.headMuzzleOffset = ReadFloat(j, "head_muzzle_offset", out.headMuzzleOffset);
    out.deathFreezeDurationSeconds = (std::max)(0.0f, ReadFloat(j, "death_freeze_duration_seconds", out.deathFreezeDurationSeconds));
    out.deathBurstStartSeconds = (std::max)(0.0f, ReadFloat(j, "death_burst_start_seconds", out.deathBurstStartSeconds));
    out.deathDurationSeconds = (std::max)(0.1f, ReadFloat(j, "death_duration_seconds", out.deathDurationSeconds));

    if (j.contains("movement") && j["movement"].is_object()) {
        const auto& m = j["movement"];
        auto& dst = outSettings.movement;
        dst.orbitAngularSpeed = ReadFloat(m, "orbit_angular_speed", dst.orbitAngularSpeed);
        dst.orbitRadiusX = ReadFloat(m, "orbit_radius_x", dst.orbitRadiusX);
        dst.orbitRadiusY = ReadFloat(m, "orbit_radius_y", dst.orbitRadiusY);
        dst.orbitHeight = ReadFloat(m, "orbit_height", dst.orbitHeight);
        dst.orbitLateralSwayFrequency = ReadFloat(m, "orbit_lateral_sway_frequency", dst.orbitLateralSwayFrequency);
        dst.orbitLateralSwayAmplitude = ReadFloat(m, "orbit_lateral_sway_amplitude", dst.orbitLateralSwayAmplitude);
        dst.orbitDepthSwayFrequency = ReadFloat(m, "orbit_depth_sway_frequency", dst.orbitDepthSwayFrequency);
        dst.orbitDepthSwayAmplitude = ReadFloat(m, "orbit_depth_sway_amplitude", dst.orbitDepthSwayAmplitude);
        dst.driftHorizontalFrequency = ReadFloat(m, "drift_horizontal_frequency", dst.driftHorizontalFrequency);
        dst.driftHorizontalAmplitude = ReadFloat(m, "drift_horizontal_amplitude", dst.driftHorizontalAmplitude);
        dst.driftHeight = ReadFloat(m, "drift_height", dst.driftHeight);
        dst.driftVerticalFrequency = ReadFloat(m, "drift_vertical_frequency", dst.driftVerticalFrequency);
        dst.driftVerticalAmplitude = ReadFloat(m, "drift_vertical_amplitude", dst.driftVerticalAmplitude);
        dst.driftDepthFrequency = ReadFloat(m, "drift_depth_frequency", dst.driftDepthFrequency);
        dst.driftDepthAmplitude = ReadFloat(m, "drift_depth_amplitude", dst.driftDepthAmplitude);
    }
    if (j.contains("entry") && j["entry"].is_object()) {
        const auto& e = j["entry"];
        auto& dst = outSettings.entry;
        dst.shadowDurationSeconds = (std::max)(0.0f, ReadFloat(e, "shadow_duration_seconds", dst.shadowDurationSeconds));
        dst.flightDurationSeconds = (std::max)(0.1f, ReadFloat(e, "flight_duration_seconds", dst.flightDurationSeconds));
        dst.segmentDelaySeconds = (std::max)(0.0f, ReadFloat(e, "segment_delay_seconds", dst.segmentDelaySeconds));
        dst.headTurnSeconds = (std::max)(0.05f, ReadFloat(e, "head_turn_seconds", dst.headTurnSeconds));
        dst.turnRadius = (std::max)(1.0f, ReadFloat(e, "turn_radius", dst.turnRadius));
        dst.gearJoinSeconds = (std::max)(0.05f, ReadFloat(e, "gear_join_seconds", dst.gearJoinSeconds));
        dst.gearFillSeconds = (std::max)(0.05f, ReadFloat(e, "gear_fill_seconds", dst.gearFillSeconds));
        dst.surfaceOffsetX = ReadFloat(e, "surface_offset_x", dst.surfaceOffsetX);
        dst.surfaceOffsetZ = ReadFloat(e, "surface_offset_z", dst.surfaceOffsetZ);
        dst.turnLiftHeight = ReadFloat(e, "turn_lift_height", dst.turnLiftHeight);
        dst.submergeDepthY = ReadFloat(e, "submerge_depth_y", dst.submergeDepthY);
        dst.arcExtraHeight = ReadFloat(e, "arc_extra_height", dst.arcExtraHeight);
        dst.arcMinHeight = ReadFloat(e, "arc_min_height", dst.arcMinHeight);
        dst.waveFrequency = ReadFloat(e, "wave_frequency", dst.waveFrequency);
        dst.waveSegmentPhaseStep = ReadFloat(e, "wave_segment_phase_step", dst.waveSegmentPhaseStep);
        dst.lateralWaveAmplitude = ReadFloat(e, "lateral_wave_amplitude", dst.lateralWaveAmplitude);
        dst.verticalWaveAmplitude = ReadFloat(e, "vertical_wave_amplitude", dst.verticalWaveAmplitude);
        dst.forwardWaveAmplitude = ReadFloat(e, "forward_wave_amplitude", dst.forwardWaveAmplitude);
    }
}

void LoadFearWormAttacks(FearWormAttacksSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kFearWormAttacksPath, j)) { return; }

    if (j.contains("beam") && j["beam"].is_object()) {
        const auto& b = j["beam"];
        auto& dst = out.beam;
        dst.damage = (std::max)(0, ReadInt(b, "damage", dst.damage));
        dst.playerCollisionRadius = (std::max)(0.05f, ReadFloat(b, "player_collision_radius", dst.playerCollisionRadius));
        dst.intimidationDurationSeconds = (std::max)(0.01f, ReadFloat(b, "intimidation_duration_seconds", dst.intimidationDurationSeconds));
        dst.centeringDurationSeconds = (std::max)(0.01f, ReadFloat(b, "centering_duration_seconds", dst.centeringDurationSeconds));
        dst.chargeDurationSeconds = (std::max)(0.05f, ReadFloat(b, "charge_duration_seconds", dst.chargeDurationSeconds));
        dst.chargeLockLeadSeconds = std::clamp(ReadFloat(b, "charge_lock_lead_seconds", dst.chargeLockLeadSeconds), 0.0f, dst.chargeDurationSeconds);
        dst.centerHeightOffset = ReadFloat(b, "center_height_offset", dst.centerHeightOffset);
        dst.waitDurationSeconds = (std::max)(0.0f, ReadFloat(b, "wait_duration_seconds", dst.waitDurationSeconds));
        dst.fireDurationSeconds = (std::max)(0.05f, ReadFloat(b, "fire_duration_seconds", dst.fireDurationSeconds));
        dst.fadeOutDurationSeconds = (std::max)(0.01f, ReadFloat(b, "fade_out_duration_seconds", dst.fadeOutDurationSeconds));
        dst.maxLength = (std::max)(1.0f, ReadFloat(b, "max_length", dst.maxLength));
        dst.extendSpeedPerSecond = (std::max)(1.0f, ReadFloat(b, "extend_speed_per_second", dst.extendSpeedPerSecond));
        dst.fireWidth = (std::max)(0.1f, ReadFloat(b, "fire_width", dst.fireWidth));
        dst.fadeOutShrinkSpeedPerSecond = (std::max)(0.1f, ReadFloat(b, "fade_out_shrink_speed_per_second", dst.fadeOutShrinkSpeedPerSecond));
        dst.chargeAimFollowBlend = std::clamp(ReadFloat(b, "charge_aim_follow_blend", dst.chargeAimFollowBlend), 0.0f, 1.0f);
        dst.fireAimFollowBlend = std::clamp(ReadFloat(b, "fire_aim_follow_blend", dst.fireAimFollowBlend), 0.0f, 1.0f);
        dst.fadeOutAimFollowBlend = std::clamp(ReadFloat(b, "fade_out_aim_follow_blend", dst.fadeOutAimFollowBlend), 0.0f, 1.0f);
    }
    if (j.contains("coil_barrage") && j["coil_barrage"].is_object()) {
        const auto& c = j["coil_barrage"];
        auto& dst = out.coilBarrage;
        dst.formationDurationSeconds = (std::max)(0.05f, ReadFloat(c, "formation_duration_seconds", dst.formationDurationSeconds));
        dst.attackDurationSeconds = (std::max)(0.05f, ReadFloat(c, "attack_duration_seconds", dst.attackDurationSeconds));
        dst.releaseDurationSeconds = (std::max)(0.05f, ReadFloat(c, "release_duration_seconds", dst.releaseDurationSeconds));
        dst.fireIntervalSeconds = (std::max)(0.02f, ReadFloat(c, "fire_interval_seconds", dst.fireIntervalSeconds));
        dst.bulletCount = (std::max)(1, ReadInt(c, "bullet_count", dst.bulletCount));
        dst.spreadRatio = (std::max)(0.0f, ReadFloat(c, "spread_ratio", dst.spreadRatio));
        dst.baseRadius = (std::max)(0.5f, ReadFloat(c, "base_radius", dst.baseRadius));
        dst.height = ReadFloat(c, "height", dst.height);
    }
    if (j.contains("drift_burst") && j["drift_burst"].is_object()) {
        const auto& d = j["drift_burst"];
        auto& dst = out.driftBurst;
        dst.shotCount = (std::max)(1, ReadInt(d, "shot_count", dst.shotCount));
        dst.shotIntervalSeconds = (std::max)(0.01f, ReadFloat(d, "shot_interval_seconds", dst.shotIntervalSeconds));
    }
    if (j.contains("head_charge") && j["head_charge"].is_object()) {
        const auto& h = j["head_charge"];
        auto& dst = out.headCharge;
        dst.chargeDurationSeconds = (std::max)(0.05f, ReadFloat(h, "charge_duration_seconds", dst.chargeDurationSeconds));
        dst.shotIntervalSeconds = (std::max)(0.02f, ReadFloat(h, "shot_interval_seconds", dst.shotIntervalSeconds));
        dst.shotMax = (std::max)(1, ReadInt(h, "shot_max", dst.shotMax));
        dst.bulletSpeed = (std::max)(0.05f, ReadFloat(h, "bullet_speed", dst.bulletSpeed));
        dst.bulletScale = (std::max)(0.05f, ReadFloat(h, "bullet_scale", dst.bulletScale));
        dst.bulletCollisionRadius = (std::max)(0.05f, ReadFloat(h, "bullet_collision_radius", dst.bulletCollisionRadius));
        dst.bulletDamage = (std::max)(0, ReadInt(h, "bullet_damage", dst.bulletDamage));
        dst.bulletLifetimeSeconds = (std::max)(0.5f, ReadFloat(h, "bullet_lifetime_seconds", dst.bulletLifetimeSeconds));
        dst.headAimFollowRate = std::clamp(ReadFloat(h, "head_aim_follow_rate", dst.headAimFollowRate), 0.0f, 1.0f);
    }
    if (j.contains("line_missile") && j["line_missile"].is_object()) {
        const auto& l = j["line_missile"];
        auto& dst = out.lineMissile;
        dst.formationDurationSeconds = (std::max)(0.05f, ReadFloat(l, "formation_duration_seconds", dst.formationDurationSeconds));
        dst.aimWaitDurationSeconds = (std::max)(0.0f, ReadFloat(l, "aim_wait_duration_seconds", dst.aimWaitDurationSeconds));
        dst.fireIntervalSeconds = (std::max)(0.02f, ReadFloat(l, "fire_interval_seconds", dst.fireIntervalSeconds));
        dst.postFireCooldownSeconds = (std::max)(0.0f, ReadFloat(l, "post_fire_cooldown_seconds", dst.postFireCooldownSeconds));
        dst.targetOffsetX = ReadFloat(l, "target_offset_x", dst.targetOffsetX);
        dst.attackHeight = ReadFloat(l, "attack_height", dst.attackHeight);
        dst.targetForwardOffset = ReadFloat(l, "target_forward_offset", dst.targetForwardOffset);
    }
    if (j.contains("spiral_barrage") && j["spiral_barrage"].is_object()) {
        const auto& s = j["spiral_barrage"];
        auto& dst = out.spiralBarrage;
        dst.threatDurationSeconds = (std::max)(0.0f, ReadFloat(s, "threat_duration_seconds", dst.threatDurationSeconds));
        dst.spiralDurationSeconds = (std::max)(0.1f, ReadFloat(s, "spiral_duration_seconds", dst.spiralDurationSeconds));
        dst.fireIntervalSeconds = (std::max)(0.01f, ReadFloat(s, "fire_interval_seconds", dst.fireIntervalSeconds));
        dst.maxShotsPerUpdate = (std::max)(1, ReadInt(s, "max_shots_per_update", dst.maxShotsPerUpdate));
        dst.forwardOffsetAdd = ReadFloat(s, "forward_offset_add", dst.forwardOffsetAdd);
        dst.height = ReadFloat(s, "height", dst.height);
        dst.maxRadius = (std::max)(1.0f, ReadFloat(s, "max_radius", dst.maxRadius));
        dst.minHeight = ReadFloat(s, "min_height", dst.minHeight);
        dst.spiralAngleSpeed = ReadFloat(s, "spiral_angle_speed", dst.spiralAngleSpeed);
        dst.barrageAngleSpeed = ReadFloat(s, "barrage_angle_speed", dst.barrageAngleSpeed);
        dst.spreadWaveFrequency = ReadFloat(s, "spread_wave_frequency", dst.spreadWaveFrequency);
        dst.spreadHalfRange = (std::max)(0.0f, ReadFloat(s, "spread_half_range", dst.spreadHalfRange));
    }
    if (j.contains("weave_spread") && j["weave_spread"].is_object()) {
        const auto& w = j["weave_spread"];
        auto& dst = out.weaveSpread;
        dst.angleRate = ReadFloat(w, "angle_rate", dst.angleRate);
        dst.width = ReadFloat(w, "width", dst.width);
        dst.height = ReadFloat(w, "height", dst.height);
        dst.verticalAmplitude = ReadFloat(w, "vertical_amplitude", dst.verticalAmplitude);
        dst.spreadAngleRadians = (std::max)(0.0f, ReadFloat(w, "spread_angle_radians", dst.spreadAngleRadians));
    }
}

void LoadIceJellyfishCore(IceJellyfishCoreSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kIceJellyfishCorePath, j)) { return; }
    out.maxHp = (std::max)(1.0f, ReadFloat(j, "max_hp", out.maxHp));
    out.segmentHp = (std::max)(1.0f, ReadFloat(j, "segment_hp", out.segmentHp));
    out.madModeHealthThreshold = std::clamp(ReadFloat(j, "mad_mode_health_threshold", out.madModeHealthThreshold), 0.0f, 1.0f);
    out.coreDamageMultiplier = (std::max)(0.1f, ReadFloat(j, "core_damage_multiplier", out.coreDamageMultiplier));
    out.coreCollisionRadius = (std::max)(0.1f, ReadFloat(j, "core_collision_radius", out.coreCollisionRadius));
    out.hitFlashSeconds = (std::max)(0.01f, ReadFloat(j, "hit_flash_seconds", out.hitFlashSeconds));
    out.hoverDistance = (std::max)(1.0f, ReadFloat(j, "hover_distance", out.hoverDistance));
    out.hoverHorizontalFrequency = ReadFloat(j, "hover_horizontal_frequency", out.hoverHorizontalFrequency);
    out.hoverHorizontalAmplitude = ReadFloat(j, "hover_horizontal_amplitude", out.hoverHorizontalAmplitude);
    out.hoverVerticalFrequency = ReadFloat(j, "hover_vertical_frequency", out.hoverVerticalFrequency);
    out.hoverVerticalAmplitude = ReadFloat(j, "hover_vertical_amplitude", out.hoverVerticalAmplitude);
    out.attackIntervalSeconds = (std::max)(0.05f, ReadFloat(j, "attack_interval_seconds", out.attackIntervalSeconds));
    out.deadDurationSeconds = (std::max)(0.1f, ReadFloat(j, "dead_duration_seconds", out.deadDurationSeconds));
    out.deadFallSpeedUnitsPerSecond = ReadFloat(j, "dead_fall_speed_units_per_second", out.deadFallSpeedUnitsPerSecond);
    out.deadForwardSpeedUnitsPerSecond = ReadFloat(j, "dead_forward_speed_units_per_second", out.deadForwardSpeedUnitsPerSecond);
}

void LoadIceJellyfishAttacks(IceJellyfishAttacksSettings& out)
{
    nlohmann::json j;
    if (!LoadJsonObject(kIceJellyfishAttacksPath, j)) { return; }

    if (j.contains("pulse_barrage") && j["pulse_barrage"].is_object()) {
        const auto& p = j["pulse_barrage"];
        auto& dst = out.pulseBarrage;
        dst.bulletDamage = (std::max)(0, ReadInt(p, "bullet_damage", dst.bulletDamage));
        dst.waveIntervalSeconds = (std::max)(0.02f, ReadFloat(p, "wave_interval_seconds", dst.waveIntervalSeconds));
        dst.firstWaveSpread = (std::max)(0.0f, ReadFloat(p, "first_wave_spread", dst.firstWaveSpread));
        dst.firstWaveSpeed = (std::max)(0.05f, ReadFloat(p, "first_wave_speed", dst.firstWaveSpeed));
        dst.secondWaveSpread = (std::max)(0.0f, ReadFloat(p, "second_wave_spread", dst.secondWaveSpread));
        dst.secondWaveSpeed = (std::max)(0.05f, ReadFloat(p, "second_wave_speed", dst.secondWaveSpeed));
        dst.finalWaveSpread = (std::max)(0.0f, ReadFloat(p, "final_wave_spread", dst.finalWaveSpread));
        dst.finalWaveSpeed = (std::max)(0.05f, ReadFloat(p, "final_wave_speed", dst.finalWaveSpeed));
        dst.muzzleOffset = ReadVec3(p, "muzzle_offset", dst.muzzleOffset);
        dst.bulletColor = ReadVec4(p, "bullet_color", dst.bulletColor);
        dst.centerBulletScale = ReadVec3(p, "center_bullet_scale", dst.centerBulletScale);
        dst.ringBulletScale = ReadVec3(p, "ring_bullet_scale", dst.ringBulletScale);
    }
    if (j.contains("ice_spear") && j["ice_spear"].is_object()) {
        const auto& s = j["ice_spear"];
        auto& dst = out.iceSpear;
        dst.spearCount = (std::max)(1, ReadInt(s, "spear_count", dst.spearCount));
        dst.bulletBaseSpeed = (std::max)(0.05f, ReadFloat(s, "bullet_base_speed", dst.bulletBaseSpeed));
        dst.bulletSpeedPerVolley = ReadFloat(s, "bullet_speed_per_volley", dst.bulletSpeedPerVolley);
        dst.bulletSpread = (std::max)(0.0f, ReadFloat(s, "bullet_spread", dst.bulletSpread));
        dst.bulletDamage = (std::max)(0, ReadInt(s, "bullet_damage", dst.bulletDamage));
        dst.centerBulletDamage = (std::max)(0, ReadInt(s, "center_bullet_damage", dst.centerBulletDamage));
        dst.firstVolleyDelaySeconds = (std::max)(0.0f, ReadFloat(s, "first_volley_delay_seconds", dst.firstVolleyDelaySeconds));
        dst.volleyIntervalSeconds = (std::max)(0.02f, ReadFloat(s, "volley_interval_seconds", dst.volleyIntervalSeconds));
        dst.bulletColor = ReadVec4(s, "bullet_color", dst.bulletColor);
        dst.chargedColor = ReadVec4(s, "charged_color", dst.chargedColor);
        dst.bulletScale = ReadVec3(s, "bullet_scale", dst.bulletScale);
        dst.centerBulletScale = ReadVec3(s, "center_bullet_scale", dst.centerBulletScale);
    }
    if (j.contains("ice_pillar") && j["ice_pillar"].is_object()) {
        const auto& p = j["ice_pillar"];
        auto& dst = out.icePillar;
        dst.damage = (std::max)(0, ReadInt(p, "damage", dst.damage));
        dst.aheadDistance = (std::max)(10.0f, ReadFloat(p, "ahead_distance", dst.aheadDistance));
        dst.revealSeconds = (std::max)(0.05f, ReadFloat(p, "reveal_seconds", dst.revealSeconds));
        dst.waveTimeoutSeconds = (std::max)(0.5f, ReadFloat(p, "wave_timeout_seconds", dst.waveTimeoutSeconds));
        dst.modelGrowthSeconds = (std::max)(0.01f, ReadFloat(p, "model_growth_seconds", dst.modelGrowthSeconds));
        dst.collisionHalfWidth = (std::max)(0.5f, ReadFloat(p, "collision_half_width", dst.collisionHalfWidth));
        dst.collisionHalfDepth = (std::max)(0.5f, ReadFloat(p, "collision_half_depth", dst.collisionHalfDepth));
        dst.collisionBottomOffset = ReadFloat(p, "collision_bottom_offset", dst.collisionBottomOffset);
        dst.collisionTopOffset = (std::max)(1.0f, ReadFloat(p, "collision_top_offset", dst.collisionTopOffset));
        dst.floorOffsetBelowHover = ReadFloat(p, "floor_offset_below_hover", dst.floorOffsetBelowHover);
        dst.passedPillarDistance = (std::max)(0.0f, ReadFloat(p, "passed_pillar_distance", dst.passedPillarDistance));
        dst.laneOffsets = ReadFloatArray3(p, "lane_offsets", dst.laneOffsets);
        dst.spikeOffsets = ReadFloatArray3(p, "spike_offsets", dst.spikeOffsets);
    }
}

BossSettingsConfig LoadAllBossSettings()
{
    BossSettingsConfig config {};
    LoadFearWormCore(config.fearWorm);
    LoadFearWormAttacks(config.fearWorm.attacks);
    LoadIceJellyfishCore(config.iceJellyfish.core);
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
