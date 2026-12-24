// 手動トリガー（F5）専用の SettingsJson 一括リローダー実装。
#include "App/Game/Config/SettingsHotReloader.h"

#include "App/Game/Config/ConfigLoader.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Effect/EffectManager.h"

SettingsHotReloader& SettingsHotReloader::GetInstance()
{
    static SettingsHotReloader instance;
    return instance;
}

void SettingsHotReloader::Initialize()
{
    entries_ = {
        { "Assets", &AssetCatalogConfigLoader::Reload },
        { "Audio", &AudioConfigLoader::Reload },
        { "Boss", &BossConfigLoader::Reload },
        { "Enemy", &EnemyConfigLoader::Reload },
        { "Gameplay", &GameplayConfigLoader::Reload },
        { "VolumetricCloud", &VolumetricCloudConfigLoader::Reload },
        { "Gimmick", &GimmickConfigLoader::Reload },
        { "Player", &PlayerConfigLoader::Reload },
        { "Title", &TitleConfigLoader::Reload },
        { "Tutorial", &TutorialConfigLoader::Reload },
        { "Ui", &UiConfigLoader::Reload },
        { "PauseMenu", &PauseMenuConfigLoader::Reload },
    };
    isInitialized_ = true;
    Logger::Log("[HotReload] Manual reload ready for " + std::to_string(entries_.size()) + " SettingsJson categories (Press F5)");
}

void SettingsHotReloader::ReloadAll()
{
    if (!isInitialized_) {
        Initialize();
    }

    for (const auto& entry : entries_) {
        if (entry.reloadCallback) {
            entry.reloadCallback();
        }
    }

    EffectManager::GetInstance()->ReloadLightSettings();
    ++reloadCount_;
    lastReloadSummary_ = "All SettingsJson reloaded (F5)";
    Logger::Log("[HotReload] " + lastReloadSummary_);
}
