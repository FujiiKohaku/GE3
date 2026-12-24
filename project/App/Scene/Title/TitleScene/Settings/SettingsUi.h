#pragma once
#include "App/Scene/Gameplay/Pause/BasePauseState.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <array>
#include <memory>

class Input;

class SettingsUi {
public:
    // 設定UIを初期化する。
    void Initialize(const char* fontPath, const char* texturePath);
    // 設定画面を開いた直後の状態へ戻す。
    void Reset();
    // 設定画面中の入力を処理し、設定を閉じる要求が出たかを返す。
    bool HandleInput(const Input& input);
    // 設定UIを更新する。
    void Update(const Input* input, float settingsAmount, float titleOffset, float titleAlpha, float deltaTimeSeconds);
    // オブジェクトを更新する。
    void UpdateObjects();
    // 背景と設定UIスプライトを描画する。
    void DrawBackground();
    // ショートカットを描画する。
    void DrawShortcut();
    // 設定テキストを描画する。
    void DrawSettingsText();

private:
    void ChangeState(PauseViewState state, int selection);
    void RequestClose();
    bool HandleMouseInput(const Input& input);
    void TriggerSelectionReaction(const PauseButtonRect& rowRect, bool strong);
    void UpdateSelectionBurst(float slideOffsetX, float alpha);

    int selection_ = 0;
    const BasePauseState* state_ = &GetPauseState(PauseViewState::Settings);
    PauseStateContext context_ { selection_ };
    bool wantsClose_ = false;
    bool controlsRevealed_ = false;
    bool selectionReactStrong_ = false;
    static constexpr float kInitialSelectionReactTimeSeconds = 10.0f;
    std::array<bool, PauseMenuRowLayout::kRowCount> rowHasGauge_ {};
    float uiTime_ = 0.0f;
    float selectionReactTime_ = kInitialSelectionReactTimeSeconds;
    Vector2 selectionReactOrigin_ {};

    std::unique_ptr<Sprite> settingsBackdrop_;
    std::unique_ptr<Sprite> settingsAccent_;
    std::unique_ptr<Sprite> headingUnderlineSprite_;
    std::unique_ptr<Sprite> selectedRowFlashSprite_;
    std::unique_ptr<Sprite> selectedRowFeatherSprite_;
    std::array<std::unique_ptr<Sprite>, PauseMenuSelectionSettings::kBurstFeatherCount> selectionBurstSprites_;
    std::unique_ptr<Sprite> dividerSprite_;
    std::array<std::unique_ptr<Sprite>, PauseMenuRowLayout::kRowCount> rowSprites_;
    std::array<std::unique_ptr<Sprite>, PauseMenuRowLayout::kRowCount> detailSprites_;
    std::array<std::array<std::unique_ptr<Sprite>, PauseMenuGaugeSettings::kDefaultSegmentCount>, PauseMenuRowLayout::kRowCount> sensitivityGaugeSprites_;
    std::array<std::unique_ptr<Sprite>, PauseMenuRowLayout::kAdjustmentButtonCount> adjustmentSprites_;

    std::unique_ptr<Text> settingsShortcutText_;
    std::unique_ptr<Text> headingText_;
    std::unique_ptr<Text> hintText_;
    std::array<std::unique_ptr<Text>, PauseMenuRowLayout::kRowCount> rowTexts_;
    std::array<std::unique_ptr<Text>, PauseMenuRowLayout::kRowCount> detailTexts_;
    std::array<std::unique_ptr<Text>, PauseMenuRowLayout::kAdjustmentButtonCount> adjustmentTexts_;
};
