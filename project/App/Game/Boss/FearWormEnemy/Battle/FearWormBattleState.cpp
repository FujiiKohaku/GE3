// 戦闘行動の切り替えと、共通の座標・弾生成・描画処理。
#include "FearWormBattleState.h"
#include "App/Game/Config/BossConfigLoader.h"
#include "App/Game/Enemy/EnemyShootingRange.h"
#include "State/FearWormTiming.h"
#include "../FearWormEnemy.h"
#include "Engine/3D/Object3d.h"
#include "Engine/Time/TimeManager.h"
#include "App/Game/Player/Player.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Math/Easing.h"
#include "Engine/Math/MathStruct.h"
#include <algorithm>
#include <cmath>
#include "Engine/Camera/Camera.h"
#include "App/Game/Enemy/Bullet/Types/NormalEnemyBullet.h"
#include <utility>

namespace {
constexpr float kMadModeHealthRateThreshold = 0.30f;
}

// フィアワーム戦闘の状態を更新する。
void FearWormBattleState::Update(FearWormEnemy& boss)
{
    if (boss.player_ == nullptr || boss.segments_.empty()) {
        return;
    }
    if (currentAction_ == nullptr && !hasPendingNextAction_) {
        ChangeAction(ActionType::OrbitShot, boss);
    }
    if (!boss.HasAliveBodyParts()) {
        ChangeAction(ActionType::Beam, boss);
    } else if (boss.HealthRate() <= kMadModeHealthRateThreshold && !hasTriggeredMadMode_) {
        ChangeAction(ActionType::SpiralBarrage, boss);
    }

    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    const float movementSpeedRate = boss.MovementSpeedRate();
    orbitAngle_ += deltaTimeSeconds * BossConfigLoader::Get().fearWorm.movement.orbitAngularSpeed * movementSpeedRate;
    if (actionType_ != ActionType::LineMissile && actionType_ != ActionType::SpiralBarrage
        && actionType_ != ActionType::Beam) {
        missileAttackTimer_ += deltaTimeSeconds;
    }

    const float currentMovementOriginZ = boss.GetBattleMovementOrigin().z;
    if (hasPreviousMovementOrigin_) {
        const float originDeltaZ = currentMovementOriginZ - previousMovementOriginZ_;
        if (deltaTimeSeconds > 0.0f && std::isfinite(originDeltaZ)) {
            boss.segments_[0].position.z += originDeltaZ;
            boss.transform_.translate.z = boss.segments_[0].position.z;
        }
    }
    previousMovementOriginZ_ = currentMovementOriginZ;
    hasPreviousMovementOrigin_ = true;

    const Vector3 previousHeadPosition = boss.segments_[0].position;
    if (actionRecoveryRemainingSeconds_ > 0.0f) {
        // 攻撃と攻撃の間は攻撃せず、緩やかに漂いながらプレイヤーに反撃の隙を作る。
        actionRecoveryRemainingSeconds_ = (std::max)(0.0f, actionRecoveryRemainingSeconds_ - deltaTimeSeconds);
        const FearWormMovementContext context = CreateMovementContext(boss);
        UpdateBattleMovement(boss, FearWormMovement::CalculateDriftTarget(context));
        if (deltaTimeSeconds > 0.0f) {
            headVelocity_ = (boss.segments_[0].position - previousHeadPosition) * (1.0f / deltaTimeSeconds);
        }
        if (actionRecoveryRemainingSeconds_ <= 0.0f && hasPendingNextAction_) {
            const ActionType nextAction = pendingNextAction_;
            hasPendingNextAction_ = false;
            ChangeAction(nextAction, boss);
        }
        return;
    }

    if (hasPendingNextAction_) {
        const ActionType nextAction = pendingNextAction_;
        hasPendingNextAction_ = false;
        ChangeAction(nextAction, boss);
    }
    if (currentAction_ == nullptr) {
        return;
    }

    currentAction_->Update(*this, boss);
    if (deltaTimeSeconds > 0.0f) {
        headVelocity_ = (boss.segments_[0].position - previousHeadPosition) * (1.0f / deltaTimeSeconds);
    }
    if (currentAction_->IsFinished()) {
        FinishAction(boss);
    }
    if (currentAction_ != nullptr) {
        currentAction_->UpdateFormation(deltaTimeSeconds);
    }
}

// 攻撃側で計算した目標位置へ、速度倍率と経過秒を反映して頭を動かす。
void FearWormBattleState::UpdateBattleMovement(FearWormEnemy& boss, const Vector3& target)
{
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    const Vector3 position = boss.segments_[0].position;
    const float movementBlend = FearWormTiming::CalculateFollowBlend(boss.moveSpeed_ * boss.GetAttackMovementSpeedRate(),
        deltaTimeSeconds);
    Vector3 nextPosition = Lerp(position, target, movementBlend);
    if (movementTransitionRemainingSeconds_ > 0.0f && deltaTimeSeconds > 0.0f) {
        movementTransitionRemainingSeconds_ =
            (std::max)(0.0f, movementTransitionRemainingSeconds_ - deltaTimeSeconds);
        const float transitionSeconds = BossConfigLoader::Get().fearWorm.core.movementTransitionSeconds;
        const float progress = 1.0f - movementTransitionRemainingSeconds_ / transitionSeconds;
        const float blend = Easing::SmoothStep(progress);
        nextPosition = Lerp(position + transitionStartVelocity_ * deltaTimeSeconds, nextPosition, blend);
    }
    SetHeadPosition(boss, nextPosition);
}

// 頭部の位置を設定する。
void FearWormBattleState::SetHeadPosition(FearWormEnemy& boss, const Vector3& position)
{
    boss.segments_[0].position = position;
    boss.transform_.translate = position;
}

// 移動の種類に対応する軌道計算を選ぶ。
Vector3 FearWormBattleState::CalculateFearWormTarget(FearWormMovementType type, const FearWormMovementContext& context,
    float actionElapsedSeconds, float spiralAngleRadians)
{
    switch (type) {
    case FearWormMovementType::Coil: return FearWormCoilBarrageState::CalculateTarget(context, actionElapsedSeconds);
    case FearWormMovementType::Weave: return FearWormWeaveSpreadState::CalculateTarget(context);
    case FearWormMovementType::Drift: return FearWormMovement::CalculateDriftTarget(context);
    case FearWormMovementType::Line: return FearWormLineMissileState::CalculateTarget(context);
    case FearWormMovementType::Spiral: return FearWormSpiralBarrageState::CalculateTarget(context, actionElapsedSeconds, spiralAngleRadians);
    default: return FearWormMovement::CalculateOrbitTarget(context);
    }
}

// 攻撃の移動基準には、操作や視線に影響されないレール位置を使う。
FearWormMovementContext FearWormBattleState::CreateMovementContext(const FearWormEnemy& boss) const
{
    Vector3 basePosition{};
    if (boss.HasAttackTarget()) {
        basePosition = boss.GetBattleMovementOrigin();
    }
    return { basePosition, orbitAngle_, boss.parallelForwardOffset_ };
}

// 指定した部位の位置から、通常射撃用の弾を生成する。
void FearWormBattleState::FireBullet(FearWormEnemy& boss, const Vector3& position)
{
    // プレイヤーへの発射方向を求め、共通の弾生成処理へ渡す。
    Vector3 direction = NormalizeSafe(boss.player_->GetTranslate() - position);
    FireDirectionalBullet(boss, position, direction);
}

// 頭部から弾やエフェクトを出す位置を返す。
Vector3 FearWormBattleState::HeadMuzzlePosition(const FearWormEnemy& boss) const
{
    // 頭部中心から照準方向へ発射口分だけ前進させる。
    Vector3 position = boss.GetPosition();

    Vector3 direction = NormalizeSafe(headAimDirection_);

    const float headMuzzleOffset = BossConfigLoader::Get().fearWorm.core.headMuzzleOffset;
    position.x += direction.x * headMuzzleOffset;
    position.y += direction.y * headMuzzleOffset;
    position.z += direction.z * headMuzzleOffset;

    return position;
}

// 頭部を照準方向へ向けるための回転を求める。
Vector3 FearWormBattleState::HeadLookRotation() const
{
    // 正規化した照準方向をピッチ角とヨー角へ変換する。
    Vector3 direction = NormalizeSafe(headAimDirection_);

    Vector3 rotate { };
    rotate.x = -std::asin(direction.y);
    rotate.y = std::atan2(direction.x, direction.z);
    rotate.z = 0.0f;

    return rotate;
}

// 指定された位置と方向を使って弾を生成する。
void FearWormBattleState::FireDirectionalBullet(FearWormEnemy& boss, const Vector3& position, const Vector3& direction,
    bool shouldPlayMuzzleEffect)
{
    auto bullet = boss.AcquireNormalBullet(bulletModel_);
    bullet->SetFogEnabled(false);

    Vector3 velocity { };
    velocity.x = direction.x * bulletSpeed_;
    velocity.y = direction.y * bulletSpeed_;
    velocity.z = direction.z * bulletSpeed_;

    bullet->SetTranslate(position);
    bullet->SetVelocity(velocity);

    boss.AddEnemyBullet(std::move(bullet));

    if (shouldPlayMuzzleEffect) {
        EffectManager::GetInstance()->PlayEffect("WormShotFlash", position);
    }
}

// ビーム本体と溜め演出を描画するリソースを準備する。
void FearWormBattleState::InitializeBeam(FearWormEnemy&)
{
    beamActionState_.Initialize();
}

// 現在のビーム状態に必要な溜め演出や光線を描画する。
void FearWormBattleState::DrawBeam(FearWormEnemy& boss)
{
    if (boss.GetBossState() == FearWormEnemy::BossState::Wait || boss.segments_.empty()
        || !boss.segments_[0].isAlive) {
        return;
    }
    beamActionState_.Draw();
}

// フィアワーム戦闘の状態のインスタンスを作る。
FearWormBattleState::FearWormBattleState() = default;
// フィアワーム戦闘の状態のインスタンスを破棄する。
FearWormBattleState::~FearWormBattleState() = default;

// フィアワーム戦闘の状態を初期化する。
void FearWormBattleState::Initialize(Model* bulletModel)
{
    bulletModel_ = bulletModel;
    hasTriggeredMadMode_ = false;
}

// フィアワーム戦闘の状態を初期状態に戻す。
void FearWormBattleState::Reset(FearWormEnemy& boss)
{
    Exit(boss);
    orbitShotState_.Reset();
    weaveSpreadState_.Reset();
    driftBurstState_.Reset();
    coilBarrageState_.Reset();
    headChargeState_.Reset();
    lineMissileState_.Reset(boss.segments_.size());
    spiralBarrageState_.Reset();
    beamActionState_.Reset();
    movementPattern_ = MovementPattern::Orbit;
    actionType_ = ActionType::OrbitShot;
    orbitAngle_ = 0.0f;
    fireSegmentIndex_ = 0;
    missileAttackTimer_ = 0.0f;
    hasTriggeredMadMode_ = false;
    headAimDirection_ = kDefaultHeadAimDirection;
    headVelocity_ = {};
    transitionStartVelocity_ = {};
    movementTransitionRemainingSeconds_ = 0.0f;
    actionRecoveryRemainingSeconds_ = 0.0f;
    pendingNextAction_ = ActionType::OrbitShot;
    hasPendingNextAction_ = false;
    previousMovementOriginZ_ = 0.0f;
    hasPreviousMovementOrigin_ = false;
}

// 開始周回の角度ラジアンを設定する。
void FearWormBattleState::SetStartOrbitAngleRadians(float orbitAngleRadians)
{
    orbitAngle_ = orbitAngleRadians;
}

// 撃破演出に入る前に進行中の攻撃とビームを止める。
void FearWormBattleState::StopAttacksForDeath(FearWormEnemy& boss)
{
    Exit(boss);
    beamActionState_.Stop();
}

// 共通の胴体追従へ、攻撃用の隊形を合成する。
float FearWormBattleState::GetFormationBlend() const
{
    if (currentAction_ == nullptr) {
        return 0.0f;
    }
    return currentAction_->GetFormationBlend();
}

// 隊形の位置を計算する。
Vector3 FearWormBattleState::CalculateFormationPosition(const FearWormEnemy& boss, int32_t segmentOrder,
    const Vector3& followPosition, float formationBlend) const
{
    if (currentAction_ == nullptr || boss.segments_.empty()) {
        return followPosition;
    }
    const FearWormFormationContext context {
        boss.segments_[0].position, orbitAngle_, segmentOrder, boss.segmentSpacing_, boss.moveTime_
    };
    return currentAction_->CalculateFormationPosition(context, followPosition, formationBlend);
}

// 照準頭部が必要かを返す。
bool FearWormBattleState::ShouldAimHead(const FearWormEnemy& boss) const
{
    if (currentAction_ == nullptr) {
        return false;
    }
    return currentAction_->ShouldAimHead(boss);
}

// レイトレーシングの描画対象に登録する。
void FearWormBattleState::SubmitRaytracing(FearWormEnemy& boss, DxrRenderer& renderer)
{
    if (!boss.segments_.empty() && boss.segments_[0].isAlive) {
        beamActionState_.SubmitRaytracing(renderer);
    }
}
// フィアワーム戦闘の状態に入るときの処理を行う。
void FearWormBattleState::Enter(FearWormEnemy& boss)
{
    const bool verifyCoil = std::wstring(GetCommandLineW()).find(L"--verify-coil-performance") != std::wstring::npos;
    ActionType startAction = ActionType::OrbitShot;
    if (verifyCoil) {
        startAction = ActionType::CoilBarrage;
    }
    ChangeAction(startAction, boss);
    if (boss.HasAttackTarget()) {
        previousMovementOriginZ_ = boss.GetBattleMovementOrigin().z;
        hasPreviousMovementOrigin_ = true;
    } else {
        previousMovementOriginZ_ = 0.0f;
        hasPreviousMovementOrigin_ = false;
    }
}

// フィアワーム戦闘の状態を抜けるときの処理を行う。
void FearWormBattleState::Exit(FearWormEnemy& boss)
{
    if (currentAction_ != nullptr) {
        // 激昂の終了・中断後は、次のミサイルまでの待機を最初から数える。
        if (actionType_ == ActionType::SpiralBarrage) {
            missileAttackTimer_ = 0.0f;
        }
        currentAction_->Exit(*this, boss);
        currentAction_ = nullptr;
    }
    movementPattern_ = MovementPattern::Orbit;
}

// 行動を切り替える。
void FearWormBattleState::ChangeAction(ActionType type, FearWormEnemy& boss)
{
    if (currentAction_ != nullptr && actionType_ == type) {
        return;
    }
    FearWormBattleAction* nextAction = nullptr;
    switch (type) {
    case ActionType::OrbitShot: nextAction = &orbitShotState_; break;
    case ActionType::WeaveSpread: nextAction = &weaveSpreadState_; break;
    case ActionType::DriftBurst: nextAction = &driftBurstState_; break;
    case ActionType::CoilBarrage: nextAction = &coilBarrageState_; break;
    case ActionType::HeadCharge: nextAction = &headChargeState_; break;
    case ActionType::LineMissile: nextAction = &lineMissileState_; break;
    case ActionType::SpiralBarrage: nextAction = &spiralBarrageState_; break;
    case ActionType::Beam: nextAction = &beamActionState_; break;
    default: return;
    }
    const auto& fwCore = BossConfigLoader::Get().fearWorm.core;
    // ビームへの移行は専用のセンタリング演出に任せる。
    movementTransitionRemainingSeconds_ =
        currentAction_ != nullptr && type != ActionType::Beam ? fwCore.movementTransitionSeconds : 0.0f;
    transitionStartVelocity_ = headVelocity_;
    actionRecoveryRemainingSeconds_ = 0.0f;
    hasPendingNextAction_ = false;
    Exit(boss);
    actionType_ = type;
    // 攻撃選択に使う記録は統括側だけで更新する。
    if (type == ActionType::LineMissile) {
        missileAttackTimer_ = 0.0f;
    }
    if (type == ActionType::SpiralBarrage) {
        hasTriggeredMadMode_ = true;
    }
    currentAction_ = nextAction;
    currentAction_->Enter(*this, boss);
}

// 行動を完了する。
void FearWormBattleState::FinishAction(FearWormEnemy& boss)
{
    const auto& fwCore = BossConfigLoader::Get().fearWorm.core;
    ActionType nextAction = ActionType::OrbitShot;
    if (missileAttackTimer_ >= fwCore.missileAttackIntervalSeconds
        && actionType_ != ActionType::LineMissile && actionType_ != ActionType::SpiralBarrage) {
        nextAction = ActionType::LineMissile;
    } else {
        switch (actionType_) {
        case ActionType::OrbitShot: nextAction = ActionType::WeaveSpread; break;
        case ActionType::WeaveSpread: nextAction = ActionType::DriftBurst; break;
        case ActionType::DriftBurst: nextAction = ActionType::CoilBarrage; break;
        case ActionType::CoilBarrage: nextAction = ActionType::HeadCharge; break;
        default: nextAction = ActionType::OrbitShot; break;
        }
    }
    // 次の攻撃へ移る前に一定の「間」を設ける。
    if (fwCore.actionRecoverySeconds <= 0.0f) {
        hasPendingNextAction_ = false;
        actionRecoveryRemainingSeconds_ = 0.0f;
        ChangeAction(nextAction, boss);
        return;
    }
    Exit(boss);
    pendingNextAction_ = nextAction;
    hasPendingNextAction_ = true;
    actionRecoveryRemainingSeconds_ = fwCore.actionRecoverySeconds;
}

// 射撃が可能かを返す。
bool FearWormBattleState::CanFire(const FearWormEnemy& boss) const
{
    if (boss.GetBossState() != FearWormEnemy::BossState::Battle
        || boss.player_ == nullptr || bulletModel_ == nullptr || boss.segments_.empty()) {
        return false;
    }
    const Vector3 toEnemy = boss.GetPosition() - boss.player_->GetTranslate();
    return IsEnemyAhead(toEnemy, boss.player_->GetFlightForward()) && Vector3Length(toEnemy) <= GetEnemyShootingRange();
}

// 発射区間を選択する。
int32_t FearWormBattleState::SelectFiringSegment(FearWormEnemy& boss)
{
    const int32_t segmentCount = static_cast<int32_t>(boss.segments_.size());
    for (int32_t count = 0; count < segmentCount; count++) {
        fireSegmentIndex_++;
        if (fireSegmentIndex_ >= segmentCount) {
            fireSegmentIndex_ = 0;
        }
        if (boss.segments_[fireSegmentIndex_].isAlive) {
            return fireSegmentIndex_;
        }
    }
    return -1;
}

// 頭部の攻撃演出に使う色を返す。
Vector4 FearWormBattleState::HeadAttackColor(const Vector4& baseColor) const
{
    if (currentAction_ == nullptr) {
        return baseColor;
    }
    return currentAction_->HeadAttackColor(baseColor);
}

// 頭部チャージパルスを適用する。
float FearWormBattleState::ApplyHeadChargePulse(float basePulse) const
{
    if (currentAction_ == nullptr) {
        return basePulse;
    }
    return currentAction_->ApplyHeadChargePulse(basePulse);
}
