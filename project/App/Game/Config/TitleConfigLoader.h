// タイトル画面の3D配置・ステージ紹介部屋・遷移時間設定を SettingsJson/Title/ から読み込むローダー。
#pragma once

#include "Engine/math/MathStruct.h"
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

struct TitleOceanConfig {
    float width = 3200.0f;
    float depth = 3200.0f;
    float height = -8.0f;
    float startZ = -1600.0f;
    float waveAmplitude = 0.24f;
    float waveFrequency = 0.14f;
    Vector4 deepColor { 0.006f, 0.05f, 0.16f, 1.0f };
    Vector4 shallowColor { 0.05f, 0.36f, 0.55f, 1.0f };
};

struct TitlePropConfig {
    std::string model;
    Vector3 position {};
    Vector3 scale { 1.0f, 1.0f, 1.0f };
    Vector3 rotation {};
    bool enableLighting = true;
    std::optional<Vector4> color;
    std::string material;
    bool useVisualPresetIce = false;
    float motionScale = 1.0f;
    float delay = 0.0f;
};

struct TitleGridRepeaterConfig {
    std::string model;
    int startXIndex = 0;
    int endXIndex = 0;
    int startZIndex = 0;
    int endZIndex = 0;
    float stepX = 20.0f;
    float stepZ = 20.0f;
    Vector3 basePosition {};
    Vector3 scale { 1.0f, 1.0f, 1.0f };
    Vector3 rotation {};
    bool enableLighting = true;
    std::optional<Vector4> color;
};

struct TitleLineRepeaterConfig {
    std::string model;
    int count = 0;
    Vector3 startPosition {};
    Vector3 step {};
    Vector3 scale { 1.0f, 1.0f, 1.0f };
    Vector3 rotation {};
    bool enableLighting = true;
    std::optional<Vector4> color;
};

struct TitleLaunchBaseConfig {
    TitleOceanConfig ocean;
    TitlePropConfig aircraft;
    std::vector<TitleGridRepeaterConfig> gridRepeaters;
    std::vector<TitleLineRepeaterConfig> lineRepeaters;
    std::vector<TitlePropConfig> props;
};

struct TitleTransitionsConfig {
    float stageEnterDurationSeconds = 3.20f;
    float stageReturnDurationSeconds = 2.20f;
    float settingsDurationSeconds = 0.46f;
    float stageConfirmDurationSeconds = 0.82f;
    float tutorialStartDurationSeconds = 1.40f;
    float stageRoomTransitionDurationSeconds = 0.70f;
};

struct TitleSettingsConfig {
    TitleLaunchBaseConfig launchBase;
    std::unordered_map<std::string, std::vector<TitlePropConfig>> stageRooms;
    TitleTransitionsConfig transitions;
};

// 読み込み済みのタイトル設定を返す（初回は自動読み込み）。
const TitleSettingsConfig& GetTitleSettingsConfig();

// SettingsJson/Title/ の各JSONファイルを再読み込みする。
void ReloadTitleSettingsConfig();

// タイトル画面設定JSONの読み込み・保持・再読み込みを担当するローダークラス。
class TitleConfigLoader final {
public:
    static const TitleSettingsConfig& Get() { return GetTitleSettingsConfig(); }
    static void Reload() { ReloadTitleSettingsConfig(); }
};
