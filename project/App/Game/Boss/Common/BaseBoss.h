#pragma once
#include "App/Game/Common/CombatTarget.h"
#include "App/Game/Common/EnemyBulletService.h"
#include "Engine/math/MathStruct.h"
#include "Engine/audio/SoundManager.h"
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
#include "App/Game/Enemy/Debug/BaseEnemyDebugView.h"
#endif
#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <array>

class ShadowMapRenderer;
class DxrRenderer;

struct BossPresentationPositions {
    Vector3 spotLightPosition;
    Vector3 pointLightPosition;
    std::array<Vector3, 2> fogCenters;
};

struct BossPresentation {
    std::optional<BossPresentationPositions> positions;
    float shakeDurationSeconds = 0.0f;
    float shakeStrength = 0.0f;
    float sustainedShakeDurationSeconds = 0.0f;
    float sustainedShakeStrength = 0.0f;
    float deathShakeStrength = 0.0f;
    const char* soundId = nullptr;
};

// 通常敵とは独立してボスのHP・死亡状態と攻撃対象の振る舞いを管理する。
class BaseBoss : public CombatTarget {
public:
    // ボスの基底クラスのインスタンスを破棄する。
    ~BaseBoss() override = default;
    // この実装では更新を行わない。
    virtual void Update() {}
    // この実装では描画を行わない。
    virtual void Draw() {}
    // この実装では描画影を行わない。
    virtual void DrawShadow(ShadowMapRenderer&) {}
    // この実装では登録Raytracingを行わない。
    virtual void SubmitRaytracing(DxrRenderer&) {}
    // 位置を設定する。
    virtual void SetPosition(const Vector3& position) { transform_.translate = position; }
    // 現在位置を返す。
    Vector3 GetPosition() const override { return transform_.translate; }
    // 死亡状態かを返す。
    bool IsDead() const override { return isDead_; }
    // 撃破演出が終わったかを返す。
    virtual bool IsDeathSequenceFinished() const = 0;
    // 怒り状態が続いているかを返す。
    virtual bool IsMadModeActive() const = 0;
    // ビームがプレイヤーに当たっているかを返す。
    virtual bool IsBeamHittingPlayer() const = 0;
    // 演出を返す。
    virtual BossPresentation GetPresentation(bool didEnterMadMode) const
    {
        constexpr float kMadShakeDurationSeconds = 7.0f;
        constexpr float kMadShakeStrength = 0.008f;
        BossPresentation presentation;
        if (didEnterMadMode) {
            presentation.shakeDurationSeconds = kMadShakeDurationSeconds;
            presentation.shakeStrength = kMadShakeStrength;
        }
        return presentation;
    }
    // 頭部HPの残量を割合で返す。
    virtual float GetHeadHpFraction() const = 0;
    // 胴体HPの残量を割合で返す。
    virtual float GetBodyHpFraction() const = 0;
    // 頭上HPゲージを表示すべき状態かを返す。
    virtual bool ShouldShowHpGauge() const { return !IsDead(); }
    // 頭上HPゲージの基準となるワールド位置を返す。
    virtual Vector3 GetHpGaugeAnchorPosition() const { return GetPosition(); }
    // 歯車HPリングの回転角（ラジアン）を返す。
    virtual float GetHpGearSpinRadians() const { return 0.0f; }
    // 登場演出などのゲージ充填割合を返す。
    virtual float GetHpGaugeFillProgress() const { return 1.0f; }
    // 頭部へのダメージが現在有効かを返す。
    virtual bool IsHeadHpVulnerable() const { return GetBodyHpFraction() <= 0.0f; }
    // HUD表示用のボス名を返す。
    virtual const char* GetBossDisplayName() const { return "BOSS"; }
    // ボス名登場演出で表示する二つ名を返す。
    virtual const char* GetBossTitlePrefix() const { return ""; }
    // ボス名登場演出で表示するサブ表記（カタカナ等）を返す。
    virtual const char* GetBossSubtitleName() const { return ""; }
    // ボス名登場演出の再生を開始してよい状態かを返す。
    virtual bool ShouldTriggerNamePresentation() const { return !IsDead(); }
    // 弾が障害物に遮られるかを確認する必要があるかを返す。
    virtual bool RequiresBulletOcclusionCheck() const { return false; }
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    // デバッグ表示を作成する。
    virtual std::unique_ptr<BaseEnemyDebugView> CreateDebugView() { return nullptr; }
#endif
    // 通常弾を取得する。
    static std::unique_ptr<NormalEnemyBullet> AcquireNormalBullet(Model* model)
    {
        return EnemyBulletService::AcquireNormalBullet(model);
    }
    // 死亡を設定する。
    void SetDead(bool isDead)
    {
        if (isDead_ == isDead) { return; }
        isDead_ = isDead;
        if (isDead_) { OnDeath(); }
    }
    // ダメージへのパーツを適用する。
    virtual void ApplyDamageToPart(int32_t, float damage)
    {
        if (isDead_ || !std::isfinite(damage) || damage <= 0.0f) { return; }
        SetHealth((std::max)(0.0f, hp_ - damage));
        if (hp_ <= 0.0f) { SetDead(true); }
    }
    // 当たり判定に使うパーツを出力先に追加する。
    void GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const override
    {
        EnemyCollisionPart part {};
        part.position = GetPosition();
        parts.push_back(part);
    }
    // 当たり判定パーツ被弾可能の状態かを返す。
    bool IsCollisionPartDamageable(int32_t) const override { return true; }
    // この実装では命中時の処理当たり判定パーツガード中を行わない。
    virtual void OnCollisionPartGuarded(int32_t, const Vector3&) {}
    // 弾の移動経路上で最初に当たった位置を調べる。
    SweepHit SweepBullet(const Sphere& bullet, const Vector3& movement, int32_t& partIndex) const override
    {
        if (IsDead()) { return {}; }
        std::vector<EnemyCollisionPart> parts;
        GetCollisionParts(parts);
        SweepHit nearest {};
        for (const auto& part : parts) {
            SweepHit hit = part.SweepSphere(bullet, movement);
            if (hit.isHit && (!nearest.isHit || hit.time < nearest.time)) {
                partIndex = part.partIndex;
                hit.position = part.position;
                nearest = hit;
            }
        }
        return nearest;
    }
    // 弾が当たったときの処理を行う。
    void OnBulletHit(int32_t partIndex, float damage, const Vector3& position) override
    {
        if (IsCollisionPartDamageable(partIndex)) { ApplyDamageToPart(partIndex, damage); }
        else { OnCollisionPartGuarded(partIndex, position); }
    }
    // レイキャストの対象を登録する。
    void RegisterRaycastTargets(CollisionObjectId& nextObjectId) const override
    {
        if (IsDead()) { return; }
        std::vector<EnemyCollisionPart> parts;
        GetCollisionParts(parts);
        for (const auto& part : parts) {
            if (part.isBox) {
                CollisionManager::GetInstance()->RegisterRaycastObbTarget(nextObjectId++, part.box);
            } else {
                CollisionManager::GetInstance()->RegisterRaycastSphereTarget(nextObjectId++, Sphere { part.position, part.radius });
            }
        }
    }
protected:
    // この実装では命中時の処理撃破を行わない。
    virtual void OnDeath() {}
    // 体力を初期化する。
    void InitializeHealth(float hp)
    {
        if (!std::isfinite(hp) || hp <= 0.0f) { return; }
        hp_ = hp;
        isDead_ = false;
    }
    // 体力を設定する。
    void SetHealth(float hp) { if (std::isfinite(hp) && hp >= 0.0f) { hp_ = hp; } }
    // 体力を返す。
    float GetHealth() const { return hp_; }
    // 敵弾を追加する。
    void AddEnemyBullet(std::unique_ptr<EnemyBullet> bullet, bool shouldPlayShotSound = true)
    {
        EnemyBulletManager* bulletManager = EnemyBulletService::GetManager();
        if (bulletManager != nullptr) {
            if (shouldPlayShotSound) { SoundManager::GetInstance()->Play("EnemyShot"); }
            bulletManager->Add(std::move(bullet));
        }
    }
    EulerTransform transform_ {};
private:
    bool isDead_ = false;
    float hp_ = 1.0f;
};
