// モデル・テクスチャのアセット登録テーブルを SettingsJson/Assets/ から読み込む設定ローダー。
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

struct AssetEntryConfig {
    std::string id;
    std::string path;
    std::string comment;
};

struct AssetCatalogConfig {
    std::unordered_map<std::string, AssetEntryConfig> modelsById;
    std::unordered_map<std::string, std::vector<AssetEntryConfig>> modelGroups;
    std::unordered_map<std::string, AssetEntryConfig> texturesById;
    std::unordered_map<std::string, std::vector<AssetEntryConfig>> textureGroups;
};

// 読み込み済みのアセットカタログを返す（初回は自動読み込み）。
const AssetCatalogConfig& GetAssetCatalogConfig();

// SettingsJson/Assets/Models.json と textures.json を再読み込みする。
void ReloadAssetCatalogConfig();

// アセットカタログJSONの読み込み・保持・再読み込みを担当するローダークラス。
class AssetCatalogConfigLoader final {
public:
    static const AssetCatalogConfig& Get() { return GetAssetCatalogConfig(); }
    static void Reload() { ReloadAssetCatalogConfig(); }
};

// モデルIDを登録パスへ解決する。未登録なら渡された文字列をそのままパスとして返す。
std::string ResolveModelAssetPath(const std::string& idOrPath);

// テクスチャIDを登録パスへ解決する。未登録なら渡された文字列をそのままパスとして返す。
std::string ResolveTextureAssetPath(const std::string& idOrPath);

// 登録済みモデルIDの日本語コメントを返す（未登録時は空文字）。
std::string GetModelAssetComment(const std::string& id);

// 登録済みテクスチャIDの日本語コメントを返す（未登録時は空文字）。
std::string GetTextureAssetComment(const std::string& id);

// 指定したモデルグループの全モデルを ModelManager へ一括ロードする。
void PreloadModelAssetGroup(const std::string& groupName);

// 指定したテクスチャグループの全テクスチャを TextureManager へ一括ロードする。
void PreloadTextureAssetGroup(const std::string& groupName);
