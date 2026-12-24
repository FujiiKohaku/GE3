#include "LevelDataLoader.h"

#include <cassert>
#include <algorithm>
#include <fstream>
#include <cmath>
#include "Engine/Logger/Logger.h"
#include "Engine/Math/MathUtility.h"

namespace {
constexpr float kDashMinActivationDistance = 50.0f;
constexpr float kDashMaxActivationDistance = 500.0f;
constexpr float kDashMinForwardOffset = 50.0f;
constexpr float kDashMaxForwardOffset = 150.0f;
constexpr float kDashMinPhaseSeconds = 0.1f;
constexpr float kDashMaxLongPhaseSeconds = 5.0f;
constexpr float kDashMinLockSeconds = 0.2f;
constexpr float kDashMaxShortPhaseSeconds = 3.0f;
constexpr float kDashMinSpeed = 50.0f;
constexpr float kDashMaxSpeed = 500.0f;
constexpr float kDashMinDistance = 50.0f;
constexpr float kDashMaxDistance = 300.0f;
constexpr float kDashMinHp = 1.0f;
constexpr float kDashMaxHp = 100.0f;
constexpr double kDashMinDamage = 1.0;
constexpr double kDashMaxDamage = 10.0;

constexpr float kStrafeMinActivationDistance = 10.0f;
constexpr float kStrafeMaxActivationDistance = 500.0f;
constexpr float kStrafeMinDurationSeconds = 1.0f;
constexpr float kStrafeMaxDurationSeconds = 20.0f;
constexpr float kStrafeMinForwardOffset = 10.0f;
constexpr float kStrafeMaxForwardOffset = 150.0f;
constexpr float kStrafeMaxPositionOffset = 80.0f;
constexpr float kStrafeMinSideDistance = 40.0f;
constexpr float kStrafeMaxSideDistance = 200.0f;
constexpr float kStrafeMaxFireProgress = 0.9f;
constexpr double kStrafeMinShotCount = 1.0;
constexpr double kStrafeMaxShotCount = 8.0;
constexpr float kStrafeDefaultFireStartProgress = 0.25f;
constexpr float kStrafeDefaultFireEndProgress = 0.75f;

constexpr float kPaceMinActivationDistance = 10.0f;
constexpr float kPaceMaxActivationDistance = 500.0f;
constexpr float kPaceMinPhaseDurationSeconds = 0.1f;
constexpr float kPaceMaxPhaseDurationSeconds = 30.0f;
constexpr float kPaceMaxHoldDurationSeconds = 120.0f;
constexpr float kPaceMinForwardOffset = 10.0f;
constexpr float kPaceMaxForwardOffset = 150.0f;
constexpr float kPaceMaxPositionOffset = 80.0f;
constexpr float kPaceMaxSwayAmplitude = 40.0f;
constexpr float kPaceMinSwayPeriodSeconds = 0.1f;
constexpr float kPaceMaxSwayPeriodSeconds = 60.0f;
constexpr float kPaceMinSideTravelDistance = 40.0f;
constexpr float kPaceMaxSideTravelDistance = 500.0f;

constexpr double kLoopMinCount = 1.0;
constexpr double kLoopMaxCount = 16.0;
constexpr double kLoopMaxSpawnIntervalSeconds = 10.0;
constexpr double kLoopMinActivationDistance = 40.0;
constexpr double kLoopMaxActivationDistance = 150.0;
constexpr float kLoopMinPhaseSeconds = 1.0f;
constexpr float kLoopMaxEntryExitSeconds = 20.0f;
constexpr float kLoopMaxLoopSeconds = 30.0f;
constexpr float kLoopMinRadius = 2.0f;
constexpr float kLoopMaxRadius = 50.0f;

constexpr double kMinEnemyLevel = 1.0;
constexpr double kMaxEnemyLevel = 3.0;

constexpr int kSwarmMinFormation = -1;
constexpr int kSwarmMaxFormation = 5;
constexpr int kSwarmMinCount = 1;
constexpr int kSwarmMaxCount = 18;
constexpr float kSwarmMaxHeightOffset = 80.0f;
constexpr float kSwarmMinForwardDistance = 10.0f;
constexpr float kSwarmMaxForwardDistance = 300.0f;
constexpr float kSwarmMinCrossingSpeed = 1.0f;
constexpr float kSwarmMaxCrossingSpeed = 100.0f;
float ReadEnemyNumber(const nlohmann::json& SettingsJson, const char* name,
    float defaultValue, float minimum, float maximum, const char* enemyName)
{
    if (!SettingsJson.contains(name)) { return defaultValue; }
    const nlohmann::json& valueJson = SettingsJson[name];
    if (valueJson.is_number()) {
        const double value = valueJson.get<double>();
        if (std::isfinite(value) && value >= minimum && value <= maximum) {
            return static_cast<float>(value);
        }
    }
    Logger::Warning(std::string("Invalid ") + enemyName + " " + name + "; using default");
    return defaultValue;
}

float ReadPaceEnemyNumber(const nlohmann::json& SettingsJson, const char* name,
    float defaultValue, float minimum, float maximum)
{
    return ReadEnemyNumber(SettingsJson, name, defaultValue, minimum, maximum, "PaceEnemy");
}

LevelData::DashEnemySpawnData ReadDashEnemySettings(const nlohmann::json& objectJson)
{
    LevelData::DashEnemySpawnData settings;
    if (!objectJson.contains("dashEnemy")) { return settings; }
    const auto& json = objectJson["dashEnemy"];
    if (!json.is_object()) { Logger::Warning("Invalid DASHENEMY settings; using defaults"); return settings; }
    const auto read = [&](const char* key, float& value, float minimum, float maximum) {
        value = ReadEnemyNumber(json, key, value, minimum, maximum, "DASHENEMY");
    };
    read("activationDistance", settings.activationDistance, kDashMinActivationDistance, kDashMaxActivationDistance);
    read("forwardOffset", settings.forwardOffset, kDashMinForwardOffset, kDashMaxForwardOffset);
    read("entrySeconds", settings.entrySeconds, kDashMinPhaseSeconds, kDashMaxLongPhaseSeconds);
    read("trackingSeconds", settings.trackingSeconds, kDashMinPhaseSeconds, kDashMaxLongPhaseSeconds);
    read("lockSeconds", settings.lockSeconds, kDashMinLockSeconds, kDashMaxShortPhaseSeconds);
    read("dashSpeed", settings.dashSpeed, kDashMinSpeed, kDashMaxSpeed);
    read("dashDistance", settings.dashDistance, kDashMinDistance, kDashMaxDistance);
    read("recoverySeconds", settings.recoverySeconds, kDashMinPhaseSeconds, kDashMaxLongPhaseSeconds);
    read("exitSeconds", settings.exitSeconds, kDashMinPhaseSeconds, kDashMaxShortPhaseSeconds);
    read("hp", settings.hp, kDashMinHp, kDashMaxHp);
    if (json.contains("damage")) {
        const auto& damage = json["damage"];
        if (damage.is_number_integer() && damage.get<double>() >= kDashMinDamage && damage.get<double>() <= kDashMaxDamage) {
            settings.damage = damage.get<int>();
        } else { Logger::Warning("Invalid DASHENEMY damage; using default"); }
    }
    return settings;
}

LevelData::StrafeEnemySpawnData ReadStrafeEnemySettings(const nlohmann::json& objectJson)
{
    LevelData::StrafeEnemySpawnData settings;
    if (!objectJson.contains("strafeEnemy")) { return settings; }
    const nlohmann::json& SettingsJson = objectJson["strafeEnemy"];
    if (!SettingsJson.is_object()) { Logger::Warning("Invalid strafeEnemy settings; using defaults"); return settings; }
    if (SettingsJson.contains("entrySide")) {
        const nlohmann::json& sideJson = SettingsJson["entrySide"];
        if (sideJson.is_string() && sideJson.get<std::string>() == "left") { settings.isEnteringFromLeft = true; }
        else if (!sideJson.is_string() || sideJson.get<std::string>() != "right") {
            Logger::Warning("Invalid StrafeEnemy entrySide; using right");
        }
    }
    settings.activationDistance = ReadEnemyNumber(SettingsJson, "activationDistance", settings.activationDistance, kStrafeMinActivationDistance, kStrafeMaxActivationDistance, "StrafeEnemy");
    settings.durationSeconds = ReadEnemyNumber(SettingsJson, "durationSeconds", settings.durationSeconds, kStrafeMinDurationSeconds, kStrafeMaxDurationSeconds, "StrafeEnemy");
    settings.forwardOffset = ReadEnemyNumber(SettingsJson, "forwardOffset", settings.forwardOffset, kStrafeMinForwardOffset, kStrafeMaxForwardOffset, "StrafeEnemy");
    settings.offsetX = ReadEnemyNumber(SettingsJson, "offsetX", settings.offsetX, -kStrafeMaxPositionOffset, kStrafeMaxPositionOffset, "StrafeEnemy");
    settings.offsetY = ReadEnemyNumber(SettingsJson, "offsetY", settings.offsetY, -kStrafeMaxPositionOffset, kStrafeMaxPositionOffset, "StrafeEnemy");
    settings.sideDistance = ReadEnemyNumber(SettingsJson, "sideDistance", settings.sideDistance, kStrafeMinSideDistance, kStrafeMaxSideDistance, "StrafeEnemy");
    const auto readEndpoint = [&](const char* key) -> std::optional<Vector3> {
        const auto point = SettingsJson.find(key);
        if (point == SettingsJson.end() || !point->is_array() || point->size() != 3) return std::nullopt;
        if (!std::all_of(point->begin(), point->end(), [](const auto& value) { return value.is_number(); })) return std::nullopt;
        const Vector3 value{(*point)[0].get<float>(), (*point)[1].get<float>(), (*point)[2].get<float>()};
        if (!std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z)) return std::nullopt;
        return value;
    };
    const auto entryPoint = readEndpoint("entryPoint");
    const auto exitPoint = readEndpoint("exitPoint");
    if (entryPoint && exitPoint) settings.endpoints = LevelData::StrafeEnemySpawnData::Endpoints{*entryPoint, *exitPoint};
    settings.fireStartProgress = ReadEnemyNumber(SettingsJson, "fireStartProgress", settings.fireStartProgress, 0.0f, kStrafeMaxFireProgress, "StrafeEnemy");
    settings.fireEndProgress = ReadEnemyNumber(SettingsJson, "fireEndProgress", settings.fireEndProgress, 0.0f, kStrafeMaxFireProgress, "StrafeEnemy");
    if (SettingsJson.contains("shotCount")) {
        const nlohmann::json& countJson = SettingsJson["shotCount"];
        if (countJson.is_number_integer() && countJson.get<double>() >= kStrafeMinShotCount && countJson.get<double>() <= kStrafeMaxShotCount) {
            settings.shotCount = countJson.get<int>();
        } else { Logger::Warning("Invalid StrafeEnemy shotCount; using 3"); }
    }
    if (settings.fireEndProgress < settings.fireStartProgress ||
        (settings.shotCount > 1 && settings.fireEndProgress == settings.fireStartProgress)) {
        Logger::Warning("Invalid StrafeEnemy firing window; using 0.25..0.75");
        settings.fireStartProgress = kStrafeDefaultFireStartProgress;
        settings.fireEndProgress = kStrafeDefaultFireEndProgress;
    }
    return settings;
}

LevelData::PaceEnemySpawnData ReadPaceEnemySettings(const nlohmann::json& objectJson)
{
    LevelData::PaceEnemySpawnData settings;
    if (!objectJson.contains("paceEnemy")) { return settings; }
    const nlohmann::json& SettingsJson = objectJson["paceEnemy"];
    if (!SettingsJson.is_object()) {
        Logger::Warning("Invalid paceEnemy settings; using defaults");
        return settings;
    }
    if (SettingsJson.contains("entrySide")) {
        const nlohmann::json& sideJson = SettingsJson["entrySide"];
        if (sideJson.is_string() && sideJson.get<std::string>() == "left") {
            settings.isEnteringFromLeft = true;
        } else if (!sideJson.is_string() || sideJson.get<std::string>() != "right") {
            Logger::Warning("Invalid PaceEnemy entrySide; using right");
        }
    }
    settings.activationDistance = ReadPaceEnemyNumber(SettingsJson, "activationDistance", settings.activationDistance, kPaceMinActivationDistance, kPaceMaxActivationDistance);
    settings.entryDurationSeconds = ReadPaceEnemyNumber(SettingsJson, "entryDurationSeconds", settings.entryDurationSeconds, kPaceMinPhaseDurationSeconds, kPaceMaxPhaseDurationSeconds);
    settings.holdDurationSeconds = ReadPaceEnemyNumber(SettingsJson, "holdDurationSeconds", settings.holdDurationSeconds, 0.0f, kPaceMaxHoldDurationSeconds);
    settings.exitDurationSeconds = ReadPaceEnemyNumber(SettingsJson, "exitDurationSeconds", settings.exitDurationSeconds, kPaceMinPhaseDurationSeconds, kPaceMaxPhaseDurationSeconds);
    settings.forwardOffset = ReadPaceEnemyNumber(SettingsJson, "forwardOffset", settings.forwardOffset, kPaceMinForwardOffset, kPaceMaxForwardOffset);
    settings.offsetX = ReadPaceEnemyNumber(SettingsJson, "offsetX", settings.offsetX, -kPaceMaxPositionOffset, kPaceMaxPositionOffset);
    settings.offsetY = ReadPaceEnemyNumber(SettingsJson, "offsetY", settings.offsetY, -kPaceMaxPositionOffset, kPaceMaxPositionOffset);
    settings.swayAmplitude = ReadPaceEnemyNumber(SettingsJson, "swayAmplitude", settings.swayAmplitude, 0.0f, kPaceMaxSwayAmplitude);
    settings.swayPeriodSeconds = ReadPaceEnemyNumber(SettingsJson, "swayPeriodSeconds", settings.swayPeriodSeconds, kPaceMinSwayPeriodSeconds, kPaceMaxSwayPeriodSeconds);
    settings.sideTravelDistance = ReadPaceEnemyNumber(SettingsJson, "sideTravelDistance", settings.sideTravelDistance, kPaceMinSideTravelDistance, kPaceMaxSideTravelDistance);
    return settings;
}

LevelData::LoopEnemySpawnData ReadLoopEnemySettings(const nlohmann::json& objectJson)
{
    LevelData::LoopEnemySpawnData settings;
    if (!objectJson.contains("loopEnemy")) { return settings; }
    const nlohmann::json& SettingsJson = objectJson["loopEnemy"];
    if (!SettingsJson.is_object()) {
        Logger::Warning("Invalid loopEnemy settings; using defaults");
        return settings;
    }
    if (SettingsJson.contains("count")) {
        const nlohmann::json& countJson = SettingsJson["count"];
        if (countJson.is_number_integer() && countJson.get<double>() >= kLoopMinCount && countJson.get<double>() <= kLoopMaxCount) {
            settings.count = countJson.get<int>();
        } else { Logger::Warning("Invalid LoopEnemy count; expected integer 1..16, using 1"); }
    }
    if (SettingsJson.contains("entrySide")) {
        const nlohmann::json& sideJson = SettingsJson["entrySide"];
        if (sideJson.is_string() && sideJson.get<std::string>() == "left") {
            settings.isEnteringFromLeft = true;
        } else if (!sideJson.is_string() || sideJson.get<std::string>() != "right") {
            Logger::Warning("Invalid LoopEnemy entrySide; expected left or right, using right");
        }
    }
    if (SettingsJson.contains("spawnIntervalSeconds")) {
        const nlohmann::json& intervalJson = SettingsJson["spawnIntervalSeconds"];
        if (intervalJson.is_number() && std::isfinite(intervalJson.get<double>()) &&
            intervalJson.get<double>() >= 0.0 && intervalJson.get<double>() <= kLoopMaxSpawnIntervalSeconds) {
            settings.spawnIntervalSeconds = intervalJson.get<float>();
        } else { Logger::Warning("Invalid LoopEnemy spawnIntervalSeconds; expected 0..10, using 0.6"); }
    }
    if (SettingsJson.contains("activationDistance")) {
        const nlohmann::json& distanceJson = SettingsJson["activationDistance"];
        if (distanceJson.is_number() && std::isfinite(distanceJson.get<double>()) &&
            distanceJson.get<double>() >= kLoopMinActivationDistance && distanceJson.get<double>() <= kLoopMaxActivationDistance) {
            settings.activationDistance = distanceJson.get<float>();
        } else { Logger::Warning("Invalid LoopEnemy activationDistance; expected 40..150, using 120"); }
    }
    settings.entrySeconds = ReadEnemyNumber(SettingsJson, "entrySeconds", settings.entrySeconds, kLoopMinPhaseSeconds, kLoopMaxEntryExitSeconds, "LoopEnemy");
    settings.loopSeconds = ReadEnemyNumber(SettingsJson, "loopSeconds", settings.loopSeconds, kLoopMinPhaseSeconds, kLoopMaxLoopSeconds, "LoopEnemy");
    settings.exitSeconds = ReadEnemyNumber(SettingsJson, "exitSeconds", settings.exitSeconds, kLoopMinPhaseSeconds, kLoopMaxEntryExitSeconds, "LoopEnemy");
    settings.horizontalRadius = ReadEnemyNumber(SettingsJson, "horizontalRadius", settings.horizontalRadius, kLoopMinRadius, kLoopMaxRadius, "LoopEnemy");
    settings.verticalRadius = ReadEnemyNumber(SettingsJson, "verticalRadius", settings.verticalRadius, kLoopMinRadius, kLoopMaxRadius, "LoopEnemy");
    return settings;
}

int ReadEnemyLevel(const nlohmann::json& objectJson)
{
    constexpr int kDefaultEnemyLevel = 2;
    if (!objectJson.contains("level")) {
        return kDefaultEnemyLevel;
    }
    const nlohmann::json& level = objectJson["level"];
    if (level.is_number_integer()) {
        const double levelValue = level.get<double>();
        if (levelValue >= kMinEnemyLevel && levelValue <= kMaxEnemyLevel) {
            return level.get<int>();
        }
    }
    Logger::Warning("Invalid enemy level for " + objectJson.value("name", std::string("unnamed")) +
        "; using level 2");
    return kDefaultEnemyLevel;
}
}

LevelData LevelDataLoader::Load(const std::string& filePath)
{
    std::ifstream file(filePath);

    if (file.fail()) {
        assert(false);
    }

    nlohmann::json jsonData;
    file >> jsonData;

    LevelData levelData;
    if (const auto waves = jsonData.find("swarmWaves"); waves != jsonData.end() && waves->is_array()) {
        auto& loaded = levelData.swarmWaves.emplace();
        for (const auto& entry : *waves) {
            if (!entry.is_object()) continue;
            LevelData::SwarmWaveData wave;
            const auto distance = entry.find("distance");
            if (distance == entry.end() || !distance->is_number()) continue;
            wave.distance = distance->get<float>();
            if (!std::isfinite(wave.distance) || wave.distance < 0.0f) continue;
            const auto readInt = [&](const char* key, int fallback, int min, int max) {
                const auto value = entry.find(key);
                if (value == entry.end() || !value->is_number_integer()) return fallback;
                const double number = value->get<double>();
                return number >= min && number <= max ? static_cast<int>(number) : fallback;
            };
            wave.formation = readInt("formation", wave.formation, kSwarmMinFormation, kSwarmMaxFormation);
            wave.direction = readInt("direction", wave.direction, -1, 1);
            wave.count = readInt("count", wave.count, kSwarmMinCount, kSwarmMaxCount);
            wave.heightOffset = ReadEnemyNumber(entry, "heightOffset", wave.heightOffset, -kSwarmMaxHeightOffset, kSwarmMaxHeightOffset, "SwarmWave");
            wave.forwardDistance = ReadEnemyNumber(entry, "forwardDistance", wave.forwardDistance, kSwarmMinForwardDistance, kSwarmMaxForwardDistance, "SwarmWave");
            wave.crossingSpeed = ReadEnemyNumber(entry, "crossingSpeed", wave.crossingSpeed, kSwarmMinCrossingSpeed, kSwarmMaxCrossingSpeed, "SwarmWave");
            loaded.push_back(wave);
        }
        std::stable_sort(loaded.begin(), loaded.end(), [](const auto& a, const auto& b) {
            return a.distance < b.distance;
        });
    }

    if (jsonData.contains("scene")) {
        for (const nlohmann::json& objectJson : jsonData["scene"]) {
            LoadObject(objectJson, levelData);
        }
    }

    return levelData;
}

void LevelDataLoader::LoadObject(const nlohmann::json& objectJson, LevelData& levelData)
{
    bool disabled = false;
    if (objectJson.contains("disabled")) {
        disabled = objectJson["disabled"].get<bool>();
    }

    if (disabled) {
        return;
    }

    if (!objectJson.contains("type")) {
        return;
    }

    std::string typeStr = objectJson["type"].get<std::string>();
    int enemyLevel = 2;
    LevelData::LoopEnemySpawnData loopEnemySettings;
    LevelData::PaceEnemySpawnData paceEnemySettings;
    LevelData::StrafeEnemySpawnData strafeEnemySettings;
    LevelData::DashEnemySpawnData dashEnemySettings;
    if (typeStr == "EnemySpawn") {
        if (objectJson.value("file_name", std::string()) == "DASHENEMY") {
            dashEnemySettings = ReadDashEnemySettings(objectJson);
        }
        enemyLevel = ReadEnemyLevel(objectJson);
        if (objectJson.value("file_name", std::string()) == "LoopEnemy") {
            loopEnemySettings = ReadLoopEnemySettings(objectJson);
        }
        if (objectJson.value("file_name", std::string()) == "PaceEnemy") {
            paceEnemySettings = ReadPaceEnemySettings(objectJson);
        }
        if (objectJson.value("file_name", std::string()) == "StrafeEnemy") {
            strafeEnemySettings = ReadStrafeEnemySettings(objectJson);
        }
    }
    if (typeStr == "PlayerSpawn") {
        LevelData::PlayerSpawnData spawnData {};

        if (objectJson.contains("transform")) {
            const nlohmann::json& transform = objectJson["transform"];

            if (transform.contains("translation")) {
                spawnData.translation.x = transform["translation"][0].get<float>();
                spawnData.translation.y = transform["translation"][2].get<float>();
                spawnData.translation.z = transform["translation"][1].get<float>();
            }

            if (transform.contains("rotation")) {
                const float degreeToRadian = MathUtility::kDegreesToRadians;
                spawnData.rotation.x = -transform["rotation"][0].get<float>() * degreeToRadian;
                spawnData.rotation.y = -transform["rotation"][2].get<float>() * degreeToRadian;
                spawnData.rotation.z = -transform["rotation"][1].get<float>() * degreeToRadian;
            }
        }

        levelData.playerSpawns.push_back(spawnData);
        return;
    }
    else if (typeStr == "EnemySpawn") {
        LevelData::EnemySpawnData spawnData {};
        spawnData.enemyLevel = enemyLevel;
        spawnData.loopEnemy = loopEnemySettings;
        spawnData.paceEnemy = paceEnemySettings;
        spawnData.strafeEnemy = strafeEnemySettings;
        spawnData.dashEnemy = dashEnemySettings;

        if (objectJson.contains("file_name")) {
            spawnData.fileName = objectJson["file_name"].get<std::string>();
        }

        if (objectJson.contains("transform")) {
            const nlohmann::json& transform = objectJson["transform"];

            if (transform.contains("translation")) {
                spawnData.translation.x = transform["translation"][0].get<float>();
                spawnData.translation.y = transform["translation"][2].get<float>();
                spawnData.translation.z = transform["translation"][1].get<float>();
            }

            if (transform.contains("rotation")) {
                const float degreeToRadian = MathUtility::kDegreesToRadians;
                spawnData.rotation.x = -transform["rotation"][0].get<float>() * degreeToRadian;
                spawnData.rotation.y = -transform["rotation"][2].get<float>() * degreeToRadian;
                spawnData.rotation.z = -transform["rotation"][1].get<float>() * degreeToRadian;
            }
        }

        levelData.enemies.push_back(spawnData);
    }

    LevelData::ObjectData objectData;
    objectData.enemyLevel = enemyLevel;
    objectData.loopEnemy = loopEnemySettings;
    objectData.paceEnemy = paceEnemySettings;
    objectData.strafeEnemy = strafeEnemySettings;
    objectData.dashEnemy = dashEnemySettings;

    objectData.type = objectJson["type"].get<std::string>();

    if (objectJson.contains("name")) {
        objectData.name = objectJson["name"].get<std::string>();
    }

    if (objectJson.contains("file_name")) {
        objectData.fileName = objectJson["file_name"].get<std::string>();
    }

    if (objectJson.contains("transform")) {
        const nlohmann::json& transform = objectJson["transform"];

        if (transform.contains("translation")) {
            objectData.translation.x = transform["translation"][0].get<float>();
            objectData.translation.y = transform["translation"][2].get<float>();
            objectData.translation.z = transform["translation"][1].get<float>();
        }

        if (transform.contains("rotation")) {
            objectData.rotation.x = -transform["rotation"][0].get<float>();
            objectData.rotation.y = -transform["rotation"][2].get<float>();
            objectData.rotation.z = -transform["rotation"][1].get<float>();
        }

        if (transform.contains("scale")) {
            objectData.scale.x = transform["scale"][0].get<float>();
            objectData.scale.y = transform["scale"][2].get<float>();
            objectData.scale.z = transform["scale"][1].get<float>();
        }

        if (transform.contains("scaling")) {
            objectData.scale.x = transform["scaling"][0].get<float>();
            objectData.scale.y = transform["scaling"][2].get<float>();
            objectData.scale.z = transform["scaling"][1].get<float>();
        }
    }

    if (objectJson.contains("disabled")) {
        objectData.disabled = objectJson["disabled"].get<bool>();
    }

    if (objectJson.contains("collider")) {
        const nlohmann::json& collider = objectJson["collider"];
        objectData.collider.exists = true;
        objectData.collider.rotateOffset = collider.value("rotate_offset", false);
        if (collider.contains("type")) {
            objectData.collider.type = collider["type"].get<std::string>();
        }
        if (collider.contains("center")) {
            objectData.collider.center.x = collider["center"][0].get<float>();
            objectData.collider.center.y = collider["center"][2].get<float>();
            objectData.collider.center.z = collider["center"][1].get<float>();
        }
        if (collider.contains("size")) {
            objectData.collider.size.x = collider["size"][0].get<float>();
            objectData.collider.size.y = collider["size"][2].get<float>();
            objectData.collider.size.z = collider["size"][1].get<float>();
        }
    }

    if (objectJson.contains("colliders")) {
        for (const nlohmann::json& colliderJson : objectJson["colliders"]) {
            LevelData::ObjectData::ColliderData colliderData {};
            colliderData.exists = true;
            colliderData.rotateOffset = colliderJson.value("rotate_offset", false);
            colliderData.type = colliderJson.at("type").get<std::string>();
            colliderData.center = {
                colliderJson.at("center")[0].get<float>(),
                colliderJson.at("center")[2].get<float>(),
                colliderJson.at("center")[1].get<float>()
            };
            colliderData.size = {
                colliderJson.at("size")[0].get<float>(),
                colliderJson.at("size")[2].get<float>(),
                colliderJson.at("size")[1].get<float>()
            };
            objectData.colliders.push_back(colliderData);
        }
    }

    if (objectJson.contains("trigger")) {
        const nlohmann::json& trigger = objectJson["trigger"];
        objectData.trigger.exists = true;
        if (trigger.contains("type")) {
            objectData.trigger.type = trigger["type"].get<std::string>();
        }
        if (trigger.contains("name")) {
            objectData.trigger.name = trigger["name"].get<std::string>();
        }
        if (trigger.contains("center")) {
            objectData.trigger.center.x = trigger["center"][0].get<float>();
            objectData.trigger.center.y = trigger["center"][2].get<float>();
            objectData.trigger.center.z = trigger["center"][1].get<float>();
        }
        if (trigger.contains("size")) {
            objectData.trigger.size.x = trigger["size"][0].get<float>();
            objectData.trigger.size.y = trigger["size"][2].get<float>();
            objectData.trigger.size.z = trigger["size"][1].get<float>();
        }
        if (trigger.contains("force")) {
            objectData.trigger.force.x = trigger["force"][0].get<float>();
            objectData.trigger.force.y = trigger["force"][2].get<float>();
            objectData.trigger.force.z = trigger["force"][1].get<float>();
        }
    }

    if (objectJson.contains("hazard")) {
        const nlohmann::json& hazard = objectJson["hazard"];
        objectData.hazard.exists = true;
        if (hazard.contains("type")) {
            objectData.hazard.type = hazard["type"].get<std::string>();
        }
        if (hazard.contains("damage")) {
            objectData.hazard.damage = hazard["damage"].get<int>();
        }
    }

    if (objectJson.contains("gimmick")) {
        const nlohmann::json& gimmick = objectJson["gimmick"];
        objectData.gimmick.exists = true;
        if (gimmick.contains("type")) {
            objectData.gimmick.type = gimmick["type"].get<std::string>();
        }
        if (gimmick.contains("speed")) {
            objectData.gimmick.speed = gimmick["speed"].get<float>();
        }
        if (gimmick.contains("range")) {
            objectData.gimmick.range.x = gimmick["range"][0].get<float>();
            objectData.gimmick.range.y = gimmick["range"][2].get<float>();
            objectData.gimmick.range.z = gimmick["range"][1].get<float>();
        }
        if (gimmick.contains("axis")) {
            objectData.gimmick.axis.x = gimmick["axis"][0].get<float>();
            objectData.gimmick.axis.y = gimmick["axis"][2].get<float>();
            objectData.gimmick.axis.z = gimmick["axis"][1].get<float>();
        }
    }

    if (objectJson.contains("destructible")) {
        const nlohmann::json& destructible = objectJson["destructible"];
        objectData.destructible.exists = true;
        if (destructible.contains("hp")) {
            objectData.destructible.hp = destructible["hp"].get<float>();
        }
    }

    if (objectJson.contains("camera_point")) {
        const nlohmann::json& cam = objectJson["camera_point"];
        objectData.cameraPoint.exists = true;
        if (cam.contains("name")) {
            objectData.cameraPoint.name = cam["name"].get<std::string>();
        }
        if (cam.contains("target")) {
            objectData.cameraPoint.target.x = cam["target"][0].get<float>();
            objectData.cameraPoint.target.y = cam["target"][2].get<float>();
            objectData.cameraPoint.target.z = cam["target"][1].get<float>();
        }
        if (cam.contains("move_time")) {
            objectData.cameraPoint.moveTime = cam["move_time"].get<float>();
        }
    }

    if (objectJson.contains("camera_fov_point")) {
        const nlohmann::json& fovPoint = objectJson["camera_fov_point"];
        objectData.cameraFovPoint.exists = true;
        if (fovPoint.contains("fov")) {
            objectData.cameraFovPoint.fov = fovPoint["fov"].get<float>();
        }
        if (fovPoint.contains("time")) {
            objectData.cameraFovPoint.time = fovPoint["time"].get<float>();
        }
    }

    if (objectJson.contains("patrol_route")) {
        const nlohmann::json& patrol = objectJson["patrol_route"];
        objectData.patrolRoute.exists = true;
        if (patrol.contains("waypoints")) {
            for (const auto& wpJson : patrol["waypoints"]) {
                Vector3 wp;
                wp.x = wpJson[0].get<float>();
                wp.y = wpJson[2].get<float>();
                wp.z = wpJson[1].get<float>();
                objectData.patrolRoute.waypoints.push_back(wp);
            }
        }
    }

    if (objectJson.contains("terrain")) {
        const nlohmann::json& terr = objectJson["terrain"];
        objectData.terrain.exists = true;
        if (terr.contains("file")) {
            objectData.terrain.file = terr["file"].get<std::string>();
        }
        if (terr.contains("width")) {
            objectData.terrain.width = terr["width"].get<float>();
        }
        if (terr.contains("height")) {
            objectData.terrain.height = terr["height"].get<float>();
        }
    }

    if (objectJson.contains("mesh_sync")) {
        objectData.meshSync = objectJson["mesh_sync"].get<bool>();
    }

    levelData.objects.push_back(objectData);

    if (objectJson.contains("children")) {
        for (const nlohmann::json& childJson : objectJson["children"]) {
            LoadObject(childJson, levelData);
        }
    }
}
