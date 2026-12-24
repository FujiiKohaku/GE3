// BGM・SEの登録テーブルを SettingsJson/Audio/SoundTable.json から読み込む設定ローダー。
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

struct BgmEntryConfig {
    std::string path;
    float volume = 0.20f;
};

struct SeEntryConfig {
    std::string id;
    std::string path;
    float volume = 1.0f;
    float cooldownSeconds = 0.0f;
};

struct AudioSettingsConfig {
    std::unordered_map<std::string, BgmEntryConfig> bgms;
    std::unordered_map<std::string, std::vector<SeEntryConfig>> seGroups;
};

// 読み込み済みのオーディオ設定テーブルを返す（初回は自動読み込み）。
const AudioSettingsConfig& GetAudioSettingsConfig();

// SettingsJson/Audio/SoundTable.json を再読み込みする。
void ReloadAudioSettingsConfig();

// オーディオ設定JSONの読み込み・保持・再読み込みを担当するローダークラス。
class AudioConfigLoader final {
public:
    static const AudioSettingsConfig& Get() { return GetAudioSettingsConfig(); }
    static void Reload() { ReloadAudioSettingsConfig(); }
};

// 指定したグループ名のSEをすべて SoundManager へ登録する。
void RegisterAudioSoundGroup(const std::string& groupName);

// 指定したIDのBGMを SoundManager で再生する。
void PlayAudioBgm(const std::string& bgmId);
