#include "IceJellyfishDeadState.h"
#include "../IceJellyfish.h"
#include "Engine/Time/TimeManager.h"

// アイスジェリーフィッシュ撃破状態を初期状態に戻す。
void IceJellyfishDeadState::Reset()
{
    elapsedSeconds_ = 0.0f;
}

// アイスジェリーフィッシュ撃破状態に入るときの処理を行う。
void IceJellyfishDeadState::Enter(IceJellyfish&)
{
    Reset();
}

// アイスジェリーフィッシュ撃破状態を更新する。
void IceJellyfishDeadState::Update(IceJellyfish& boss)
{
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    elapsedSeconds_ += deltaTimeSeconds;
    boss.bodyPosition_.y -= kFallSpeedUnitsPerSecond * deltaTimeSeconds;
    boss.bodyPosition_.z += kForwardSpeedUnitsPerSecond * deltaTimeSeconds;
}
