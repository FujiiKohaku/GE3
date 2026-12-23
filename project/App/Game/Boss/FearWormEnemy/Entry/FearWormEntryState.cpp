#include <numbers>
#include "FearWormEntryState.h"
#include "../FearWormEnemy.h"
#include "../Battle/Movement/FearWormMovement.h"
#include "App/Game/Config/BossSettingsConfig.h"
#include "App/Game/Player/Player.h"
#include "Engine/Math/Bezier.h"
#include "Engine/Math/Easing.h"
#include "Engine/Time/TimeManager.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kMinDirectionLengthSquared = 0.000001f;
constexpr float kTurnFirstControlDivisor = 6.0f;
constexpr float kTurnLastControlZRatio = 0.8f;
constexpr float kEntryVerticalWavePhaseOffset = 0.9f;
}

// フィアワーム登場状態のインスタンスを作る。
FearWormEntryState::FearWormEntryState() = default;
// フィアワーム登場状態のインスタンスを破棄する。
FearWormEntryState::~FearWormEntryState() = default;

// フィアワーム登場状態を初期状態に戻す。
void FearWormEntryState::Reset()
{
    elapsedSeconds_ = 0.0f;
    durationSeconds_ = 0.0f;
    hasPlayedSplash_ = false;
    hasPlayedGearJoin_ = false;
    phase_ = EntryPhase::JumpOut;
    currentPhase_ = nullptr;
}

// フィアワーム登場状態を初期化する。
void FearWormEntryState::Initialize()
{
    jumpOutState_.Initialize();
}

// フィアワーム登場状態を描画する。
void FearWormEntryState::Draw()
{
    jumpOutState_.Draw();
}

// フィアワーム登場状態に入るときの処理を行う。
void FearWormEntryState::Enter(FearWormEnemy& boss)
{
    Reset();
    durationSeconds_ = CalculateEntryDurationSeconds(boss.segments_.size());
    ChangePhase(EntryPhase::JumpOut, boss);
}

// フィアワーム登場状態を更新する。
void FearWormEntryState::Update(FearWormEnemy& boss)
{
    if (boss.player_ == nullptr) {
        boss.ChangeState(FearWormEnemy::BossState::Wait);
        return;
    }

    elapsedSeconds_ += TimeManager::GetInstance()->GetDeltaTime();
    // 低フレームレートで複数段階を越えた場合も、そのフレーム内で追いつく。
    for (int phaseIndex = 0; phaseIndex < kMaxPhaseUpdatesPerFrame; ++phaseIndex) {
        if (currentPhase_ == nullptr) {
            break;
        }
        FearWormEntryPhase* previousPhase = currentPhase_;
        currentPhase_->Update(*this, boss);
        if (currentPhase_ == previousPhase) {
            break;
        }
    }
}

// フィアワーム登場状態を抜けるときの処理を行う。
void FearWormEntryState::Exit(FearWormEnemy& boss)
{
    if (currentPhase_ != nullptr) {
        currentPhase_->Exit(*this, boss);
        currentPhase_ = nullptr;
    }
}

// 段階を切り替える。
void FearWormEntryState::ChangePhase(EntryPhase phase, FearWormEnemy& boss)
{
    if (currentPhase_ != nullptr && phase_ == phase) {
        return;
    }
    FearWormEntryPhase* nextPhase = nullptr;
    switch (phase) {
    case EntryPhase::JumpOut:
        nextPhase = &jumpOutState_;
        break;
    case EntryPhase::WaitForBody:
        nextPhase = &waitForBodyState_;
        break;
    default:
        return;
    }
    if (currentPhase_ != nullptr) {
        currentPhase_->Exit(*this, boss);
    }
    phase_ = phase;
    currentPhase_ = nextPhase;
    currentPhase_->Enter(*this, boss);
}

// 両段階で共通の登場時刻を使い、全身の位置とボスの代表位置を更新する。
void FearWormEntryState::UpdateSegmentPositions(FearWormEnemy& boss)
{
    if (boss.segments_.empty()) {
        return;
    }

    const Vector3 playerPosition = boss.player_->GetRailBasePosition();
    const Vector3 surfacePosition = EntrySurfacePosition(playerPosition);
    const FearWormMovementContext movementContext {
        boss.GetBattleMovementOrigin(), kExitOrbitAngleRadians, boss.parallelForwardOffset_
    };
    const Vector3 battlePosition = FearWormMovement::CalculateOrbitTarget(movementContext);
    if (elapsedSeconds_ > durationSeconds_) {
        const float progress = GetHeadTurnProgress();
        const float pathProgress = Easing::SmoothStep(progress);
        const Vector3 headPosition = battlePosition + CalculateTurnOffset(pathProgress);
        const Vector3 awayFromPlayer = headPosition - boss.player_->GetTranslate();
        const Vector3 rearDirection = Vector3LengthSquared(awayFromPlayer) > kMinDirectionLengthSquared
            ? Normalize(awayFromPlayer) : Vector3 { 0.0f, 0.0f, 1.0f };
        constexpr float kAlignStartProgress = 0.72f;
        const float alignProgress = (progress - kAlignStartProgress) / (1.0f - kAlignStartProgress);
        const float alignBlend = Easing::SmoothStep(alignProgress);
        // 胴体と尾は頭と同じ軌道を、部位間隔に応じて遅れてたどる。
        boss.segments_[0].position = headPosition;
        const float turnPathLength = 2.0f * std::numbers::pi_v<float> * GetBossSettingsConfig().fearWorm.entry.turnRadius;
        for (size_t index = 1; index < boss.segments_.size(); ++index) {
            const float distanceBehindHead = static_cast<float>(index) * boss.segmentSpacing_;
            const float lag = distanceBehindHead / turnPathLength;
            const Vector3 turnPosition = battlePosition + CalculateTurnOffset(pathProgress - lag);
            const Vector3 alignedPosition = headPosition + rearDirection * distanceBehindHead;
            boss.segments_[index].position = turnPosition + (alignedPosition - turnPosition) * alignBlend;
        }
        boss.transform_.translate = headPosition;
        return;
    }
    // 頭から尾へ開始時刻をずらし、段階が変わっても同じ軌道を継続する。
    for (size_t index = 0; index < boss.segments_.size(); ++index) {
        boss.segments_[index].position = CalculateEntryPosition(
            surfacePosition, battlePosition, elapsedSeconds_, index, boss.segmentSpacing_);
    }
    boss.transform_.translate = boss.segments_[0].position;
}

bool FearWormEntryState::IsHeadFlightFinished() const
{
    const auto& entry = GetBossSettingsConfig().fearWorm.entry;
    return elapsedSeconds_ >= entry.shadowDurationSeconds + entry.flightDurationSeconds;
}

Vector3 FearWormEntryState::CalculateTurnOffset(float pathProgress)
{
    const auto& entry = GetBossSettingsConfig().fearWorm.entry;
    constexpr float kPi = std::numbers::pi_v<float>;
    constexpr float kArcEnd = 0.75f;
    const float turnRadius = entry.turnRadius;
    const float turnPathLength = 2.0f * kPi * turnRadius;
    if (pathProgress < 0.0f) {
        return { 0.0f, 0.0f, pathProgress * turnPathLength };
    }
    const float lift = std::sin(kPi * pathProgress);
    const float height = entry.turnLiftHeight * lift * lift;
    if (pathProgress <= kArcEnd) {
        const float angle = 2.0f * kPi * pathProgress;
        return { turnRadius * (1.0f - std::cos(angle)), height, turnRadius * std::sin(angle) };
    }
    // 円弧の接線を引き継ぎ、最後は自機側へ向かうベジェ曲線。
    const float t = (pathProgress - kArcEnd) / (1.0f - kArcEnd);
    const Vector3 arcEnd { turnRadius, 0.0f, -turnRadius };
    const Vector3 firstControl = arcEnd - Vector3 { turnRadius * kPi / kTurnFirstControlDivisor, 0.0f, 0.0f };
    const Vector3 lastControl { 0.0f, 0.0f, kTurnLastControlZRatio * turnRadius };
    return CubicBezier(arcEnd, firstControl, lastControl, Vector3 {}, t) + Vector3 { 0.0f, height, 0.0f };
}

// 登場継続時間秒を計算する。
float FearWormEntryState::CalculateEntryDurationSeconds(size_t segmentCount)
{
    const auto& entry = GetBossSettingsConfig().fearWorm.entry;
    size_t delayedSegmentCount = 0;
    if (segmentCount > 0) {
        delayedSegmentCount = segmentCount - 1;
    }
    return entry.shadowDurationSeconds + entry.flightDurationSeconds
        + static_cast<float>(delayedSegmentCount) * entry.segmentDelaySeconds;
}

float FearWormEntryState::GetHeadTurnProgress() const
{
    return Easing::Clamp01((elapsedSeconds_ - durationSeconds_) / GetBossSettingsConfig().fearWorm.entry.headTurnSeconds);
}

float FearWormEntryState::GetGearJoinProgress() const
{
    const auto& entry = GetBossSettingsConfig().fearWorm.entry;
    return Easing::Clamp01((elapsedSeconds_ - durationSeconds_ - entry.headTurnSeconds) / entry.gearJoinSeconds);
}

float FearWormEntryState::GetGearFillProgress() const
{
    return Easing::Clamp01(GetGearJoinedSeconds() / GetBossSettingsConfig().fearWorm.entry.gearFillSeconds);
}

float FearWormEntryState::GetGearJoinedSeconds() const
{
    const auto& entry = GetBossSettingsConfig().fearWorm.entry;
    return (std::max)(0.0f, elapsedSeconds_ - (durationSeconds_ + entry.headTurnSeconds + entry.gearJoinSeconds));
}

// 登場の位置を計算する。
Vector3 FearWormEntryState::CalculateEntryPosition(const Vector3& surfacePosition, const Vector3& battlePosition,
    float elapsedSeconds, size_t segmentIndex, float segmentSpacing)
{
    const auto& entry = GetBossSettingsConfig().fearWorm.entry;
    float flightRate = Easing::Clamp01((elapsedSeconds - entry.shadowDurationSeconds
        - static_cast<float>(segmentIndex) * entry.segmentDelaySeconds) / entry.flightDurationSeconds);
    float easedRate = Easing::SmoothStep(flightRate);
    Vector3 target = battlePosition;
    target.z -= static_cast<float>(segmentIndex) * segmentSpacing;
    Vector3 start = surfacePosition;
    start.y -= entry.submergeDepthY;
    float arcHeight = (std::max)(battlePosition.y - surfacePosition.y + entry.arcExtraHeight, entry.arcMinHeight);
    float arcEnvelope = std::sin(flightRate * std::numbers::pi_v<float>);
    float waveEnvelope = arcEnvelope * arcEnvelope;
    float wavePhase = elapsedSeconds * entry.waveFrequency - static_cast<float>(segmentIndex) * entry.waveSegmentPhaseStep;
    // 頭の横位置は中央に保ち、胴体と尾だけ左右にうねらせる。
    float lateralWave = segmentIndex == 0 ? 0.0f : std::sin(wavePhase) * entry.lateralWaveAmplitude * waveEnvelope;
    float verticalWave = std::sin(wavePhase + kEntryVerticalWavePhaseOffset) * entry.verticalWaveAmplitude * waveEnvelope;
    float forwardWave = std::cos(wavePhase) * entry.forwardWaveAmplitude * waveEnvelope;
    return {
        start.x + (target.x - start.x) * easedRate + lateralWave,
        start.y + (target.y - start.y) * easedRate + arcEnvelope * arcHeight + verticalWave,
        start.z + (target.z - start.z) * easedRate + forwardWave
    };
}

// ボスが登場する水面上の位置を返す。
Vector3 FearWormEntryState::EntrySurfacePosition(const Vector3& playerPosition) const
{
    const auto& entry = GetBossSettingsConfig().fearWorm.entry;
    return {
        playerPosition.x + entry.surfaceOffsetX,
        waterHeight_,
        playerPosition.z + entry.surfaceOffsetZ
    };
}

