// 全 SettingsJson カテゴリの読み込み・参照・一括再読み込みをまとめる統一ローダークラス。
#pragma once

#include "App/Game/Config/AssetCatalogConfigLoader.h"
#include "App/Game/Config/AudioConfigLoader.h"
#include "App/Game/Config/BossConfigLoader.h"
#include "App/Game/Config/EnemyConfigLoader.h"
#include "App/Game/Config/GameplayConfigLoader.h"
#include "App/Game/Config/GimmickConfigLoader.h"
#include "App/Game/Config/PlayerConfigLoader.h"
#include "App/Game/Config/TitleConfigLoader.h"
#include "App/Game/Config/TutorialConfigLoader.h"
#include "App/Game/Config/UiConfigLoader.h"
#include "App/Game/Config/VolumetricCloudConfigLoader.h"
#include "App/Scene/Gameplay/Pause/PauseMenuSettings.h"

class ConfigLoader final {
public:
    static const AssetCatalogConfig& Assets() { return AssetCatalogConfigLoader::Get(); }
    static const AudioSettingsConfig& Audio() { return AudioConfigLoader::Get(); }
    static const BossSettingsConfig& Boss() { return BossConfigLoader::Get(); }
    static const EnemySettingsConfig& Enemy() { return EnemyConfigLoader::Get(); }
    static const GameplaySettingsConfig& Gameplay() { return GameplayConfigLoader::Get(); }
    static const GimmickSettingsConfig& Gimmick() { return GimmickConfigLoader::Get(); }
    static const PlayerSettingsConfig& Player() { return PlayerConfigLoader::Get(); }
    static const TitleSettingsConfig& Title() { return TitleConfigLoader::Get(); }
    static const TutorialSettingsConfig& Tutorial() { return TutorialConfigLoader::Get(); }
    static const UiSettingsConfig& Ui() { return UiConfigLoader::Get(); }
    static const VolumetricCloudSettings& VolumetricCloud() { return VolumetricCloudConfigLoader::Get(); }
    static const PauseMenuSettings& PauseMenu() { return PauseMenuConfigLoader::Get(); }

    // 登録済みの全 SettingsJson カテゴリを再読み込みする。
    static void ReloadAll();
};
