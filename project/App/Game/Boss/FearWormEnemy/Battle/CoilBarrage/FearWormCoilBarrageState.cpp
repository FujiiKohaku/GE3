#include "FearWormCoilBarrageState.h"
#include "App/Game/Config/BossConfigLoader.h"
#include "../FearWormBattleState.h"
#include "../../FearWormEnemy.h"
#include "App/Game/Player/Player.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Math/Easing.h"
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
    const auto& coil = BossConfigLoader::Get().fearWorm.attacks.coilBarrage;
    isFinished_ = elapsedSeconds_ >= coil.formationDurationSeconds
        + coil.attackDurationSeconds + coil.releaseDurationSeconds;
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

    const auto& coil = BossConfigLoader::Get().fearWorm.attacks.coilBarrage;
    // 攻撃開始からの経過時間で、次の発射時刻を判定する。
    const float attackElapsedSeconds = elapsedSeconds_ - coil.formationDurationSeconds;
    if (attackElapsedSeconds < nextFireSeconds_) {
        return;
    }

    // 処理落ちからの復帰時も、同じフレームに大量の弾を生成しない。
    const float elapsedIntervals = std::floor((attackElapsedSeconds - nextFireSeconds_) / coil.fireIntervalSeconds);
    nextFireSeconds_ += (elapsedIntervals + 1.0f) * coil.fireIntervalSeconds;

    // 360度を弾数で均等に分割
    float angleStep = (2.0f * battle.kPi) / static_cast<float>(coil.bulletCount);
    // 全弾の速さを維持し、広がる速さと後方へ進む速さの比率を決める。
    const float backwardSpeedRatio = 1.0f / std::sqrt(1.0f + coil.spreadRatio * coil.spreadRatio);
    const float radialSpeedRatio = coil.spreadRatio * backwardSpeedRatio;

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
        const float angleOffset = static_cast<float>(segmentIndex) * coil.barrageSegmentAngleRadians
            + elapsedSeconds_ * coil.barrageAngularSpeedRadiansPerSecond;

        for (int32_t bulletIndex = 0; bulletIndex < coil.bulletCount; bulletIndex++) {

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
        elapsedSeconds_, aliveSegments, aliveSegments * coil.bulletCount,
        ms(Clock::now() - volleyStart), ms(bulletTime), ms(effectTime)));
}

// 対象を計算する。
Vector3 FearWormCoilBarrageState::CalculateTarget(const FearWormMovementContext& context, float elapsedSeconds)
{
    const auto& coil = BossConfigLoader::Get().fearWorm.attacks.coilBarrage;
    // 解除中は次の移動先へ頭を向け、胴体も通常の追従へ戻す。
    if (elapsedSeconds >= coil.formationDurationSeconds + coil.attackDurationSeconds) {
        return FearWormMovement::CalculateDriftTarget(context);
    }
    Vector3 result = context.playerPosition;
    float coilAngle = context.orbitAngle * coil.coilAngleRate;
    result.x += std::cos(coilAngle) * coil.baseRadius;
    result.y += coil.height;
    result.z += context.forwardOffset + std::sin(coilAngle) * coil.baseRadius;
    return result;
}

// 隊形ブレンドを計算する。
float FearWormCoilBarrageState::CalculateFormationBlend(float elapsedSeconds)
{
    const auto& coil = BossConfigLoader::Get().fearWorm.attacks.coilBarrage;
    float blend = std::clamp(elapsedSeconds / coil.formationDurationSeconds, 0.0f, 1.0f);
    const float releaseStartSeconds = coil.formationDurationSeconds + coil.attackDurationSeconds;
    if (elapsedSeconds >= releaseStartSeconds) {
        blend = 1.0f - std::clamp(
            (elapsedSeconds - releaseStartSeconds) / coil.releaseDurationSeconds, 0.0f, 1.0f);
    }
    return Easing::SmoothStep(blend);
}

// 発射の状態かを返す。
bool FearWormCoilBarrageState::IsFiring(float elapsedSeconds)
{
    const auto& coil = BossConfigLoader::Get().fearWorm.attacks.coilBarrage;
    return elapsedSeconds >= coil.formationDurationSeconds
        && elapsedSeconds < coil.formationDurationSeconds + coil.attackDurationSeconds;
}

// 区間の位置を計算する。
Vector3 FearWormCoilBarrageState::CalculateSegmentPosition(const Vector3& headPosition, float orbitAngle,
    int32_t segmentOrder, float segmentSpacing)
{
    const auto& coil = BossConfigLoader::Get().fearWorm.attacks.coilBarrage;
    const float headAngle = orbitAngle * coil.coilAngleRate;
    const float segmentAngle = headAngle - static_cast<float>(segmentOrder) * coil.coilSegmentAngleRadians;
    Vector3 position = headPosition;
    position.x += (std::cos(segmentAngle) - std::cos(headAngle)) * coil.baseRadius;
    position.y -= static_cast<float>(segmentOrder) * segmentSpacing * coil.coilSegmentHeightRate;
    position.z += (std::sin(segmentAngle) - std::sin(headAngle)) * coil.baseRadius;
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
