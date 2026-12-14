#include "FearWormCoilBarrageState.h"
#include "../FearWormBattleState.h"
#include "../../FearWormEnemy.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Debug/Profiler/FpsMonitor.h"
#include <cmath>
#include <algorithm>
#include <chrono>
#include <format>

// 隊形の位置を計算する。
Vector3 FearWormCoilBarrageState::CalculateFormationPosition(const FearWormFormationContext& context,
    const Vector3& followPosition, float) const
{
    return CalculateFormationPosition(context.headPosition, context.orbitAngleRadians,
        context.segmentOrder, context.segmentSpacing, followPosition);
}

// フィアワームとぐろ弾幕の状態を初期状態に戻す。
void FearWormCoilBarrageState::Reset()
{
    isFinished_ = false;
    elapsedSeconds_ = 0.0f;
    nextFireSeconds_ = 0.0f;
}

// フィアワームとぐろ弾幕の状態に入るときの処理を行う。
void FearWormCoilBarrageState::Enter(FearWormBattleState& battle, FearWormEnemy&)
{
    Reset();
    battle.movementPattern_ = FearWormBattleState::MovementPattern::Coil;
    Logger::Log("[CoilPerformance] begin");
}

// フィアワームとぐろ弾幕の状態を更新する。
void FearWormCoilBarrageState::Update(FearWormBattleState& battle, FearWormEnemy& boss)
{
    elapsedSeconds_ += TimeManager::GetInstance()->GetDeltaTime();
    const FearWormMovementContext context = battle.CreateMovementContext(boss);
    battle.UpdateBattleMovement(boss, CalculateTarget(context, elapsedSeconds_));
    FireBarrage(battle, boss);
    isFinished_ = elapsedSeconds_ >= kCoilFormationDurationSeconds
        + kCoilAttackDurationSeconds + kCoilReleaseDurationSeconds;
}

// フィアワームとぐろ弾幕の状態を抜けるときの処理を行う。
void FearWormCoilBarrageState::Exit(FearWormBattleState&, FearWormEnemy&)
{
    Logger::Log("[CoilPerformance] end");
    elapsedSeconds_ = 0.0f;
    nextFireSeconds_ = 0.0f;
}

// 弾幕を発射する。
void FearWormCoilBarrageState::FireBarrage(FearWormBattleState& battle, FearWormEnemy& boss)
{
    if (TimeManager::GetInstance()->GetDeltaTime() <= 0.0f) {
        return;
    }
    if (!battle.CanFire(boss) || !IsFiring(elapsedSeconds_)) {
        nextFireSeconds_ = 0.0f;
        return;
    }

    // 攻撃開始からの経過時間で、次の発射時刻を判定する。
    const float attackElapsedSeconds = elapsedSeconds_ - kCoilFormationDurationSeconds;
    if (attackElapsedSeconds < nextFireSeconds_) {
        return;
    }

    // 処理落ちからの復帰時も、同じフレームに大量の弾を生成しない。
    const float elapsedIntervals = std::floor((attackElapsedSeconds - nextFireSeconds_) / kCoilBarrageFireIntervalSeconds);
    nextFireSeconds_ += (elapsedIntervals + 1.0f) * kCoilBarrageFireIntervalSeconds;

    // 360度を弾数で均等に分割
    float angleStep = (2.0f * battle.kPi) / static_cast<float>(kCoilBarrageBulletCount);
    // 全弾の速さを維持し、広がる速さと後方へ進む速さの比率を決める。
    const float backwardSpeedRatio = 1.0f / std::sqrt(1.0f + kCoilBarrageSpreadRatio * kCoilBarrageSpreadRatio);
    const float radialSpeedRatio = kCoilBarrageSpreadRatio * backwardSpeedRatio;

    // 発射単位で集計し、普段のフレームへのログ出力を避ける。
    using Clock = std::chrono::steady_clock;
    const auto volleyStart = Clock::now();
    Clock::duration bulletTime {};
    Clock::duration effectTime {};
    size_t aliveSegments = 0;
    // 生存している各部位から発射
    for (size_t segmentIndex = 0; segmentIndex < boss.GetAttackSegmentCount(); segmentIndex++) {

        if (!boss.IsAttackSegmentAlive(segmentIndex)) {
            continue;
        }
        ++aliveSegments;

        const Vector3 position = boss.GetAttackSegmentPosition(segmentIndex);
        const float angleOffset = static_cast<float>(segmentIndex) * kCoilBarrageSegmentAngleRadians
            + elapsedSeconds_ * kCoilBarrageAngularSpeedRadiansPerSecond;

        for (int32_t bulletIndex = 0; bulletIndex < kCoilBarrageBulletCount; bulletIndex++) {

            float angle = angleStep * static_cast<float>(bulletIndex) + angleOffset;

            // プレイヤー座標を使わず、XY平面で360度へ広げながら-Z方向へ進める。
            Vector3 direction = {
                std::cos(angle) * radialSpeedRatio,
                std::sin(angle) * radialSpeedRatio,
                -backwardSpeedRatio
            };

            const auto bulletStart = Clock::now();
            {
                FpsScope scope("Coil.BulletCreate");
                battle.FireDirectionalBullet(boss, position, direction, false);
            }
            bulletTime += Clock::now() - bulletStart;
        }
        const auto effectStart = Clock::now();
        {
            FpsScope scope("Coil.ShotEffect");
            EffectManager::GetInstance()->PlayEffect("WormShotFlash", position);
        }
        effectTime += Clock::now() - effectStart;
    }
    const auto ms = [](Clock::duration duration) { return std::chrono::duration<double, std::milli>(duration).count(); };
    Logger::Log(std::format("[CoilPerformance] volley elapsed={:.3f}s segments={} bullets={} total={:.3f}ms bulletCreate={:.3f}ms shotEffect={:.3f}ms",
        elapsedSeconds_, aliveSegments, aliveSegments * kCoilBarrageBulletCount,
        ms(Clock::now() - volleyStart), ms(bulletTime), ms(effectTime)));
}

// 対象を計算する。
Vector3 FearWormCoilBarrageState::CalculateTarget(const FearWormMovementContext& context, float elapsedSeconds)
{
    // 解除中は次の移動先へ頭を向け、胴体も通常の追従へ戻す。
    if (elapsedSeconds >= kCoilFormationDurationSeconds + kCoilAttackDurationSeconds) {
        return FearWormMovement::CalculateDriftTarget(context);
    }
    Vector3 result = context.playerPosition;
    float coilAngle = context.orbitAngle * kCoilAngleRate;
    result.x += std::cos(coilAngle) * kCoilBaseRadius;
    result.y += kCoilHeight;
    result.z += context.forwardOffset + std::sin(coilAngle) * kCoilBaseRadius;
    return result;
}

// 隊形ブレンドを計算する。
float FearWormCoilBarrageState::CalculateFormationBlend(float elapsedSeconds)
{
    float blend = std::clamp(elapsedSeconds / kCoilFormationDurationSeconds, 0.0f, 1.0f);
    const float releaseStartSeconds = kCoilFormationDurationSeconds + kCoilAttackDurationSeconds;
    if (elapsedSeconds >= releaseStartSeconds) {
        blend = 1.0f - std::clamp(
            (elapsedSeconds - releaseStartSeconds) / kCoilReleaseDurationSeconds, 0.0f, 1.0f);
    }
    return blend * blend * (3.0f - 2.0f * blend);
}

// 発射の状態かを返す。
bool FearWormCoilBarrageState::IsFiring(float elapsedSeconds)
{
    return elapsedSeconds >= kCoilFormationDurationSeconds
        && elapsedSeconds < kCoilFormationDurationSeconds + kCoilAttackDurationSeconds;
}

// 区間の位置を計算する。
Vector3 FearWormCoilBarrageState::CalculateSegmentPosition(const Vector3& headPosition, float orbitAngle,
    int32_t segmentOrder, float segmentSpacing)
{
    const float headAngle = orbitAngle * kCoilAngleRate;
    const float segmentAngle = headAngle - static_cast<float>(segmentOrder) * kCoilSegmentAngleRadians;
    Vector3 position = headPosition;
    position.x += (std::cos(segmentAngle) - std::cos(headAngle)) * kCoilBaseRadius;
    position.y -= static_cast<float>(segmentOrder) * segmentSpacing * kCoilSegmentHeightRate;
    position.z += (std::sin(segmentAngle) - std::sin(headAngle)) * kCoilBaseRadius;
    return position;
}

// 隊形の位置を計算する。
Vector3 FearWormCoilBarrageState::CalculateFormationPosition(const Vector3& headPosition, float orbitAngle,
    int32_t segmentOrder, float segmentSpacing, const Vector3& followPosition, float elapsedSeconds)
{
    const Vector3 coilPosition = CalculateSegmentPosition(headPosition, orbitAngle, segmentOrder, segmentSpacing);
    return Lerp(followPosition, coilPosition, CalculateFormationBlend(elapsedSeconds));
}

// 隊形の位置を計算する。
Vector3 FearWormCoilBarrageState::CalculateFormationPosition(const Vector3& headPosition, float orbitAngle,
    int32_t segmentOrder, float segmentSpacing, const Vector3& followPosition) const
{
    return CalculateFormationPosition(headPosition, orbitAngle, segmentOrder, segmentSpacing, followPosition, elapsedSeconds_);
}
