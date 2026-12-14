#pragma once

#include "../State/IceJellyfishState.h"

class IceJellyfishDeadState final : public IceJellyfishState {
public:
    // アイスジェリーフィッシュ撃破状態を初期状態に戻す。
    void Reset();
    // アイスジェリーフィッシュ撃破状態に入るときの処理を行う。
    void Enter(IceJellyfish& boss) override;
    // アイスジェリーフィッシュ撃破状態を更新する。
    void Update(IceJellyfish& boss) override;
    // 撃破演出が終わったかを返す。
    bool IsDeathSequenceFinished() const { return elapsedSeconds_ >= kDurationSeconds; }

private:
    // アイスジェリーフィッシュの状態テストを実行する。
    friend bool RunIceJellyfishStateTests();
    static constexpr float kDurationSeconds = 2.0f;
    static constexpr float kFallSpeedUnitsPerSecond = 9.0f;
    static constexpr float kForwardSpeedUnitsPerSecond = 5.0f;
    float elapsedSeconds_ = 0.0f;
};
