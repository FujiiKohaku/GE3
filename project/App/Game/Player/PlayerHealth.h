#pragma once

// HP と被弾後の無敵時間を管理する。死亡への遷移は Player が行う。
class PlayerHealth {
public:
    void Initialize() { currentHp_ = GetMaxHp(); }
    bool ApplyDamage(int damage);
    bool Heal(int amount);
    void UpdateInvincibility(float deltaTimeSeconds);
    void ClearInvincibility() { invincibleRemainingSeconds_ = 0.0f; }
    bool IsVisible() const;
    bool IsDead() const { return currentHp_ <= 0; }
    int GetCurrentHp() const { return currentHp_; }
    int GetMaxHp() const;
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    // 開発用の無敵モードを設定する。
    void SetInvincibleMode(bool isEnabled) { isInvincibleMode_ = isEnabled; }
    // 開発用の無敵モードが有効かを返す。
    bool IsInvincibleMode() const { return isInvincibleMode_; }
#endif

private:
    static constexpr int kMaxHp = 10;
    int currentHp_ = kMaxHp;
    float invincibleRemainingSeconds_ = 0;
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    bool isInvincibleMode_ = false;
#endif
};
