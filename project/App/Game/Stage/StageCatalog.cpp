// ステージ一覧と各ステージのJSON設定を読み込み、IDで参照できるようにする。
#include "StageCatalog.h"
#include "App/Game/Config/JsonReadHelper.h"

#include "externals/json.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>

namespace {
constexpr uint32_t kDefaultShadowResolution = 2048u;
constexpr float kDefaultShadowDistance = 350.0f;
constexpr float kDefaultShadowCasterMargin = 220.0f;
constexpr float kDefaultShadowStrength = 0.65f;
constexpr float kDefaultShadowDepthBias = 0.00025f;
constexpr float kDefaultShadowNormalBias = 0.18f;
constexpr float kDefaultShadowPcfRadius = 1.0f;
constexpr uint32_t kMinShadowResolution = 256u;
constexpr uint32_t kMaxShadowResolution = 4096u;
constexpr float kMaxShadowPcfRadius = 4.0f;
constexpr float kMinFlightAreaRadius = 100.0f;

// 高さ範囲を読み取る。
RailHeightRangeSettings ReadHeightRange(const nlohmann::json& value, RailHeightRangeSettings fallback)
{
    fallback.minimumOffsetY = value.value("minimum_offset_y", fallback.minimumOffsetY);
    fallback.maximumOffsetY = value.value("maximum_offset_y", fallback.maximumOffsetY);
    fallback.shouldUseFloorMinimum = value.value("use_floor_minimum", fallback.shouldUseFloorMinimum);
    fallback.floorClearance = value.value("floor_clearance", fallback.floorClearance);
    return fallback;
}

// ベクトル3を読み取る。
Vector3 ReadVector3(const nlohmann::json& value, const Vector3& fallback)
{
    return JsonReadHelper::ParseVector3(value, fallback);
}
}

// 共有インスタンスを返す。
StageCatalog* StageCatalog::GetInstance()
{
    static StageCatalog instance;
    return &instance;
}

// 一覧JSONから各設定を読み込み、IDの重複や読み込み失敗を検出する。
bool StageCatalog::Load(const std::string& catalogPath)
{
    stages_.clear();
    lastError_.clear();
    std::vector<StageSettings> loadedStages;

    std::ifstream file(catalogPath);
    if (!file) {
        lastError_ = "Stage catalog not found: " + catalogPath;
        return false;
    }

    try {
        nlohmann::json catalog;
        file >> catalog;
        if (!catalog.contains("stages") || !catalog["stages"].is_array()) {
            lastError_ = "Stage catalog has no stages array: " + catalogPath;
            return false;
        }

        for (const nlohmann::json& entry : catalog["stages"]) {
            if (!entry.contains("settings")) {
                continue;
            }
            StageSettings settings;
            const std::string path = entry["settings"].get<std::string>();
            if (!LoadStageSettings(path, settings)) {
                return false;
            }
            for (const StageSettings& existing : loadedStages) {
                if (existing.id == settings.id) {
                    lastError_ = "Duplicate stage id: " + settings.id;
                    return false;
                }
            }
            loadedStages.push_back(std::move(settings));
        }
    } catch (const std::exception& exception) {
        lastError_ = "Failed to load stage catalog: ";
        lastError_ += exception.what();
        stages_.clear();
        return false;
    }

    if (loadedStages.empty()) {
        lastError_ = "Stage catalog is empty: " + catalogPath;
        return false;
    }
    stages_ = std::move(loadedStages);
    return true;
}

// ステージIDに一致する設定を探す。見つからない場合はnullptrを返す。
const StageSettings* StageCatalog::Find(const std::string& id) const
{
    for (const StageSettings& stage : stages_) {
        if (stage.id == id) {
            return &stage;
        }
    }
    return nullptr;
}

// レイアウト・見た目・敵などのステージ固有設定をJSONから取り込む。
bool StageCatalog::LoadStageSettings(
    const std::string& settingsPath,
    StageSettings& settings)
{
    std::ifstream file(settingsPath);
    if (!file) {
        lastError_ = "Stage settings not found: " + settingsPath;
        return false;
    }

    nlohmann::json json;
    file >> json;
    settings.settingsFile = settingsPath;
    settings.id = json.value("id", "");
    settings.name = json.value("name", settings.id);
    settings.description = json.value("description", "");
    settings.objective = json.value("objective", "");
    settings.layoutFile = json.value("layout", "");

    if (json.contains("shadows")) {
        const auto& shadows = json["shadows"];
        settings.shadows.enabled = shadows.value("enabled", false);
        settings.shadows.resolution = shadows.value("resolution", kDefaultShadowResolution);
        settings.shadows.distance = shadows.value("distance", kDefaultShadowDistance);
        settings.shadows.casterMargin = shadows.value("caster_margin", kDefaultShadowCasterMargin);
        settings.shadows.strength = shadows.value("strength", kDefaultShadowStrength);
        settings.shadows.depthBias = shadows.value("depth_bias", kDefaultShadowDepthBias);
        settings.shadows.normalBias = shadows.value("normal_bias", kDefaultShadowNormalBias);
        settings.shadows.pcfRadius = shadows.value("pcf_radius", kDefaultShadowPcfRadius);
        if (settings.shadows.resolution < kMinShadowResolution || settings.shadows.resolution > kMaxShadowResolution ||
            settings.shadows.distance <= 1.0f || settings.shadows.casterMargin < 0.0f ||
            settings.shadows.strength < 0.0f || settings.shadows.strength > 1.0f ||
            settings.shadows.depthBias < 0.0f || settings.shadows.normalBias < 0.0f ||
            settings.shadows.pcfRadius < 0.0f || settings.shadows.pcfRadius > kMaxShadowPcfRadius) {
            lastError_ = "Invalid shadow settings: " + settings.id;
            return false;
        }
    }

    if (json.contains("flight")) {
        const nlohmann::json& flight = json["flight"];
        settings.allRangeMode = flight.value("mode", "rail") == "all_range";
        settings.flightAreaRadius = flight.value("area_radius", settings.flightAreaRadius);
        settings.flightMinHeight = flight.value("min_height", settings.flightMinHeight);
        settings.flightMaxHeight = flight.value("max_height", settings.flightMaxHeight);
        if (settings.flightAreaRadius <= kMinFlightAreaRadius ||
            settings.flightMinHeight >= settings.flightMaxHeight) {
            lastError_ = "Invalid flight area: " + settings.id;
            return false;
        }
    }

    if (json.contains("rail")) {
        const nlohmann::json& rail = json["rail"];
        settings.railLength = rail.value("length", settings.railLength);
        settings.railPointInterval =
            rail.value("point_interval", settings.railPointInterval);
        settings.railSpeed = rail.value("speed", settings.railSpeed);
        if (rail.contains("lower_branch")) {
            const nlohmann::json& branch = rail["lower_branch"];
            settings.railBranch.isEnabled = branch.value("enabled", false);
            settings.railBranch.startDistance = branch.value("start_distance", settings.railBranch.startDistance);
            settings.railBranch.endDistance = branch.value("end_distance", settings.railBranch.endDistance);
            settings.railBranch.previewDistance = branch.value("preview_distance", settings.railBranch.previewDistance);
            settings.railBranch.selectionOffsetY = branch.value("selection_offset_y", settings.railBranch.selectionOffsetY);
            if (branch.contains("offset")) {
                settings.railBranch.offset = ReadVector3(branch["offset"], settings.railBranch.offset);
            }
        }
        if (rail.contains("height_range")) {
            settings.railHeightRange = ReadHeightRange(rail["height_range"], settings.railHeightRange);
        }
        settings.railLowerHeightRange = settings.railHeightRange;
        if (rail.contains("lower_height_range")) {
            settings.railLowerHeightRange = ReadHeightRange(rail["lower_height_range"], settings.railLowerHeightRange);
        }
        if (rail.contains("height_zones")) {
            for (const nlohmann::json& zoneJson : rail["height_zones"]) {
                RailHeightZoneSettings zone;
                zone.startDistance = zoneJson.at("start_distance").get<float>();
                zone.endDistance = zoneJson.at("end_distance").get<float>();
                zone.isLowerRoute = zoneJson.value("is_lower_route", false);
                zone.range = settings.railHeightRange;
                if (zone.isLowerRoute) { zone.range = settings.railLowerHeightRange; }
                zone.range = ReadHeightRange(zoneJson, zone.range);
                settings.railHeightZones.push_back(zone);
            }
        }
        if (rail.contains("control_points") &&
            rail["control_points"].is_array()) {
            for (const nlohmann::json& point : rail["control_points"]) {
                settings.railControlPoints.push_back(ReadVector3(point, {}));
            }
        }
    }
    if (json.contains("opening")) {
        const auto& opening = json.at("opening");
        const auto& points = opening.at("control_points");
        const auto& bossPosition = opening.at("boss_position");
        settings.opening.bossSpawnDistance = opening.at("boss_spawn_distance").get<float>();
        settings.opening.shieldPracticeDistance = opening.value("shield_practice_distance", settings.opening.bossSpawnDistance);
        settings.opening.retreatDistance = opening.at("retreat_distance").get<float>();
        if (!points.is_array() || points.size() < 4 || !bossPosition.is_array() || bossPosition.size() != 3 ||
            !std::isfinite(settings.opening.bossSpawnDistance) || !std::isfinite(settings.opening.retreatDistance) ||
            settings.opening.bossSpawnDistance < 0.0f ||
            !std::isfinite(settings.opening.shieldPracticeDistance) ||
            settings.opening.shieldPracticeDistance < settings.opening.bossSpawnDistance ||
            settings.opening.shieldPracticeDistance >= settings.opening.retreatDistance ||
            settings.opening.retreatDistance <= settings.opening.bossSpawnDistance) {
            lastError_ = "Invalid opening settings: " + settings.id;
            return false;
        }
        for (const auto& point : points) {
            if (!point.is_array() || point.size() != 3) {
                lastError_ = "Invalid opening rail point: " + settings.id;
                return false;
            }
            settings.opening.railControlPoints.push_back(ReadVector3(point, {}));
        }
        settings.opening.bossPosition = ReadVector3(bossPosition, {});
    }
    if (json.contains("ruins_branch")) {
        const auto& branch = json.at("ruins_branch");
        settings.ruinsBranch.isEnabled = branch.value("enabled", false);
        settings.ruinsBranch.isForced = branch.value("forced", false);
        settings.ruinsBranch.startDistance = branch.at("start_distance").get<float>();
        settings.ruinsBranch.endDistance = branch.at("end_distance").get<float>();
        settings.ruinsBranch.previewDistance = branch.value("preview_distance", settings.ruinsBranch.previewDistance);
        settings.ruinsBranch.selectionOffsetX = branch.value("selection_offset_x", settings.ruinsBranch.selectionOffsetX);
        for (const auto& point : branch.at("control_points")) {
            if (!point.is_array() || point.size() != 3) {
                lastError_ = "Invalid ruins branch control point: " + settings.id;
                return false;
            }
            settings.ruinsBranch.controlPoints.push_back(ReadVector3(point, {}));
        }
    }
    if (json.contains("camera_rail")) {
        for (const auto& point : json.at("camera_rail").at("points")) {
            CameraRailPoint cameraPoint;
            cameraPoint.distance = point.at("distance").get<float>();
            const auto& offset = point.at("offset");
            if (!offset.is_array() || offset.size() != 3) {
                lastError_ = "Camera rail offset requires three coordinates: " + settings.id;
                return false;
            }
            cameraPoint.offset = ReadVector3(offset, {});
            settings.cameraRailPoints.push_back(cameraPoint);
        }
        if (!CameraRail::IsValid(settings.cameraRailPoints)) {
            lastError_ = "Invalid camera rail points (requires four ordered points and zero end offsets): " + settings.id;
            return false;
        }
    }
    if (json.contains("boss")) {
        const nlohmann::json& boss = json["boss"];
        settings.bossType = boss.value("type", settings.bossType);
        settings.bossSpawnDistance =
            boss.value("spawn_distance", settings.bossSpawnDistance);
        settings.bossRailAutoExtension =
            boss.value("rail_auto_extension", settings.bossRailAutoExtension);
        settings.bossRailExtensionBuffer =
            boss.value("rail_extension_buffer", settings.bossRailExtensionBuffer);
        if (boss.contains("position")) {
            settings.bossPosition =
                ReadVector3(boss["position"], settings.bossPosition);
        }
    }
    if (json.contains("environment")) {
        const nlohmann::json& environment = json["environment"];
        settings.skybox = environment.value("skybox", settings.skybox);
        settings.bgm = environment.value("bgm", settings.bgm);
        settings.floorTexture =
            environment.value("floor_texture", settings.floorTexture);
        settings.floorEnabled =
            environment.value("floor_enabled", settings.floorEnabled);
        settings.floorHeight =
            environment.value("floor_height", settings.floorHeight);
    }
    if (json.contains("swarm_wave_distances")) {
        settings.swarmWaveDistances =
            json["swarm_wave_distances"].get<std::vector<float>>();
    }
    if (json.contains("recovery_items")) {
        for (const nlohmann::json& position : json["recovery_items"]) {
            settings.recoveryItemPositions.push_back(
                ReadVector3(position, {}));
        }
    }
    if (json.contains("recovery_item_distances")) {
        settings.recoveryItemDistances =
            json["recovery_item_distances"].get<std::vector<float>>();
    }
    if (json.contains("save_point_distances")) {
        settings.savePointDistances = json["save_point_distances"].get<std::vector<float>>();
    }
    for (float distance : settings.savePointDistances) {
        if (!std::isfinite(distance) || distance <= 0.0f || distance > settings.railLength
            || settings.allRangeMode) {
            lastError_ = "Invalid save point distance: " + settings.id;
            return false;
        }
    }
    if (json.contains("electric_gate_cycle")) {
        const nlohmann::json& cycle = json["electric_gate_cycle"];
        if (!cycle.is_object()) {
            lastError_ = "Invalid electric_gate_cycle: " + settings.id;
            return false;
        }
        const char* fieldNames[] = { "off_duration_seconds", "warning_duration_seconds",
            "on_duration_seconds", "initial_phase_seconds" };
        for (const char* fieldName : fieldNames) {
            if (cycle.contains(fieldName) && !cycle[fieldName].is_number()) {
                lastError_ = "Invalid electric_gate_cycle." + std::string(fieldName) + ": " + settings.id;
                return false;
            }
        }
        settings.electricGateCycle.offDurationSeconds = cycle.value("off_duration_seconds", settings.electricGateCycle.offDurationSeconds);
        settings.electricGateCycle.warningDurationSeconds = cycle.value("warning_duration_seconds", settings.electricGateCycle.warningDurationSeconds);
        settings.electricGateCycle.onDurationSeconds = cycle.value("on_duration_seconds", settings.electricGateCycle.onDurationSeconds);
        settings.electricGateCycle.initialPhaseSeconds = cycle.value("initial_phase_seconds", settings.electricGateCycle.initialPhaseSeconds);
    }
    if (!settings.electricGateCycle.IsValid()) {
        lastError_ = "Invalid electric_gate_cycle (off_duration_seconds, warning_duration_seconds, "
            "on_duration_seconds, initial_phase_seconds): " + settings.id;
        return false;
    }
    if (json.contains("electric_gate_distances")) {
        settings.electricGateDistances = json["electric_gate_distances"].get<std::vector<float>>();
    }
    for (float distance : settings.electricGateDistances) {
        if (!std::isfinite(distance) || distance <= 0.0f || distance > settings.railLength || settings.allRangeMode) {
            lastError_ = "Invalid electric gate distance: " + settings.id;
            return false;
        }
    }
    if (json.contains("paint_enemy_distances")) {
        settings.paintEnemyDistances =
            json["paint_enemy_distances"].get<std::vector<float>>();
    }

    if (settings.id.empty() || settings.layoutFile.empty()) {
        lastError_ = "Stage id or layout is missing: " + settingsPath;
        return false;
    }
    if (settings.railLength <= 0.0f || settings.railPointInterval <= 0.0f) {
        lastError_ = "Invalid rail settings: " + settings.id;
        return false;
    }
    if (!settings.railControlPoints.empty() &&
        settings.railControlPoints.size() < 4) {
        lastError_ = "Rail requires at least four control points: " + settings.id;
        return false;
    }
    if (settings.railBranch.isEnabled &&
        (settings.allRangeMode || !settings.railBranch.IsValid(settings.railLength))) {
        lastError_ = "Invalid lower rail branch: " + settings.id;
        return false;
    }
    if (settings.ruinsBranch.isEnabled && (settings.allRangeMode ||
        !settings.ruinsBranch.IsValid(settings.railLength) ||
        (settings.railBranch.isEnabled && settings.ruinsBranch.startDistance <= settings.railBranch.endDistance) ||
        settings.ruinsBranch.endDistance >= settings.bossSpawnDistance)) {
        lastError_ = "Invalid ruins branch: " + settings.id;
        return false;
    }
    if (!settings.railHeightRange.IsValid() || !settings.railLowerHeightRange.IsValid()) {
        lastError_ = "Invalid rail height range: " + settings.id;
        return false;
    }
    for (const RailHeightZoneSettings& zone : settings.railHeightZones) {
        if (!std::isfinite(zone.startDistance) || !std::isfinite(zone.endDistance) ||
            zone.startDistance < 0.0f || zone.endDistance <= zone.startDistance ||
            zone.endDistance > settings.railLength || !zone.range.IsValid()) {
            lastError_ = "Invalid rail height zone: " + settings.id;
            return false;
        }
    }
    if (settings.bossSpawnDistance > settings.railLength) {
        lastError_ = "Boss distance exceeds rail length: " + settings.id;
        return false;
    }
    if (settings.bossRailExtensionBuffer < 0.0f) {
        lastError_ = "Boss rail extension buffer is negative: " + settings.id;
        return false;
    }
    if (!std::filesystem::exists(settings.layoutFile)) {
        lastError_ = "Stage layout not found: " + settings.layoutFile;
        return false;
    }
    return true;
}
