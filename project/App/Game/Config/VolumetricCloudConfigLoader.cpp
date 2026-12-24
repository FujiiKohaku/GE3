#include "VolumetricCloudConfigLoader.h"
#include "App/Game/Config/JsonReadHelper.h"
#include <chrono>
#include <filesystem>
#include <type_traits>

namespace {
constexpr const char* kPath = "resources/SettingsJson/Gameplay/VolumetricCloud.json";
VolumetricCloudSettings cloudSettings;
bool isLoaded = false;
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
std::filesystem::file_time_type lastWriteTime;
#endif

template<class Number>
bool ReadCloudNumber(const nlohmann::json& root, const char* key, Number& destination, double minimum, double maximum)
{
    const auto value = root.find(key);
    if (value == root.end()) { return true; }
    if (value->is_number() && (!std::is_integral_v<Number> || value->is_number_integer())) {
        const double number = value->get<double>();
        if (number >= minimum && number <= maximum) {
            destination = static_cast<Number>(number);
            return true;
        }
    }
    Logger::Log(std::string("[VolumetricCloud] Invalid value for ") + key);
    return false;
}
}

void ReloadVolumetricCloudSettings()
{
    isLoaded = true;
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    std::error_code error;
    lastWriteTime = std::filesystem::last_write_time(kPath, error);
#endif
    nlohmann::json root;
    if (!JsonReadHelper::LoadJsonObject(kPath, root, "VolumetricCloud")) {
        Logger::Log("[VolumetricCloud] Cannot load settings, keeping previous values");
        return;
    }
    VolumetricCloudSettings next;
    if (root.contains("Enabled") && !root.at("Enabled").is_boolean()) {
        Logger::Log("[VolumetricCloud] Enabled must be a boolean");
        return;
    }
    JsonReadHelper::ReadBool(root, "Enabled", next.isEnabled);
    if (!ReadCloudNumber(root, "BottomHeight", next.bottomHeight, 0, 60000) ||
        !ReadCloudNumber(root, "TopHeight", next.topHeight, 1, 60000) ||
        !ReadCloudNumber(root, "MaxDistance", next.maxDistance, 1, 60000) ||
        !ReadCloudNumber(root, "Density", next.density, 0, 1) ||
        !ReadCloudNumber(root, "Coverage", next.coverage, 0, 1) ||
        !ReadCloudNumber(root, "NoiseScale", next.noiseScale, 0.01, 100) ||
        !ReadCloudNumber(root, "DetailScale", next.detailScale, 0.01, 100) ||
        !ReadCloudNumber(root, "BaseVariation", next.baseVariation, 0, 0.7) ||
        !ReadCloudNumber(root, "BaseSoftness", next.baseSoftness, 0.01, 0.6) ||
        !ReadCloudNumber(root, "LightAbsorption", next.lightAbsorption, 0, 20) ||
        !ReadCloudNumber(root, "WakeRadius", next.wakeRadius, 0, 50) ||
        !ReadCloudNumber(root, "RecoverySeconds", next.recoverySeconds, 0.1, 10) ||
        !ReadCloudNumber(root, "LowCloudCenterZ", next.lowCloudCenterZ, -1, 60000) ||
        !ReadCloudNumber(root, "LowCloudDensityScale", next.lowCloudDensityScale, 0, 10) ||
        !ReadCloudNumber(root, "BulletHoleRadius", next.bulletHoleRadius, 0, 30) ||
        !ReadCloudNumber(root, "BulletRecoverySeconds", next.bulletRecoverySeconds, 0.1, 10) ||
        !ReadCloudNumber(root, "SampleCount", next.sampleCount, 8, 96) ||
        !ReadCloudNumber(root, "LightSampleCount", next.lightSampleCount, 1, 8)) { return; }
    if (next.topHeight <= next.bottomHeight) {
        Logger::Log("[VolumetricCloud] TopHeight must exceed BottomHeight");
        return;
    }
    cloudSettings = next;
    Logger::Log("[VolumetricCloud] Applied settings, density=" + std::to_string(next.density));
}

const VolumetricCloudSettings& GetVolumetricCloudSettings()
{
    if (!isLoaded) { ReloadVolumetricCloudSettings(); }
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    constexpr auto kCheckInterval = std::chrono::milliseconds(500);
    const auto now = std::chrono::steady_clock::now();
    static auto nextCheck = now + kCheckInterval;
    if (now >= nextCheck) {
        nextCheck = now + kCheckInterval;
        std::error_code error;
        const auto timestamp = std::filesystem::last_write_time(kPath, error);
        if (!error && timestamp != lastWriteTime) { ReloadVolumetricCloudSettings(); }
    }
#endif
    return cloudSettings;
}
