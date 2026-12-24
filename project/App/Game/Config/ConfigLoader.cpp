// 全 SettingsJson カテゴリの読み込み・参照・一括再読み込みをまとめる統一ローダークラス実装。
#include "App/Game/Config/ConfigLoader.h"

void ConfigLoader::ReloadAll()
{
    AssetCatalogConfigLoader::Reload();
    AudioConfigLoader::Reload();
    BossConfigLoader::Reload();
    EnemyConfigLoader::Reload();
    GameplayConfigLoader::Reload();
    GimmickConfigLoader::Reload();
    PlayerConfigLoader::Reload();
    TitleConfigLoader::Reload();
    TutorialConfigLoader::Reload();
    UiConfigLoader::Reload();
    VolumetricCloudConfigLoader::Reload();
    PauseMenuConfigLoader::Reload();
}
