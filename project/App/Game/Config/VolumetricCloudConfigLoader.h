#pragma once
#include "Engine/PostEffect/VolumetricCloud/VolumetricCloudSettings.h"

const VolumetricCloudSettings& GetVolumetricCloudSettings();
void ReloadVolumetricCloudSettings();

// ボリュメトリック雲設定JSONの読み込み・保持・再読み込みを担当するローダークラス。
class VolumetricCloudConfigLoader final {
public:
    static const VolumetricCloudSettings& Get() { return GetVolumetricCloudSettings(); }
    static void Reload() { ReloadVolumetricCloudSettings(); }
};
