#include "IceJellyfishDeadState.h"
#include "../IceJellyfish.h"
#include "App/Game/Boss/Common/BossSettingsConfig.h"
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
    const auto& ijCore = GetBossSettingsConfig().iceJellyfish.core;
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    elapsedSeconds_ += deltaTimeSeconds;
    boss.bodyPosition_.y -= ijCore.deadFallSpeedUnitsPerSecond * deltaTimeSeconds;
    boss.bodyPosition_.z += ijCore.deadForwardSpeedUnitsPerSecond * deltaTimeSeconds;
}

// 撃破演出が終わったかを返す。
bool IceJellyfishDeadState::IsDeathSequenceFinished() const
{
    return elapsedSeconds_ >= GetBossSettingsConfig().iceJellyfish.core.deadDurationSeconds;
}
