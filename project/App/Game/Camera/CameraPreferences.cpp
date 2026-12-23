#include "CameraPreferences.h"
#include "Engine/Math/MathUtility.h"
#include "externals/json.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <numbers>

namespace {
constexpr int kPresetCount = 3;
constexpr float kDistances[kPresetCount] = { 35.0f, 27.0f, 22.0f };
constexpr float kFovs[kPresetCount] = { 25.783f, 32.0f, 28.0f };
constexpr float kMinDistance = 18.0f;
constexpr float kMaxDistance = 60.0f;
constexpr float kMinFovDegrees = 20.0f;
constexpr float kMaxFovDegrees = 60.0f;
constexpr float kBoostFovMultiplier = 4.0f / 3.0f;
constexpr float kMaxBoostFovDegrees = 75.0f;
constexpr float kPresetMatchEpsilon = 0.001f;
constexpr int kJsonIndentSpaces = 2;
}
// プリセットを順に切り替える。
void CameraPreferences::CyclePreset(int direction) {
    if (preset < 0) preset = direction < 0 ? (kPresetCount - 1) : 0;
    else preset = (preset + (direction < 0 ? (kPresetCount - 1) : 1)) % kPresetCount;
    distance = kDistances[preset]; verticalFovDegrees = kFovs[preset];
}
// 距離を調整する。
void CameraPreferences::AdjustDistance(float amount) {
    if (!std::isfinite(amount)) return;
    distance = std::clamp(distance + amount, kMinDistance, kMaxDistance); preset = -1;
}
// 視野角を調整する。
void CameraPreferences::AdjustFov(float degrees) {
    if (!std::isfinite(degrees)) return;
    verticalFovDegrees = std::clamp(verticalFovDegrees + degrees, kMinFovDegrees, kMaxFovDegrees); preset = -1;
}
// 垂直視野角を度からラジアンに換算して返す。
float CameraPreferences::FovRadians() const { return MathUtility::DegreesToRadians(verticalFovDegrees); }
// 視野角ラジアンを増加させる。
float CameraPreferences::BoostFovRadians() const {
    return MathUtility::DegreesToRadians((std::min)(verticalFovDegrees * kBoostFovMultiplier, kMaxBoostFovDegrees));
}
// 名前のプリセットを返す。
const char* CameraPreferences::PresetName() const {
    switch (preset) { case 0: return "標準"; case 1: return "低空・速度感"; case 2: return "機体重視"; default: return "カスタム"; }
}
// カメラ環境設定を読み込む。
bool CameraPreferences::Load(const std::filesystem::path& path) {
    *this = CameraPreferences{};
    try {
        std::ifstream stream(path); if (!stream) return false;
        nlohmann::json data; stream >> data;
        const float d = data.at("distance").get<float>(), f = data.at("vertical_fov_degrees").get<float>();
        if (!std::isfinite(d) || !std::isfinite(f) ||
            d < kMinDistance || d > kMaxDistance || f < kMinFovDegrees || f > kMaxFovDegrees) return false;
        distance = d; verticalFovDegrees = f; preset = -1;
        for (int i = 0; i < kPresetCount; ++i) {
            if (std::abs(d - kDistances[i]) < kPresetMatchEpsilon &&
                std::abs(f - kFovs[i]) < kPresetMatchEpsilon) {
                preset = i;
            }
        }
        return true;
    } catch (const std::exception&) { return false; }
}
// カメラ環境設定を保存する。
bool CameraPreferences::Save(const std::filesystem::path& path) const {
    try {
        if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
        std::ofstream stream(path);
        if (!stream) return false;
        stream << nlohmann::json{{"distance",distance},{"vertical_fov_degrees",verticalFovDegrees}}.dump(kJsonIndentSpaces) << '\n';
        stream.flush(); return bool(stream);
    } catch (const std::exception&) { return false; }
}
