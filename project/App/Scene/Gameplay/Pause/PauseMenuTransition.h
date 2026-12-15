#pragma once

#include "App/Scene/Gameplay/Pause/PauseMenuSettings.h"
#include "Engine/2D/Sprite.h"
#include <array>
#include <memory>
#include <optional>

// ポーズ画面を開く翼、散る羽、フェードの演出と進行度を管理する。
class PauseMenuTransition {
public:
    void Initialize(const PauseMenuTransitionSettings& settings);
    void Reset(bool shouldAnimateOpening);
    void FinishOpening() { progress_ = 1.0f; }
    // ポーズ中も進められるよう、時間倍率を適用していない経過秒を受け取る。
    void Update(float deltaTimeSeconds, float verticalFovRadians);
    void SetWingScreenMatch(const std::array<Vector2, 2>& points) { wingScreenMatch_ = points; }
    float GetProgress() const { return progress_; }
    // 自機の翼のアニメーションに使う、画面を覆うまでの進行度。
    float GetAnimationProgress() const;
    bool IsAnimationActive() const;
    bool AreControlsVisible() const;
    float GetWingTimeSeconds() const { return wingTimeSeconds_; }

    void DrawWing() const;
    void DrawFade() const;

private:
    void UpdateWing(float deltaTimeSeconds, float verticalFovRadians);
    void UpdateScatterFeathers(float deltaTimeSeconds);

    static constexpr float kMinimumScatterIdleTimeSeconds = 10.0f;
    PauseMenuTransitionSettings settings_;
    float coverProgress_ = settings_.coverSeconds / settings_.durationSeconds;
    float revealProgress_ = coverProgress_ + settings_.revealDelayProgress;
    float progress_ = 1.0f;
    float wingTimeSeconds_ = 0.0f;
    float scatterIdleTimeSeconds_ = kMinimumScatterIdleTimeSeconds;
    float featherScatterTimeSeconds_ = kMinimumScatterIdleTimeSeconds;
    std::optional<std::array<Vector2, 2>> wingScreenMatch_;
    std::unique_ptr<Sprite> fadeSprite_;
    std::unique_ptr<Sprite> wingHandoffSprite_;
    std::array<std::unique_ptr<Sprite>, 4> wingSprites_;
    std::array<std::unique_ptr<Sprite>, PauseMenuTransitionSettings::kScatterFeatherCount> scatterFeatherSprites_;
};
