#include "IceJellyfishEntryState.h"
#include "../IceJellyfish.h"

// アイスジェリーフィッシュ登場状態を更新する。
void IceJellyfishEntryState::Update(IceJellyfish& boss)
{
    boss.ChangeState(IceJellyfish::BossState::Battle);
}
