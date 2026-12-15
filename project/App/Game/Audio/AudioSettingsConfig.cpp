// BGM・SEの登録テーブルを SettingsJson/audio/sound_table.json から読み込む設定ローダー。
#include "App/Game/Audio/AudioSettingsConfig.h"

#include "Engine/audio/SoundManager.h"
#include "externals/json.hpp"
#include <algorithm>
#include <fstream>

namespace {
constexpr const char* kSoundTablePath = "resources/SettingsJson/audio/sound_table.json";

AudioSettingsConfig gAudioSettings;
bool gIsAudioSettingsLoaded = false;

AudioSettingsConfig MakeDefaultAudioSettings()
{
    AudioSettingsConfig config;
    config.bgms["Title"] = { "resources/Audio/Bgm/title.bgm", 0.24f };
    config.bgms["Gameplay"] = { "resources/Audio/Bgm/gameplay.bgm", 0.20f };

    config.seGroups["Title"] = {
        { "UiSelect", "resources/Audio/GameSfx/ui_select.wav", 0.22f, 0.08f },
        { "UiConfirm", "resources/Audio/GameSfx/ui_confirm.wav", 0.32f, 0.20f },
    };

    config.seGroups["Gameplay"] = {
        { "MissileShot", "resources/Audio/GameSfx/player_missile_shot.wav", 0.30f, 0.12f },
        { "AssaultShot", "resources/Audio/GameSfx/player_minigun_shot.wav", 0.13f, 0.10f },
        { "EnemyHit", "resources/Audio/GameSfx/enemy_hit.wav", 0.16f, 0.08f },
        { "ArmorDeflect", "resources/Audio/GameSfx/armor_deflect.wav", 0.24f, 0.10f },
        { "ShieldDeflect", "resources/Audio/GameSfx/armor_deflect.wav", 0.20f, 0.10f },
        { "PlayerDamage", "resources/Audio/GameSfx/player_damage.wav", 0.38f, 0.15f },
        { "HealPickup", "resources/Audio/GameSfx/heal_pickup.wav", 0.28f, 0.20f },
        { "EnemyDestroyed", "resources/Audio/GameSfx/enemy_destroyed.wav", 0.25f, 0.10f },
        { "BossDestroyed", "resources/Audio/GameSfx/boss_destroyed.wav", 0.42f, 0.50f },
        { "StageClear", "resources/Audio/GameSfx/stage_clear.wav", 0.34f, 0.50f },
        { "FearWormIntimidation", "resources/Audio/GameSfx/fear_worm_intimidation.wav", 0.45f, 0.0f },
        { "FearWormGearJoin", "resources/Audio/GameSfx/armor_deflect.wav", 0.52f, 0.0f },
        { "EnemyShot", "resources/Audio/GameSfx/enemy_shot.wav", 0.10f, 0.12f },
        { "TurretShot", "resources/Audio/GameSfx/turret_shot.wav", 0.22f, 0.10f },
        { "HomingLock", "resources/Audio/GameSfx/homing_lock.wav", 0.20f, 0.12f },
        { "PauseToggle", "resources/Audio/GameSfx/pause_toggle.wav", 0.18f, 0.15f },
        { "SettingsOpen", "resources/Audio/GameSfx/ui_select.wav", 0.22f, 0.0f },
        { "TutorialConfirm", "resources/Audio/GameSfx/ui_confirm.wav", 0.20f, 0.15f },
        { "WeaponSwitch", "resources/Audio/GameSfx/ui_select.wav", 0.28f, 0.0f },
        { "EnvironmentCollision", "resources/Audio/GameSfx/environment_collision.wav", 0.20f, 0.20f },
        { "LowHpWarning", "resources/Audio/GameSfx/low_hp_warning.wav", 0.28f, 0.80f },
    };

    config.seGroups["Clear"] = {
        { "StageClear", "resources/Audio/GameSfx/stage_clear.wav", 0.34f, 0.50f },
    };

    config.seGroups["GameOver"] = {
        { "GameOver", "resources/Audio/GameSfx/game_over.wav", 0.34f, 0.50f },
    };

    return config;
}

bool IsCommentKey(const std::string& key)
{
    return !key.empty() && key[0] == '_';
}

void LoadFromJsonFile(AudioSettingsConfig& config)
{
    std::ifstream file(kSoundTablePath);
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

    if (const auto bgmIt = root.find("bgm"); bgmIt != root.end() && bgmIt->is_object()) {
        for (const auto& [bgmId, entry] : bgmIt->items()) {
            if (IsCommentKey(bgmId) || !entry.is_object()) {
                continue;
            }
            BgmEntryConfig bgm = config.bgms.contains(bgmId) ? config.bgms[bgmId] : BgmEntryConfig {};
            if (const auto it = entry.find("path"); it != entry.end() && it->is_string()) {
                bgm.path = it->get<std::string>();
            }
            if (const auto it = entry.find("volume"); it != entry.end() && it->is_number()) {
                bgm.volume = std::clamp(it->get<float>(), 0.0f, 2.0f);
            }
            if (!bgm.path.empty()) {
                config.bgms[bgmId] = std::move(bgm);
            }
        }
    }

    if (const auto groupsIt = root.find("se_groups"); groupsIt != root.end() && groupsIt->is_object()) {
        for (const auto& [groupName, groupObj] : groupsIt->items()) {
            if (IsCommentKey(groupName) || !groupObj.is_object()) {
                continue;
            }
            std::vector<SeEntryConfig> entries;
            for (const auto& [seId, entry] : groupObj.items()) {
                if (IsCommentKey(seId) || !entry.is_object()) {
                    continue;
                }
                SeEntryConfig se;
                se.id = seId;
                if (const auto it = entry.find("path"); it != entry.end() && it->is_string()) {
                    se.path = it->get<std::string>();
                }
                if (const auto it = entry.find("volume"); it != entry.end() && it->is_number()) {
                    se.volume = std::clamp(it->get<float>(), 0.0f, 2.0f);
                }
                if (const auto it = entry.find("cooldown_seconds"); it != entry.end() && it->is_number()) {
                    se.cooldownSeconds = (std::max)(0.0f, it->get<float>());
                }
                if (!se.path.empty()) {
                    entries.push_back(std::move(se));
                }
            }
            if (!entries.empty()) {
                config.seGroups[groupName] = std::move(entries);
            }
        }
    }
}
} // namespace

const AudioSettingsConfig& GetAudioSettingsConfig()
{
    if (!gIsAudioSettingsLoaded) {
        ReloadAudioSettingsConfig();
    }
    return gAudioSettings;
}

void ReloadAudioSettingsConfig()
{
    gAudioSettings = MakeDefaultAudioSettings();
    LoadFromJsonFile(gAudioSettings);
    gIsAudioSettingsLoaded = true;
}

void RegisterAudioSoundGroup(const std::string& groupName)
{
    const auto& config = GetAudioSettingsConfig();
    const auto it = config.seGroups.find(groupName);
    if (it == config.seGroups.end()) {
        return;
    }

    SoundManager* soundManager = SoundManager::GetInstance();
    if (soundManager == nullptr) {
        return;
    }

    for (const auto& entry : it->second) {
        soundManager->Register(entry.id, entry.path, entry.volume, entry.cooldownSeconds);
    }
}

void PlayAudioBgm(const std::string& bgmId)
{
    const auto& config = GetAudioSettingsConfig();
    const auto it = config.bgms.find(bgmId);
    if (it == config.bgms.end() || it->second.path.empty()) {
        return;
    }

    if (SoundManager* soundManager = SoundManager::GetInstance()) {
        soundManager->PlayBgm(it->second.path, it->second.volume);
    }
}
