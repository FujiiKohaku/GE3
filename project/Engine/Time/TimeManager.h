#pragma once

#include <chrono>
#include <cstdint>

class TimeManager {
public:
    static TimeManager* GetInstance();

    void Initialize();
    void Update();

    // フレーム時間は有限かつ0以上。不正な値は0として扱う。
    float GetDeltaTime() const { return deltaTime_; }
    float GetUnscaledDeltaTime() const { return unscaledDeltaTime_; }
    float GetTimeScale() const { return timeScale_; }
    float GetMaxDeltaTime() const { return maxDeltaTime_; }
    double GetTotalTime() const { return totalTime_; }
    double GetUnscaledTotalTime() const { return unscaledTotalTime_; }
    uint64_t GetFrameCount() const { return frameCount_; }

    void SetTimeScale(float timeScale);
    void SetMaxDeltaTime(float maxDeltaTime);

    // 開発・デバッグ用の時間操作（ゲーム本体の timeScale_ とは独立して適用）。
    void SetDebugTimeScale(float debugTimeScale);
    float GetDebugTimeScale() const { return debugTimeScale_; }
    float CycleDebugTimeScale();
    void SetDebugPaused(bool paused) { isDebugPaused_ = paused; }
    bool ToggleDebugPaused();
    bool IsDebugPaused() const { return isDebugPaused_; }
    void RequestDebugStepFrame(float stepSeconds = 1.0f / 60.0f);

private:
    TimeManager() = default;

    using Clock = std::chrono::steady_clock;

    Clock::time_point previousTime_ {};
    float deltaTime_ = 0.0f;
    float unscaledDeltaTime_ = 0.0f;
    float timeScale_ = 1.0f;
    float debugTimeScale_ = 1.0f;
    float pendingDebugStepSeconds_ = 0.0f;
    float maxDeltaTime_ = 0.1f;
    double totalTime_ = 0.0;
    double unscaledTotalTime_ = 0.0;
    uint64_t frameCount_ = 0;
    bool isInitialized_ = false;
    bool isDebugPaused_ = false;
};
