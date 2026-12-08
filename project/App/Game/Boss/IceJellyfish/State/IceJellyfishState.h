#pragma once

class IceJellyfish;

// 各個体が所有する、大きな状態の開始・更新・終了処理。
class IceJellyfishState {
public:
    // アイスジェリーフィッシュの状態のインスタンスを破棄する。
    virtual ~IceJellyfishState() = default;
    // この実装では開始を行わない。
    virtual void Enter(IceJellyfish&) {}
    // アイスジェリーフィッシュの状態を更新する。
    virtual void Update(IceJellyfish& boss) = 0;
    // この実装では終了を行わない。
    virtual void Exit(IceJellyfish&) {}
};
