// ステージごとの照明・霧・材質・画面効果を、共通のプリセットとして定義する。
#pragma once
#include "Engine/Light/LightManager.h"
#include "App/Scene/Common/SceneManager.h"
#include "externals/json.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_map>

// Asset identifiers and preset selection belong to application data, not the renderer.
class VisualPresetLibrary {
public:
    // JSONから読み込んだ見た目の設定を、アプリ内で共有する。
    static VisualPresetLibrary& GetInstance()
    {
        static VisualPresetLibrary library;
        return library;
    }
    // 照明プリセットを探し、未登録の名前ならdefaultの照明を返す。
    const LightingPreset& GetLighting(const std::string& presetId) const
    {
        const auto preset = lightingPresets_.find(presetId);
        if (preset == lightingPresets_.end()) { return lightingPresets_.at("default"); }
        return preset->second;
    }
    // 霧や露出のプリセットを探し、未登録の名前ならdefaultの設定を返す。
    const AtmospherePreset& GetAtmosphere(const std::string& presetId) const
    {
        const auto preset = atmospherePresets_.find(presetId);
        if (preset == atmospherePresets_.end()) { return atmospherePresets_.at("default"); }
        return preset->second;
    }
    // モデルに割り当てられた材質を返す。個別指定がなければ標準材質を使う。
    const std::string& GetMaterial(const std::string& modelPath) const
    {
        const auto material = materials_.find(modelPath);
        if (material == materials_.end()) { return defaultMaterial_; }
        return material->second;
    }
    // 指定したプリセットの画面効果を、適用順を保った一覧として返す。
    const std::vector<PostEffectInfo>& GetPostEffects(const std::string& presetId) const
    {
        return effectChains_.at(presetId);
    }
    // 光沢を返す。
    float GetShininess(const std::string& presetId) const { return shininess_.at(presetId); }

private:
    // 照明・霧・材質・画面効果の対応表を読み込み、未定義の効果名などを検出する。
    VisualPresetLibrary()
    {
        std::ifstream file("resources/SettingsJson/Graphics/VisualPresets.json");
        if (!file) { throw std::runtime_error("Cannot open graphics preset data"); }
        const nlohmann::json data = nlohmann::json::parse(file);
        for (const auto& entry : data.at("lighting").items()) {
            const auto& value = entry.value();
            LightingPreset preset;
            preset.color = ReadVector4(value.at("color"));
            preset.direction = ReadVector3(value.at("direction"));
            preset.intensity = value.at("intensity").get<float>();
            preset.ambient = ReadVector4(value.at("ambient"));
            preset.skyColor = ReadVector3(value.at("skyColor"));
            preset.groundColor = ReadVector3(value.at("groundColor"));
            lightingPresets_.emplace(entry.key(), preset);
        }
        for (const auto& entry : data.at("atmosphere").items()) {
            const auto& value = entry.value();
            AtmospherePreset preset;
            preset.exposure = value.at("exposure").get<float>();
            const auto& fog = value.at("distanceFog");
            preset.distanceFog = { fog.at(0).get<float>(), fog.at(1).get<float>(),
                fog.at(2).get<float>(), fog.at(3).get<float>() };
            if (value.contains("fogColor")) {
                preset.shouldApplyFogColor = true;
                preset.fogColor = ReadVector4(value.at("fogColor"));
            }
            atmospherePresets_.emplace(entry.key(), preset);
        }
        defaultMaterial_ = data.at("defaultMaterial").get<std::string>();
        for (const auto& entry : data.at("materials").items()) {
            materials_.emplace(entry.key(), entry.value().get<std::string>());
        }
        for (const auto& entry : data.at("shininess").items()) {
            shininess_.emplace(entry.key(), entry.value().get<float>());
        }
        for (const auto& entry : data.at("effectChains").items()) {
            std::vector<PostEffectInfo> effects;
            for (const auto& value : entry.value()) {
                PostEffectInfo effect;
                bool isFound = false;
                const std::string effectName = value.get<std::string>();
                for (int typeIndex = 0; typeIndex <= static_cast<int>(PostEffectType::ScreenLighting); ++typeIndex) {
                    const auto type = static_cast<PostEffectType>(typeIndex);
                    if (effectName == GetPostEffectTypeName(type)) { effect.type = type; isFound = true; break; }
                }
                if (!isFound) { throw std::runtime_error("Unknown effect in graphics preset: " + effectName); }
                effects.push_back(effect);
            }
            effectChains_.emplace(entry.key(), std::move(effects));
        }
    }
    // ベクトル3を読み取る。
    static Vector3 ReadVector3(const nlohmann::json& value)
    {
        return { value.at(0).get<float>(), value.at(1).get<float>(), value.at(2).get<float>() };
    }
    // ベクトル4を読み取る。
    static Vector4 ReadVector4(const nlohmann::json& value)
    {
        return { value.at(0).get<float>(), value.at(1).get<float>(), value.at(2).get<float>(), value.at(3).get<float>() };
    }
    std::unordered_map<std::string, LightingPreset> lightingPresets_;
    std::unordered_map<std::string, AtmospherePreset> atmospherePresets_;
    std::unordered_map<std::string, std::string> materials_;
    std::unordered_map<std::string, std::vector<PostEffectInfo>> effectChains_;
    std::unordered_map<std::string, float> shininess_;
    std::string defaultMaterial_;
};
