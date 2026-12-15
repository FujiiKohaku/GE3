// モデル・テクスチャのアセット登録テーブルを SettingsJson/assets/ から読み込む設定ローダー。
#include "App/Game/Assets/AssetCatalogConfig.h"

#include "Engine/3D/ModelManager.h"
#include "Engine/TextureManager/TextureManager.h"
#include "externals/json.hpp"
#include <fstream>

namespace {
constexpr const char* kModelsTablePath = "resources/SettingsJson/assets/models.json";
constexpr const char* kTexturesTablePath = "resources/SettingsJson/assets/textures.json";

AssetCatalogConfig gAssetCatalog;
bool gIsAssetCatalogLoaded = false;

bool IsCommentKey(const std::string& key)
{
    return !key.empty() && key[0] == '_';
}

void RegisterFallbackDefaults(AssetCatalogConfig& catalog)
{
    auto addTexture = [&](const char* group, const char* id, const char* path, const char* comment) {
        AssetEntryConfig entry { id, path, comment };
        catalog.texturesById[id] = entry;
        catalog.textureGroups[group].push_back(std::move(entry));
    };

    addTexture("Common", "White", "resources/Textures/white.png", "単色塗りつぶし用白テクスチャ");
    addTexture("Common", "Skybox", "resources/Textures/skybox.dds", "環境マップ・背景用スカイボックス");
    addTexture("UiMenu", "UiFeather", "resources/Textures/UI/SettingsFeather.png", "メニュー通常項目の羽アイコン");
    addTexture("UiMenu", "UiFeatherSelected", "resources/Textures/UI/SettingsSelectedFeather.png", "メニュー選択中項目の羽アイコン");
    addTexture("UiMenu", "ClearLogo", "resources/Textures/Clear.png", "クリア画面ロゴ");
}

void LoadAssetTableFile(
    const char* filePath,
    std::unordered_map<std::string, AssetEntryConfig>& byId,
    std::unordered_map<std::string, std::vector<AssetEntryConfig>>& groups)
{
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return;
    }

    nlohmann::json root;
    try {
        file >> root;
    } catch (...) {
        return;
    }

    if (!root.is_object()) {
        return;
    }

    auto parseEntry = [](const std::string& id, const nlohmann::json& value, AssetEntryConfig& out) -> bool {
        out.id = id;
        if (value.is_string()) {
            out.path = value.get<std::string>();
            out.comment.clear();
            return !out.path.empty();
        }
        if (value.is_object()) {
            if (const auto it = value.find("path"); it != value.end() && it->is_string()) {
                out.path = it->get<std::string>();
            }
            if (const auto it = value.find("_comment"); it != value.end() && it->is_string()) {
                out.comment = it->get<std::string>();
            } else if (const auto it2 = value.find("comment"); it2 != value.end() && it2->is_string()) {
                out.comment = it2->get<std::string>();
            }
            return !out.path.empty();
        }
        return false;
    };

    if (const auto groupsIt = root.find("groups"); groupsIt != root.end() && groupsIt->is_object()) {
        for (const auto& [groupName, groupObj] : groupsIt->items()) {
            if (IsCommentKey(groupName) || !groupObj.is_object()) {
                continue;
            }
            std::vector<AssetEntryConfig> groupEntries;
            for (const auto& [assetId, value] : groupObj.items()) {
                if (IsCommentKey(assetId)) {
                    continue;
                }
                AssetEntryConfig entry;
                if (parseEntry(assetId, value, entry)) {
                    byId[assetId] = entry;
                    groupEntries.push_back(std::move(entry));
                }
            }
            if (!groupEntries.empty()) {
                groups[groupName] = std::move(groupEntries);
            }
        }
    }
}
} // namespace

const AssetCatalogConfig& GetAssetCatalogConfig()
{
    if (!gIsAssetCatalogLoaded) {
        ReloadAssetCatalogConfig();
    }
    return gAssetCatalog;
}

void ReloadAssetCatalogConfig()
{
    AssetCatalogConfig loaded;
    RegisterFallbackDefaults(loaded);
    LoadAssetTableFile(kModelsTablePath, loaded.modelsById, loaded.modelGroups);
    LoadAssetTableFile(kTexturesTablePath, loaded.texturesById, loaded.textureGroups);
    gAssetCatalog = std::move(loaded);
    gIsAssetCatalogLoaded = true;
}

std::string ResolveModelAssetPath(const std::string& idOrPath)
{
    const auto& catalog = GetAssetCatalogConfig();
    if (const auto it = catalog.modelsById.find(idOrPath); it != catalog.modelsById.end()) {
        return it->second.path;
    }
    return idOrPath;
}

std::string ResolveTextureAssetPath(const std::string& idOrPath)
{
    const auto& catalog = GetAssetCatalogConfig();
    if (const auto it = catalog.texturesById.find(idOrPath); it != catalog.texturesById.end()) {
        return it->second.path;
    }
    return idOrPath;
}

std::string GetModelAssetComment(const std::string& id)
{
    const auto& catalog = GetAssetCatalogConfig();
    if (const auto it = catalog.modelsById.find(id); it != catalog.modelsById.end()) {
        return it->second.comment;
    }
    return {};
}

std::string GetTextureAssetComment(const std::string& id)
{
    const auto& catalog = GetAssetCatalogConfig();
    if (const auto it = catalog.texturesById.find(id); it != catalog.texturesById.end()) {
        return it->second.comment;
    }
    return {};
}

void PreloadModelAssetGroup(const std::string& groupName)
{
    const auto& catalog = GetAssetCatalogConfig();
    const auto it = catalog.modelGroups.find(groupName);
    if (it == catalog.modelGroups.end()) {
        return;
    }
    ModelManager* modelManager = ModelManager::GetInstance();
    if (modelManager == nullptr) {
        return;
    }
    for (const auto& entry : it->second) {
        modelManager->Load(entry.path);
    }
}

void PreloadTextureAssetGroup(const std::string& groupName)
{
    const auto& catalog = GetAssetCatalogConfig();
    const auto it = catalog.textureGroups.find(groupName);
    if (it == catalog.textureGroups.end()) {
        return;
    }
    TextureManager* textureManager = TextureManager::GetInstance();
    if (textureManager == nullptr) {
        return;
    }
    for (const auto& entry : it->second) {
        textureManager->LoadTexture(entry.path);
    }
}
