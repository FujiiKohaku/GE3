// SettingsJson 系の各 *SettingsConfig ローダーで共通利用する安全なJSON読み取りヘルパー。
#pragma once

#include "Engine/Logger/Logger.h"
#include "Engine/math/MathStruct.h"
#include "externals/json.hpp"
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <optional>
#include <string>

namespace JsonReadHelper {

inline bool IsCommentKey(const std::string& key)
{
    return !key.empty() && key[0] == '_';
}

inline bool LoadJsonObject(const char* path, nlohmann::json& outRoot, const char* logTag = nullptr)
{
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }
    try {
        file >> outRoot;
    } catch (const std::exception& e) {
        if (logTag != nullptr) {
            Logger::Log(std::string("[") + logTag + "] Failed to parse " + path + ": " + e.what());
        }
        return false;
    } catch (...) {
        return false;
    }
    return outRoot.is_object();
}

// --- 戻り値スタイル（fallback 付き取得） ---

inline float GetFloat(const nlohmann::json& j, const char* key, float fallback)
{
    if (!j.is_object() || !j.contains(key) || !j[key].is_number()) { return fallback; }
    return j[key].get<float>();
}

inline double GetDouble(const nlohmann::json& j, const char* key, double fallback)
{
    if (!j.is_object() || !j.contains(key) || !j[key].is_number()) { return fallback; }
    return j[key].get<double>();
}

inline int32_t GetInt(const nlohmann::json& j, const char* key, int32_t fallback)
{
    if (!j.is_object() || !j.contains(key) || !j[key].is_number_integer()) { return fallback; }
    return j[key].get<int32_t>();
}

inline Vector2 GetVector2(const nlohmann::json& j, const char* key, const Vector2& fallback)
{
    if (!j.is_object() || !j.contains(key) || !j[key].is_array() || j[key].size() < 2) { return fallback; }
    const auto& a = j[key];
    if (!a[0].is_number() || !a[1].is_number()) { return fallback; }
    return { a[0].get<float>(), a[1].get<float>() };
}

inline Vector3 ParseVector3(const nlohmann::json& value, const Vector3& fallback)
{
    if (!value.is_array() || value.size() < 3) { return fallback; }
    if (!value[0].is_number() || !value[1].is_number() || !value[2].is_number()) { return fallback; }
    return { value[0].get<float>(), value[1].get<float>(), value[2].get<float>() };
}

inline Vector3 GetVector3(const nlohmann::json& j, const char* key, const Vector3& fallback)
{
    if (!j.is_object() || !j.contains(key)) { return fallback; }
    return ParseVector3(j[key], fallback);
}

inline Vector4 GetVector4(const nlohmann::json& j, const char* key, const Vector4& fallback)
{
    if (!j.is_object() || !j.contains(key) || !j[key].is_array() || j[key].size() < 4) { return fallback; }
    const auto& a = j[key];
    if (!a[0].is_number() || !a[1].is_number() || !a[2].is_number() || !a[3].is_number()) { return fallback; }
    return { a[0].get<float>(), a[1].get<float>(), a[2].get<float>(), a[3].get<float>() };
}

// --- 参照更新スタイル（キーが存在するときだけ値を上書き） ---

inline void ReadFloat(const nlohmann::json& obj, const char* key, float& value, float minValue = -1e9f)
{
    if (const auto it = obj.find(key); it != obj.end() && it->is_number()) {
        value = (std::max)(minValue, it->get<float>());
    }
}

inline void ReadInt(const nlohmann::json& obj, const char* key, int& value)
{
    if (const auto it = obj.find(key); it != obj.end() && it->is_number_integer()) {
        value = it->get<int>();
    }
}

inline void ReadIntMin(const nlohmann::json& obj, const char* key, int& value, int minValue)
{
    if (const auto it = obj.find(key); it != obj.end() && it->is_number_integer()) {
        value = (std::max)(minValue, it->get<int>());
    }
}

inline void ReadBool(const nlohmann::json& obj, const char* key, bool& value)
{
    if (const auto it = obj.find(key); it != obj.end() && it->is_boolean()) {
        value = it->get<bool>();
    }
}

inline void ReadString(const nlohmann::json& obj, const char* key, std::string& value)
{
    if (const auto it = obj.find(key); it != obj.end() && it->is_string()) {
        value = it->get<std::string>();
    }
}

inline void ReadVec2(const nlohmann::json& obj, const char* key, Vector2& value)
{
    if (const auto it = obj.find(key); it != obj.end() && it->is_array() && it->size() == 2) {
        if ((*it)[0].is_number() && (*it)[1].is_number()) {
            value = { (*it)[0].get<float>(), (*it)[1].get<float>() };
        }
    }
}

inline void ReadVec3(const nlohmann::json& obj, const char* key, Vector3& value)
{
    if (const auto it = obj.find(key); it != obj.end() && it->is_array() && it->size() == 3) {
        if ((*it)[0].is_number() && (*it)[1].is_number() && (*it)[2].is_number()) {
            value = { (*it)[0].get<float>(), (*it)[1].get<float>(), (*it)[2].get<float>() };
        }
    }
}

inline void ReadVec4(const nlohmann::json& obj, const char* key, Vector4& value)
{
    if (const auto it = obj.find(key); it != obj.end() && it->is_array() && it->size() == 4) {
        if ((*it)[0].is_number() && (*it)[1].is_number() && (*it)[2].is_number() && (*it)[3].is_number()) {
            value = { (*it)[0].get<float>(), (*it)[1].get<float>(), (*it)[2].get<float>(), (*it)[3].get<float>() };
        }
    }
}

inline void ReadOptionalVec4(const nlohmann::json& obj, const char* key, std::optional<Vector4>& value)
{
    if (const auto it = obj.find(key); it != obj.end() && it->is_array() && it->size() == 4) {
        if ((*it)[0].is_number() && (*it)[1].is_number() && (*it)[2].is_number() && (*it)[3].is_number()) {
            value = Vector4 { (*it)[0].get<float>(), (*it)[1].get<float>(), (*it)[2].get<float>(), (*it)[3].get<float>() };
        }
    }
}

} // namespace JsonReadHelper
