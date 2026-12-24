// タイトル画面の3D配置・ステージ紹介部屋・遷移時間設定を SettingsJson/Title/ から読み込むローダー。
#include "App/Game/Config/TitleConfigLoader.h"

#include "App/Game/Config/AssetCatalogConfigLoader.h"
#include "App/Game/Config/JsonReadHelper.h"

namespace {
using namespace JsonReadHelper;
constexpr const char* kLaunchBasePath = "resources/SettingsJson/Title/LaunchBase.json";
constexpr const char* kStageRoomsPath = "resources/SettingsJson/Title/StageRooms.json";
constexpr const char* kPresentationPath = "resources/SettingsJson/Title/Presentation.json";

TitleSettingsConfig gTitleSettings;
bool gIsTitleSettingsLoaded = false;

bool ParseProp(const nlohmann::json& entry, TitlePropConfig& out)
{
    if (!entry.is_object()) {
        return false;
    }
    ReadString(entry, "Model", out.model);
    if (out.model.empty()) {
        return false;
    }
    out.model = ResolveModelAssetPath(out.model);
    ReadVec3(entry, "Position", out.position);
    ReadVec3(entry, "Scale", out.scale);
    ReadVec3(entry, "Rotation", out.rotation);
    ReadBool(entry, "EnableLighting", out.enableLighting);
    ReadOptionalVec4(entry, "Color", out.color);
    ReadString(entry, "Material", out.material);
    ReadBool(entry, "UseVisualPresetIce", out.useVisualPresetIce);
    ReadFloat(entry, "MotionScale", out.motionScale, 0.0f);
    ReadFloat(entry, "Delay", out.delay, 0.0f);
    return true;
}

TitleSettingsConfig MakeDefaultTitleSettings()
{
    TitleSettingsConfig cfg;
    cfg.launchBase.aircraft.model = "Characters/Player/AirPlane/AirPlane.obj";
    cfg.launchBase.aircraft.position = { 0.0f, 3.0f, -5.0f };
    cfg.launchBase.aircraft.scale = { 1.45f, 1.45f, 1.45f };
    cfg.launchBase.aircraft.material = "resources/Shaders/3D/Object3D/ShadowToon";
    cfg.launchBase.aircraft.enableLighting = true;
    return cfg;
}

void LoadLaunchBase(TitleLaunchBaseConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kLaunchBasePath, root)) {
        return;
    }
    if (const auto it = root.find("Ocean"); it != root.end() && it->is_object()) {
        const auto& o = *it;
        ReadFloat(o, "Width", dst.ocean.width, 10.0f);
        ReadFloat(o, "Depth", dst.ocean.depth, 10.0f);
        ReadFloat(o, "Height", dst.ocean.height);
        ReadFloat(o, "StartZ", dst.ocean.startZ);
        ReadFloat(o, "WaveAmplitude", dst.ocean.waveAmplitude, 0.0f);
        ReadFloat(o, "WaveFrequency", dst.ocean.waveFrequency, 0.0f);
        ReadVec4(o, "DeepColor", dst.ocean.deepColor);
        ReadVec4(o, "ShallowColor", dst.ocean.shallowColor);
    }
    if (const auto it = root.find("Aircraft"); it != root.end() && it->is_object()) {
        TitlePropConfig aircraft = dst.aircraft;
        if (ParseProp(*it, aircraft)) {
            dst.aircraft = std::move(aircraft);
        }
    }
    if (const auto it = root.find("GridRepeaters"); it != root.end() && it->is_array()) {
        dst.gridRepeaters.clear();
        for (const auto& entry : *it) {
            if (!entry.is_object()) { continue; }
            TitleGridRepeaterConfig g;
            ReadString(entry, "Model", g.model);
            if (g.model.empty()) { continue; }
            g.model = ResolveModelAssetPath(g.model);
            ReadInt(entry, "StartXIndex", g.startXIndex);
            ReadInt(entry, "EndXIndex", g.endXIndex);
            ReadInt(entry, "StartZIndex", g.startZIndex);
            ReadInt(entry, "EndZIndex", g.endZIndex);
            ReadFloat(entry, "StepX", g.stepX);
            ReadFloat(entry, "StepZ", g.stepZ);
            ReadVec3(entry, "BasePosition", g.basePosition);
            ReadVec3(entry, "Scale", g.scale);
            ReadVec3(entry, "Rotation", g.rotation);
            ReadBool(entry, "EnableLighting", g.enableLighting);
            ReadOptionalVec4(entry, "Color", g.color);
            dst.gridRepeaters.push_back(std::move(g));
        }
    }
    if (const auto it = root.find("LineRepeaters"); it != root.end() && it->is_array()) {
        dst.lineRepeaters.clear();
        for (const auto& entry : *it) {
            if (!entry.is_object()) { continue; }
            TitleLineRepeaterConfig l;
            ReadString(entry, "Model", l.model);
            if (l.model.empty()) { continue; }
            l.model = ResolveModelAssetPath(l.model);
            ReadInt(entry, "Count", l.count);
            ReadVec3(entry, "StartPosition", l.startPosition);
            ReadVec3(entry, "Step", l.step);
            ReadVec3(entry, "Scale", l.scale);
            ReadVec3(entry, "Rotation", l.rotation);
            ReadBool(entry, "EnableLighting", l.enableLighting);
            ReadOptionalVec4(entry, "Color", l.color);
            dst.lineRepeaters.push_back(std::move(l));
        }
    }
    if (const auto it = root.find("Props"); it != root.end() && it->is_array()) {
        dst.props.clear();
        for (const auto& entry : *it) {
            TitlePropConfig prop;
            if (ParseProp(entry, prop)) {
                dst.props.push_back(std::move(prop));
            }
        }
    }
}

void LoadStageRooms(std::unordered_map<std::string, std::vector<TitlePropConfig>>& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kStageRoomsPath, root)) {
        return;
    }
    if (const auto it = root.find("Rooms"); it != root.end() && it->is_object()) {
        dst.clear();
        for (const auto& [stageId, arr] : it->items()) {
            if ((!stageId.empty() && stageId[0] == '_') || !arr.is_array()) {
                continue;
            }
            std::vector<TitlePropConfig> props;
            for (const auto& entry : arr) {
                TitlePropConfig prop;
                if (ParseProp(entry, prop)) {
                    props.push_back(std::move(prop));
                }
            }
            dst[stageId] = std::move(props);
        }
    }
}

void LoadPresentation(TitleTransitionsConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kPresentationPath, root)) {
        return;
    }
    if (const auto it = root.find("Transitions"); it != root.end() && it->is_object()) {
        const auto& t = *it;
        ReadFloat(t, "StageEnterDurationSeconds", dst.stageEnterDurationSeconds, 0.05f);
        ReadFloat(t, "StageReturnDurationSeconds", dst.stageReturnDurationSeconds, 0.05f);
        ReadFloat(t, "SettingsDurationSeconds", dst.settingsDurationSeconds, 0.05f);
        ReadFloat(t, "StageConfirmDurationSeconds", dst.stageConfirmDurationSeconds, 0.05f);
        ReadFloat(t, "TutorialStartDurationSeconds", dst.tutorialStartDurationSeconds, 0.05f);
        ReadFloat(t, "StageRoomTransitionDurationSeconds", dst.stageRoomTransitionDurationSeconds, 0.05f);
    }
}
} // namespace

const TitleSettingsConfig& GetTitleSettingsConfig()
{
    if (!gIsTitleSettingsLoaded) {
        ReloadTitleSettingsConfig();
    }
    return gTitleSettings;
}

void ReloadTitleSettingsConfig()
{
    ReloadAssetCatalogConfig();
    TitleSettingsConfig loaded = MakeDefaultTitleSettings();
    LoadLaunchBase(loaded.launchBase);
    LoadStageRooms(loaded.stageRooms);
    LoadPresentation(loaded.transitions);
    gTitleSettings = std::move(loaded);
    gIsTitleSettingsLoaded = true;
}
