// 手動トリガー（F5）で SettingsJson/ 全10カテゴリの設定を一括再読み込みするリローダー。
// 自動ポーリングを行わないため、通常フレームのディスクI/O負荷は完全にゼロ。
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

class SettingsHotReloader {
public:
    static SettingsHotReloader& GetInstance();

    // 全設定カテゴリの再読み込みコールバックを登録する。
    void Initialize();

    // 全カテゴリの設定を即時一括再読み込みする（F5 押下時に呼び出す）。
    void ReloadAll();

    // デバッグ表示用の統計情報。
    uint32_t GetReloadCount() const { return reloadCount_; }
    const std::string& GetLastReloadSummary() const { return lastReloadSummary_; }

private:
    SettingsHotReloader() = default;

    struct ReloadEntry {
        std::string name;
        std::function<void()> reloadCallback;
    };

    std::vector<ReloadEntry> entries_;
    bool isInitialized_ = false;
    uint32_t reloadCount_ = 0;
    std::string lastReloadSummary_;
};
