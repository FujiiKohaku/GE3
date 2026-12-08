#pragma once

#include "../State/FearWormBattleAction.h"
#include "FearWormBeam.h"
#include "Engine/Math/MathStruct.h"
#include <cstdint>

class FearWormBeamState final : public FearWormBattleAction {
public:
    enum class Phase { Centering, Intimidating, Wait, Charge, Fire, FadeOut };
    static constexpr float kIntimidationDurationSeconds = 2.0f;
    // フィアワームビームの状態を初期化する。
    void Initialize();
    // フィアワームビームの状態を初期状態に戻す。
    void Reset();
    // フィアワームビームの状態を停止する。
    void Stop();
    // 照準の状態かを返す。
    bool IsAiming() const { return phase_ == Phase::Charge || phase_ == Phase::Fire || phase_ == Phase::FadeOut; }
    // Intimidatingの状態かを返す。
    bool IsIntimidating() const { return phase_ == Phase::Intimidating; }
    // 開始威嚇現在フレームが発生したかを返す。
    bool DidStartIntimidationThisFrame() const { return didStartIntimidationThisFrame_; }
    // 完了威嚇があるかを返す。
    bool HasCompletedIntimidation() const { return hasCompletedIntimidation_; }
    // 照準頭部が必要かを返す。
    bool ShouldAimHead(const FearWormEnemy& boss) const override;
    // 命中プレイヤーの状態かを返す。
    bool IsHittingPlayer() const { return beam_.IsHittingPlayer(); }
    // フィアワームビームの状態を描画する。
    void Draw();
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer);
    // フィアワームビームの状態に入るときの処理を行う。
    void Enter(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームビームの状態を更新する。
    void Update(FearWormBattleState& battle, FearWormEnemy& boss) override;
    // フィアワームビームの状態を抜けるときの処理を行う。
    void Exit(FearWormBattleState& battle, FearWormEnemy& boss) override;

private:
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();
    // ビームの状態テストを実行する。
    friend bool RunBeamStateTests();
    // フィアワーム戦闘行動テストを実行する。
    friend bool RunFearWormBattleActionTests();
    static constexpr float kCenteringDurationSeconds = 1.0f;
    // 威嚇中心を計算する。
    Vector3 CalculateIntimidationCenter(const FearWormBattleState& battle, const FearWormEnemy& boss) const;
    // 移動を更新する。
    void UpdateMovement(FearWormBattleState& battle, FearWormEnemy& boss);
    // 段階を更新する。
    void UpdatePhase(FearWormBattleState& battle, FearWormEnemy& boss, float deltaTime);
    // 待機を更新する。
    void UpdateWait(FearWormBattleState& battle, FearWormEnemy& boss, float deltaTime);
    // チャージを更新する。
    void UpdateCharge(FearWormBattleState& battle, FearWormEnemy& boss, float deltaTime);
    // 射撃を更新する。
    void UpdateFire(FearWormBattleState& battle, FearWormEnemy& boss, float deltaTime);
    // フェード外を更新する。
    void UpdateFadeOut(FearWormBattleState& battle, FearWormEnemy& boss, float deltaTime);
    // 段階を切り替える。
    void ChangePhase(FearWormBattleState& battle, FearWormEnemy& boss, Phase phase);
    FearWormBeam beam_;
    int32_t pendingShotEffectCount_ = 0;
    Phase phase_ = Phase::Wait;
    float elapsedSeconds_ = 0.0f;
    float effectTimerSeconds_ = 0.0f;
    Vector3 centeringOffset_ {};
    bool didStartIntimidationThisFrame_ = false;
    bool hasCompletedIntimidation_ = false;
};
