#include "App/Scene/Gameplay/GamePlayScene.h"

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS) || defined(USE_IMGUI)
#include "App/Game/Boss/Common/BaseBoss.h"
#include "Engine/EditorManager/EditorManager.h"
#endif

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
#include "App/Game/Boss/Encounter/BossEncounterController.h"
#include "App/Game/Enemy/BaseEnemy.h"
#include "App/Game/Player/Player.h"
#include "Engine/Camera/Camera.h"
#include "Engine/CollisionManager/BoxCollider.h"
#include "Engine/Debug/CrashDumpHandler.h"
#include "Engine/Debug/DebugRenderer.h"
#include "Engine/Development/DevelopmentToolWindow.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/ModelManager.h"

#include <algorithm>
#include <cmath>
#endif

#if defined(ENABLE_DEVELOPMENT_TOOLS)
#include "App/Game/Boss/Encounter/BossEncounterController.h"
#include "App/Game/Player/Player.h"
#include "App/Game/Enemy/StrafeEnemy/StrafeEnemyPath.h"
#include "App/Game/Config/VisualPresetLibrary.h"
#include "Engine/Development/DevelopmentWebPanel.h"
#include "Engine/SceneObjectManager/SceneObjectManager.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/math/MatrixMath.h"
#include "externals/imgui/ImGuizmo.h"

#include <cfloat>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#endif

#ifdef USE_IMGUI
#include "imgui/imgui.h"

namespace {
constexpr float kBossWarningTextRedGreenComponent = 0.2f;
constexpr float kBossHeadHpGreenComponent = 0.6f;
constexpr float kBossHeadHpPanelRed = 0.1f;
constexpr float kBossHeadHpPanelBlue = 0.3f;
constexpr float kBossHpPanelAlpha = 0.4f;
constexpr float kBossHpSeparatorThickness = 2.0f;
constexpr float kCameraFollowEditorStep = 0.01f;
constexpr float kDrawImGuiRailDistanceOffset = 130.0f;
constexpr float kDrawImGuiRailDistanceDefault = 1750.0f;
constexpr int kHpSeparatorRgb = 10;
constexpr int kHpSeparatorAlpha = 255;
}
#endif

#if defined(ENABLE_DEVELOPMENT_TOOLS)
namespace {
using PlacementJson = nlohmann::ordered_json;

struct EnemyPlacementType {
    const char* fileName;
    const char* label;
    const char* icon;
    ImU32 color;
    const char* behavior;
};

constexpr EnemyPlacementType kEnemyPlacementTypes[] = {
    {"NormalEnemy", "通常射撃敵", "N", IM_COL32(109, 194, 255, 255), "プレイヤーに向けて弾を撃つ基本の敵です。"},
    {"TurretEnemy", "固定砲台", "T", IM_COL32(255, 166, 87, 255), "配置した場所に留まり、プレイヤーに向けて射撃します。"},
    {"MoveEnemy", "左右移動敵", "M", IM_COL32(115, 226, 194, 255), "通常は左右に往復します。巡回ポイントがあれば、その経路に沿って移動します。"},
    {"ArmoredEnemy", "装甲敵", "A", IM_COL32(178, 175, 255, 255), "装甲を持つ敵です。巡回ポイントを設定すると、その経路に沿って移動します。"},
    {"DASHENEMY", "突進敵", "D", IM_COL32(255, 137, 147, 255), "プレイヤーを追い、狙いを定めた方向へ一気に突進します。"},
    {"PaceEnemy", "滞空敵", "P", IM_COL32(137, 224, 115, 255), "横から現れ、プレイヤーの近くでしばらく滞空してから離脱します。"},
    {"StrafeEnemy", "横切り射撃敵", "S", IM_COL32(248, 145, 222, 255), "プレイヤーの前を横切りながら弾を撃ちます。"},
    {"LoopEnemy", "旋回飛行敵", "L", IM_COL32(136, 224, 236, 255), "横から進入し、一周旋回してから離脱します。"},
};

// 配置の種類を探す。
const EnemyPlacementType& FindPlacementType(const std::string& fileName)
{
    for (const auto& type : kEnemyPlacementTypes) {
        if (fileName == type.fileName) return type;
    }
    return kEnemyPlacementTypes[0];
}

// 出現の位置を返す。
Vector3 GetSpawnPosition(const PlacementJson& entry)
{
    const auto& position = entry["transform"]["translation"];
    return {position[0].get<float>(), position[2].get<float>(), position[1].get<float>()};
}

// 出現の位置を設定する。
void SetSpawnPosition(PlacementJson& entry, const Vector3& position)
{
    entry["transform"]["translation"] = {position.x, position.z, position.y};
}

struct StrafeRouteField {
    const char* key;
    const char* label;
    float LevelData::StrafeEnemySpawnData::* value;
    float minimum;
    float maximum;
};

constexpr StrafeRouteField kStrafeRouteFields[] = {
    {"activationDistance", "登場の先読み距離", &LevelData::StrafeEnemySpawnData::activationDistance, 10.0f, 500.0f},
    {"forwardOffset", "レール基準の前方距離", &LevelData::StrafeEnemySpawnData::forwardOffset, 10.0f, 150.0f},
    {"offsetY", "レール基準の高さ", &LevelData::StrafeEnemySpawnData::offsetY, -80.0f, 80.0f},
    {"offsetX", "横切る中央の左右オフセット", &LevelData::StrafeEnemySpawnData::offsetX, -80.0f, 80.0f},
    {"sideDistance", "横切る幅の半分", &LevelData::StrafeEnemySpawnData::sideDistance, 40.0f, 200.0f},
    {"durationSeconds", "横切る時間（秒）", &LevelData::StrafeEnemySpawnData::durationSeconds, 1.0f, 20.0f},
};

// 横移動のルートを読み取る。
LevelData::StrafeEnemySpawnData ReadStrafeRoute(const PlacementJson& entry)
{
    LevelData::StrafeEnemySpawnData settings;
    const auto config = entry.find("strafeEnemy");
    if (config == entry.end() || !config->is_object()) return settings;
    const auto side = config->find("entrySide");
    settings.isEnteringFromLeft = side != config->end() && *side == "left";
    for (const auto& field : kStrafeRouteFields) {
        const auto number = config->find(field.key);
        if (number == config->end() || !number->is_number()) continue;
        const float value = number->get<float>();
        if (value >= field.minimum && value <= field.maximum) settings.*field.value = value;
    }
    const auto readEndpoint = [&](const char* key) -> std::optional<Vector3> {
        const auto point = config->find(key);
        if (point == config->end() || !point->is_array() || point->size() != 3) return std::nullopt;
        if (!std::all_of(point->begin(), point->end(), [](const auto& number) { return number.is_number(); })) return std::nullopt;
        const Vector3 value{(*point)[0].get<float>(), (*point)[1].get<float>(), (*point)[2].get<float>()};
        if (!std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z)) return std::nullopt;
        return value;
    };
    const auto entryPoint = readEndpoint("entryPoint");
    const auto exitPoint = readEndpoint("exitPoint");
    if (entryPoint && exitPoint) settings.endpoints = LevelData::StrafeEnemySpawnData::Endpoints{*entryPoint, *exitPoint};
    return settings;
}

// 横移動のルートを保存する。
void SaveStrafeRoute(PlacementJson& entry, const LevelData::StrafeEnemySpawnData& settings)
{
    auto& config = entry["strafeEnemy"];
    if (!config.is_object()) config = PlacementJson::object();
    config["entrySide"] = settings.isEnteringFromLeft ? "left" : "right";
    for (const auto& field : kStrafeRouteFields) {
        config[field.key] = settings.*field.value;
    }
    if (settings.endpoints) {
        const auto& [entryPoint, exitPoint] = *settings.endpoints;
        config["entryPoint"] = {entryPoint.x, entryPoint.y, entryPoint.z};
        config["exitPoint"] = {exitPoint.x, exitPoint.y, exitPoint.z};
    } else {
        config.erase("entryPoint");
        config.erase("exitPoint");
    }
}

// 配置浮動小数点を編集する。
bool EditPlacementFloat(PlacementJson& config, const char* key, const char* label, float fallback,
    float minimum, float maximum)
{
    const auto field = config.find(key);
    float value = field != config.end() && field->is_number() ? field->get<float>() : fallback;
    if (!std::isfinite(value) || value < minimum || value > maximum) value = fallback;
    ImGui::TextUnformatted(label);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::PushID(key);
    const bool changed = ImGui::DragFloat("##Value", &value, 0.25f, minimum, maximum, "%.2f",
        ImGuiSliderFlags_AlwaysClamp) && std::isfinite(value);
    ImGui::PopID();
    if (changed) config[key] = std::clamp(value, minimum, maximum);
    return changed;
}

// 配置整数を読み取る。
int ReadPlacementInt(const PlacementJson& config, const char* key, int fallback, int minimum, int maximum)
{
    const auto field = config.find(key);
    if (field == config.end() || !field->is_number_integer()) return fallback;
    const double value = field->get<double>();
    return value >= minimum && value <= maximum ? static_cast<int>(value) : fallback;
}

// 配置整数を編集する。
bool EditPlacementInt(PlacementJson& config, const char* key, const char* label, int fallback, int minimum, int maximum)
{
    int value = ReadPlacementInt(config, key, fallback, minimum, maximum);
    if (!ImGui::DragInt(label, &value, 1.0f, minimum, maximum, "%d", ImGuiSliderFlags_AlwaysClamp)) return false;
    config[key] = std::clamp(value, minimum, maximum);
    return true;
}

// 登場側面を編集する。
bool EditEntrySide(PlacementJson& config)
{
    const auto side = config.find("entrySide");
    int selected = side != config.end() && *side == "left" ? 0 : 1;
    if (!ImGui::Combo("進入方向", &selected, "左から\0右から\0")) return false;
    config["entrySide"] = selected == 0 ? "left" : "right";
    return true;
}

// 追加敵の設定を描画する。
bool DrawAdditionalEnemySettings(PlacementJson& enemy, const std::string& type)
{
    const char* key = nullptr;
    if (type == "PaceEnemy") key = "paceEnemy";
    else if (type == "LoopEnemy") key = "loopEnemy";
    else if (type == "DASHENEMY") key = "dashEnemy";
    if (!key || !ImGui::CollapsingHeader("登場・飛行設定", ImGuiTreeNodeFlags_DefaultOpen)) return false;

    const auto original = enemy.find(key);
    auto config = original != enemy.end() && original->is_object() ? *original : PlacementJson::object();
    bool changed = false;
    const auto edit = [&](const char* name, const char* label, float fallback, float minimum, float maximum) {
        changed |= EditPlacementFloat(config, name, label, fallback, minimum, maximum);
    };
    if (type == "PaceEnemy") {
        const LevelData::PaceEnemySpawnData defaults;
        changed |= EditEntrySide(config);
        edit("activationDistance", "登場の先読み距離", defaults.activationDistance, 10, 500);
        edit("entryDurationSeconds", "進入時間（秒）", defaults.entryDurationSeconds, 0.1f, 30);
        edit("holdDurationSeconds", "滞空時間（秒）", defaults.holdDurationSeconds, 0, 120);
        edit("exitDurationSeconds", "離脱時間（秒）", defaults.exitDurationSeconds, 0.1f, 30);
        edit("forwardOffset", "レール基準の前方距離", defaults.forwardOffset, 10, 150);
        edit("offsetX", "レール基準の左右位置", defaults.offsetX, -80, 80);
        edit("offsetY", "レール基準の高さ", defaults.offsetY, -80, 80);
        edit("swayAmplitude", "滞空中の揺れ幅", defaults.swayAmplitude, 0, 40);
        edit("swayPeriodSeconds", "揺れの周期（秒）", defaults.swayPeriodSeconds, 0.1f, 60);
        edit("sideTravelDistance", "横からの移動距離", defaults.sideTravelDistance, 40, 500);
    } else if (type == "LoopEnemy") {
        const LevelData::LoopEnemySpawnData defaults;
        changed |= EditEntrySide(config);
        edit("activationDistance", "登場の先読み距離", defaults.activationDistance, 40, 150);
        edit("spawnIntervalSeconds", "各機の出現間隔（秒）", defaults.spawnIntervalSeconds, 0, 10);
        changed |= EditPlacementInt(config, "count", "機数", defaults.count, 1, 16);
        edit("entrySeconds", "進入時間（秒）", defaults.entrySeconds, 1, 20);
        edit("loopSeconds", "一周する時間（秒）", defaults.loopSeconds, 1, 30);
        edit("exitSeconds", "離脱時間（秒）", defaults.exitSeconds, 1, 20);
        edit("horizontalRadius", "旋回の横半径", defaults.horizontalRadius, 2, 50);
        edit("verticalRadius", "旋回の縦半径", defaults.verticalRadius, 2, 50);
    } else {
        const LevelData::DashEnemySpawnData defaults;
        edit("activationDistance", "登場の先読み距離", defaults.activationDistance, 50, 500);
        edit("forwardOffset", "突進前に構える前方距離", defaults.forwardOffset, 50, 150);
        edit("entrySeconds", "進入時間（秒）", defaults.entrySeconds, 0.1f, 5);
        edit("trackingSeconds", "追尾時間（秒）", defaults.trackingSeconds, 0.1f, 5);
        edit("lockSeconds", "狙いを固定する時間（秒）", defaults.lockSeconds, 0.2f, 3);
        edit("dashSpeed", "突進速度", defaults.dashSpeed, 50, 500);
        edit("dashDistance", "突進距離", defaults.dashDistance, 50, 300);
        edit("recoverySeconds", "突進後の待機時間（秒）", defaults.recoverySeconds, 0.1f, 5);
        edit("exitSeconds", "離脱時間（秒）", defaults.exitSeconds, 0.1f, 3);
        edit("hp", "耐久力", defaults.hp, 1, 100);
        changed |= EditPlacementInt(config, "damage", "接触ダメージ", defaults.damage, 1, 10);
    }
    if (changed) enemy[key] = std::move(config);
    return changed;
}

// 群れ波一覧を読み取る。
PlacementJson ReadSwarmWaveList(const PlacementJson& layout, const std::vector<float>& legacyDistances)
{
    auto waves = PlacementJson::array();
    if (const auto saved = layout.find("swarmWaves"); saved != layout.end() && saved->is_array()) {
        for (const auto& wave : *saved) {
            if (wave.is_object()) waves.push_back(wave);
        }
    } else {
        for (const float distance : legacyDistances) {
            waves.push_back({{"distance", distance}});
        }
    }
    return waves;
}

// 敵の種類に対応する配置設定のJSONキーを返す。
const char* CodexSettingsKey(const std::string& type)
{
    if (type == "StrafeEnemy") return "strafeEnemy";
    if (type == "PaceEnemy") return "paceEnemy";
    if (type == "LoopEnemy") return "loopEnemy";
    if (type == "DASHENEMY") return "dashEnemy";
    return nullptr;
}

// 3D座標のX・Y・Z成分を配置用のJSONに変換する。
PlacementJson CodexPoint(const Vector3& point)
{
    return {{"x", point.x}, {"y", point.y}, {"z", point.z}};
}

// Codexフィールドを組み立てる。
PlacementJson BuildCodexFields(const PlacementJson& target, const std::string& type, bool wave, float railLength)
{
    PlacementJson fields = PlacementJson::object();
    const char* settingsKey = CodexSettingsKey(type);
    const auto config = settingsKey ? target.find(settingsKey) : target.end();
    const auto& data = config != target.end() && config->is_object() ? *config : target;
    const auto number = [&](const char* key, double fallback, double min, double max, bool integer = false) {
        const auto value = data.find(key);
        double current = value != data.end() && (integer ? value->is_number_integer() : value->is_number())
            ? value->get<double>() : fallback;
        if (!std::isfinite(current) || current < min || current > max) current = fallback;
        fields[key] = {{"current", current}, {"min", min}, {"max", max}, {"kind", integer ? "integer" : "number"}};
    };
    const auto side = [&] {
        fields["entrySide"] = {{"current", data.value("entrySide", PlacementJson("right"))}, {"kind", "side"}};
    };
    if (wave) {
        const LevelData::SwarmWaveData defaults;
        number("distance", 0, 0, (std::max)(1.0f, railLength));
        number("formation", defaults.formation, -1, 5, true);
        number("direction", defaults.direction, -1, 1, true);
        number("count", defaults.count, 1, 18, true);
        number("heightOffset", defaults.heightOffset, -80, 80);
        number("forwardDistance", defaults.forwardDistance, 10, 300);
        number("crossingSpeed", defaults.crossingSpeed, 1, 100);
        return fields;
    }
    fields["position"] = {{"current", CodexPoint(GetSpawnPosition(target))}, {"kind", "point"}};
    const auto& transform = target["transform"];
    const auto rotation = transform.find("rotation");
    if (!settingsKey) {
        constexpr double kDegreesPerRadian = 57.295779513;
        const double yaw = rotation != transform.end() && rotation->is_array() && rotation->size() == 3 &&
            (*rotation)[2].is_number() ? -(*rotation)[2].get<double>() * kDegreesPerRadian : 0.0;
        fields["yawDegrees"] = {{"current", yaw}, {"min", -360.0}, {"max", 360.0}, {"kind", "number"}};
    }
    if (type == "NormalEnemy" || type == "TurretEnemy" || type == "StrafeEnemy" || type == "PaceEnemy") {
        fields["level"] = {{"current", ReadPlacementInt(target, "level", 2, 1, 3)},
            {"min", 1}, {"max", 3}, {"kind", "integer"}};
    }
    if (type == "StrafeEnemy") {
        const auto settings = ReadStrafeRoute(target);
        const auto endpoints = StrafeEnemyPath::GetEndpoints(settings);
        fields["entryPoint"] = {{"current", CodexPoint(endpoints.entry)}, {"kind", "point"}};
        fields["exitPoint"] = {{"current", CodexPoint(endpoints.exit)}, {"kind", "point"}};
        for (const auto& field : kStrafeRouteFields) {
            if (settings.endpoints && field.value != &LevelData::StrafeEnemySpawnData::activationDistance &&
                field.value != &LevelData::StrafeEnemySpawnData::durationSeconds) continue;
            number(field.key, settings.*field.value, field.minimum, field.maximum);
        }
        if (!settings.endpoints) side();
        number("shotCount", 3, 1, 8, true);
        number("fireStartProgress", 0.25, 0, 0.9);
        number("fireEndProgress", 0.75, 0, 0.9);
    } else if (type == "PaceEnemy") {
        const LevelData::PaceEnemySpawnData defaults;
        side();
        number("activationDistance", defaults.activationDistance, 10, 500);
        number("entryDurationSeconds", defaults.entryDurationSeconds, 0.1, 30);
        number("holdDurationSeconds", defaults.holdDurationSeconds, 0, 120);
        number("exitDurationSeconds", defaults.exitDurationSeconds, 0.1, 30);
        number("forwardOffset", defaults.forwardOffset, 10, 150);
        number("offsetX", defaults.offsetX, -80, 80);
        number("offsetY", defaults.offsetY, -80, 80);
        number("swayAmplitude", defaults.swayAmplitude, 0, 40);
        number("swayPeriodSeconds", defaults.swayPeriodSeconds, 0.1, 60);
        number("sideTravelDistance", defaults.sideTravelDistance, 40, 500);
    } else if (type == "LoopEnemy") {
        const LevelData::LoopEnemySpawnData defaults;
        side();
        number("activationDistance", defaults.activationDistance, 40, 150);
        number("spawnIntervalSeconds", defaults.spawnIntervalSeconds, 0, 10);
        number("count", defaults.count, 1, 16, true);
        number("entrySeconds", defaults.entrySeconds, 1, 20);
        number("loopSeconds", defaults.loopSeconds, 1, 30);
        number("exitSeconds", defaults.exitSeconds, 1, 20);
        number("horizontalRadius", defaults.horizontalRadius, 2, 50);
        number("verticalRadius", defaults.verticalRadius, 2, 50);
    } else if (type == "DASHENEMY") {
        const LevelData::DashEnemySpawnData defaults;
        number("activationDistance", defaults.activationDistance, 50, 500);
        number("forwardOffset", defaults.forwardOffset, 50, 150);
        number("entrySeconds", defaults.entrySeconds, 0.1, 5);
        number("trackingSeconds", defaults.trackingSeconds, 0.1, 5);
        number("lockSeconds", defaults.lockSeconds, 0.2, 3);
        number("dashSpeed", defaults.dashSpeed, 50, 500);
        number("dashDistance", defaults.dashDistance, 50, 300);
        number("recoverySeconds", defaults.recoverySeconds, 0.1, 5);
        number("exitSeconds", defaults.exitSeconds, 0.1, 3);
        number("hp", defaults.hp, 1, 100);
        number("damage", defaults.damage, 1, 10, true);
    }
    return fields;
}

// Codexフィールドを適用する。
bool ApplyCodexFields(PlacementJson& target, const std::string& type, const PlacementJson& fields, const PlacementJson& changes)
{
    const char* settingsKey = CodexSettingsKey(type);
    PlacementJson seen = PlacementJson::object();
    auto endpoints = type == "StrafeEnemy" ? StrafeEnemyPath::GetEndpoints(ReadStrafeRoute(target))
        : LevelData::StrafeEnemySpawnData::Endpoints{};
    bool endpointsChanged = false;
    for (const auto& change : changes) {
        if (!change.is_object() || !change.contains("key") || !change["key"].is_string() || !change.contains("value")) return false;
        const auto key = change["key"].get<std::string>();
        const auto rule = fields.find(key);
        if (rule == fields.end() || seen.contains(key)) return false;
        seen[key] = true;
        const auto& value = change["value"];
        const auto kind = (*rule)["kind"].get<std::string>();
        if (kind == "point") {
            if (!value.is_object() || value.size() != 3 || !value.contains("x") || !value.contains("y") || !value.contains("z") ||
                !value["x"].is_number() || !value["y"].is_number() || !value["z"].is_number()) return false;
            const Vector3 point{value["x"].get<float>(), value["y"].get<float>(), value["z"].get<float>()};
            if (!ValueValidation::IsFinite(point)) return false;
            if (key == "position") {
                SetSpawnPosition(target, point);
            } else {
                if (key == "entryPoint") endpoints.entry = point;
                else endpoints.exit = point;
                endpointsChanged = true;
            }
            continue;
        }
        if (kind == "side") {
            if (value != "left" && value != "right") return false;
        } else {
            if (!value.is_number()) return false;
            const double numeric = value.get<double>();
            if (!std::isfinite(numeric) || numeric < (*rule)["min"].get<double>() || numeric > (*rule)["max"].get<double>() ||
                (kind == "integer" && std::trunc(numeric) != numeric)) return false;
        }
        if (key == "yawDegrees") {
            auto& rotation = target["transform"]["rotation"];
            if (!rotation.is_array() || rotation.size() != 3) rotation = {0.0, 0.0, 0.0};
            rotation[2] = -value.get<double>() / 57.295779513;
        } else {
            auto& config = settingsKey && key != "level" ? target[settingsKey] : target;
            if (!config.is_object()) config = PlacementJson::object();
            config[key] = kind == "integer" ? PlacementJson(static_cast<int>(value.get<double>())) : value;
        }
    }
    if (endpointsChanged) {
        auto& config = target["strafeEnemy"];
        if (!config.is_object()) config = PlacementJson::object();
        config["entryPoint"] = {endpoints.entry.x, endpoints.entry.y, endpoints.entry.z};
        config["exitPoint"] = {endpoints.exit.x, endpoints.exit.y, endpoints.exit.z};
    }
    if (type == "StrafeEnemy" && (seen.contains("shotCount") || seen.contains("fireStartProgress") || seen.contains("fireEndProgress"))) {
        const auto rule = BuildCodexFields(target, type, false, 0.0f);
        const double start = rule["fireStartProgress"]["current"].get<double>();
        const double end = rule["fireEndProgress"]["current"].get<double>();
        const int count = rule["shotCount"]["current"].get<int>();
        if (start > end || (start == end && count > 1)) return false;
    }
    return true;
}

// 群れ波の設定を描画する。
bool DrawSwarmWaveSettings(PlacementJson& layout, const std::vector<float>& legacyDistances,
    int& selected, float currentDistance, float railLength)
{
    if (!layout.is_object() || !ImGui::CollapsingHeader("編隊敵の出現設定")) return false;
    ImGui::TextWrapped("編隊は、プレイヤーが指定したレール距離へ到達すると出現します。");
    auto waves = ReadSwarmWaveList(layout, legacyDistances);
    bool changed = false;
    if (ImGui::Button("編隊を追加")) {
        waves.push_back({{"distance", std::clamp(currentDistance, 0.0f, railLength)}});
        selected = static_cast<int>(waves.size()) - 1;
        changed = true;
    }
    if (!waves.empty()) {
        selected = std::clamp(selected, 0, static_cast<int>(waves.size()) - 1);
        ImGui::SameLine();
        if (ImGui::Button("選択中の編隊を削除")) {
            waves.erase(waves.begin() + selected);
            selected = (std::max)(0, selected - 1);
            changed = true;
        }
    }
    if (!waves.empty()) {
        const std::string selectedLabel = "編隊 " + std::to_string(selected + 1);
        if (ImGui::BeginCombo("編集する編隊", selectedLabel.c_str())) {
            for (int i = 0; i < static_cast<int>(waves.size()); ++i) {
                const std::string label = "編隊 " + std::to_string(i + 1);
                if (ImGui::Selectable(label.c_str(), selected == i)) selected = i;
            }
            ImGui::EndCombo();
        }
        auto& wave = waves[selected];
        const LevelData::SwarmWaveData defaults;
        changed |= EditPlacementFloat(wave, "distance", "登場するレール距離", 0.0f, 0.0f, railLength);
        int formation = ReadPlacementInt(wave, "formation", -1, -1, 5) + 1;
        if (ImGui::Combo("編隊の形", &formation, "自動\0らせん\0壁\0文字\0ひし形\0波\0矢印\0")) {
            wave["formation"] = formation - 1;
            changed = true;
        }
        int direction = ReadPlacementInt(wave, "direction", 0, -1, 1) + 1;
        if (ImGui::Combo("横切る方向", &direction, "右から左\0自動\0左から右\0")) {
            wave["direction"] = direction - 1;
            changed = true;
        }
        changed |= EditPlacementInt(wave, "count", "機数", defaults.count, 1, 18);
        changed |= EditPlacementFloat(wave, "heightOffset", "標準位置からの高さ", defaults.heightOffset, -80, 80);
        changed |= EditPlacementFloat(wave, "forwardDistance", "プレイヤー前方の距離", defaults.forwardDistance, 10, 300);
        changed |= EditPlacementFloat(wave, "crossingSpeed", "横切る速度", defaults.crossingSpeed, 1, 100);
    }
    if (changed) layout["swarmWaves"] = std::move(waves);
    return changed;
}

// Find a local estimate along the rail near the authored anchor.
StageRailPose EstimateStrafeTrigger(const StageRail& rail, const Vector3& anchor, float activationDistance,
    float& anchorError)
{
    const float length = rail.GetTotalLength();
    const int steps = static_cast<int>(std::clamp(std::ceil(length / 5.0f), 1.0f, 3000.0f));
    const float step = length / steps;
    float nearestDistance = 0.0f;
    anchorError = Vector3Length(anchor - rail.GetPositionByDistance(0.0f));
    for (int i = 1; i <= steps; ++i) {
        const float distance = step * i;
        const float error = Vector3Length(anchor - rail.GetPositionByDistance(distance));
        if (error < anchorError) {
            anchorError = error;
            nearestDistance = distance;
        }
    }
    float later = nearestDistance;
    while (later > 0.0f && step > 0.0f) {
        const float earlier = (std::max)(0.0f, later - step);
        const auto pose = rail.GetPose(earlier);
        if (Dot(anchor - pose.position, pose.forward) > activationDistance) {
            float lower = earlier;
            float upper = later;
            for (int i = 0; i < 8; ++i) {
                const float middle = (lower + upper) * 0.5f;
                const auto sample = rail.GetPose(middle);
                if (Dot(anchor - sample.position, sample.forward) > activationDistance) lower = middle;
                else upper = middle;
            }
            return rail.GetPose(upper);
        }
        later = earlier;
    }
    return rail.GetPose(0.0f);
}

// 出現固定を描画する。
void DrawSpawnPin(ImDrawList& drawList, ImVec2 position, const EnemyPlacementType& type, bool highlighted)
{
    constexpr ImU32 kMapMarkerBackgroundColor = IM_COL32(14, 20, 31, 255);
    const ImU32 border = highlighted ? IM_COL32(255, 220, 86, 255) : type.color;
    const ImVec2 center(position.x, position.y - 19.0f);
    drawList.AddTriangleFilled(position, ImVec2(position.x - 5.0f, position.y - 9.0f),
        ImVec2(position.x + 5.0f, position.y - 9.0f), border);
    drawList.AddCircleFilled(center, 12.5f, kMapMarkerBackgroundColor);
    drawList.AddCircle(center, 12.5f, border, 0, highlighted ? 3.0f : 2.0f);
    const ImVec2 textSize = ImGui::CalcTextSize(type.icon);
    drawList.AddText(ImVec2(center.x - textSize.x * 0.5f, center.y - textSize.y * 0.5f),
        type.color, type.icon);
}

// 配置ファイルを読み取る。
std::string ReadPlacementFile(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

// 敵配置を集める。
void CollectEnemyPlacements(PlacementJson& objects, std::vector<PlacementJson*>& placements)
{
    if (!objects.is_array()) return;
    for (auto& object : objects) {
        if (!object.is_object()) continue;
        const auto transform = object.find("transform");
        if (object.value("type", std::string()) == "EnemySpawn" &&
            transform != object.end() && transform->is_object()) {
            const auto position = transform->find("translation");
            if (position != transform->end() && position->is_array() && position->size() == 3 &&
                std::all_of(position->begin(), position->end(), [](const auto& value) { return value.is_number(); })) {
                placements.push_back(&object);
            }
        }
        if (auto children = object.find("children"); children != object.end()) {
            CollectEnemyPlacements(*children, placements);
        }
    }
}
}

// 敵配置のモードを設定する。
void GamePlayScene::SetEnemyPlacementMode(bool enabled)
{
    if (enemyPlacementOpen_ == enabled || !camera_) return;
    if (enabled) {
        enemyPlacementReturnPosition_ = camera_->GetTranslate();
        enemyPlacementReturnRotation_ = camera_->GetRotate();
        enemyPlacementCamera_.SetTargetCamera(camera_.get());
        enemyPlacementCamera_.SetRotationMouseButton(MouseButton::Right);
        enemyPlacementCamera_.SetDebugMode(true);
    } else {
        placingNewEnemy_ = false;
        codexPlacementClient_.Cancel();
        codexPendingIndex_ = -1;
        strafePreviewActive_ = false;
        strafePreviewPlaying_ = false;
        strafePreviewVisible_ = false;
        strafePreviewSelection_ = -1;
        enemyPlacementCamera_.SetDebugMode(false);
        camera_->SetTranslate(enemyPlacementReturnPosition_);
        camera_->SetRotate(enemyPlacementReturnRotation_);
        camera_->Update();
        if (player_) player_->BlockFireUntilRelease();
    }
    enemyPlacementOpen_ = enabled;
}

// 敵配置エディターを描画する。
void GamePlayScene::DrawEnemyPlacementEditor()
{
    ImGui::PushFont(ImGuiManager::GetInstance()->GetDevelopmentJapaneseFont(), 18.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 14.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(9.0f, 7.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 9.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.065f, 0.085f, 0.12f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.14f, 0.18f, 0.24f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.19f, 0.34f, 0.51f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.23f, 0.40f, 0.58f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.24f, 0.33f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.94f, 0.96f, 1.0f, 1.0f));
    const auto restoreStyle = [] {
        ImGui::PopStyleColor(6);
        ImGui::PopStyleVar(5);
        ImGui::PopFont();
    };

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    static ImGuiTextFilter filter;
    if (!enemyPlacementOpen_) {
        ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 16.0f,
            viewport->WorkPos.y + 115.0f), ImGuiCond_Always);
        ImGui::Begin("##PlacementToolbar", nullptr, ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize);
        if (ImGui::Button(isDevelopmentPaused_ ? "RESUME" : "STOP")) {
            SetDevelopmentBool("paused", !isDevelopmentPaused_);
        }
        ImGui::SameLine();
        if (ImGui::Button("敵配置エディターを開く  F4")) {
            SetEnemyPlacementMode(true);
        }
        enemyPlacementToolbarHovered_ = ImGui::IsWindowHovered();
        ImGui::End();
        restoreStyle();
        return;
    }

    if (!camera_ || !stageRail_) {
        restoreStyle();
        return;
    }
    const std::filesystem::path path(stageSettings_.layoutFile);
    const auto loadLayout = [&] {
        enemyPlacementSource_ = ReadPlacementFile(path);
        enemyPlacementLayout_ = PlacementJson::parse(enemyPlacementSource_, nullptr, false);
        selectedEnemyPlacement_ = -1;
        codexPendingIndex_ = -1;
        codexUndoIndex_ = -1;
        strafePreviewSelection_ = -1;
        strafePreviewActive_ = false;
        strafePreviewPlaying_ = false;
        selectedSwarmWave_ = 0;
        placingNewEnemy_ = false;
        enemyPlacementDirty_ = false;
        enemyPlacementStatus_ = enemyPlacementLayout_.is_object() && enemyPlacementLayout_.contains("scene")
            ? "" : "ステージの配置データを読み込めませんでした。";
    };
    if (enemyPlacementLayout_.is_null()) loadLayout();

    std::vector<PlacementJson*> placements;
    if (enemyPlacementLayout_.is_object() && enemyPlacementLayout_.contains("scene")) {
        CollectEnemyPlacements(enemyPlacementLayout_["scene"], placements);
    }

    const float panelWidth = (std::min)(viewport->WorkSize.x - 32.0f,
        std::clamp(viewport->WorkSize.x * 0.27f, 330.0f, 500.0f));
    const float panelHeight = viewport->WorkSize.y - 32.0f;
    const float panelLeft = viewport->WorkPos.x + viewport->WorkSize.x - 16.0f - panelWidth;
    auto* overlay = ImGui::GetBackgroundDrawList();
    const auto project = [&](const Vector3& position, ImVec2& screen) {
        const float depth = MatrixMath::Transform(position, camera_->GetViewMatrix()).z;
        if (depth <= camera_->GetNearClip() || depth >= camera_->GetFarClip()) return false;
        const Vector3 clip = MatrixMath::Transform(position, camera_->GetUnjitteredViewProjectionMatrix());
        screen = ImVec2(viewport->Pos.x + (clip.x + 1.0f) * 0.5f * viewport->Size.x,
            viewport->Pos.y + (1.0f - clip.y) * 0.5f * viewport->Size.y);
        return std::isfinite(screen.x) && std::isfinite(screen.y);
    };
    const auto pinOnCanvas = [&](const ImVec2& point) {
        return point.x >= viewport->Pos.x + 14.0f && point.x < panelLeft - 14.0f &&
            point.y >= viewport->Pos.y + 34.0f && point.y < viewport->Pos.y + viewport->Size.y - 4.0f;
    };
    const auto drawRailGuide = [&](const StageRail& rail) {
        constexpr float kGuideDrop = 4.0f;
        constexpr float kArrowSpacing = 42.0f;
        constexpr ImU32 kRailColor = IM_COL32(240, 248, 74, 255);
        const float startDistance = rail.GetStartDistance();
        const float railLength = rail.GetTotalLength() - startDistance;
        const int segments = static_cast<int>(std::clamp(std::ceil(railLength / 5.0f), 1.0f, 1200.0f));
        ImVec2 previous;
        bool previousVisible = false;
        float arrowDistance = 0.0f;
        for (int i = 0; i <= segments; ++i) {
            Vector3 position = rail.GetPositionByDistance(startDistance + railLength * i / segments);
            // Keep straight sections legible when the camera is aligned with the rail.
            position.y -= kGuideDrop;
            ImVec2 point;
            const bool visible = project(position, point);
            if (visible && previousVisible) {
                overlay->AddLine(previous, point, IM_COL32(10, 12, 0, 220), 6.0f);
                overlay->AddLine(previous, point, kRailColor, 3.0f);
                const float dx = point.x - previous.x;
                const float dy = point.y - previous.y;
                const float length = std::hypot(dx, dy);
                arrowDistance += length;
                if (arrowDistance >= kArrowSpacing && length > 0.1f) {
                    const float x = dx / length;
                    const float y = dy / length;
                    overlay->AddTriangleFilled(point, ImVec2(point.x - 12*x - 6*y, point.y - 12*y + 6*x),
                        ImVec2(point.x - 12*x + 6*y, point.y - 12*y - 6*x), kRailColor);
                    arrowDistance = 0.0f;
                }
            } else {
                arrowDistance = 0.0f;
            }
            previous = point;
            previousVisible = visible;
        }
    };
    if (!stageSettings_.allRangeMode) {
        drawRailGuide(*stageRail_);
    }

    strafePreviewVisible_ = false;
    if (strafePreviewSelection_ != selectedEnemyPlacement_) {
        strafePreviewSelection_ = selectedEnemyPlacement_;
        strafeEditPoint_ = 0;
        strafePreviewTime_ = 0.0f;
        strafePreviewPlaying_ = false;
        strafePreviewActive_ = false;
    }
    bool gizmoConsumesClick = false;
    std::optional<Vector3> strafeFocusPoint;
    if (!placingNewEnemy_ && selectedEnemyPlacement_ >= 0 &&
        static_cast<size_t>(selectedEnemyPlacement_) < placements.size()) {
        auto& entry = *placements[selectedEnemyPlacement_];
        ImVec2 point;
        const Vector3 position = GetSpawnPosition(entry);
        Vector3 gizmoPosition = position;
        std::optional<StageRailPose> strafeTrigger;
        auto settings = LevelData::StrafeEnemySpawnData{};
        ImVec2 start, finish;
        bool startVisible = false;
        bool finishVisible = false;
        if (entry.value("file_name", std::string()) == "StrafeEnemy") {
            settings = ReadStrafeRoute(entry);
            float anchorError = 0.0f;
            StageRailPose trigger;
            if (stageSettings_.allRangeMode && player_) {
                trigger.position = player_->GetTranslate();
                trigger.forward = player_->GetFlightForward();
                StageRail::CalculateBasis(trigger.forward, trigger.right, trigger.up);
                trigger.forward = Normalize(Cross(trigger.right, trigger.up));
            } else {
                trigger = EstimateStrafeTrigger(*stageRail_, position, settings.activationDistance, anchorError);
            }
            strafeTrigger = trigger;
            const auto worldPoint = [&](float seconds) {
                const auto sample = StrafeEnemyPath::Sample(seconds, settings);
                return trigger.position + trigger.right * sample.position.x +
                    trigger.up * sample.position.y + trigger.forward * sample.position.z;
            };
            constexpr ImU32 kTriggerColor = IM_COL32(103, 236, 255, 255);
            constexpr ImU32 kRouteColor = IM_COL32(255, 130, 222, 255);
            ImVec2 triggerOnScreen;
            if (project(trigger.position, triggerOnScreen)) {
                overlay->AddCircleFilled(triggerOnScreen, 5.0f, kTriggerColor);
                overlay->AddText(ImVec2(triggerOnScreen.x + 8.0f, triggerOnScreen.y), kTriggerColor, "登場判定の目安");
                if (project(position, point)) overlay->AddLine(triggerOnScreen, point, kTriggerColor, 2.0f);
            }
            constexpr int kRouteSegmentCount = 24;
            ImVec2 previous;
            bool previousVisible = false;
            for (int i = 0; i <= kRouteSegmentCount; ++i) {
                ImVec2 current;
                const bool visible = project(worldPoint(settings.durationSeconds * i / kRouteSegmentCount), current);
                if (visible && previousVisible) {
                    overlay->AddLine(previous, current, IM_COL32(22, 9, 27, 235), 7.0f);
                    overlay->AddLine(previous, current, kRouteColor, 3.0f);
                }
                previous = current;
                previousVisible = visible;
            }
            const Vector3 startPosition = worldPoint(0.0f);
            const Vector3 finishPosition = worldPoint(settings.durationSeconds);
            startVisible = project(startPosition, start);
            finishVisible = project(finishPosition, finish);
            if (startVisible) {
                overlay->AddCircleFilled(start, strafeEditPoint_ == 1 ? 9.0f : 6.0f, kRouteColor);
                overlay->AddText(ImVec2(start.x + 8.0f, start.y - 20.0f), kRouteColor, "進入");
            }
            if (finishVisible) {
                overlay->AddCircle(finish, strafeEditPoint_ == 2 ? 9.0f : 6.0f, kRouteColor, 0, 2.0f);
                overlay->AddText(ImVec2(finish.x + 8.0f, finish.y - 20.0f), kRouteColor, "離脱");
            }
            if (strafeEditPoint_ == 1) gizmoPosition = startPosition;
            if (strafeEditPoint_ == 2) gizmoPosition = finishPosition;
            strafeFocusPoint = gizmoPosition;

            if (strafePreviewActive_) {
                if (strafePreviewPlaying_) {
                    strafePreviewTime_ += (std::max)(0.0f, TimeManager::GetInstance()->GetUnscaledDeltaTime());
                    if (strafePreviewTime_ >= settings.durationSeconds) strafePreviewPlaying_ = false;
                }
                strafePreviewTime_ = std::clamp(strafePreviewTime_, 0.0f, settings.durationSeconds);
                if (!strafePreviewModel_) {
                    strafePreviewModel_ = std::make_unique<Object3d>();
                    strafePreviewModel_->Initialize(Object3dManager::GetInstance());
                    strafePreviewModel_->SetModel(EnemySpawner::GetStrafeModelPath(stageId_));
                    strafePreviewModel_->SetCamera(camera_.get());
                    strafePreviewModel_->SetScale({4.0f, 2.5f, 4.0f});
                    strafePreviewModel_->SetColor({1.0f, 0.65f, 0.08f, 1.0f});
                    strafePreviewModel_->SetNormalMapStrength(0.0f);
                }
                const Vector3 previewPosition = worldPoint(strafePreviewTime_);
                strafePreviewModel_->SetTranslate(previewPosition);
                strafePreviewModel_->SetRotate(StrafeEnemyPath::GetRotation(settings, trigger.right, trigger.up, trigger.forward));
                strafePreviewModel_->Update();
                strafePreviewVisible_ = true;
                ImVec2 previewOnScreen;
                if (project(previewPosition, previewOnScreen)) {
                    overlay->AddCircle(previewOnScreen, 12.0f, kRouteColor, 0, 2.0f);
                }
            }
        }
        if (project(gizmoPosition, point) && pinOnCanvas(point)) {
            auto transform = MatrixMath::MakeTranslateMatrix(gizmoPosition);
            ImGuizmo::BeginFrame();
            ImGuizmo::SetOrthographic(false);
            ImGuizmo::SetDrawlist(overlay);
            ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, viewport->Size.x, viewport->Size.y);
            ImGuizmo::PushID("Enemy placement");
            ImGuizmo::PushID(strafeTrigger ? strafeEditPoint_ : 0);
            if (ImGuizmo::Manipulate(&camera_->GetViewMatrix().m[0][0], &camera_->GetProjectionMatrix().m[0][0],
                ImGuizmo::TRANSLATE, ImGuizmo::WORLD, &transform.m[0][0])) {
                const Vector3 moved{transform.m[3][0], transform.m[3][1], transform.m[3][2]};
                if (std::isfinite(moved.x) && std::isfinite(moved.y) && std::isfinite(moved.z)) {
                    if (strafeTrigger && strafeEditPoint_ != 0) {
                        auto endpoints = StrafeEnemyPath::GetEndpoints(settings);
                        const Vector3 offset = moved - strafeTrigger->position;
                        Vector3& endpoint = strafeEditPoint_ == 1 ? endpoints.entry : endpoints.exit;
                        endpoint = {Dot(offset, strafeTrigger->right), Dot(offset, strafeTrigger->up),
                            Dot(offset, strafeTrigger->forward)};
                        settings.endpoints = endpoints;
                        SaveStrafeRoute(entry, settings);
                    } else {
                        SetSpawnPosition(entry, moved);
                    }
                    enemyPlacementDirty_ = true;
                    enemyPlacementStatus_.clear();
                }
            }
            gizmoConsumesClick = ImGuizmo::IsOver() || ImGuizmo::IsUsing();
            ImGuizmo::PopID();
            ImGuizmo::PopID();
        } else {
            const ImVec2 badge(viewport->Pos.x + 34.0f, viewport->Pos.y + 50.0f);
            DrawSpawnPin(*overlay, badge, FindPlacementType(entry.value("file_name", std::string())), true);
            overlay->AddText(ImVec2(badge.x + 20.0f, badge.y - 28.0f), IM_COL32(255, 220, 86, 255),
                "選択中の編集点は画面外です");
        }
        if (strafeTrigger && !gizmoConsumesClick && !ImGui::GetIO().WantCaptureMouse &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            const ImVec2 mouse = ImGui::GetMousePos();
            if (startVisible && std::hypot(start.x - mouse.x, start.y - mouse.y) <= 14.0f) {
                strafeEditPoint_ = 1;
                gizmoConsumesClick = true;
            } else if (finishVisible && std::hypot(finish.x - mouse.x, finish.y - mouse.y) <= 14.0f) {
                strafeEditPoint_ = 2;
                gizmoConsumesClick = true;
            }
        }
    }

    const bool wantsWorldMouse = !gizmoConsumesClick && !ImGui::GetIO().WantCaptureMouse && ImGui::IsMousePosValid();
    const bool worldClicked = wantsWorldMouse && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    const ImVec2 mouse = ImGui::GetMousePos();
    float closestMarker = 14.0f;
    for (size_t i = 0; i < placements.size(); ++i) {
        const auto& entry = *placements[i];
        ImVec2 point;
        if (!project(GetSpawnPosition(entry), point) || !pinOnCanvas(point)) continue;
        const float distance = std::hypot(point.x - mouse.x, point.y - 19.0f - mouse.y);
        if (worldClicked && !placingNewEnemy_ && distance < closestMarker) {
            selectedEnemyPlacement_ = static_cast<int>(i);
            closestMarker = distance;
        }
        DrawSpawnPin(*overlay, point, FindPlacementType(entry.value("file_name", std::string())),
            selectedEnemyPlacement_ == static_cast<int>(i));
    }

    if (placingNewEnemy_ && wantsWorldMouse && viewport->Size.x > 0.0f && viewport->Size.y > 0.0f) {
        const auto& type = kEnemyPlacementTypes[newEnemyType_];
        DrawSpawnPin(*overlay, mouse, type, true);
        if (worldClicked) {
            const float x = 2.0f * (mouse.x - viewport->Pos.x) / viewport->Size.x - 1.0f;
            const float y = 1.0f - 2.0f * (mouse.y - viewport->Pos.y) / viewport->Size.y;
            const Matrix4x4 inverse = MatrixMath::Inverse(camera_->GetUnjitteredViewProjectionMatrix());
            const Vector3 nearPoint = MatrixMath::Transform({x, y, 0.0f}, inverse);
            const Vector3 farPoint = MatrixMath::Transform({x, y, 1.0f}, inverse);
            const Vector3 position = nearPoint + Normalize(farPoint - nearPoint) * newEnemyDistance_;
            if (std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z)) {
                std::string name;
                int number = static_cast<int>(placements.size()) + 1;
                do {
                    name = std::string("Enemy_") + type.fileName + "_" + std::to_string(number++);
                } while (std::any_of(placements.begin(), placements.end(), [&](const PlacementJson* entry) {
                    return entry->value("name", std::string()) == name;
                }));
                auto& scene = enemyPlacementLayout_["scene"];
                scene.push_back({
                    {"name", name}, {"type", "EnemySpawn"}, {"file_name", type.fileName},
                    {"transform", {{"translation", {position.x, position.z, position.y}},
                        {"rotation", {0.0f, 0.0f, 0.0f}}}},
                });
                placements.clear();
                CollectEnemyPlacements(scene, placements);
                selectedEnemyPlacement_ = static_cast<int>(placements.size()) - 1;
                enemyPlacementDirty_ = true;
                enemyPlacementStatus_.clear();
                placingNewEnemy_ = false;
                filter.Clear();
            }
        }
    }

    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 16.0f,
        viewport->WorkPos.y + 16.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(panelWidth, panelHeight), ImGuiCond_Always);
    bool keepOpen = true;
    if (ImGui::Begin("敵配置##PlacementInspector", nullptr, ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::PushFont(ImGuiManager::GetInstance()->GetDevelopmentJapaneseFont(), 23.0f);
        ImGui::TextUnformatted("敵配置");
        ImGui::PopFont();
        ImGui::SameLine();
        constexpr float kExitButtonWidth = 108.0f;
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - kExitButtonWidth);
        keepOpen = !ImGui::Button("閉じる  F4", ImVec2(kExitButtonWidth, 0.0f));
        ImGui::TextDisabled("%s  /  %zu 体", stageId_.c_str(), placements.size());
        if (ImGui::Button("Codex チャット")) codexPlacementChatOpen_ = !codexPlacementChatOpen_;
        const bool canAdd = enemyPlacementLayout_.is_object() && enemyPlacementLayout_.contains("scene") &&
            enemyPlacementLayout_["scene"].is_array();
        ImGui::BeginDisabled(!canAdd);
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 126.0f);
        if (ImGui::BeginCombo("##NewEnemyType", kEnemyPlacementTypes[newEnemyType_].label)) {
            for (int i = 0; i < IM_ARRAYSIZE(kEnemyPlacementTypes); ++i) {
                if (ImGui::Selectable(kEnemyPlacementTypes[i].label, newEnemyType_ == i)) newEnemyType_ = i;
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", kEnemyPlacementTypes[i].behavior);
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        if (ImGui::Button(placingNewEnemy_ ? "キャンセル" : "敵を追加", ImVec2(116.0f, 0.0f))) {
            placingNewEnemy_ = !placingNewEnemy_;
        }
        ImGui::EndDisabled();
        if (placingNewEnemy_) {
            ImGui::TextWrapped("ワールドをクリックすると、指定した距離に敵を配置します。");
            ImGui::SliderFloat("距離", &newEnemyDistance_, 5.0f, 600.0f, "%.0f");
        }
        ImGui::SeparatorText("敵一覧");
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::InputTextWithHint("##SpawnFilter", "名前・種類で検索",
            filter.InputBuf, IM_ARRAYSIZE(filter.InputBuf))) {
            filter.Build();
        }
        const float listHeight = std::clamp(panelHeight - (placingNewEnemy_ ? 530.0f : 465.0f), 100.0f, 410.0f);
        if (ImGui::BeginListBox("##Placements", ImVec2(-1.0f, listHeight))) {
            for (size_t i = 0; i < placements.size(); ++i) {
                const auto& enemy = *placements[i];
                const std::string name = enemy.value("name", std::string("Enemy"));
                const std::string type = enemy.value("file_name", std::string());
                const std::string searchText = name + " " + type;
                if (!filter.PassFilter(searchText.c_str())) continue;
                const char* label = name.starts_with("Enemy_") ? name.c_str() + 6 : name.c_str();
                const auto& icon = FindPlacementType(type);
                ImGui::PushID(static_cast<int>(i));
                const ImVec2 row = ImGui::GetCursorScreenPos();
                const std::string rowLabel = std::string("    ") + label;
                if (ImGui::Selectable(rowLabel.c_str(), selectedEnemyPlacement_ == static_cast<int>(i),
                    ImGuiSelectableFlags_None, ImVec2(0.0f, 26.0f))) {
                    selectedEnemyPlacement_ = static_cast<int>(i);
                }
                ImGui::GetWindowDrawList()->AddText(ImVec2(row.x + 3.0f, row.y + 2.0f), icon.color, icon.icon);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s\n%s\n%s", name.c_str(), icon.label, icon.behavior);
                ImGui::PopID();
            }
            ImGui::EndListBox();
        }
        ImGui::SeparatorText("選択中の敵");
        if (selectedEnemyPlacement_ >= 0 && static_cast<size_t>(selectedEnemyPlacement_) < placements.size()) {
            auto& enemy = *placements[selectedEnemyPlacement_];
            const auto typeName = enemy.value("file_name", std::string());
            const bool isStrafe = typeName == "StrafeEnemy";
            const bool isApproachEnemy = isStrafe || typeName == "PaceEnemy" ||
                typeName == "LoopEnemy" || typeName == "DASHENEMY";
            const auto& info = FindPlacementType(typeName);
            ImGui::TextWrapped("%s", enemy.value("name", std::string("Enemy")).c_str());
            ImGui::TextUnformatted(info.label);
            ImGui::TextWrapped("%s", info.behavior);
            if (ImGui::Button(isStrafe ? "編集中の点に視点を合わせる" : "選択中の敵に視点を合わせる")) {
                const Vector3 target = strafeFocusPoint.value_or(GetSpawnPosition(enemy));
                camera_->LookAt(target + Vector3{0.0f, 8.0f, -32.0f}, target);
                camera_->Update();
            }
            auto& transform = enemy["transform"];
            const Vector3 position = GetSpawnPosition(enemy);
            float xyz[] = {position.x, position.y, position.z};
            ImGui::TextUnformatted(isApproachEnemy ? "登場の目印  X / Y / Z" : "位置  X / Y / Z");
            ImGui::SetNextItemWidth(-FLT_MIN);
            if (ImGui::DragFloat3("##Position", xyz, 0.25f, 0.0f, 0.0f, "%.2f") &&
                std::all_of(std::begin(xyz), std::end(xyz), [](float value) { return std::isfinite(value); })) {
                SetSpawnPosition(enemy, {xyz[0], xyz[1], xyz[2]});
                enemyPlacementDirty_ = true;
                enemyPlacementStatus_.clear();
            }
            if (isStrafe && ImGui::CollapsingHeader("登場・横切りルート", ImGuiTreeNodeFlags_DefaultOpen)) {
                auto settings = ReadStrafeRoute(enemy);
                ImGui::TextUnformatted("ギズモで動かす点");
                ImGui::RadioButton("登場の目印", &strafeEditPoint_, 0);
                ImGui::SameLine();
                ImGui::RadioButton("進入", &strafeEditPoint_, 1);
                ImGui::SameLine();
                ImGui::RadioButton("離脱", &strafeEditPoint_, 2);
                bool changed = false;
                if (settings.endpoints) {
                    if (ImGui::Button("中央と幅で指定する方式に戻す")) {
                        settings.endpoints.reset();
                        changed = true;
                    }
                } else {
                    int entrySide = settings.isEnteringFromLeft ? 0 : 1;
                    changed |= ImGui::Combo("進入方向", &entrySide, "左から\0右から\0");
                    settings.isEnteringFromLeft = entrySide == 0;
                }
                for (const auto& field : kStrafeRouteFields) {
                    if (settings.endpoints && field.value != &LevelData::StrafeEnemySpawnData::activationDistance &&
                        field.value != &LevelData::StrafeEnemySpawnData::durationSeconds) continue;
                    ImGui::TextUnformatted(field.label);
                    ImGui::SetNextItemWidth(-FLT_MIN);
                    ImGui::PushID(field.key);
                    changed |= ImGui::DragFloat("##Value", &(settings.*field.value), 0.25f,
                        field.minimum, field.maximum, "%.2f", ImGuiSliderFlags_AlwaysClamp);
                    ImGui::PopID();
                }
                auto endpoints = StrafeEnemyPath::GetEndpoints(settings);
                const auto editEndpoint = [](const char* label, const char* id, Vector3& endpoint) {
                    ImGui::TextUnformatted(label);
                    ImGui::SetNextItemWidth(-FLT_MIN);
                    float xyz[3]{endpoint.x, endpoint.y, endpoint.z};
                    if (!ImGui::DragFloat3(id, xyz, 0.25f, 0.0f, 0.0f, "%.2f") ||
                        !std::all_of(std::begin(xyz), std::end(xyz), [](float value) { return std::isfinite(value); })) return false;
                    endpoint = {xyz[0], xyz[1], xyz[2]};
                    return true;
                };
                bool editedEndpoints = editEndpoint("進入点  左右 / 高さ / 前後", "##StrafeEntry", endpoints.entry);
                editedEndpoints |= editEndpoint("離脱点  左右 / 高さ / 前後", "##StrafeExit", endpoints.exit);
                if (editedEndpoints) {
                    settings.endpoints = endpoints;
                    changed = true;
                }
                if (changed) {
                    SaveStrafeRoute(enemy, settings);
                    enemyPlacementDirty_ = true;
                    enemyPlacementStatus_.clear();
                }
                ImGui::SeparatorText("動作プレビュー");
                if (ImGui::Button(strafePreviewPlaying_ ? "一時停止" : "再生")) {
                    strafePreviewPlaying_ = !strafePreviewPlaying_;
                    strafePreviewActive_ = true;
                    if (strafePreviewTime_ >= settings.durationSeconds) strafePreviewTime_ = 0.0f;
                }
                ImGui::SameLine();
                if (ImGui::Button("停止")) {
                    strafePreviewPlaying_ = false;
                    strafePreviewActive_ = false;
                    strafePreviewTime_ = 0.0f;
                    strafePreviewVisible_ = false;
                }
                ImGui::SetNextItemWidth(-FLT_MIN);
                if (ImGui::SliderFloat("##PreviewTime", &strafePreviewTime_, 0.0f, settings.durationSeconds, "%.2f 秒")) {
                    strafePreviewActive_ = true;
                    strafePreviewPlaying_ = false;
                }
                ImGui::TextWrapped("水色は登場判定の目安。ピンクは判定時点のレールを基準にしたルートです。");
            }
            if (DrawAdditionalEnemySettings(enemy, typeName)) {
                enemyPlacementDirty_ = true;
                enemyPlacementStatus_.clear();
            }
            if (!isApproachEnemy) {
                constexpr float kRadiansPerDegree = 0.01745329252f;
                const auto rotation = transform.find("rotation");
                const bool hasRotation = rotation != transform.end() && rotation->is_array() &&
                    rotation->size() == 3 && (*rotation)[2].is_number();
                float yaw = hasRotation ? -(*rotation)[2].get<float>() / kRadiansPerDegree : 0.0f;
                ImGui::TextUnformatted("向き（度）");
                ImGui::SetNextItemWidth(-FLT_MIN);
                if (ImGui::DragFloat("##Yaw", &yaw, 0.5f, 0.0f, 0.0f, "%.1f") && std::isfinite(yaw)) {
                    if (!hasRotation) transform["rotation"] = {0.0f, 0.0f, 0.0f};
                    transform["rotation"][2] = -yaw * kRadiansPerDegree;
                    enemyPlacementDirty_ = true;
                    enemyPlacementStatus_.clear();
                }
            }
        } else {
            ImGui::TextWrapped("一覧かワールド上のアイコンから敵を選んでください。");
        }
        if (!stageSettings_.allRangeMode && DrawSwarmWaveSettings(enemyPlacementLayout_,
            stageSettings_.swarmWaveDistances, selectedSwarmWave_, (std::max)(0.0f, railDistance_),
            stageRail_->GetTotalLength())) {
            enemyPlacementDirty_ = true;
            enemyPlacementStatus_.clear();
        }
        ImGui::Separator();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.36f, 0.64f, 1.0f));
        ImGui::BeginDisabled(!enemyPlacementDirty_);
        if (ImGui::Button("保存", ImVec2(108.0f, 0.0f))) {
            if (ReadPlacementFile(path) != enemyPlacementSource_) {
                enemyPlacementStatus_ = "JSON が外部で変更されました。再読み込みしてから編集してください。";
            } else {
                const std::string updated = enemyPlacementLayout_.dump(2) + "\n";
                auto temporary = path;
                temporary += ".enemy-placement.tmp";
                std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
                file.write(updated.data(), static_cast<std::streamsize>(updated.size()));
                file.close();
                std::error_code error;
                if (file) std::filesystem::rename(temporary, path, error);
                if (file && !error) {
                    enemyPlacementSource_ = updated;
                    enemyPlacementDirty_ = false;
                    enemyPlacementStatus_ = "保存しました。ステージを再読み込みすると反映されます。";
                } else {
                    std::filesystem::remove(temporary, error);
                    enemyPlacementStatus_ = "ステージの配置データを保存できませんでした。";
                }
            }
        }
        ImGui::EndDisabled();
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (ImGui::Button(enemyPlacementDirty_ ? "編集を取り消す" : "JSON を再読み込み")) loadLayout();
        if (!enemyPlacementStatus_.empty()) ImGui::TextWrapped("%s", enemyPlacementStatus_.c_str());
        ImGui::SeparatorText("カメラ操作");
        ImGui::TextWrapped("WASD 移動  /  Q・E 上下\n右ドラッグ 視点  /  Shift 加速  /  ホイール 速度");
    }
    ImGui::End();
    if (!keepOpen) SetEnemyPlacementMode(false);
    if (keepOpen) {
        const bool validSelection = selectedEnemyPlacement_ >= 0 &&
            static_cast<size_t>(selectedEnemyPlacement_) < placements.size();
        // The layout root can be modified by the wave editor. Resolve the selected entry again after it runs.
        placements.clear();
        if (validSelection && enemyPlacementLayout_.is_object() && enemyPlacementLayout_.contains("scene")) {
            CollectEnemyPlacements(enemyPlacementLayout_["scene"], placements);
        }
        DrawCodexPlacementChat(validSelection && static_cast<size_t>(selectedEnemyPlacement_) < placements.size()
            ? placements[selectedEnemyPlacement_] : nullptr);
    }
    restoreStyle();
}

// Codex用の配置チャットを描画する。
void GamePlayScene::DrawCodexPlacementChat(PlacementJson* enemy)
{
    if (!codexPlacementChatOpen_ && codexPendingIndex_ < 0) return;
    const bool waveTarget = codexPlacementTargetWave_ && !stageSettings_.allRangeMode;
    auto waves = waveTarget ? ReadSwarmWaveList(enemyPlacementLayout_, stageSettings_.swarmWaveDistances) : PlacementJson::array();
    if (!waves.empty()) selectedSwarmWave_ = std::clamp(selectedSwarmWave_, 0, static_cast<int>(waves.size()) - 1);
    PlacementJson* target = waveTarget
        ? (waves.empty() ? nullptr : &waves[selectedSwarmWave_]) : enemy;
    const int index = waveTarget ? selectedSwarmWave_ : selectedEnemyPlacement_;
    const std::string type = waveTarget ? "SwarmEnemy" : target ? target->value("file_name", std::string()) : "";
    const float railLength = stageRail_->GetTotalLength();
    const auto commit = [&](const PlacementJson& updated, const char* status) {
        *target = updated;
        if (waveTarget) enemyPlacementLayout_["swarmWaves"] = waves;
        enemyPlacementDirty_ = true;
        enemyPlacementStatus_ = status;
    };
    if (auto response = codexPlacementClient_.TakeResult(); response && codexPendingIndex_ >= 0) {
        std::string notification = std::move(response->error);
        if (notification.empty()) {
            const auto answer = PlacementJson::parse(response->output, nullptr, false);
            if (!answer.is_object() || answer.size() != 2 || !answer.contains("reply") ||
                !answer["reply"].is_string() || !answer.contains("changes") || !answer["changes"].is_array()) {
                notification = "Codex の返答を読み取れませんでした。";
            } else {
                notification = answer["reply"].get<std::string>();
                if (notification.size() > 4096) notification = "Codex の返答が長すぎます。短く質問してください。";
                const auto& changes = answer["changes"];
                if (!changes.empty()) {
                    if (!target || codexPendingWave_ != waveTarget || codexPendingIndex_ != index || *target != codexPendingEnemy_) {
                        notification += "\n編集中の対象や設定が変わったため、変更案は適用されませんでした。";
                    } else {
                        auto updated = *target;
                        const auto fields = BuildCodexFields(*target, type, waveTarget, railLength);
                        if (ApplyCodexFields(updated, type, fields, changes)) {
                            codexUndoIndex_ = index;
                            codexUndoWave_ = waveTarget;
                            codexUndoEnemy_ = *target;
                            codexAppliedEnemy_ = updated;
                            commit(updated, "Codex の変更を仮適用しました。");
                            if (type == "StrafeEnemy") {
                                strafePreviewSelection_ = selectedEnemyPlacement_;
                                strafePreviewTime_ = 0.0f;
                                strafePreviewPlaying_ = true;
                                strafePreviewActive_ = true;
                            }
                        } else {
                            notification += "\n対象外の項目か範囲外の値があるため、変更案は適用されませんでした。";
                        }
                    }
                }
            }
        }
        codexPlacementHistory_.emplace_back("Codex", std::move(notification));
        codexPendingIndex_ = -1;
    }
    if (!codexPlacementChatOpen_) return;

    const auto* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 16.0f, viewport->WorkPos.y + 85.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2((std::min)(460.0f, viewport->WorkSize.x * 0.46f),
        (std::min)(570.0f, viewport->WorkSize.y - 100.0f)), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Codex チャット##PlacementChat", &codexPlacementChatOpen_, ImGuiWindowFlags_NoSavedSettings)) {
        if (!stageSettings_.allRangeMode) {
            if (ImGui::RadioButton("配置した敵", !codexPlacementTargetWave_)) codexPlacementTargetWave_ = false;
            ImGui::SameLine();
            if (ImGui::RadioButton("編隊", codexPlacementTargetWave_)) codexPlacementTargetWave_ = true;
        }
        const bool switchingTarget = codexPlacementTargetWave_ != waveTarget && !stageSettings_.allRangeMode;
        const std::string targetName = waveTarget ? "編隊 " + std::to_string(index + 1)
            : target ? target->value("name", std::string()) : "";
        if (target) {
            ImGui::TextWrapped("対象  %s", targetName.c_str());
            if (waveTarget && ImGui::BeginCombo("編集する編隊", targetName.c_str())) {
                for (int i = 0; i < static_cast<int>(waves.size()); ++i) {
                    const std::string label = "編隊 " + std::to_string(i + 1);
                    if (ImGui::Selectable(label.c_str(), selectedSwarmWave_ == i)) selectedSwarmWave_ = i;
                }
                ImGui::EndCombo();
            }
        } else {
            ImGui::TextWrapped(waveTarget ? "編隊敵の出現設定で、先に編隊を追加してください。"
                : "敵一覧かワールド上のアイコンから、編集したい敵を選んでください。");
        }
        const bool busy = codexPlacementClient_.IsBusy();
        if (busy) ImGui::TextUnformatted("Codex が設定を確認しています。");
        const float chatHeight = (std::max)(100.0f, ImGui::GetContentRegionAvail().y - 137.0f);
        if (ImGui::BeginChild("##CodexTimeline", ImVec2(0.0f, chatHeight), ImGuiChildFlags_Borders)) {
            if (codexPlacementHistory_.empty()) {
                ImGui::TextWrapped("「左奥から入って、右手前の高い位置へ2秒で抜けて」のように入力できます。");
            }
            for (const auto& [author, message] : codexPlacementHistory_) {
                ImGui::TextDisabled("%s", author.c_str());
                ImGui::TextWrapped("%s", message.c_str());
                ImGui::Spacing();
            }
            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 24.0f) ImGui::SetScrollHereY(1.0f);
        }
        ImGui::EndChild();
        ImGui::BeginDisabled(!target || switchingTarget || (waveTarget && selectedSwarmWave_ != index) || busy);
        const bool enter = ImGui::InputTextMultiline("##CodexPrompt", codexPlacementInput_, IM_ARRAYSIZE(codexPlacementInput_),
            ImVec2(-FLT_MIN, 62.0f), ImGuiInputTextFlags_CtrlEnterForNewLine | ImGuiInputTextFlags_EnterReturnsTrue);
        if ((ImGui::Button("送信") || enter) && codexPlacementInput_[0]) {
            const std::string message(codexPlacementInput_);
            PlacementJson context{
                {"stage", stageId_}, {"layoutFile", stageSettings_.layoutFile},
                {"target", targetName}, {"type", type}, {"request", message},
                {"editableFields", BuildCodexFields(*target, type, waveTarget, railLength)},
            };
            auto& history = context["conversation"] = PlacementJson::array();
            const size_t beginning = codexPlacementHistory_.size() > 4 ? codexPlacementHistory_.size() - 4 : 0;
            for (size_t i = beginning; i < codexPlacementHistory_.size(); ++i) {
                const auto& [author, text] = codexPlacementHistory_[i];
                history.push_back({{"speaker", author}, {"text", text}});
            }
            const std::string prompt =
                "You are integrated in MyEngine's enemy placement editor. Answer in concise Japanese. "
                "Only propose changes to the selected target using keys from editableFields. Do not edit files. "
                "Read the indicated project files only if needed. The editor snapshot is current, including unsaved changes. "
                "Return changes as a list of key and value pairs. Return an empty list for questions or unsupported actions. "
                "World position uses x right, y up, z forward. Strafe entryPoint and exitPoint are relative to the rail: "
                "x positive right, y positive up, z positive ahead. Supply all three coordinates for any point. "
                "Swarm formation: -1 automatic, 0 spiral, 1 wall, 2 glyph, 3 diamond, 4 wave, 5 arrow. "
                "Swarm direction: -1 right to left, 0 automatic, 1 left to right. Do not claim changes have been saved.\n"
                "Editor context:\n" + context.dump();
            if (codexPlacementClient_.Start(prompt)) {
                codexPendingEnemy_ = *target;
                codexPendingIndex_ = index;
                codexPendingWave_ = waveTarget;
                codexPlacementHistory_.emplace_back("あなた", message);
                if (codexPlacementHistory_.size() > 40) {
                    codexPlacementHistory_.erase(codexPlacementHistory_.begin(), codexPlacementHistory_.begin() + 2);
                }
                codexPlacementInput_[0] = '\0';
            } else {
                codexPlacementHistory_.emplace_back("Codex", "入力が長すぎるか、前の依頼が処理中です。");
            }
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (busy) {
            if (ImGui::Button("中止")) {
                codexPlacementClient_.Cancel();
                codexPendingIndex_ = -1;
                codexPlacementHistory_.emplace_back("Codex", "依頼を中止しました。");
            }
        } else if (target && !switchingTarget && codexUndoWave_ == waveTarget && codexUndoIndex_ == index && *target == codexAppliedEnemy_) {
            if (ImGui::Button("AI の変更を元に戻す")) {
                commit(codexUndoEnemy_, "Codex の変更を元に戻しました。");
                codexUndoIndex_ = -1;
            }
        }
    }
    ImGui::End();
}
#endif

// 開発用の画面に内部状態や調整項目を表示する。
void GamePlayScene::DrawImGui()
{
    if (player_ && player_->IsClearing()) { return; }
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    enemyPlacementToolbarHovered_ = false;
    if (!isPaused_) DrawEnemyPlacementEditor();
    if (enemyPlacementOpen_) return;
#endif
#ifdef USE_IMGUI
    if (isPaused_) return; // Native UI handles all pause mouse input, including Release.
#endif
#if defined(ENABLE_DEVELOPMENT_TOOLS) && !defined(_DEBUG)
    // Keep the TAB pause menu available alongside the legacy ImGui tools.
    if (!DevelopmentWebPanel::GetInstance().IsLegacyUiVisible()) {
        editorManager_->DrawGizmo(camera_.get());
        return;
    }
#endif
#ifdef USE_IMGUI
    // ボス出現時、画面上部中央にスタイリッシュな2本の横長HPバーをHUD風にオーバーレイ表示する
    if (GetActiveBoss() != nullptr && !GetActiveBoss()->IsDeathSequenceFinished()) {
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        // 画面上部中央付近に横幅550pxで表示
        ImVec2 windowPos = ImVec2(viewport->Pos.x + viewport->Size.x * 0.5f - 275.0f, viewport->Pos.y + 40.0f);
        ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(550.0f, 95.0f), ImGuiCond_Always);

        // 背景・タイトルバー・枠線などを非表示にして、HUDスプライトのように見せる
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoTitleBar |
                                       ImGuiWindowFlags_NoResize |
                                       ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoScrollbar |
                                       ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoBackground;

        if (ImGui::Begin("Boss HP HUD", nullptr, windowFlags)) {
            // ボス名称
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, kBossWarningTextRedGreenComponent, kBossWarningTextRedGreenComponent, 1.0f));
            const char* debugBossName = "FEAR WORM";
            if (stageSettings_.bossType == "IceJellyfish") {
                debugBossName = "ICE JELLYFISH";
            }
            ImGui::Text("BOSS: %s", debugBossName);
            ImGui::PopStyleColor();

            // 頭部HPバー (ネオンブルー)
            float headFraction = GetActiveBoss()->GetHeadHpFraction();
            ImGui::Text(stageSettings_.bossType == "IceJellyfish" ? "CORE HP  " : "HEAD CORE  ");
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(kBossWarningTextRedGreenComponent, kBossHeadHpGreenComponent, 1.0f, 1.0f)); // ネオンブルー
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(kBossHeadHpPanelRed, kBossWarningTextRedGreenComponent, kBossHeadHpPanelBlue, kBossHpPanelAlpha));       // 暗い青背景
            ImGui::ProgressBar(headFraction, ImVec2(-1, 14.0f), "");
            ImGui::PopStyleColor(2);

            // 胴体HPバー (ネオンレッド + 胴体数に応じた9分割の区切り線)
            float bodyFraction = GetActiveBoss()->GetBodyHpFraction();
            ImGui::Text(stageSettings_.bossType == "IceJellyfish" ? "TENTACLES  " : "BODY SHIELD");
            ImGui::SameLine();

            ImVec2 barPosMin = ImGui::GetCursorScreenPos();

            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(1.0f, kBossWarningTextRedGreenComponent, kBossWarningTextRedGreenComponent, 1.0f)); // ネオンレッド
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(kBossHeadHpPanelBlue, kBossHeadHpPanelRed, kBossHeadHpPanelRed, kBossHpPanelAlpha));       // 暗い赤背景
            ImGui::ProgressBar(bodyFraction, ImVec2(-1, 14.0f), "");
            ImGui::PopStyleColor(2);

            // 直前に描画したProgressBarの領域を取得して、9分割(8本の縦線)で区切る
            ImVec2 barPosMax = ImGui::GetItemRectMax();
            float barWidth = barPosMax.x - barPosMin.x;
            const int kSegmentDivisions = stageSettings_.bossType == "IceJellyfish" ? 6 : 9;
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            ImU32 lineColor = IM_COL32(kHpSeparatorRgb, kHpSeparatorRgb, kHpSeparatorRgb, kHpSeparatorAlpha); // ほぼ黒のシャープな区切り線

            for (int i = 1; i < kSegmentDivisions; ++i) {
                float splitX = barPosMin.x + (barWidth * i / static_cast<float>(kSegmentDivisions));
                drawList->AddLine(
                    ImVec2(splitX, barPosMin.y),
                    ImVec2(splitX, barPosMax.y),
                    lineColor,
                    kBossHpSeparatorThickness // 2pxの太さでしっかり区切る
                );
            }
        }
        ImGui::End();
    }

    camera_->DrawImGui();
    editorManager_->DrawImGui();
    editorManager_->DrawGizmo(camera_.get());
    player_->DrawImGui();

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    ImGui::Begin("MoveEnemy Adjuster");
    int32_t moveEnemyCount = 0;
    for (std::unique_ptr<BaseEnemy>& enemy : enemies_) {
        if (!enemy->IsDead()) {
            auto debugView = enemy->CreateDebugView();
            if (debugView && debugView->HasMovementControls()) {
                char label[64];
                sprintf_s(label, "MoveEnemy [%d]", moveEnemyCount);
                if (ImGui::TreeNode(label)) {
                    debugView->DrawInspector();
                    ImGui::TreePop();
                }
                moveEnemyCount = moveEnemyCount + 1;
            }
        }
    }
    if (moveEnemyCount == 0) {
        ImGui::Text("No active MoveEnemy found.");
    }
    ImGui::End();
#endif

    ImGui::Begin("Camera Adjuster");
    ImGui::DragFloat("Height Follow Factor", &gameplayCamera_.GetFollowSettings().heightFollowFactor, kCameraFollowEditorStep, 0.0f, 1.0f);
    ImGui::DragFloat("Look Up Factor", &gameplayCamera_.GetFollowSettings().lookUpFactor, 0.01f, 0.0f, 2.0f);
    ImGui::End();

    ImGui::Begin("Debug Teleport Menu");
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    if (auto view = GetActiveBoss() ? GetActiveBoss()->CreateDebugView() : nullptr;
        view && view->HasBossInspector()) {
        view->DrawBossInspector(showIceJellyfishCollision_, railDistance_, stageSettings_.bossPosition);
    }
#endif
    if (GetActiveBoss() != nullptr) {
        ImGui::Text("Boss Z: %.2f", GetActiveBoss()->GetPosition().z);
        if (ImGui::Button("Teleport to Boss")) {
            float bossZ = GetActiveBoss()->GetPosition().z;
            railDistance_ = bossZ - kDrawImGuiRailDistanceOffset;
            if (railDistance_ < 0.0f) {
                railDistance_ = 0.0f;
            }
        }
    } else {
        ImGui::Text("Boss has not spawned yet.");
        if (ImGui::Button("Warp to Boss Area (Trigger Spawn)")) {
            railDistance_ = kDrawImGuiRailDistanceDefault;
        }
    }
    ImGui::End();
#endif
}

#if defined(ENABLE_DEVELOPMENT_TOOLS)
namespace {
constexpr float kObjectPositionXLowerLimitMagnitude = 10000.0f;
constexpr float kObjectPositionXUpperLimit = 10000.0f;
constexpr float kObjectPositionYLowerLimitMagnitude = 10000.0f;
constexpr float kObjectPositionYUpperLimit = 10000.0f;
constexpr float kObjectPositionZLowerLimitMagnitude = 10000.0f;
constexpr float kObjectPositionZUpperLimit = 10000.0f;
constexpr float kObjectRotationXLowerLimitMagnitude = 6.28f;
constexpr float kObjectRotationXUpperLimit = 6.28f;
constexpr float kObjectRotationYLowerLimitMagnitude = 6.28f;
constexpr float kObjectRotationYUpperLimit = 6.28f;
constexpr float kObjectRotationZLowerLimitMagnitude = 6.28f;
constexpr float kObjectRotationZUpperLimit = 6.28f;
constexpr float kObjectScaleXMinimum = 0.01f;
constexpr float kObjectScaleXMaximum = 100.0f;
constexpr float kObjectScaleYMinimum = 0.01f;
constexpr float kObjectScaleYMaximum = 100.0f;
constexpr float kObjectScaleZMinimum = 0.01f;
constexpr float kObjectScaleZMaximum = 100.0f;
constexpr float kDirectionalIntensityMaximum = 5.0f;
constexpr float kPointPositionXLowerLimitMagnitude = 10.0f;
constexpr float kPointPositionXUpperLimit = 10.0f;
constexpr float kPointPositionYLowerLimitMagnitude = 10.0f;
constexpr float kPointPositionYUpperLimit = 10.0f;
constexpr float kPointPositionZLowerLimitMagnitude = 10.0f;
constexpr float kPointPositionZUpperLimit = 10.0f;
constexpr float kPointIntensityMaximum = 5.0f;
constexpr float kPointRadiusMinimumAction = 0.1f;
constexpr float kPointRadiusMaximumAction = 30.0f;
constexpr float kPointDecayMinimum = 0.1f;
constexpr float kPointDecayMaximum = 5.0f;
constexpr float kSpotIntensityMaximum = 10.0f;
constexpr float kSpotDistanceMinimumAction = 0.1f;
constexpr float kSpotDistanceMaximumAction = 30.0f;
constexpr float kSpotDecayMinimum = 0.1f;
constexpr float kSpotDecayMaximum = 5.0f;
constexpr float kSpotAngleMinimumDegrees = 2.0f;
constexpr float kSpotAngleMaximumDegrees = 90.0f;
constexpr float kCameraLookUpMaximum = 2.0f;
constexpr float kApplyDevelopmentActionNumberThreshold = 0.5f;
constexpr float kCameraScaleXMinimum = 0.01f;
constexpr float kCameraScaleXMaximum = 10.0f;
constexpr float kCameraScaleYMinimum = 0.01f;
constexpr float kCameraScaleYMaximum = 10.0f;
constexpr float kCameraScaleZMinimum = 0.01f;
constexpr float kCameraScaleZMaximum = 10.0f;
constexpr float kCollisionDebugMinimumDistance = 20.0f;
constexpr float kCollisionDebugMaximumDistance = 2000.0f;
constexpr float kApplyDevelopmentActionRailDistanceDefault = 1750.0f;
constexpr float kApplyDevelopmentActionBossOffset = 130.0f;
constexpr float kApplyDevelopmentActionRailDistanceOffset = 200.0f;
}

// 開発用パネルへこのシーンを登録し、内部状態の確認や設定変更を受け付ける。
void GamePlayScene::RegisterDevelopmentPanel()
{
    DevelopmentWebPanel::GetInstance().RegisterSource(this, "gameplay", "ゲームプレイ", true,
        &GamePlayScene::GetDevelopmentState, &GamePlayScene::GetDevelopmentControls,
        &GamePlayScene::SetDevelopmentBool, &GamePlayScene::SetDevelopmentNumber,
        &GamePlayScene::ExecuteDevelopmentCommand);
}

// 開発用パネルに表示する操作項目をJSONとして組み立てる。
nlohmann::json GamePlayScene::GetDevelopmentControls() const
{
    static const nlohmann::json kControls = nlohmann::json::array({
        {{"key", "controlMode"}, {"label", "操作モード"}, {"group", "操作・カメラ"}, {"type", "select"}, {"options", nlohmann::json::array({{{"value", 0.0}, {"label", "WASD＋マウス"}}, {{"value", 1.0}, {"label", "Controller"}}})}},
        {{"key", "mouseSensitivity"}, {"label", "マウス感度"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.5}, {"maximum", 2}, {"step", 0.1}},
        {{"key", "cameraHeightFollowFactor"}, {"label", "高さ追従率"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "cameraLookUpFactor"}, {"label", "見上げ率"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0}, {"maximum", 2}, {"step", 0.01}},
        {{"key", "cameraX"}, {"label", "カメラ位置 X"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}},
        {{"key", "cameraY"}, {"label", "カメラ位置 Y"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}},
        {{"key", "cameraZ"}, {"label", "カメラ位置 Z"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}},
        {{"key", "cameraRotX"}, {"label", "カメラ回転 X"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}},
        {{"key", "cameraRotY"}, {"label", "カメラ回転 Y"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}},
        {{"key", "cameraRotZ"}, {"label", "カメラ回転 Z"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}},
        {{"key", "cameraScaleX"}, {"label", "カメラ倍率 X"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 10}, {"step", 0.01}},
        {{"key", "cameraScaleY"}, {"label", "カメラ倍率 Y"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 10}, {"step", 0.01}},
        {{"key", "cameraScaleZ"}, {"label", "カメラ倍率 Z"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 10}, {"step", 0.01}},
        {{"key", "cameraFovY"}, {"label", "視野角（rad）"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 3.13}, {"step", 0.01}},
        {{"key", "cameraNearClip"}, {"label", "近クリップ"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.001}, {"maximum", 10000}, {"step", 0.01}},
        {{"key", "cameraFarClip"}, {"label", "遠クリップ"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 10000}, {"step", 1}},
        {{"key", "lightEnabled"}, {"label", "平行光"}, {"group", "平行光・環境光"}, {"type", "bool"}},
        {{"key", "lightColorR"}, {"label", "光の色 R"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightColorG"}, {"label", "光の色 G"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightColorB"}, {"label", "光の色 B"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightIntensity"}, {"label", "光の強さ"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 5}, {"step", 0.05}},
        {{"key", "lightDirX"}, {"label", "光の向き X"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightDirY"}, {"label", "光の向き Y"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightDirZ"}, {"label", "光の向き Z"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "ambientColorR"}, {"label", "環境光 R"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "ambientColorG"}, {"label", "環境光 G"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "ambientColorB"}, {"label", "環境光 B"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "ambientIntensity"}, {"label", "環境光の強さ"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "pointEnabled"}, {"label", "点光源"}, {"group", "点光源"}, {"type", "bool"}},
        {{"key", "pointColorR"}, {"label", "色 R"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "pointColorG"}, {"label", "色 G"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "pointColorB"}, {"label", "色 B"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "pointPosX"}, {"label", "位置 X"}, {"group", "点光源"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "pointPosY"}, {"label", "位置 Y"}, {"group", "点光源"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "pointPosZ"}, {"label", "位置 Z"}, {"group", "点光源"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "pointIntensity"}, {"label", "強さ"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0}, {"maximum", 5}, {"step", 0.05}},
        {{"key", "pointRadius"}, {"label", "半径"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0.1}, {"maximum", 30}, {"step", 0.1}},
        {{"key", "pointDecay"}, {"label", "減衰"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0.1}, {"maximum", 5}, {"step", 0.1}},
        {{"key", "spotEnabled"}, {"label", "スポットライト"}, {"group", "スポットライト"}, {"type", "bool"}},
        {{"key", "spotColorR"}, {"label", "色 R"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotColorG"}, {"label", "色 G"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotColorB"}, {"label", "色 B"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotPosX"}, {"label", "位置 X"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "spotPosY"}, {"label", "位置 Y"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "spotPosZ"}, {"label", "位置 Z"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "spotDirX"}, {"label", "向き X"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotDirY"}, {"label", "向き Y"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotDirZ"}, {"label", "向き Z"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotIntensity"}, {"label", "強さ"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0}, {"maximum", 10}, {"step", 0.05}},
        {{"key", "spotDistance"}, {"label", "距離"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0.1}, {"maximum", 30}, {"step", 0.1}},
        {{"key", "spotDecay"}, {"label", "減衰"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0.1}, {"maximum", 5}, {"step", 0.1}},
        {{"key", "spotAngleDeg"}, {"label", "角度（度）"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 2}, {"maximum", 90}, {"step", 1}},
        {{"key", "spotFalloffStartDeg"}, {"label", "減衰開始角（度）"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 1}, {"maximum", 89}, {"step", 1}},
        {{"key", "invincibleMode"}, {"label", "無敵モード"}, {"type", "bool"}, {"group", "操作"}},
        {{"key", "freeCamera"}, {"label", "自由カメラ"}, {"type", "bool"}, {"group", "操作"}},
        {{"key", "paused"}, {"label", "一時停止"}, {"type", "bool"}, {"group", "操作"}},
        {{"key", "cameraSpeed"}, {"label", "自由カメラ速度"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 1000}, {"step", 0.1}, {"group", "操作"}},
        {{"key", "step"}, {"label", "1フレーム進める"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "returnCamera"}, {"label", "プレイヤーカメラに戻る"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "resetLight"}, {"label", "光をリセット"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "resetLightDirection"}, {"label", "光の向きをリセット"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "teleportBoss"}, {"label", "現在のボス付近へ"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "teleportJellyfish"}, {"label", "クラゲ付近へ"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "teleportBossArea"}, {"label", "ボス出現エリアへ"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "warpRailDistance"}, {"valueKey", "railDistance"}, {"label", "レール進行距離（ワープ）"}, {"type", "number"}, {"minimum", -20000}, {"maximum", 50000}, {"step", 10}, {"group", "操作"}},
        {{"key", "editorSave"}, {"label", "シーンを保存"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "editorLoad"}, {"label", "シーンを読み込む"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "showRail"}, {"label", "レール"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showCollision"}, {"label", "当たり判定"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showPlayer"}, {"label", "プレイヤー"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showEnemy"}, {"label", "敵・ボス"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showStage"}, {"label", "地形"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showBullet"}, {"label", "弾"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showIce"}, {"label", "クラゲの部位"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "collisionOverlay"}, {"label", "線を手前に表示"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "drawDistance"}, {"label", "当たり判定の表示距離"}, {"type", "number"}, {"minimum", 20}, {"maximum", 2000}, {"step", 10}, {"group", "デバッグ表示"}},
        {{"key", "objectX"}, {"label", "位置 X"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}, {"group", "オブジェクト"}},
        {{"key", "objectRotX"}, {"label", "回転 X"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectScaleX"}, {"label", "倍率 X"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 100}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectY"}, {"label", "位置 Y"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}, {"group", "オブジェクト"}},
        {{"key", "objectRotY"}, {"label", "回転 Y"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectScaleY"}, {"label", "倍率 Y"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 100}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectZ"}, {"label", "位置 Z"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}, {"group", "オブジェクト"}},
        {{"key", "objectRotZ"}, {"label", "回転 Z"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectScaleZ"}, {"label", "倍率 Z"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 100}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "gizmoMode"}, {"label", "ギズモ"}, {"group", "オブジェクト"}, {"type", "select"}, {"options", nlohmann::json::array({{{"value", 0}, {"label", "移動"}}, {{"value", 1}, {"label", "回転"}}, {{"value", 2}, {"label", "拡大縮小"}}})}},
    });
    nlohmann::json controls = kControls;
    nlohmann::json options = nlohmann::json::array({{{"value",-1},{"label","未選択"}}});
    const auto& objects = sceneObjectManager_->GetObjects();
    for (std::size_t index = 0; index < objects.size(); ++index) {
        options.push_back({{"value",index},{"label",objects[index]->GetName()}});
    }
    controls.push_back({{"key","objectSelect"},{"valueKey","selectedObject"},{"label","オブジェクト"},
        {"type","select"},{"group","オブジェクト"},{"options",std::move(options)}});
    int enemyIndex = 0;
    for (const auto& enemy : enemies_) {
        if (enemy->IsDead()) continue;
        auto view = enemy->CreateDebugView();
        if (!view || !view->HasMovementControls()) continue;
        view->AppendControls(controls, enemyIndex++);
    }    return controls;
}

// 開発パネルからの真偽値変更を、共通の設定反映処理へ渡す。
bool GamePlayScene::SetDevelopmentBool(const std::string& key, bool isEnabled)
{
    if (isEnabled) { return ApplyDevelopmentAction(key, "true"); }
    return ApplyDevelopmentAction(key, "false");
}

// 開発パネルからの数値変更を、共通の設定反映処理へ渡す。
bool GamePlayScene::SetDevelopmentNumber(const std::string& key, double value)
{
    if (!std::isfinite(value)) { return false; }
    return ApplyDevelopmentAction(key, nlohmann::json(value).dump());
}

// 開発パネルで指定されたコマンドを実行する。
bool GamePlayScene::ExecuteDevelopmentCommand(const std::string& key)
{
    return ApplyDevelopmentAction(key, "");
}

// シーンの現在状態を、開発パネル向けのJSONへまとめる。
nlohmann::json GamePlayScene::GetDevelopmentState() const
{
    BaseBoss* boss = GetActiveBoss();
    std::unique_ptr<BaseEnemyDebugView> bossDebug;
    float bossZ = 0.0f;
    if (boss != nullptr) {
        bossDebug = boss->CreateDebugView();
        bossZ = boss->GetPosition().z;
    }
    const bool hasBossInspector = bossDebug && bossDebug->HasBossInspector();
    nlohmann::json bossHp = nullptr;
    if (hasBossInspector) {
        bossHp = bossDebug->GetBossHp();
    }
    nlohmann::json state = {
        { "active", true },
        { "freeCamera", debugCameraController_->GetDebugMode() },
        { "cameraSpeed", debugCameraController_->GetMoveSpeed() },
        { "paused", isDevelopmentPaused_ },
        { "invincibleMode", player_->IsInvincibleMode() },
        { "playerHp", player_->GetCurrentHp() },
        { "playerMaxHp", player_->GetMaxHp() },
        { "showRail", showRailDebug_ },
        { "showCollision", showCollisionDebug_ },
        { "showPlayer", showPlayerCollision_ },
        { "showEnemy", showEnemyCollision_ },
        { "showStage", showStageCollision_ },
        { "showBullet", showBulletCollision_ },
        { "showIce", showIceJellyfishCollision_ },
        { "controlMode", static_cast<int>(controlMode_) },
        { "mouseSensitivity", mouseSensitivity_ },
        { "cameraHeightFollowFactor", gameplayCamera_.GetFollowSettings().heightFollowFactor },
        { "cameraLookUpFactor", gameplayCamera_.GetFollowSettings().lookUpFactor },
        { "cameraX", camera_->GetTranslate().x }, { "cameraY", camera_->GetTranslate().y },
        { "cameraZ", camera_->GetTranslate().z },
        { "cameraRotX", camera_->GetRotate().x }, { "cameraRotY", camera_->GetRotate().y },
        { "cameraRotZ", camera_->GetRotate().z },
        { "cameraScaleX", camera_->GetScale().x }, { "cameraScaleY", camera_->GetScale().y },
        { "cameraScaleZ", camera_->GetScale().z },
        { "cameraFovY", camera_->GetFovY() }, { "cameraNearClip", camera_->GetNearClip() },
        { "cameraFarClip", camera_->GetFarClip() },
        { "lightEnabled", isLightEnabled_ },
        { "lightColorR", lightColor_.x }, { "lightColorG", lightColor_.y }, { "lightColorB", lightColor_.z },
        { "lightIntensity", lightIntensity_ },
        { "lightDirX", lightDir_.x }, { "lightDirY", lightDir_.y }, { "lightDirZ", lightDir_.z },
        { "ambientColorR", ambientColor_.x }, { "ambientColorG", ambientColor_.y },
        { "ambientColorB", ambientColor_.z }, { "ambientIntensity", ambientColor_.w },
        { "pointEnabled", pointEnabled_ },
        { "pointColorR", pointColor_.x }, { "pointColorG", pointColor_.y }, { "pointColorB", pointColor_.z },
        { "pointPosX", pointPos_.x }, { "pointPosY", pointPos_.y }, { "pointPosZ", pointPos_.z },
        { "pointIntensity", pointIntensity_ }, { "pointRadius", pointRadius_ }, { "pointDecay", pointDecay_ },
        { "spotEnabled", spotEnabled_ },
        { "spotColorR", spotColor_.x }, { "spotColorG", spotColor_.y }, { "spotColorB", spotColor_.z },
        { "spotPosX", spotPos_.x }, { "spotPosY", spotPos_.y }, { "spotPosZ", spotPos_.z },
        { "spotDirX", spotDir_.x }, { "spotDirY", spotDir_.y }, { "spotDirZ", spotDir_.z },
        { "spotIntensity", spotIntensity_ }, { "spotDistance", spotDistance_ },
        { "spotDecay", spotDecay_ }, { "spotAngleDeg", spotAngleDeg_ },
        { "spotFalloffStartDeg", spotFalloffStartDeg_ },
        { "collisionOverlay", collisionOverlay_ },
        { "drawDistance", collisionDrawDistance_ },
        { "railDistance", railDistance_ },
        { "bossAvailable", boss != nullptr && !boss->IsDead() },
        { "jellyfishAvailable", hasBossInspector && !boss->IsDead() },
        { "bossZ", bossZ },
        { "bossHp", bossHp }
    };
    state["moveEnemies"] = nlohmann::json::array();
    state["objects"] = nlohmann::json::array();
    state["selectedObject"] = nullptr;
    state["gizmoMode"] = static_cast<int>(editorManager_->GetGizmoMode());
    const auto& sceneObjects = sceneObjectManager_->GetObjects();
    for (std::size_t index = 0; index < sceneObjects.size(); ++index) {
        const Object3d* object = sceneObjects[index].get();
        state["objects"].push_back({{"index", index}, {"name", object->GetName()}});
        if (object == editorManager_->GetSelectedObject()) {
            state["selectedObject"] = index;
            state["objectX"] = object->GetTranslate().x;
            state["objectY"] = object->GetTranslate().y;
            state["objectZ"] = object->GetTranslate().z;
            state["objectRotX"] = object->GetRotate().x;
            state["objectRotY"] = object->GetRotate().y;
            state["objectRotZ"] = object->GetRotate().z;
            state["objectScaleX"] = object->GetScale().x;
            state["objectScaleY"] = object->GetScale().y;
            state["objectScaleZ"] = object->GetScale().z;
        }
    }
    int moveEnemyIndex = 0;
    for (const auto& enemy : enemies_) {
        if (enemy->IsDead()) continue;
        auto view = enemy->CreateDebugView();
        if (view && view->HasMovementControls()) {
            state["moveEnemies"].push_back(view->GetState(moveEnemyIndex++));
        }
    }    for (const auto& enemy : state["moveEnemies"]) {
        const std::string prefix = "enemy." + std::to_string(enemy["index"].get<int>()) + ".";
        for (const char* field : {"pattern", "speed", "amplitude", "frequency"}) { state[prefix+field] = enemy[field]; }
    }
    return state;
}

// シーンの開発用状態をJSON文字列に変換する。
std::string GamePlayScene::GetDevelopmentStateJson() const
{
    return GetDevelopmentState().dump();
}

// 指定されたキーと値を調べ、対応する検証用設定や操作へ反映する。
bool GamePlayScene::ApplyDevelopmentAction(const std::string& key, const std::string& value)
{
    if ((key == "invincibleMode" || key == "lightEnabled" || key == "pointEnabled" || key == "spotEnabled" || key == "freeCamera" || key == "paused" || key == "showRail" || key == "showCollision" || key == "showPlayer" || key == "showEnemy" || key == "showStage" || key == "showBullet" || key == "showIce" || key == "collisionOverlay") && value != "true" && value != "false") { return false; }
    const bool isEnabled = value == "true";
    if (key == "invincibleMode") {
        player_->SetInvincibleMode(isEnabled);
        return true;
    }
    if (key == "editorSave") { editorManager_->SaveJson("resources/SettingsJson/Debug/TestScene.json"); return true; }
    if (key == "editorLoad") { editorManager_->LoadJson("resources/SettingsJson/Debug/TestScene.json"); return true; }
    if (key == "objectSelect" || key == "gizmoMode") {
        char* end = nullptr;
        const long index = std::strtol(value.c_str(), &end, 10);
        if (end == value.c_str() || *end != '\0') return false;
        if (key == "gizmoMode") {
            if (index < 0 || index > 2) { return false; }
            editorManager_->SetGizmoMode(static_cast<GizmoMode>(index));
        } else if (index == -1) {
            editorManager_->SetSelectedObject(nullptr);
        } else if (index >= 0 && static_cast<std::size_t>(index) < sceneObjectManager_->GetObjects().size()) {
            editorManager_->SetSelectedObject(sceneObjectManager_->GetObjects()[index].get());
        } else { return false; }
        return true;
    }
    if (key.starts_with("object")) {
        Object3d* object = editorManager_->GetSelectedObject();
        if (!object) return false;
        char* end = nullptr;
        const float number = std::strtof(value.c_str(), &end);
        if (end == value.c_str() || *end != '\0' || !std::isfinite(number)) return false;
        if (key != "objectX" && key != "objectY" && key != "objectZ" &&
            key != "objectRotX" && key != "objectRotY" && key != "objectRotZ" &&
            key != "objectScaleX" && key != "objectScaleY" && key != "objectScaleZ") { return false; }
        Vector3 translate = object->GetTranslate();
        Vector3 rotate = object->GetRotate();
        Vector3 scale = object->GetScale();
#define OBJECT_FIELD(name, field, low, high) if (key == name) { field = std::clamp(number, low, high); }
        OBJECT_FIELD("objectX", translate.x, -kObjectPositionXLowerLimitMagnitude, kObjectPositionXUpperLimit)
        OBJECT_FIELD("objectY", translate.y, -kObjectPositionYLowerLimitMagnitude, kObjectPositionYUpperLimit)
        OBJECT_FIELD("objectZ", translate.z, -kObjectPositionZLowerLimitMagnitude, kObjectPositionZUpperLimit)
        OBJECT_FIELD("objectRotX", rotate.x, -kObjectRotationXLowerLimitMagnitude, kObjectRotationXUpperLimit)
        OBJECT_FIELD("objectRotY", rotate.y, -kObjectRotationYLowerLimitMagnitude, kObjectRotationYUpperLimit)
        OBJECT_FIELD("objectRotZ", rotate.z, -kObjectRotationZLowerLimitMagnitude, kObjectRotationZUpperLimit)
        OBJECT_FIELD("objectScaleX", scale.x, kObjectScaleXMinimum, kObjectScaleXMaximum)
        OBJECT_FIELD("objectScaleY", scale.y, kObjectScaleYMinimum, kObjectScaleYMaximum)
        OBJECT_FIELD("objectScaleZ", scale.z, kObjectScaleZMinimum, kObjectScaleZMaximum)
#undef OBJECT_FIELD
        object->SetTranslate(translate);
        object->SetRotate(rotate);
        object->SetScale(scale);
        return true;
    }
    if (key.starts_with("enemy.")) {
        const std::size_t separator = key.find('.', 6);
        if (separator == std::string::npos) return false;
        const std::string indexText = key.substr(6, separator - 6);
        char* indexEnd = nullptr;
        const long targetIndex = std::strtol(indexText.c_str(), &indexEnd, 10);
        if (indexEnd == indexText.c_str() || *indexEnd != '\0' || targetIndex < 0) return false;
        int currentIndex = 0;
        for (const auto& enemy : enemies_) {
            if (enemy->IsDead()) continue;
            auto view = enemy->CreateDebugView();
            if (!view || !view->HasMovementControls()) continue;
            if (currentIndex++ != targetIndex) continue;
            return view->Apply(key.substr(separator + 1), value);
        }
        return false;
    }
    if (key == "lightEnabled") { isLightEnabled_ = isEnabled; ApplyDevelopmentLighting(); return true; }
    if (key == "pointEnabled") { pointEnabled_ = isEnabled; ApplyDevelopmentLighting(); return true; }
    if (key == "spotEnabled") { spotEnabled_ = isEnabled; ApplyDevelopmentLighting(); return true; }
    if (key == "resetLightDirection") {
        lightDir_ = VisualPresetLibrary::GetInstance().GetLighting(stageId_).direction;
        ApplyDevelopmentLighting();
        return true;
    }
    if (key == "resetLight") {
        isLightEnabled_ = true;
        ApplyStageVisualPreset();
        ApplyDevelopmentLighting();
        return true;
    }
    char* settingEnd = nullptr;
    const float number = std::strtof(value.c_str(), &settingEnd);
    if (settingEnd != value.c_str() && *settingEnd == '\0' && std::isfinite(number)) {
#define SET_LIGHT(name, field, low, high) if (key == name) { field = std::clamp(number, low, high); ApplyDevelopmentLighting(); return true; }
#define SET_VALUE(name, field, low, high) if (key == name) { field = std::clamp(number, low, high); return true; }
        SET_LIGHT("lightColorR", lightColor_.x, 0.0f, 1.0f)
        SET_LIGHT("lightColorG", lightColor_.y, 0.0f, 1.0f)
        SET_LIGHT("lightColorB", lightColor_.z, 0.0f, 1.0f)
        SET_LIGHT("lightIntensity", lightIntensity_, 0.0f, kDirectionalIntensityMaximum)
        SET_LIGHT("lightDirX", lightDir_.x, -1.0f, 1.0f)
        SET_LIGHT("lightDirY", lightDir_.y, -1.0f, 1.0f)
        SET_LIGHT("lightDirZ", lightDir_.z, -1.0f, 1.0f)
        SET_LIGHT("ambientColorR", ambientColor_.x, 0.0f, 1.0f)
        SET_LIGHT("ambientColorG", ambientColor_.y, 0.0f, 1.0f)
        SET_LIGHT("ambientColorB", ambientColor_.z, 0.0f, 1.0f)
        SET_LIGHT("ambientIntensity", ambientColor_.w, 0.0f, 1.0f)
        SET_LIGHT("pointColorR", pointColor_.x, 0.0f, 1.0f)
        SET_LIGHT("pointColorG", pointColor_.y, 0.0f, 1.0f)
        SET_LIGHT("pointColorB", pointColor_.z, 0.0f, 1.0f)
        SET_LIGHT("pointPosX", pointPos_.x, -kPointPositionXLowerLimitMagnitude, kPointPositionXUpperLimit)
        SET_LIGHT("pointPosY", pointPos_.y, -kPointPositionYLowerLimitMagnitude, kPointPositionYUpperLimit)
        SET_LIGHT("pointPosZ", pointPos_.z, -kPointPositionZLowerLimitMagnitude, kPointPositionZUpperLimit)
        SET_LIGHT("pointIntensity", pointIntensity_, 0.0f, kPointIntensityMaximum)
        SET_LIGHT("pointRadius", pointRadius_, kPointRadiusMinimumAction, kPointRadiusMaximumAction)
        SET_LIGHT("pointDecay", pointDecay_, kPointDecayMinimum, kPointDecayMaximum)
        SET_LIGHT("spotColorR", spotColor_.x, 0.0f, 1.0f)
        SET_LIGHT("spotColorG", spotColor_.y, 0.0f, 1.0f)
        SET_LIGHT("spotColorB", spotColor_.z, 0.0f, 1.0f)
        SET_LIGHT("spotPosX", spotPos_.x, -kPointPositionXLowerLimitMagnitude, kPointPositionXUpperLimit)
        SET_LIGHT("spotPosY", spotPos_.y, -kPointPositionYLowerLimitMagnitude, kPointPositionYUpperLimit)
        SET_LIGHT("spotPosZ", spotPos_.z, -kPointPositionZLowerLimitMagnitude, kPointPositionZUpperLimit)
        SET_LIGHT("spotDirX", spotDir_.x, -1.0f, 1.0f)
        SET_LIGHT("spotDirY", spotDir_.y, -1.0f, 1.0f)
        SET_LIGHT("spotDirZ", spotDir_.z, -1.0f, 1.0f)
        SET_LIGHT("spotIntensity", spotIntensity_, 0.0f, kSpotIntensityMaximum)
        SET_LIGHT("spotDistance", spotDistance_, kSpotDistanceMinimumAction, kSpotDistanceMaximumAction)
        SET_LIGHT("spotDecay", spotDecay_, kSpotDecayMinimum, kSpotDecayMaximum)
        if (key == "spotAngleDeg") {
            spotAngleDeg_ = std::clamp(number, kSpotAngleMinimumDegrees, kSpotAngleMaximumDegrees);
            spotFalloffStartDeg_ = (std::min)(spotFalloffStartDeg_, spotAngleDeg_ - 1.0f);
            ApplyDevelopmentLighting();
            return true;
        }
        if (key == "spotFalloffStartDeg") {
            spotFalloffStartDeg_ = std::clamp(number, 1.0f, spotAngleDeg_ - 1.0f);
            ApplyDevelopmentLighting();
            return true;
        }
        SET_VALUE("cameraHeightFollowFactor", gameplayCamera_.GetFollowSettings().heightFollowFactor, 0.0f, 1.0f)
        SET_VALUE("cameraLookUpFactor", gameplayCamera_.GetFollowSettings().lookUpFactor, 0.0f, kCameraLookUpMaximum)
        if (key == "controlMode") {
            if (number >= kApplyDevelopmentActionNumberThreshold) {
                controlMode_ = Player::ControlMode::Controller;
            } else {
                controlMode_ = Player::ControlMode::KeyboardAndMouse;
            }
            player_->SetControlMode(controlMode_);
            return true;
        }
        if (key == "mouseSensitivity") {
            mouseSensitivity_ = std::clamp(number, 0.5f, 2.0f);
            player_->SetMouseSensitivity(mouseSensitivity_);
            return true;
        }
        if (key == "cameraFovY") {
            const float fovY = std::clamp(number, 0.01f, 3.13f);
            gameplayCamera_.SetFovY(fovY);
            camera_->SetFovY(fovY);
            return true;
        }
        if (key == "cameraNearClip") { camera_->SetNearClip(std::clamp(number, 0.001f, camera_->GetFarClip() - 0.001f)); return true; }
        if (key == "cameraFarClip") { camera_->SetFarClip(std::clamp(number, camera_->GetNearClip() + 0.001f, 10000.0f)); return true; }
        if (debugCameraController_->GetDebugMode()) {
            if (key == "cameraX" || key == "cameraY" || key == "cameraZ") {
                Vector3 cameraPosition = camera_->GetTranslate();
                const float positionValue = std::clamp(number, -10000.0f, 10000.0f);
                if (key == "cameraX") { cameraPosition.x = positionValue; }
                if (key == "cameraY") { cameraPosition.y = positionValue; }
                if (key == "cameraZ") { cameraPosition.z = positionValue; }
                camera_->SetTranslate(cameraPosition);
                return true;
            }
            if (key == "cameraRotX" || key == "cameraRotY" || key == "cameraRotZ") {
                Vector3 cameraRotation = camera_->GetRotate();
                const float rotationValue = std::clamp(number, -6.28f, 6.28f);
                if (key == "cameraRotX") { cameraRotation.x = rotationValue; }
                if (key == "cameraRotY") { cameraRotation.y = rotationValue; }
                if (key == "cameraRotZ") { cameraRotation.z = rotationValue; }
                camera_->SetRotate(cameraRotation);
                return true;
            }
        }
        if (key == "cameraScaleX" || key == "cameraScaleY" || key == "cameraScaleZ") {
            Vector3 scale = camera_->GetScale();
            if (key == "cameraScaleX") scale.x = std::clamp(number, kCameraScaleXMinimum, kCameraScaleXMaximum);
            if (key == "cameraScaleY") scale.y = std::clamp(number, kCameraScaleYMinimum, kCameraScaleYMaximum);
            if (key == "cameraScaleZ") scale.z = std::clamp(number, kCameraScaleZMinimum, kCameraScaleZMaximum);
            camera_->SetScale(scale);
            return true;
        }
#undef SET_LIGHT
#undef SET_VALUE
    }
    else if (key == "freeCamera") debugCameraController_->SetDebugMode(isEnabled);
    else if (key == "returnCamera") debugCameraController_->SetDebugMode(false);
    else if (key == "cameraSpeed") {
        char* end = nullptr;
        const float speed = std::strtof(value.c_str(), &end);
        if (end == value.c_str() || *end != '\0' || !std::isfinite(speed)) { return false; }
        debugCameraController_->SetMoveSpeed(speed);
    }
    else if (key == "paused") {
        isDevelopmentPaused_ = isEnabled;
        if (!isEnabled) stepDevelopmentFrame_ = false;
    } else if (key == "step") {
        if (!isDevelopmentPaused_) { return false; }
        stepDevelopmentFrame_ = true;
    } else if (key == "showRail") showRailDebug_ = isEnabled;
    else if (key == "showCollision") showCollisionDebug_ = isEnabled;
    else if (key == "showPlayer") showPlayerCollision_ = isEnabled;
    else if (key == "showEnemy") showEnemyCollision_ = isEnabled;
    else if (key == "showStage") showStageCollision_ = isEnabled;
    else if (key == "showBullet") showBulletCollision_ = isEnabled;
    else if (key == "showIce") showIceJellyfishCollision_ = isEnabled;
    else if (key == "collisionOverlay") collisionOverlay_ = isEnabled;
    else if (key == "drawDistance") {
        char* end = nullptr;
        const float distance = std::strtof(value.c_str(), &end);
        if (end != value.c_str() && *end == '\0' && std::isfinite(distance)) {
            collisionDrawDistance_ = std::clamp(distance, kCollisionDebugMinimumDistance, kCollisionDebugMaximumDistance);
        } else { return false; }
    } else if (key == "warpRailDistance") {
        if (!stageRail_ || !player_) { return false; }
        char* end = nullptr;
        const float targetDistance = std::strtof(value.c_str(), &end);
        if (end == value.c_str() || *end != '\0' || !std::isfinite(targetDistance)) { return false; }
        WarpToRailDistanceForDev(targetDistance);
    } else if (key == "teleportBossArea") {
        railDistance_ = kApplyDevelopmentActionRailDistanceDefault;
    } else if (key == "teleportBoss") {
        if (const BaseBoss* boss = GetActiveBoss()) {
            railDistance_ = (std::max)(0.0f, boss->GetPosition().z - kApplyDevelopmentActionBossOffset);
        } else { return false; }
    } else if (key == "teleportJellyfish") {
        BaseBoss* boss = GetActiveBoss();
        if (boss == nullptr) { return false; }
        auto view = boss->CreateDebugView();
        if (!view || !view->HasBossInspector()) { return false; }
        railDistance_ = (std::max)(0.0f, stageSettings_.bossPosition.z - kApplyDevelopmentActionRailDistanceOffset);
    } else { return false; }
    return true;
}
#endif

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
namespace {
std::wstring Utf8ToWideDev(const std::string& utf8)
{
    if (utf8.empty()) { return {}; }
    const int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0);
    if (sizeNeeded <= 0) { return {}; }
    std::wstring result(static_cast<size_t>(sizeNeeded), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), result.data(), sizeNeeded);
    return result;
}
} // namespace

void GamePlayScene::WarpToRailDistanceForDev(float targetDistance)
{
    if (!stageRail_ || !player_ || !std::isfinite(targetDistance)) {
        return;
    }
    const float startDist = stageRail_->GetStartDistance();
    const float totalLen = stageRail_->GetTotalLength();
    const float clampedDistance = std::clamp(targetDistance, startDist, totalLen);
    if (clampedDistance >= 0.0f) {
        if (IsConnectedTrainingActive()) { FinishConnectedTraining(); }
        if (isStageOpeningActive_) { FinishStageOpening(); }
    }
    player_->EndCinematic();
    stageRail_->ResetBranches(stageSettings_.railBranch, stageSettings_.ruinsBranch);
    railDistance_ = clampedDistance;
    player_->ClearHomingTargets();
    enemyBulletManager_.Clear();
    if (bossController_ && bossController_->IsSpawned() && railDistance_ < stageSettings_.bossSpawnDistance) {
        ConfigureBossEncounter(stageSettings_.bossType, stageSettings_.bossSpawnDistance,
            stageSettings_.bossPosition, stageSettings_.bossRailAutoExtension);
        stageRail_->GetMainRail().StopAutoExtension();
    }
    const StageRailPose pose = player_->WarpToRail(railDistance_);
    enemySpawner_.SyncSwarmWavesAfterWarp(railDistance_, swarmWaves_);
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    if (debugCameraController_) {
        debugCameraController_->SetDebugMode(false);
    }
#endif
    gameplayCamera_.ResetFollow();
    cameraShakeTime_ = cameraShakeDuration_ = cameraShakeStrength_ = 0.0f;
    UpdateCamera(pose.position, pose.forward, pose.right, pose.up, railDistance_);
    UpdateRailBranchPresentation(railDistance_);
}

void GamePlayScene::RegisterSplineWarpTool()
{
    DevelopmentToolWindow::GetInstance().SetSplineWarpProvider(
        this,
        [this]() -> DevelopmentSplineMapData {
            DevelopmentSplineMapData data;
            if (!stageRail_) {
                return data;
            }
            const float startDist = stageRail_->GetStartDistance();
            const float totalLen = stageRail_->GetTotalLength();
            const float span = (std::max)(1.0f, totalLen - startDist);
            data.stageLabel = Utf8ToWideDev(stageSettings_.name.empty() ? stageId_ : stageSettings_.name);
            data.startDistance = startDist;
            data.totalLength = totalLen;
            data.currentDistance = railDistance_;
            const Vector3 curPos = stageRail_->GetPositionByDistance(std::clamp(railDistance_, startDist, totalLen));
            data.currentX = curPos.x;
            data.currentY = curPos.y;
            data.currentZ = curPos.z;
            CrashDumpHandler::SetContextInfo(
                "GamePlayScene stage=" + stageId_ + " railDistance=" + std::to_string(static_cast<int>(railDistance_)) + "m");

            constexpr int kSampleCount = 240;
            data.points.reserve(kSampleCount + 1);
            for (int i = 0; i <= kSampleCount; ++i) {
                const float ratio = static_cast<float>(i) / static_cast<float>(kSampleCount);
                const float d = startDist + span * ratio;
                const Vector3 p = stageRail_->GetPositionByDistance(d);
                data.points.push_back({ d, p.x, p.y, p.z });
            }

            auto addTag = [&](const std::wstring& label, float distance, COLORREF color) {
                if (!std::isfinite(distance)) { return; }
                const float clamped = std::clamp(distance, startDist, totalLen);
                const Vector3 p = stageRail_->GetPositionByDistance(clamped);
                data.tags.push_back({ label, clamped, p.x, p.y, p.z, color });
            };

            if (startDist < -1.0f) {
                addTag(L"導入開始", startDist, RGB(52, 211, 153));
            }
            addTag(L"スタート", 0.0f, RGB(52, 211, 153));
            for (std::size_t i = 0; i < stageSettings_.savePointDistances.size(); ++i) {
                addTag(L"セーブ" + std::to_wstring(i + 1), stageSettings_.savePointDistances[i], RGB(74, 222, 128));
            }
            if (stageSettings_.railBranch.isEnabled) {
                addTag(L"下分岐", stageSettings_.railBranch.startDistance, RGB(56, 189, 248));
                addTag(L"浮上合流", stageSettings_.railBranch.endDistance, RGB(56, 189, 248));
            }
            if (stageSettings_.ruinsBranch.isEnabled) {
                addTag(L"遺跡分岐", stageSettings_.ruinsBranch.startDistance, RGB(56, 189, 248));
                addTag(L"遺跡合流", stageSettings_.ruinsBranch.endDistance, RGB(56, 189, 248));
            }
            for (std::size_t i = 0; i < stageSettings_.swarmWaveDistances.size(); ++i) {
                addTag(L"ウェーブ" + std::to_wstring(i + 1), stageSettings_.swarmWaveDistances[i], RGB(250, 204, 21));
            }
            for (std::size_t i = 0; i < stageSettings_.electricGateDistances.size(); ++i) {
                addTag(L"ゲート" + std::to_wstring(i + 1), stageSettings_.electricGateDistances[i], RGB(251, 146, 60));
            }
            if (stageSettings_.bossSpawnDistance > 0.0f && stageSettings_.bossSpawnDistance <= totalLen) {
                const float preBoss = (std::max)(0.0f, stageSettings_.bossSpawnDistance - 130.0f);
                addTag(L"ボス手前", preBoss, RGB(248, 113, 113));
                addTag(L"ボス", stageSettings_.bossSpawnDistance, RGB(248, 113, 113));
            }
            addTag(L"終点", totalLen, RGB(192, 132, 252));
            return data;
        },
        [this](float targetDistance) {
            WarpToRailDistanceForDev(targetDistance);
        });

    DevelopmentCombatCallbacks combat {};
    combat.isInvincible = [this]() -> bool {
        return player_ != nullptr && player_->IsInvincibleMode();
    };
    combat.toggleInvincible = [this]() {
        if (player_ != nullptr) {
            player_->SetInvincibleMode(!player_->IsInvincibleMode());
        }
    };
    combat.healPlayerFull = [this]() {
        if (player_ != nullptr) {
            player_->Heal(player_->GetMaxHp());
        }
    };
    combat.clearNormalEnemies = [this]() {
        for (const auto& enemy : enemies_) {
            if (enemy && !enemy->IsDead()) {
                enemy->ApplyDamage(99999.0f);
            }
        }
        enemyBulletManager_.Clear();
    };
    combat.defeatActiveBoss = [this]() {
        if (BaseBoss* boss = GetActiveBoss(); boss != nullptr && !boss->IsDead()) {
            boss->SetDead(true);
        }
    };
    DevelopmentToolWindow::GetInstance().SetCombatCallbacks(this, std::move(combat));
}

namespace {
constexpr float kBossCollisionDebugMargin = 100.0f;
constexpr float kDrawCollisionDebugDebugRendererAddWireSphereMultiplier = 0.5f;

// 対象の半径も含めて、カメラから描画距離内にあるかを返す。
bool IsNearCamera(const Vector3& cameraPosition, float drawDistance, const Vector3& position, float radius)
{
    const float dx = position.x - cameraPosition.x;
    const float dy = position.y - cameraPosition.y;
    const float dz = position.z - cameraPosition.z;
    const float range = drawDistance + (std::max)(0.0f, radius);
    return dx * dx + dy * dy + dz * dz <= range * range;
}
}

// 開発中に障害物・敵・トリガーの当たり判定を可視化する。
void GamePlayScene::DrawCollisionDebug()
{
    DebugRenderer* debugRenderer = DebugRenderer::GetInstance();
    const bool previousOverlay = debugRenderer->IsWireframeOverlay();
    debugRenderer->SetWireframeOverlay(collisionOverlay_);
    const Vector3 cameraPosition = camera_->GetTranslate();
    if (showEnemyCollision_ && showIceJellyfishCollision_) {
        if (BaseBoss* boss = GetActiveBoss(); boss && IsNearCamera(cameraPosition, collisionDrawDistance_, boss->GetPosition(), kBossCollisionDebugMargin)) {
            if (auto view = boss->CreateDebugView(); view && view->HasBossInspector()) {
                view->DrawCollisionDebug();
            }
        }
    }
    constexpr Vector4 kPlayerColor = { 0.0f, 1.0f, 0.0f, 1.0f };
    constexpr Vector4 kEnemyColor = { 1.0f, 0.15f, 0.15f, 1.0f };
    constexpr Vector4 kPlayerBulletColor = { 0.0f, 0.8f, 1.0f, 1.0f };
    constexpr Vector4 kEnemyBulletColor = { 1.0f, 0.85f, 0.0f, 1.0f };
    constexpr Vector4 kStageColliderColor = { 1.0f, 0.0f, 1.0f, 1.0f };
    constexpr float kLineThickness = 3.0f;

    if (showPlayerCollision_ && IsNearCamera(cameraPosition, collisionDrawDistance_, player_->GetTranslate(), kPlayerEnemyCollisionRadius)) {
        debugRenderer->AddWireSphere(
            player_->GetTranslate(), kPlayerEnemyCollisionRadius * kDrawCollisionDebugDebugRendererAddWireSphereMultiplier,
            kPlayerColor, kLineThickness);
    }

    if (showBulletCollision_) {
      for (const std::unique_ptr<PlayerBullet>& bullet : player_->GetBullets()) {
        if (bullet->IsAlive() && IsNearCamera(cameraPosition, collisionDrawDistance_, bullet->GetPosition(), bullet->GetCollisionRadius())) {
            debugRenderer->AddWireSphere(
                bullet->GetPosition(),
                bullet->GetCollisionRadius(),
                kPlayerBulletColor,
                kLineThickness);
        }
      }
    }

    if (showStageCollision_) {
      for (const std::unique_ptr<Object3d>& levelObject : levelObjects_) {
       for (size_t colliderIndex = 0; colliderIndex < levelObject->GetColliderCount(); ++colliderIndex) {
        const BoxCollider* collider = levelObject->GetCollider(colliderIndex);
        const Vector3 size = collider->GetSize();
        const float radius = 0.5f * std::sqrt(size.x * size.x + size.y * size.y + size.z * size.z);
        if (!IsNearCamera(cameraPosition, collisionDrawDistance_, collider->GetCenter(), radius)) continue;
        const OBB& box = collider->GetOBB();
        debugRenderer->AddWireOBB(
            box.center,
            box.size,
            box.orientation[0],
            box.orientation[1],
            box.orientation[2],
            kStageColliderColor,
            kLineThickness);
       }
      }
    }

    std::vector<EnemyCollisionPart> collisionParts;
    if (showEnemyCollision_) {
      for (const std::unique_ptr<BaseEnemy>& enemy : enemies_) {
        if (enemy->IsDead()) {
            continue;
        }

        collisionParts.clear();
        enemy->GetCollisionParts(collisionParts);
        for (const EnemyCollisionPart& part : collisionParts) {
            if (!IsNearCamera(cameraPosition, collisionDrawDistance_, part.position, part.radius)) continue;
            if (part.isBox) {
                debugRenderer->AddWireOBB(part.box.center, part.box.size,
                    part.box.orientation[0], part.box.orientation[1], part.box.orientation[2], kEnemyColor);
                continue;
            }
            debugRenderer->AddWireSphere(
                part.position,
                part.radius,
                kEnemyColor,
                kLineThickness);
        }
      }
    }

    if (showBulletCollision_) {
      for (const std::unique_ptr<EnemyBullet>& bullet : enemyBulletManager_.GetBullets()) {
        if (bullet->IsAlive() && IsNearCamera(cameraPosition, collisionDrawDistance_, bullet->GetPosition(), bullet->GetCollisionRadius())) {
            debugRenderer->AddWireSphere(
                bullet->GetPosition(),
                bullet->GetCollisionRadius() * kDrawCollisionDebugDebugRendererAddWireSphereMultiplier,
                kEnemyBulletColor,
                kLineThickness);
        }
      }
    }

    if (showEnemyCollision_ && GetActiveBoss() != nullptr && !GetActiveBoss()->IsDead()) {
        collisionParts.clear();
        GetActiveBoss()->GetCollisionParts(collisionParts);
        for (const EnemyCollisionPart& part : collisionParts) {
            if (!IsNearCamera(cameraPosition, collisionDrawDistance_, part.position, part.radius)) continue;
            debugRenderer->AddWireSphere(
                part.position,
                part.radius,
                kEnemyColor,
                kLineThickness);
        }
    }
    debugRenderer->SetWireframeOverlay(previousOverlay);
}
#endif
