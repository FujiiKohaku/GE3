#include "App/Game/Player/PlayerHealth.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include <algorithm>

namespace {
constexpr float kInvincibilityToleranceSeconds = 0.000001f;
constexpr float kBlinkStepTolerance = 0.00001f;
}

int PlayerHealth::GetMaxHp() const
{
    return GetPlayerSettingsConfig().core.maxHp;
}

// 被弾後の無敵時間を経過秒数で進める。残り時間が0になると通常状態に戻る。
void PlayerHealth::UpdateInvincibility(float deltaTimeSeconds)
{
    if (invincibleRemainingSeconds_ > kInvincibilityToleranceSeconds) {
        invincibleRemainingSeconds_ = (std::max)(0.0f, invincibleRemainingSeconds_ - deltaTimeSeconds);
    }
}

bool PlayerHealth::IsVisible() const
{
    const float blinkSteps = GetPlayerSettingsConfig().core.invincibilityBlinkStepsPerSecond;
    return invincibleRemainingSeconds_ <= kInvincibilityToleranceSeconds ||
        static_cast<int>(invincibleRemainingSeconds_ * blinkSteps + kBlinkStepTolerance) % 2 == 0;
}

// 無敵時間を確認し、HPを減らす。死亡状態への遷移は呼び出し元で行う。
bool PlayerHealth::ApplyDamage(int damage)
{
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    if (isInvincibleMode_) {
        return false;
    }
#endif
    if (damage <= 0 || invincibleRemainingSeconds_ > kInvincibilityToleranceSeconds || currentHp_ <= 0) {
        return false;
    }

    currentHp_ -= damage;
    if (currentHp_ < 0) {
        currentHp_ = 0;
    }
    invincibleRemainingSeconds_ = GetPlayerSettingsConfig().core.invincibleDurationSeconds;
    return true;
}

// 生存中のHPを上限まで回復する。回復量が0以下、死亡中、またはHPが上限に達している場合は回復しない。
bool PlayerHealth::Heal(int amount)
{
    const int maxHp = GetPlayerSettingsConfig().core.maxHp;
    if (amount <= 0 || currentHp_ <= 0 || currentHp_ >= maxHp) {
        return false;
    }

    currentHp_ += (std::min)(amount, maxHp - currentHp_);
    return true;
}
