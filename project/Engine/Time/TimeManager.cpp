#include "Engine/Time/TimeManager.h"

#include <algorithm>
#include <cmath>

TimeManager* TimeManager::GetInstance()
{
    static TimeManager instance;
    return &instance;
}

void TimeManager::Initialize()
{
    previousTime_ = Clock::now();
    deltaTime_ = 0.0f;
    unscaledDeltaTime_ = 0.0f;
    timeScale_ = 1.0f;
    debugTimeScale_ = 1.0f;
    pendingDebugStepSeconds_ = 0.0f;
    totalTime_ = 0.0;
    unscaledTotalTime_ = 0.0;
    frameCount_ = 0;
    isInitialized_ = true;
    isDebugPaused_ = false;
}

void TimeManager::Update()
{
    const Clock::time_point currentTime = Clock::now();
    if (!isInitialized_) {
        Initialize();
        return;
    }

    const float measuredDeltaTime =
        std::chrono::duration<float>(currentTime - previousTime_).count();
    previousTime_ = currentTime;

    unscaledDeltaTime_ = 0.0f;
    if (std::isfinite(measuredDeltaTime) && measuredDeltaTime >= 0.0f) {
        unscaledDeltaTime_ = std::clamp(measuredDeltaTime, 0.0f, maxDeltaTime_);
    }
    if (isDebugPaused_) {
        if (pendingDebugStepSeconds_ > 0.0f) {
            deltaTime_ = pendingDebugStepSeconds_ * timeScale_;
            pendingDebugStepSeconds_ = 0.0f;
        } else {
            deltaTime_ = 0.0f;
        }
    } else {
        deltaTime_ = unscaledDeltaTime_ * timeScale_ * debugTimeScale_;
    }
    if (!std::isfinite(deltaTime_) || deltaTime_ < 0.0f) {
        deltaTime_ = 0.0f;
    }
    unscaledTotalTime_ += static_cast<double>(unscaledDeltaTime_);
    totalTime_ += static_cast<double>(deltaTime_);
    ++frameCount_;
}

void TimeManager::SetTimeScale(float timeScale)
{
    if (!std::isfinite(timeScale)) {
        return;
    }
    timeScale_ = std::clamp(timeScale, 0.0f, 100.0f);
}

void TimeManager::SetMaxDeltaTime(float maxDeltaTime)
{
    if (!std::isfinite(maxDeltaTime) || maxDeltaTime <= 0.0f) {
        return;
    }
    maxDeltaTime_ = maxDeltaTime;
}

void TimeManager::SetDebugTimeScale(float debugTimeScale)
{
    if (!std::isfinite(debugTimeScale)) {
        return;
    }
    debugTimeScale_ = std::clamp(debugTimeScale, 0.0f, 4.0f);
}

float TimeManager::CycleDebugTimeScale()
{
    if (debugTimeScale_ > 0.75f) {
        debugTimeScale_ = 0.5f;
    } else if (debugTimeScale_ > 0.35f) {
        debugTimeScale_ = 0.25f;
    } else {
        debugTimeScale_ = 1.0f;
    }
    return debugTimeScale_;
}

bool TimeManager::ToggleDebugPaused()
{
    isDebugPaused_ = !isDebugPaused_;
    pendingDebugStepSeconds_ = 0.0f;
    return isDebugPaused_;
}

void TimeManager::RequestDebugStepFrame(float stepSeconds)
{
    if (!std::isfinite(stepSeconds) || stepSeconds <= 0.0f) {
        return;
    }
    isDebugPaused_ = true;
    pendingDebugStepSeconds_ = std::clamp(stepSeconds, 0.001f, maxDeltaTime_);
}
