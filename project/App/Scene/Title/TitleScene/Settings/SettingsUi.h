#pragma once
#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <memory>

class Input;

class SettingsUi {
public:
    // 設定UIを初期化する。
    void Initialize(const char* fontPath, const char* texturePath);
    // 設定UIを更新する。
    void Update(const Input* input, float settingsAmount, float titleOffset, float titleAlpha);
    // オブジェクトを更新する。
    void UpdateObjects();
    // 背景を描画する。
    void DrawBackground();
    // ショートカットを描画する。
    void DrawShortcut();
    // 設定テキストを描画する。
    void DrawSettingsText();

private:
    std::unique_ptr<Sprite> settingsBackdrop_;
    std::unique_ptr<Sprite> settingsAccent_;
    std::unique_ptr<Text> settingsShortcutText_;
    std::unique_ptr<Text> settingsTitleText_;
    std::unique_ptr<Text> settingsItemsText_;
    std::unique_ptr<Text> settingsBackText_;
};
