#pragma once

#include <numbers>
#include "../State/FearWormState.h"
#include "Movement/FearWormMovement.h"
#include "OrbitShot/FearWormOrbitShotState.h"
#include "WeaveSpread/FearWormWeaveSpreadState.h"
#include "DriftBurst/FearWormDriftBurstState.h"
#include "CoilBarrage/FearWormCoilBarrageState.h"
#include "HeadCharge/FearWormHeadChargeState.h"
#include "LineMissile/FearWormLineMissileState.h"
#include "SpiralBarrage/FearWormSpiralBarrageState.h"
#include "Beam/FearWormBeamState.h"
#include "Engine/Math/MathStruct.h"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

class Model;
class Object3d;
class DxrRenderer;

// 移動と攻撃をまとめた行動の選択、共通の座標計算と描画資源を管理する。
class FearWormBattleState final : public FearWormState {
public:
    // フィアワーム戦闘の状態のインスタンスを作る。
    FearWormBattleState();
    // フィアワーム戦闘の状態のインスタンスを破棄する。
    ~FearWormBattleState() override;
    // フィアワーム戦闘の状態を初期化する。
    void Initialize(Model* bulletModel);
    // フィアワーム戦闘の状態を初期状態に戻す。
    void Reset(FearWormEnemy& boss);
    // 開始周回の角度ラジアンを設定する。
    void SetStartOrbitAngleRadians(float orbitAngleRadians);
    // 撃破演出に入る前に進行中の攻撃とビームを止める。
    void StopAttacksForDeath(FearWormEnemy& boss);
    // 怒り状態が続いているかを返す。
    bool IsMadModeActive() const { return currentAction_ != nullptr && actionType_ == ActionType::SpiralBarrage; }
    // ビームがプレイヤーに当たっているかを返す。
    bool IsBeamHittingPlayer() const { return beamActionState_.IsHittingPlayer(); }
    // フィアワーム戦闘の状態に入るときの処理を行う。
    void Enter(FearWormEnemy& boss) override;
    // フィアワーム戦闘の状態を更新する。
    void Update(FearWormEnemy& boss) override;
    // フィアワーム戦闘の状態を抜けるときの処理を行う。
    void Exit(FearWormEnemy& boss) override;

private:
    friend class FearWormEnemy;
    friend class FearWormOrbitShotState;
    friend class FearWormWeaveSpreadState;
    friend class FearWormDriftBurstState;
    friend class FearWormCoilBarrageState;
    friend class FearWormHeadChargeState;
    friend class FearWormLineMissileState;
    friend class FearWormSpiralBarrageState;
    friend class FearWormBeamState;
    // フィアワーム戦闘行動テストを実行する。
    friend bool RunFearWormBattleActionTests();
    // ビームの状態テストを実行する。
    friend bool RunBeamStateTests();
    // フィアワーム移動テストを実行する。
    friend bool RunFearWormMovementTests();
    // フィアワーム登場テストを実行する。
    friend bool RunFearWormEntryTests();
    // フィアワームの状態テストを実行する。
    friend bool RunFearWormStateTests();

    // 戦闘専用の設定値。
    static constexpr Vector3 kDefaultHeadAimDirection = { 0.0f, 0.0f, -1.0f };
    static constexpr float kMissileAttackInterval = 18.0f;  // ミサイル攻撃の間隔（秒）
    static constexpr float kHeadMuzzleOffset = 4.2f;
    static constexpr float kPi = std::numbers::pi_v<float>;

    enum class FearWormMovementType { Orbit, Coil, Weave, Drift, Line, Spiral };

    using FearWormMovementContext = ::FearWormMovementContext;

    using MovementPattern = FearWormMovementType;
    enum class ActionType { OrbitShot, WeaveSpread, DriftBurst, CoilBarrage, HeadCharge, LineMissile, SpiralBarrage, Beam };

    // 攻撃側で計算した目標へ、共通の追従処理を適用する。
    void UpdateBattleMovement(FearWormEnemy& boss, const Vector3& target);
    // 頭部の位置を設定する。
    void SetHeadPosition(FearWormEnemy& boss, const Vector3& position);
    // 座標計算の実装は各攻撃と共通軌道へ委譲する。
    static Vector3 CalculateFearWormTarget(FearWormMovementType type, const FearWormMovementContext& context,
        float actionElapsedSeconds = 0.0f, float spiralAngleRadians = 0.0f);
    // プレイヤー位置をカメラの視線で補正し、攻撃の座標計算に渡す。
    FearWormMovementContext CreateMovementContext(const FearWormEnemy& boss) const;
    // 指定した部位の位置から、通常射撃用の弾を生成する。
    void FireBullet(FearWormEnemy& boss, const Vector3& position);
    // 頭の向きと大きさを考慮して、弾を出す位置を求める。
    Vector3 HeadMuzzlePosition(const FearWormEnemy& boss) const;
    // 頭が照準方向を向くように描画用の回転角を計算する。
    Vector3 HeadLookRotation() const;
    // 指定された位置と方向を使って弾を生成する。
    void FireDirectionalBullet(FearWormEnemy& boss, const Vector3& position, const Vector3& direction,
        bool shouldPlayMuzzleEffect = true);
    // ビーム本体と溜め演出を描画するリソースを準備する。
    void InitializeBeam(FearWormEnemy& boss);
    // 現在のビーム状態に必要な溜め演出や光線を描画する。
    void DrawBeam(FearWormEnemy& boss);
    // 共通の胴体追従へ、攻撃用の隊形を合成する。
    float GetFormationBlend() const;
    // 隊形の位置を計算する。
    Vector3 CalculateFormationPosition(const FearWormEnemy& boss, int32_t segmentOrder,
        const Vector3& followPosition, float formationBlend) const;
    // 共通の見た目を基準に、攻撃による色・拡縮・照準を反映する。
    Vector4 HeadAttackColor(const Vector4& baseColor) const;
    // 頭部チャージパルスを適用する。
    float ApplyHeadChargePulse(float basePulse) const;
    // 照準頭部が必要かを返す。
    bool ShouldAimHead(const FearWormEnemy& boss) const;
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(FearWormEnemy& boss, DxrRenderer& renderer);

    // 行動を切り替える。
    void ChangeAction(ActionType type, FearWormEnemy& boss);
    // 行動を完了する。
    void FinishAction(FearWormEnemy& boss);
    // 弾モデルを返す。
    Model* GetBulletModel() const { return bulletModel_; }
    // 射撃が可能かを返す。
    bool CanFire(const FearWormEnemy& boss) const;
    // 発射区間を選択する。
    int32_t SelectFiringSegment(FearWormEnemy& boss);

    // 行動は各ボスが所有し、切り替え時の動的確保は行わない。
    FearWormOrbitShotState orbitShotState_;
    FearWormWeaveSpreadState weaveSpreadState_;
    FearWormDriftBurstState driftBurstState_;
    FearWormCoilBarrageState coilBarrageState_;
    FearWormHeadChargeState headChargeState_;
    FearWormLineMissileState lineMissileState_;
    FearWormSpiralBarrageState spiralBarrageState_;
    FearWormBeamState beamActionState_;
    FearWormBattleAction* currentAction_ = nullptr;
    ActionType actionType_ = ActionType::OrbitShot;

    // 各ボスの戦闘状態と攻撃リソース。
    Model* bulletModel_ = nullptr;
    float bulletSpeed_ = 0.95f;

    // 戦闘移動の周回角と、通常行動の継続時間設定。
    float orbitAngle_ = 0.0f;
    float movementPatternDuration_ = 3.40f;
    static constexpr float kMovementTransitionSeconds = 0.22f;
    static constexpr float kActionRecoverySeconds = 1.6f; // 攻撃と攻撃の間のインターバル（秒）
    Vector3 headVelocity_ {};
    Vector3 transitionStartVelocity_ {};
    float movementTransitionRemainingSeconds_ = 0.0f;
    float actionRecoveryRemainingSeconds_ = 0.0f;
    ActionType pendingNextAction_ = ActionType::OrbitShot;
    bool hasPendingNextAction_ = false;
    float previousMovementOriginZ_ = 0.0f;
    bool hasPreviousMovementOrigin_ = false;

    // 共通の射撃設定と描画用の照準・移動情報。
    static constexpr float kFireIntervalSeconds = 22.0f / 60.0f;
    int32_t fireSegmentIndex_ = 0;
    Vector3 headAimDirection_ = { 0.0f, 0.0f, 0.0f };
    MovementPattern movementPattern_ = MovementPattern::Orbit;

    // 通常行動の終了時にミサイルへ移るための待機時間。
    float missileAttackTimer_ = 0.0f;

    // 激昂を一度だけ実行するための記録。
    bool hasTriggeredMadMode_ = false;

};
