#pragma once

#include "../State/FearWormState.h"
#include "JumpOut/FearWormJumpOutState.h"
#include "WaitForBody/FearWormWaitForBodyState.h"
#include "Engine/Math/MathStruct.h"
#include <cstddef>
#include <numbers>

// 登場全体の経過時間・内部状態と、各段階で共有する軌道計算を管理する。
class FearWormEntryState final : public FearWormState {
public:
    enum class EntryPhase { JumpOut, WaitForBody };

    // フィアワーム登場状態のインスタンスを作る。
    FearWormEntryState();
    // フィアワーム登場状態のインスタンスを破棄する。
    ~FearWormEntryState() override;
    // フィアワーム登場状態を初期化する。
    void Initialize();
    // フィアワーム登場状態を初期状態に戻す。
    void Reset();
    // フィアワーム登場状態に入るときの処理を行う。
    void Enter(FearWormEnemy& boss) override;
    // フィアワーム登場状態を更新する。
    void Update(FearWormEnemy& boss) override;
    // フィアワーム登場状態を抜けるときの処理を行う。
    void Exit(FearWormEnemy& boss) override;
    // フィアワーム登場状態を描画する。
    void Draw();

    // 突破水面があるかを返す。
    bool HasBreachedSurface() const { return hasPlayedSplash_; }
    // 水の高さを設定する。
    void SetWaterHeight(float waterHeight) { waterHeight_ = waterHeight; }
    // 水の高さを返す。
    float GetWaterHeight() const { return waterHeight_; }
    // 段階を返す。
    EntryPhase GetPhase() const { return phase_; }
    // 登場軌道の終点で使う周回角。次の状態への受け渡しはEnemy本体が行う。
    float GetExitOrbitAngleRadians() const { return kExitOrbitAngleRadians; }
    float GetHeadTurnProgress() const;
    float GetGearJoinProgress() const;
    float GetGearFillProgress() const;
    bool HasJoinedGear() const { return hasPlayedGearJoin_; }
    float GetGearJoinedSeconds() const;

    // 頭部が登場軌道の終点に到着する時刻を過ぎたか確認する。
    bool IsHeadFlightFinished() const
    {
        return elapsedSeconds_ >= kEntryShadowDurationSeconds + kEntryFlightDurationSeconds;
    }

    // 登場継続時間秒を計算する。
    static float CalculateEntryDurationSeconds(size_t segmentCount);
    // 登場の位置を計算する。
    static Vector3 CalculateEntryPosition(const Vector3& surfacePosition, const Vector3& battlePosition,
        float elapsedSeconds, size_t segmentIndex, float segmentSpacing);

private:
    friend class FearWormJumpOutState;
    friend class FearWormWaitForBodyState;
    // フィアワーム登場テストを実行する。
    friend bool RunFearWormEntryTests();
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();

    static constexpr float kEntryShadowDurationSeconds = 2.0f;
    static constexpr float kEntryFlightDurationSeconds = 2.4f;
    static constexpr float kEntrySegmentDelaySeconds = 0.075f;
    static constexpr float kHeadTurnSeconds = 2.1f;
    static constexpr float kEntryTurnRadius = 24.0f;
    static constexpr float kEntryTurnPathLength = 2.0f * std::numbers::pi_v<float> * kEntryTurnRadius;
    static constexpr float kGearJoinSeconds = 0.90f;
    static constexpr float kGearFillSeconds = 1.50f;
    static constexpr float kGearRevealSeconds = kHeadTurnSeconds + kGearJoinSeconds + kGearFillSeconds;
    static constexpr float kExitOrbitAngleRadians = std::numbers::pi_v<float> / 2.0f;
    // レール中央を基準にした、水面上の出現位置のオフセット。
    static constexpr float kEntrySurfaceOffsetX = 0.0f;
    static constexpr float kEntrySurfaceOffsetZ = 124.0f;
    static constexpr int kMaxPhaseUpdatesPerFrame = 2;

    // 段階を切り替える。
    void ChangePhase(EntryPhase phase, FearWormEnemy& boss);
    // 両段階で共通の登場時刻を使い、全身の位置とボスの代表位置を更新する。
    void UpdateSegmentPositions(FearWormEnemy& boss);
    static Vector3 CalculateTurnOffset(float pathProgress);
    // ボスが登場する水面上の位置を返す。
    Vector3 EntrySurfacePosition(const Vector3& playerPosition) const;

    FearWormJumpOutState jumpOutState_;
    FearWormWaitForBodyState waitForBodyState_;
    FearWormEntryPhase* currentPhase_ = nullptr;
    EntryPhase phase_ = EntryPhase::JumpOut;

    float elapsedSeconds_ = 0.0f;
    float durationSeconds_ = 0.0f;
    float waterHeight_ = -30.0f;
    bool hasPlayedSplash_ = false;
    bool hasPlayedGearJoin_ = false;
};
