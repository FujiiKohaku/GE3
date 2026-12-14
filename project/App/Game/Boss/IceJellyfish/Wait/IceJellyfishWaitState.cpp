#include "IceJellyfishWaitState.h"
#include "../IceJellyfish.h"

// アイスジェリーフィッシュ待機状態を更新する。
void IceJellyfishWaitState::Update(IceJellyfish& boss)
{
    boss.ChangeState(IceJellyfish::BossState::Entry);
}
