// 手動トリガー（F5）専用の SettingsJson 一括リローダー実装。
#include "App/Game/Config/SettingsHotReloader.h"

#include "App/Game/Config/AssetCatalogConfig.h"
#include "App/Game/Config/AudioSettingsConfig.h"
#include "App/Game/Config/BossSettingsConfig.h"
#include "App/Game/Config/EnemySettingsConfig.h"
#include "App/Game/Config/GameplaySettingsConfig.h"
#include "App/Game/Config/VolumetricCloudConfig.h"
#include "App/Game/Config/GimmickSettingsConfig.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "App/Game/Config/TitleSettingsConfig.h"
#include "App/Game/Config/TutorialSettingsConfig.h"
#include "App/Game/Config/UiSettingsConfig.h"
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
        { "Assets", &ReloadAssetCatalogConfig },
        { "Audio", &ReloadAudioSettingsConfig },
        { "Boss", &ReloadBossSettingsConfig },
        { "Enemy", &ReloadEnemySettingsConfig },
        { "Gameplay", &ReloadGameplaySettingsConfig },
        { "VolumetricCloud", &ReloadVolumetricCloudSettings },
        { "Gimmick", &ReloadGimmickSettingsConfig },
        { "Player", &ReloadPlayerSettingsConfig },
        { "Title", &ReloadTitleSettingsConfig },
        { "Tutorial", &ReloadTutorialSettingsConfig },
        { "Ui", &ReloadUiSettingsConfig },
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
