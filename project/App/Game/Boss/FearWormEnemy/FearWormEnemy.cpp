#include "Battle/State/FearWormTiming.h"
#include "App/Game/Config/BossConfigLoader.h"
#include "App/Game/Enemy/EnemyShootingRange.h"
#include "App/Game/Enemy/Bullet/Types/TrackingEnemyBullet.h"
#include "App/Game/Player/Player.h"
// 頭と胴体が連なるボス。水面からの登場、移動、各種攻撃、部位破壊と死亡演出を扱う。
#include "FearWormEnemy.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/OceanSurface.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Math/Easing.h"
#include "Engine/Math/MathStruct.h"
#include "Engine/Math/MathUtility.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <numbers>
#include "Engine/math/MatrixMath.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/ModelManager.h"

namespace {
// 海面航跡・着水波紋の定数
constexpr float kOceanWakeHorizontalSpeedRef = 20.0f;
constexpr float kOceanWakeScaleRadiusRatio = 0.7f;
constexpr float kOceanWakeMinScale = 0.8f;
constexpr float kOceanWakeMaxScale = 3.5f;
constexpr float kOceanImpactVerticalSpeedRef = 15.0f;
constexpr float kOceanImpactMaxStrength = 1.5f;
constexpr float kOceanPendingImpactMinStrength = 0.005f;
constexpr float kOceanWakeMinMoveDistanceSquared = 9.0f;

// 登場・頭部開閉・HP歯車ゲージ演出定数
constexpr float kEntryHeadFacingStartProgress = 0.85f;
constexpr float kEntryHeadFacingSpanProgress = 0.15f;
constexpr float kBattleHeadFacingDecayPerSecond = 2.5f;
constexpr float kHeadOpenSpeedPerSecond = 3.5f;
constexpr float kHeadPoseMaxIndex = 4.0f;
constexpr float kGearSurfaceRoughness = 0.3f;
constexpr float kGearSurfaceMetallic = 0.65f;
constexpr float kGearSurfaceSpecularStrength = 0.7f;
constexpr float kGearJoinRecoilAmplitude = 1.1f;
constexpr float kGearHalfMaxSeparation = 12.0f;
constexpr Vector3 kGearGaugeBaseRgb { 0.055f, 0.065f, 0.08f };
constexpr Vector3 kGearDamageFlashRgbScale { 1.4f, 1.45f, 1.55f };
constexpr Vector3 kHeadHpGearLightRgb { 1.25f, 0.67f, 0.08f };
constexpr Vector3 kHeadShieldGearLightRgb { 0.05f, 0.85f, 1.25f };
constexpr float kHpGaugeAnchorExtraHeight = 6.5f;
}

// コンストラクタ。初期状態を待機状態に設定する。
FearWormEnemy::FearWormEnemy()
{
    ChangeState(BossState::Wait);
}

// ボスの状態を返す。
FearWormEnemy::BossState FearWormEnemy::GetBossState() const { return state_; }

// 海操作を更新する。
void FearWormEnemy::UpdateOceanInteraction(OceanSurface& oceanSurface, float deltaTimeSeconds)
{
    constexpr float kBossWakeIntervalSeconds = 0.18f;
    constexpr float kSegmentWakeIntervalSeconds = 0.18f;
    constexpr float kImpactRetentionSeconds = 0.8f;
    constexpr float kStationaryWakeIntervalSeconds = 0.4f;
    constexpr float kTeleportDistanceSquared = 1600.0f;
    if (deltaTimeSeconds <= 0.0f || segments_.empty()) {
        return;
    }
    oceanWakeCooldownSeconds_ = (std::max)(0.0f, oceanWakeCooldownSeconds_ - deltaTimeSeconds);
    const size_t startIndex = nextOceanSegment_ % segments_.size();
    for (size_t offsetIndex = 0; offsetIndex < segments_.size(); ++offsetIndex) {
        const size_t segmentIndex = (startIndex + offsetIndex) % segments_.size();
        Segment& segment = segments_[segmentIndex];
        if (!segment.isAlive || state_ == BossState::Wait || state_ == BossState::Dead
            || !oceanSurface.Contains(segment.position.x, segment.position.z)) {
            segment.hasOceanPosition_ = false;
            segment.isOceanImpactArmed_ = false;
            segment.oceanVelocity_ = {};
            segment.oceanWakeStrength_ = 0.0f;
            segment.pendingOceanImpactStrength_ = 0.0f;
            continue;
        }
        const float waterHeight = oceanSurface.GetNaturalHeightAt(segment.position.x, segment.position.z);
        const float currentOffset = segment.position.y - waterHeight;
        const Vector3 movement = segment.position - segment.previousOceanPosition_;
        const float movementSquared = Vector3LengthSquared(movement);
        const bool hasMovementHistory = segment.hasOceanPosition_ && movementSquared < kTeleportDistanceSquared;
        if (hasMovementHistory) {
            segment.oceanWakeElapsedSeconds_ += deltaTimeSeconds;
            segment.pendingOceanImpactAgeSeconds_ += deltaTimeSeconds;
            if (segment.pendingOceanImpactAgeSeconds_ > kImpactRetentionSeconds) {
                segment.pendingOceanImpactStrength_ = 0.0f;
            }
            const Vector3 velocity = movement * (1.0f / deltaTimeSeconds);
            segment.oceanVelocity_.x = OceanSurface::FollowWakeValue(segment.oceanVelocity_.x, velocity.x, deltaTimeSeconds);
            segment.oceanVelocity_.y = OceanSurface::FollowWakeValue(segment.oceanVelocity_.y, velocity.y, deltaTimeSeconds);
            segment.oceanVelocity_.z = OceanSurface::FollowWakeValue(segment.oceanVelocity_.z, velocity.z, deltaTimeSeconds);
            const float horizontalSpeed = std::sqrt(segment.oceanVelocity_.x * segment.oceanVelocity_.x
                + segment.oceanVelocity_.z * segment.oceanVelocity_.z);
            const float verticalSpeed = std::abs(segment.oceanVelocity_.y);
            segment.oceanWakeDirection_ = OceanSurface::FollowWakeDirection(
                segment.oceanWakeDirection_, segment.oceanVelocity_, deltaTimeSeconds);
            const float contactFraction = OceanSurface::FindSphereContactFraction(
                segment.previousOceanOffset_, currentOffset, segment.radius);
            const bool hasImpact = OceanSurface::ShouldEmitSphereImpact(
                segment.isOceanImpactArmed_, segment.previousOceanOffset_, currentOffset, segment.radius);
            Vector3 source = segment.position;
            float contactOffset = currentOffset;
            if (contactFraction >= 0.0f && contactFraction < 1.0f) {
                source = segment.previousOceanPosition_ + movement * contactFraction;
                contactOffset = 0.0f;
            }
            const float contactRadius = std::sqrt((std::max)(0.0f,
                segment.radius * segment.radius - contactOffset * contactOffset));
            constexpr float kMinSegmentRadiusEpsilon = 0.001f;
            const float contactAmount = contactRadius / (std::max)(segment.radius, kMinSegmentRadiusEpsilon);
            const float targetStrength = contactAmount * Easing::Clamp01(horizontalSpeed / kOceanWakeHorizontalSpeedRef);
            segment.oceanWakeStrength_ = OceanSurface::FollowWakeValue(
                segment.oceanWakeStrength_, targetStrength, deltaTimeSeconds);
            const float stableScale = std::clamp(segment.radius * kOceanWakeScaleRadiusRatio, kOceanWakeMinScale, kOceanWakeMaxScale);
            if (hasImpact && verticalSpeed > 1.0f) {
                // Keep a crossing until the shared emission budget can accept it.
                const float crossingFraction = std::clamp(segment.previousOceanOffset_
                    / (segment.previousOceanOffset_ - currentOffset), 0.0f, 1.0f);
                segment.pendingOceanImpactPosition_ = segment.previousOceanPosition_ + movement * crossingFraction;
                segment.pendingOceanImpactStrength_ = std::clamp(verticalSpeed / kOceanImpactVerticalSpeedRef, 0.0f, kOceanImpactMaxStrength);
                segment.pendingOceanImpactScale_ = stableScale;
                segment.pendingOceanImpactAgeSeconds_ = deltaTimeSeconds * (1.0f - crossingFraction);
            }
            const bool hasPendingImpact = segment.pendingOceanImpactStrength_ >= kOceanPendingImpactMinStrength;
            const Vector3 wakeMovement = source - segment.lastOceanWakePosition_;
            const float wakeDistanceSquared = wakeMovement.x * wakeMovement.x + wakeMovement.z * wakeMovement.z;
            if ((contactFraction >= 0.0f || hasPendingImpact) && oceanWakeCooldownSeconds_ <= 0.0f
                && segment.oceanWakeElapsedSeconds_ >= kSegmentWakeIntervalSeconds
                && (hasPendingImpact || hasImpact || wakeDistanceSquared >= kOceanWakeMinMoveDistanceSquared
                    || segment.oceanWakeElapsedSeconds_ >= kStationaryWakeIntervalSeconds)) {
                OceanSurface::WakeType wakeType = OceanSurface::WakeType::Directional;
                float strength = segment.oceanWakeStrength_;
                float scale = stableScale;
                float ageSeconds = 0.0f;
                if (hasPendingImpact) {
                    wakeType = OceanSurface::WakeType::Radial;
                    source = segment.pendingOceanImpactPosition_;
                    strength = segment.pendingOceanImpactStrength_;
                    scale = segment.pendingOceanImpactScale_;
                    ageSeconds = segment.pendingOceanImpactAgeSeconds_;
                }
                if (oceanSurface.AddWake(source, segment.oceanWakeDirection_, strength, scale,
                    wakeType, OceanSurface::WakeSource::Boss, ageSeconds)) {
                    segment.lastOceanWakePosition_ = source;
                    segment.oceanWakeElapsedSeconds_ = 0.0f;
                    segment.pendingOceanImpactStrength_ = 0.0f;
                    oceanWakeCooldownSeconds_ = kBossWakeIntervalSeconds;
                    nextOceanSegment_ = (segmentIndex + 1) % segments_.size();
                }
            }
        } else {
            segment.oceanWakeElapsedSeconds_ = kSegmentWakeIntervalSeconds;
            segment.pendingOceanImpactStrength_ = 0.0f;
            segment.oceanVelocity_ = {};
            segment.oceanWakeStrength_ = 0.0f;
            segment.isOceanImpactArmed_ = false;
            segment.lastOceanWakePosition_ = segment.position;
            segment.oceanWakeDirection_ = {0.0f, 0.0f, 1.0f};
        }
        segment.previousOceanPosition_ = segment.position;
        segment.previousOceanOffset_ = currentOffset;
        segment.hasOceanPosition_ = true;
    }
}

// 現在のボス状態に対応する処理を呼び、登場・戦闘・死亡の流れを進める。
void FearWormEnemy::UpdateState()
{
    currentState_->Update(*this);
}

// 終了処理を実行してから状態を切り替え、切替先の開始処理を実行する。
void FearWormEnemy::ChangeState(BossState state)
{
    if (currentState_ != nullptr && state_ == state) {
        return;
    }

    FearWormState* nextState = nullptr;
    switch (state) {
    case BossState::Wait:
        nextState = &waitState_;
        break;
    case BossState::Entry:
        nextState = &entryState_;
        break;
    case BossState::Battle:
        nextState = &battleState_;
        break;
    case BossState::Dead:
        nextState = &deadState_;
        break;
    default:
        return;
    }

    if (currentState_ != nullptr) {
        currentState_->Exit(*this);
    }
    // 登場の終点と戦闘開始の軌道を揃える。兄弟State間の準備は本体が仲介する。
    if (state_ == BossState::Entry && state == BossState::Battle) {
        battleState_.SetStartOrbitAngleRadians(entryState_.GetExitOrbitAngleRadians());
    }
    if (state == BossState::Entry) {
        headHpGearSpinRadians_ = 0.0f;
        entryHeadFacingWeight_ = 0.0f;
    }
    state_ = state;
    currentState_ = nextState;
    currentState_->Enter(*this);
}

// 敵としての共通状態、連結部位とビームなどの攻撃用リソースを準備する。
void FearWormEnemy::Initialize(Model* bulletModel, Player* player)
{
    ResetForInitialize();
    player_ = player;

    battleState_.Initialize(bulletModel);

    InitializeSegments();
    InitializeHeadHpGear();
    InitializeBeam();
    entryState_.Initialize();
    SetPosition(transform_.translate);
}

// Updateの入口と状態の選択。
void FearWormEnemy::ResetForInitialize()
{
    // 古い状態の終了処理は、部位や攻撃リソースを作り直す前に実行する。
    ChangeState(BossState::Wait);
    BossConfigLoader::Reload();
    const auto& fwCore = BossConfigLoader::Get().fearWorm.core;
    InitializeHealth(fwCore.headHp);
    moveSpeed_ = fwCore.baseMoveSpeed;
    moveTime_ = 0.0f;
    deadState_ = FearWormDeadState{};
}

// ボスの配置を更新し、頭や連結部位の基準位置にも反映する。
void FearWormEnemy::SetPosition(const Vector3& position)
{
    // 基準位置と行動状態を初期状態へ戻す。
    transform_.translate = position;
    headForward_ = { 0.0f, 0.0f, 1.0f };
    waitState_.SetStartPosition(position);
    ChangeState(BossState::Wait);
    entryState_.Reset();
    battleState_.Reset(*this);
    vulnerableEffectPlayed_ = false;
    oceanWakeCooldownSeconds_ = 0.0f;
    nextOceanSegment_ = 0;
    // 全セグメントを基準位置から後方へ等間隔に並べる。
    for (size_t index = 0; index < segments_.size(); index = index + 1) {
        float offset = segmentSpacing_ * static_cast<float>(index);
        segments_[index].position = position;
        segments_[index].position.z -= offset;
        segments_[index].hasOceanPosition_ = false;
        segments_[index].isOceanImpactArmed_ = false;
        segments_[index].oceanVelocity_ = {};
        segments_[index].oceanWakeStrength_ = 0.0f;
        segments_[index].pendingOceanImpactStrength_ = 0.0f;
    }
}

// 現在位置を返す。
Vector3 FearWormEnemy::GetPosition() const
{
    if (segments_.empty()) {
        return transform_.translate;
    }

    return segments_[0].position;
}

// 追尾のパーツの数を返す。
int32_t FearWormEnemy::GetHomingPartCount() const
{
    if (IsDead() || GetBossState() != BossState::Battle) {
        return 0;
    }
    return static_cast<int32_t>(segments_.size());
}

// 追尾の位置を試みる。
bool FearWormEnemy::TryGetHomingPosition(int32_t partIndex, Vector3& position) const
{
    if (IsDead() || !IsCollisionPartDamageable(partIndex)) {
        return false;
    }
    position = segments_[partIndex].position;
    return true;
}

// ボスの状態を進め、連結部位と描画オブジェクトを現在の位置へ追従させる。
void FearWormEnemy::Update()
{
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    for (auto* flashes : { &headHpGearFlashSeconds_, &headShieldGearFlashSeconds_ }) {
        for (float& remaining : *flashes) {
            remaining = (std::max)(0.0f, remaining - deltaTimeSeconds);
        }
    }

    // 外部から撃破された場合も、死亡状態への移行は一度だけ行う。
    if (IsDead()) {
        ChangeState(BossState::Dead);
    }

    moveTime_ += deltaTimeSeconds;
    const bool hadJoinedGear = entryState_.HasJoinedGear();
    UpdateState();
    constexpr float kGearSpinSpeed = 2.4f;
    if (state_ == BossState::Entry) {
        const float turnProgress = std::clamp(
            (entryState_.GetHeadTurnProgress() - kEntryHeadFacingStartProgress) / kEntryHeadFacingSpanProgress, 0.0f, 1.0f);
        entryHeadFacingWeight_ = Easing::SmoothStep(turnProgress);
        headHpGearSpinRadians_ += kGearSpinSpeed * entryState_.GetGearFillProgress() * deltaTimeSeconds;
    } else if (state_ == BossState::Battle) {
        entryHeadFacingWeight_ = (std::max)(0.0f, entryHeadFacingWeight_ - deltaTimeSeconds * kBattleHeadFacingDecayPerSecond);
        headHpGearSpinRadians_ += kGearSpinSpeed * deltaTimeSeconds;
    }

    // 各セグメントの移動・回転・拡縮・カラー等の更新
    // ※ Wait中も画面外で追従描画するために常に実行
    UpdateSegments();
    UpdateSegmentObjects();
    if (!hadJoinedGear && entryState_.HasJoinedGear() && !segments_.empty() && segments_[0].object) {
        constexpr float kSeamRadius = 4.8f;
        constexpr float kSparkFrontOffset = -0.55f;
        const Matrix4x4 gearWorld = CalculateHeadHpGearWorld();
        for (float seamHeight : { -kSeamRadius, kSeamRadius }) {
            const Vector3 sparkPosition = MatrixMath::Transform({ 0.0f, seamHeight, kSparkFrontOffset }, gearWorld);
            EffectManager::GetInstance()->PlayEffect("EnemyHitSpark", sparkPosition);
        }
    }

    // 威圧が終わり、頭部にダメージが通るタイミングで通知する。
    if (GetBossState() == BossState::Battle && !vulnerableEffectPlayed_ && IsHeadVulnerable()) {
        vulnerableEffectPlayed_ = true;
        PlayHeadVulnerableEffect(GetPosition());
    }
}

// 撃破演出が終わったかを返す。
bool FearWormEnemy::IsDeathSequenceFinished() const
{
    return deadState_.IsDeathSequenceFinished();
}

// 演出を返す。
BossPresentation FearWormEnemy::GetPresentation(bool didEnterMadMode) const
{
    constexpr float kIntimidationShakeStrength = 0.004f;
    constexpr float kBeamShakeDurationSeconds = 0.1f;
    constexpr float kBeamShakeStrength = 0.0015f;

    BossPresentation presentation = BaseBoss::GetPresentation(didEnterMadMode);
    if (DidStartIntimidationThisFrame()) {
        presentation.shakeDurationSeconds = FearWormBeamState::kIntimidationDurationSeconds;
        presentation.shakeStrength = kIntimidationShakeStrength;
        presentation.soundId = "FearWormIntimidation";
    }
    if (IsBeamHittingPlayer()) {
        presentation.sustainedShakeDurationSeconds = kBeamShakeDurationSeconds;
        presentation.sustainedShakeStrength = kBeamShakeStrength;
    }
    if (IsDead()) {
        presentation.deathShakeStrength = GetDeathCameraShakeStrength();
    }
    return presentation;
}

// 撃破カメラ揺れの強度を返す。
float FearWormEnemy::GetDeathCameraShakeStrength() const
{
    if (state_ != BossState::Dead) {
        return 0.0f;
    }
    return deadState_.GetCameraShakeStrength();
}

// 撃破後の演出へ切り替え、通常の戦闘処理を終える。
void FearWormEnemy::OnDeath()
{
    ChangeState(BossState::Dead);
}

// 移動の種類に対応する軌道計算を選ぶ。
Vector3 FearWormEnemy::CalculateFearWormTarget(FearWormMovementType type, const FearWormMovementContext& context,
    float actionElapsedSeconds, float spiralAngleRadians)
{
    return FearWormBattleState::CalculateFearWormTarget(type, context, actionElapsedSeconds, spiralAngleRadians);
}



// 頭から後ろへ順に追従位置を計算し、胴体がつながってうねる形を作る。
void FearWormEnemy::UpdateSegments()
{
    if (state_ == BossState::Entry) { return; }
    if (segments_.empty()) {
        return;
    }

    const float formationBlend = battleState_.GetFormationBlend();
    Segment* previousSegment = &segments_[0];
    int32_t aliveOrder = 0;

    for (size_t index = 1; index < segments_.size(); index = index + 1) {
        Segment& segment = segments_[index];

        if (!segment.isAlive) {
            continue;
        }
        aliveOrder++;

        // 通常の追従目標位置 (縦並び - 元の引き戻し拘束)
        Vector3 diff = segment.position - previousSegment->position;
        Vector3 direction = Normalize(diff);
        Vector3 posNormal = previousSegment->position + direction * segmentSpacing_;

        segment.position = battleState_.CalculateFormationPosition(*this, aliveOrder, posNormal, formationBlend);

        previousSegment = &segment;
    }
}

// ボスの残りHPが少ないほど大きくなる移動・攻撃の速度倍率を返す。
float FearWormEnemy::MovementSpeedRate() const
{
    // HPが減るほど移動と攻撃の速度倍率を上げる。
    float healthRate = HealthRate();

    float damageRate = 1.0f - healthRate;

    return 1.0f + damageRate * BossConfigLoader::Get().fearWorm.core.maxMoveSpeedAdd;
}


// 頭部を照準方向へ向けるための回転を求める。
Vector3 FearWormEnemy::HeadLookRotation() const
{
    return battleState_.HeadLookRotation();
}

// ビーム本体と溜め演出を描画するリソースを準備する。
void FearWormEnemy::InitializeBeam()
{
    battleState_.InitializeBeam(*this);
}

// 現在のビーム状態に必要な溜め演出や光線を描画する。
void FearWormEnemy::DrawBeam()
{
    battleState_.DrawBeam(*this);
}

// 頭・胴体・尾の部位データと描画オブジェクトを生成する。
void FearWormEnemy::InitializeSegments()
{
    const auto& fwCore = BossConfigLoader::Get().fearWorm.core;
    const int32_t segmentCount = fwCore.segmentCount;
    // 体のセグメントを初期化
    segments_.clear();
    segments_.reserve(segmentCount);
    Model* bodyModel = ModelManager::GetInstance()->Load("Boss/FearWorm/Body/FearWormBody.obj");
    for (size_t index = 0; index < headPoseModels_.size(); ++index) {
        headPoseModels_[index] = ModelManager::GetInstance()->Load(
            "Boss/FearWorm/Head/FearWormHead_" + std::to_string(index) + ".obj");
    }
    headOpenAmount_ = 0.0f;
    headPoseIndex_ = 0;
    headEye_ = std::make_unique<Object3d>();
    headEye_->Initialize(Object3dManager::GetInstance());
    headEye_->SetModel(ModelManager::GetInstance()->Load("Boss/FearWorm/Head/FearWormEye.obj"));
    headEye_->SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
    headEye_->SetEnableLighting(false);
    headEye_->SetCastShadow(false);

    // 体作成
    for (int32_t index = 0; index < segmentCount; index = index + 1) {
        Segment segment { };
        segment.object = std::make_unique<Object3d>();
        segment.object->Initialize(Object3dManager::GetInstance());
        segment.object->SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
        segment.object->SetCastShadow(true);
        segment.object->SetReceiveShadow(true);
        segment.object->SetModel(index == 0 ? headPoseModels_[0] : bodyModel);
        segment.object->SetEnableLighting(true);
        segment.isHead = false;
        segment.isAlive = true;
        segment.hp = fwCore.bodyHp;

        float scale = fwCore.bodyScale;
        if (index == 0) { // 頭のセグメント
            segment.isHead = true;
            segment.hp = fwCore.headHp;
            scale = fwCore.headScale;
        }

        if (index == segmentCount - 1) { // 尾のセグメント
            scale = fwCore.tailScale;
        }

        segment.scale = { scale, scale, scale };
        segment.radius = scale * fwCore.collisionRadiusScale;

        segments_.push_back(std::move(segment));
    }
}

// 計算済みの部位位置と向きを、描画用のオブジェクトへ反映する。
void FearWormEnemy::UpdateSegmentObjects()
{
    if (state_ == BossState::Dead) {
        // 死亡状態で設定した発光・震え・拡縮を維持し、目だけ追従させる。
        if (headEye_ && !segments_.empty() && segments_[0].object && segments_[0].isAlive) {
            headEye_->SetCustomWorldMatrix(segments_[0].object->GetWorldMatrix());
            headEye_->Update();
        }
        return;
    }
    const bool openHead = state_ == BossState::Battle &&
        battleState_.actionType_ == FearWormBattleState::ActionType::Beam &&
        (battleState_.beamActionState_.IsAiming() || battleState_.beamActionState_.IsIntimidating());
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    const float openStep = (std::max)(0.0f, deltaTimeSeconds) * kHeadOpenSpeedPerSecond;
    headOpenAmount_ = Easing::Clamp01(headOpenAmount_ + (openHead ? openStep : -openStep));
    const int nextHeadPose = static_cast<int>(std::round(headOpenAmount_ * kHeadPoseMaxIndex));
    if (nextHeadPose != headPoseIndex_ && !segments_.empty() && segments_[0].object && headPoseModels_[nextHeadPose]) {
        segments_[0].object->SetModel(headPoseModels_[nextHeadPose]);
        headPoseIndex_ = nextHeadPose;
    }
    for (size_t index = 0; index < segments_.size(); index = index + 1) {
        Segment& segment = segments_[index];

        if (segment.object == nullptr) {
            continue;
        }

        if (segment.hitFlashTimer > 0.0f) {
            segment.hitFlashTimer -= deltaTimeSeconds;
            if (segment.hitFlashTimer < 0.0f) {
                segment.hitFlashTimer = 0.0f;
            }
        }

        Vector4 color { };
        if (segment.isHead) {
            color = { 1.0f, 1.0f, 1.0f, 1.0f };

            if (IsHeadVulnerable()) {
                color = kVulnerableHeadColor;
            }

            color = battleState_.HeadAttackColor(color);
        } else {
            color = { 1.0f, 1.0f, 1.0f, 1.0f };
        }

        if (segment.hitFlashTimer > 0.0f) {
            color = kHitFlashColor;
        }

        float pulse = 1.0f + std::sin(moveTime_ * kBodyPulseFrequency + static_cast<float>(index)) * kBodyPulseAmplitude;
        const float hitScale = segment.hitScale_.Update(deltaTimeSeconds);
        if (segment.isHead) {
            pulse = battleState_.ApplyHeadChargePulse(pulse);
            headHitScale_ = hitScale;
        }
        pulse *= hitScale;

        Vector3 scale { };
        scale.x = segment.scale.x * pulse;
        scale.y = segment.scale.y * pulse;
        scale.z = segment.scale.z * pulse;

        Vector3 rotate { };
        rotate.y = moveTime_ + static_cast<float>(index) * kSegmentRotationOffset;
        if (!segment.isHead) {
            // 前の生存部位へ向け、リングの軸を胴体のつながりに沿わせる。
            size_t front = index;
            while (front > 0) {
                --front;
                if (segments_[front].isAlive) { break; }
            }
            constexpr float kDirectionLengthEpsilon = 0.0001f;
            const Vector3 direction = segments_[front].position - segment.position;
            const float horizontal = std::sqrt(direction.x * direction.x + direction.z * direction.z);
            if (Vector3Length(direction) > kDirectionLengthEpsilon) {
                rotate.x = -std::atan2(direction.y, horizontal);
                rotate.y = -std::atan2(direction.x, direction.z);
            }
        }
        if (segment.isHead) {
            constexpr float kHeadDirectionLengthEpsilon = 0.0001f;
            // 体が向かう方向を正面にし、ビームを狙う間だけ照準方向へ向ける。
            for (size_t next = 1; next < segments_.size(); ++next) {
                if (!segments_[next].isAlive) { continue; }
                const Vector3 forward = segment.position - segments_[next].position;
                if (Vector3Length(forward) > kHeadDirectionLengthEpsilon) { headForward_ = Normalize(forward); }
                break;
            }
            Vector3 direction = headForward_;
            if (battleState_.actionType_ == FearWormBattleState::ActionType::Beam &&
                battleState_.ShouldAimHead(*this)) { direction = battleState_.headAimDirection_; }
            // 頭だけになったらプレイヤーを見る。
            if (!HasAliveBodyParts() && player_ != nullptr) {
                direction = player_->GetTranslate() - segment.position;
            }
            const float horizontal = std::sqrt(direction.x * direction.x + direction.z * direction.z);
            if (Vector3Length(direction) > kHeadDirectionLengthEpsilon) {
                rotate.x = -std::atan2(direction.y, horizontal);
                // OBJの正面はローカル+Z方向。
                rotate.y = -std::atan2(direction.x, direction.z);
            }
            if (entryHeadFacingWeight_ > 0.0f && player_ != nullptr) {
                const Vector3 toPlayer = player_->GetTranslate() - segment.position;
                const float playerPitch = -std::atan2(toPlayer.y, std::hypot(toPlayer.x, toPlayer.z));
                const float playerYaw = -std::atan2(toPlayer.x, toPlayer.z);
                rotate.x = MathUtility::LerpAngleRadians(rotate.x, playerPitch, entryHeadFacingWeight_);
                rotate.y = MathUtility::LerpAngleRadians(rotate.y, playerYaw, entryHeadFacingWeight_);
            }
        }

        segment.object->SetScale(scale);
        segment.object->SetRotate(rotate);
        segment.object->SetTranslate(segment.position);
        segment.object->SetColor(color);
        segment.object->Update();
    }
    if (headEye_ && !segments_.empty() && segments_[0].object) {
        // コアは頭に固定し、頭の姿勢に追従させる。
        headEye_->SetCustomWorldMatrix(segments_[0].object->GetWorldMatrix());
        headEye_->Update();
    }
}

// 現在表示するモデルや追加パーツを描画する。
void FearWormEnemy::Draw()
{
    if (state_ == BossState::Entry) {
        entryState_.Draw();
    }
    if (GetBossState() != BossState::Wait) {
        for (Segment& segment : segments_) {
            if (state_ == BossState::Entry && segment.position.y + segment.scale.y < entryState_.GetWaterHeight()) {
                continue;
            }
            if (!segment.isAlive) {
                continue;
            }

            if (segment.object == nullptr) {
                continue;
            }

            segment.object->Draw();
            if (segment.isHead && headEye_) { headEye_->Draw(); }
        }
    }

    DrawHeadHpGear();
    DrawBeam();
}

// 頭の外周に置く歯車とHP目盛りを作る。
void FearWormEnemy::InitializeHeadHpGear()
{
    headHpGearFlashSeconds_.fill(0.0f);
    headShieldGearFlashSeconds_.fill(0.0f);
    ModelManager* models = ModelManager::GetInstance();
    Model* frameModel = models->Load("Boss/FearWorm/HpGear/Frame.obj");
    Model* halfFrameModel = models->Load("Boss/FearWorm/HpGear/FrameHalf.obj");
    Model* segmentModel = models->Load("Boss/FearWorm/HpGear/HpSegment.obj");
    Model* shieldModel = models->Load("Boss/FearWorm/HpGear/ShieldSegment.obj");
    const auto createObject = [](Model* model, bool lighting) {
        auto object = std::make_unique<Object3d>();
        object->Initialize(Object3dManager::GetInstance());
        object->SetModel(model);
        object->SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
        object->SetEnableLighting(lighting);
        object->SetCastShadow(false);
        object->SetReceiveShadow(false);
        object->SetSurfaceProperties(kGearSurfaceRoughness, kGearSurfaceMetallic, kGearSurfaceSpecularStrength);
        return object;
    };
    constexpr Vector4 kGearColor { 0.56f, 0.38f, 0.18f, 1.0f };
    headHpGearFrame_ = createObject(frameModel, true);
    headHpGearFrame_->SetColor(kGearColor);
    for (auto& half : headHpGearFrameHalves_) {
        half = createObject(halfFrameModel, true);
        half->SetColor(kGearColor);
    }
    for (auto& segment : headHpGearSegments_) {
        segment = createObject(segmentModel, false);
    }
    for (auto& segment : headShieldGearSegments_) {
        segment = createObject(shieldModel, false);
    }
}

Matrix4x4 FearWormEnemy::CalculateHeadHpGearWorld(float recoil) const
{
    // モデルの表を頭の正面(+Z)へ向け、頭の拡大率を基準サイズに換算する。
    constexpr float kHpGearScale = 1.4f;
    const float scale = kHpGearScale / (BossConfigLoader::Get().fearWorm.core.headScale * headHitScale_);
    const Matrix4x4 local = MatrixMath::MakeAffineMatrix(
        Vector3 { scale, scale, scale }, Vector3 { 0.0f, std::numbers::pi_v<float>, 0.0f },
        Vector3 { 0.0f, 0.0f, -recoil * scale });
    return MatrixMath::Multiply(local, segments_[0].object->GetWorldMatrix());
}

// 頭の姿勢に追従し、内側にHP、外側にシールドを表示する。
void FearWormEnemy::DrawHeadHpGear()
{
    if ((state_ != BossState::Entry && state_ != BossState::Battle) || IsDead() || segments_.empty()
        || !segments_[0].isAlive || !segments_[0].object || !headHpGearFrame_) { return; }
    const bool isEntering = state_ == BossState::Entry;
    if (isEntering && entryState_.GetHeadTurnProgress() < 1.0f) { return; }
    Camera* camera = Object3dManager::GetInstance()->GetDefaultCamera();
    if (camera == nullptr) { return; }

    constexpr float kGearRecoilSeconds = 0.18f;
    float recoil = 0.0f;
    if (isEntering && entryState_.HasJoinedGear()) {
        const float impactProgress = Easing::Clamp01(entryState_.GetGearJoinedSeconds() / kGearRecoilSeconds);
        recoil = kGearJoinRecoilAmplitude * std::sin(std::numbers::pi_v<float> * impactProgress) * (1.0f - impactProgress);
    }
    const Matrix4x4 world = CalculateHeadHpGearWorld(recoil);
    const auto drawFrame = [camera](Object3d& frame, const Matrix4x4& matrix) {
        frame.SetCamera(camera);
        frame.SetCustomWorldMatrix(matrix);
        frame.Update();
        frame.Draw();
    };
    const float joinProgress = entryState_.GetGearJoinProgress();
    if (isEntering && joinProgress < 1.0f) {
        const float eased = joinProgress * joinProgress;
        const float separation = kGearHalfMaxSeparation * (1.0f - eased);
        for (size_t index = 0; index < headHpGearFrameHalves_.size(); ++index) {
            const float angle = static_cast<float>(index) * std::numbers::pi_v<float>;
            const float offset = index == 0 ? -separation : separation;
            const Matrix4x4 halfTransform = MatrixMath::MakeAffineMatrix(
                Vector3 { 1.0f, 1.0f, 1.0f }, Vector3 { 0.0f, 0.0f, angle }, Vector3 { offset, 0.0f, 0.0f });
            drawFrame(*headHpGearFrameHalves_[index], MatrixMath::Multiply(halfTransform, world));
        }
        return;
    }
    drawFrame(*headHpGearFrame_, MatrixMath::Multiply(MatrixMath::MakeRotateZMatrix(headHpGearSpinRadians_), world));

    const auto drawGauge = [&](auto& objects, const auto& flashes, float fraction, const Vector3& light) {
        const float filledSegments = Easing::Clamp01(fraction)
            * static_cast<float>(kHeadHpGearSegmentCount);
        for (size_t index = 0; index < objects.size(); ++index) {
            Object3d& segment = *objects[index];
            const float fill = Easing::Clamp01(filledSegments - static_cast<float>(index));
            Vector4 color { kGearGaugeBaseRgb.x + light.x * fill, kGearGaugeBaseRgb.y + light.y * fill,
                kGearGaugeBaseRgb.z + light.z * fill, 1.0f };
            const float flash = flashes[index] / kHeadHpGearFlashDurationSeconds;
            constexpr float kDamageFlashBoost = 2.0f;
            color.x += flash * kGearDamageFlashRgbScale.x * kDamageFlashBoost;
            color.y += flash * kGearDamageFlashRgbScale.y * kDamageFlashBoost;
            color.z += flash * kGearDamageFlashRgbScale.z * kDamageFlashBoost;
            const float angle = -2.0f * std::numbers::pi_v<float>
                * static_cast<float>(index) / static_cast<float>(kHeadHpGearSegmentCount);
            segment.SetCamera(camera);
            segment.SetColor(color);
            segment.SetCustomWorldMatrix(MatrixMath::Multiply(MatrixMath::MakeRotateZMatrix(angle), world));
            segment.Update();
            segment.Draw();
        }
    };
    const float fillProgress = isEntering ? entryState_.GetGearFillProgress() : 1.0f;
    drawGauge(headHpGearSegments_, headHpGearFlashSeconds_, GetHeadHpFraction() * fillProgress, kHeadHpGearLightRgb);
    drawGauge(headShieldGearSegments_, headShieldGearFlashSeconds_, GetBodyHpFraction() * fillProgress, kHeadShieldGearLightRgb);
}

// 影を落とす対象のモデルを、影用の描画処理へ渡す。
void FearWormEnemy::DrawShadow(ShadowMapRenderer& renderer)
{
    if (GetBossState() == BossState::Wait) { return; }
    for (Segment& segment : segments_) {
        if (state_ == BossState::Entry && segment.position.y < entryState_.GetWaterHeight()) { continue; }
        if (segment.isAlive && segment.object != nullptr) { segment.object->DrawShadow(renderer); }
    }
}

// 描画対象をレイトレーシング用のシーンへ登録する。
void FearWormEnemy::SubmitRaytracing(DxrRenderer& renderer) {
    if (GetBossState() == BossState::Wait) { return; }
    for (const Segment& segment : segments_) {
        if (state_ == BossState::Entry && segment.position.y < entryState_.GetWaterHeight()) { continue; }
        if (segment.isAlive && segment.object) { segment.object->SubmitRaytracing(renderer); }
    }
    battleState_.SubmitRaytracing(*this, renderer);
}

// 現在存在する部位の位置と半径を、衝突判定用の一覧へ書き出す。
void FearWormEnemy::GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const
{
    if (GetBossState() == BossState::Wait || GetBossState() == BossState::Entry) {
        return;
    }

    // 生存中の部位だけを当たり判定として登録する。
    for (size_t index = 0; index < segments_.size(); index = index + 1) {
        const Segment& segment = segments_[index];

        if (!segment.isAlive) {
            continue;
        }

        EnemyCollisionPart part { };
        part.position = segment.position;
        part.radius = segment.radius;
        part.partIndex = static_cast<int32_t>(index);

        parts.push_back(part);
    }
}

// 部位が生存し、現在の状態でダメージを受けられるかを調べる。
bool FearWormEnemy::IsCollisionPartDamageable(int32_t partIndex) const
{
    if (state_ != BossState::Battle) { return false; }
    // 範囲外または破壊済みの部位にはダメージを通さない。
    if (!IsValidSegmentIndex(partIndex)) {
        return false;
    }

    const Segment& segment = segments_[partIndex];
    if (!segment.isAlive) {
        return false;
    }

    // 胴体が残っている間と、全壊後の威圧が終わるまでは頭部を守る。
    if (segment.isHead && !IsHeadVulnerable()) {
        return false;
    }

    return true;
}

// 命中した部位のHPを減らし、破壊や頭の弱点状態の変化を反映する。
void FearWormEnemy::ApplyDamageToPart(int32_t partIndex, float damage)
{
    if (IsDead() || !std::isfinite(damage) || damage <= 0.0f) { return; }
    if (!IsValidSegmentIndex(partIndex)) {
        return;
    }

    // ダメージ無効の部位ならガード演出だけを出す。
    if (!IsCollisionPartDamageable(partIndex)) {
        OnCollisionPartGuarded(partIndex, segments_[partIndex].position);
        return;
    }

    // HPを減らし、まだ残っていれば被弾表示だけ更新する。
    Segment& segment = segments_[partIndex];
    const float previousFraction = segment.isHead ? GetHeadHpFraction() : GetBodyHpFraction();
    segment.hp -= damage;
    const float currentFraction = segment.isHead ? GetHeadHpFraction() : GetBodyHpFraction();
    auto& flashes = segment.isHead ? headHpGearFlashSeconds_ : headShieldGearFlashSeconds_;
    const float previousFill = previousFraction * static_cast<float>(flashes.size());
    const float currentFill = currentFraction * static_cast<float>(flashes.size());
    for (size_t index = 0; index < flashes.size(); ++index) {
        const float start = static_cast<float>(index);
        // ダメージで失われた範囲と重なる目盛りだけを発光させる。
        if ((std::min)(previousFill, start + 1.0f) > (std::max)(currentFill, start)) {
            flashes[index] = kHeadHpGearFlashDurationSeconds;
        }
    }
    segment.hitFlashTimer = kDamageHitFlashDuration;
    segment.hitScale_.Start();

    if (segment.hp > 0.0f) {
        return;
    }

    // 頭部のHPが尽きた場合はボス撃破へ移行する。
    if (segment.isHead) {
        SetDead(true);
        return;
    }

    // 胴体の場合は対象部位だけを破壊する。
    segment.isAlive = false;
    PlayBodyBreakEffect(segment.position);
}

// ダメージを防いだ部位に、ガードされたことが分かる演出を出す。
void FearWormEnemy::OnCollisionPartGuarded(int32_t partIndex, const Vector3& position)
{
    if (!IsValidSegmentIndex(partIndex)) {
        return;
    }

    // 対象部位を短時間点滅させ、命中位置にガード演出を出す。
    segments_[partIndex].hitFlashTimer = kGuardHitFlashDuration;
    PlayHeadGuardEffect(position);
}

// 胴体が破壊された位置に、破片や爆発の演出を出す。
void FearWormEnemy::PlayBodyBreakEffect(const Vector3& position)
{
    EffectManager::GetInstance()->PlayEffect("WormBodyBreak", position);
    EffectManager::GetInstance()->PlayEffect("FearWormBodyDebris", position);
}

// 頭が攻撃を防いだ位置へ、ガードのエフェクトを出す。
void FearWormEnemy::PlayHeadGuardEffect(const Vector3& position)
{
    EffectManager::GetInstance()->PlayEffect("WormHeadGuard", position);
}

// 頭の弱点に命中した位置へ、ダメージのエフェクトを出す。
void FearWormEnemy::PlayHeadVulnerableEffect(const Vector3& position)
{
    EffectManager::GetInstance()->PlayEffect("WormHeadVulnerable", position);
}

// 全部位の最大HPに対する生存部位の残りHPの割合を返す。
float FearWormEnemy::HealthRate() const
{
    float currentHealth = 0.0f;
    float maxHealth = 0.0f;

    const auto& fwCore = BossConfigLoader::Get().fearWorm.core;
    // 全部位の最大HPと、生存部位の残りHPを合計する。
    for (const Segment& segment : segments_) {
        if (segment.isHead) {
            maxHealth += fwCore.headHp;
        } else {
            maxHealth += fwCore.bodyHp;
        }

        if (!segment.isAlive) {
            continue;
        }

        if (segment.hp > 0.0f) {
            currentHealth += segment.hp;
        }
    }

    if (maxHealth <= kMinimumHealth) {
        return 0.0f;
    }

    // 最大HPに対する割合を求め、0～1の範囲に収める。
    float healthRate = currentHealth / maxHealth;

    if (healthRate < 0.0f) {
        healthRate = 0.0f;
    }

    if (healthRate > 1.0f) {
        healthRate = 1.0f;
    }

    return healthRate;
}

// 生き残っている胴体部位があるかを確認する。
bool FearWormEnemy::HasAliveBodyParts() const
{
    // 先頭の頭部を除き、生存している胴体を探す。
    for (size_t index = 1; index < segments_.size(); index = index + 1) {
        if (segments_[index].isAlive) {
            return true;
        }
    }

    return false;
}

// 頭部被弾可能の状態かを返す。
bool FearWormEnemy::IsHeadVulnerable() const
{
    return battleState_.beamActionState_.HasCompletedIntimidation() && !HasAliveBodyParts();
}

// 部位番号が配列の有効範囲内かを確認し、範囲外アクセスを防ぐ。
bool FearWormEnemy::IsValidSegmentIndex(int32_t partIndex) const
{
    // 負数と配列末尾より後ろの番号を無効とする。
    if (partIndex < 0) {
        return false;
    }

    if (partIndex >= static_cast<int32_t>(segments_.size())) {
        return false;
    }

    return true;
}

// 頭の残りHPを割合で返し、ボスのHP表示に使う。
float FearWormEnemy::GetHeadHpFraction() const
{
    if (segments_.empty()) {
        return 0.0f;
    }
    return (std::max)(0.0f, segments_[0].hp) / BossConfigLoader::Get().fearWorm.core.headHp;
}

// 胴体HPの残量を割合で返す。
float FearWormEnemy::GetBodyHpFraction() const
{
    if (segments_.size() <= 1) {
        return 0.0f;
    }

    float totalMaxHp = (segments_.size() - 1) * BossConfigLoader::Get().fearWorm.core.bodyHp;
    float currentTotalHp = 0.0f;

    for (size_t index = 1; index < segments_.size(); ++index) {
        if (segments_[index].isAlive) {
            currentTotalHp += (std::max)(0.0f, segments_[index].hp);
        }
    }

    return currentTotalHp / totalMaxHp;
}

// 頭上HPゲージを表示すべき状態かを返す。
bool FearWormEnemy::ShouldShowHpGauge() const
{
    if (IsDead() || segments_.empty() || !segments_[0].isAlive) {
        return false;
    }
    if (state_ == BossState::Battle) {
        return true;
    }
    if (state_ == BossState::Entry) {
        return entryState_.GetHeadTurnProgress() >= 1.0f && entryState_.GetGearJoinProgress() >= 1.0f;
    }
    return false;
}

// 頭上HPゲージの基準となるワールド位置を返す。
Vector3 FearWormEnemy::GetHpGaugeAnchorPosition() const
{
    if (segments_.empty()) {
        return GetPosition();
    }
    const Vector3 headPosition = segments_[0].position;
    return { headPosition.x, headPosition.y + segments_[0].radius + kHpGaugeAnchorExtraHeight, headPosition.z };
}

// 登場演出のゲージ充填割合を返す。
float FearWormEnemy::GetHpGaugeFillProgress() const
{
    return state_ == BossState::Entry ? entryState_.GetGearFillProgress() : 1.0f;
}

// 攻撃対象の位置を返す。
Vector3 FearWormEnemy::GetAttackTargetPosition() const
{
    return player_ != nullptr ? player_->GetTranslate() : Vector3{};
}

// 戦闘中の移動と登場終点に使うレール基準の位置。
Vector3 FearWormEnemy::GetBattleMovementOrigin() const
{
    Vector3 origin = player_ != nullptr ? player_->GetRailBasePosition() : Vector3 {};
    origin.y += BossConfigLoader::Get().fearWorm.core.battleHeightOffset;
    return origin;
}

// 攻撃区間が生存しているかを返す。
bool FearWormEnemy::IsAttackSegmentAlive(size_t index) const
{
    return index < segments_.size() && segments_[index].isAlive;
}

// 攻撃区間の位置を返す。
Vector3 FearWormEnemy::GetAttackSegmentPosition(size_t index) const
{
    return index < segments_.size() ? segments_[index].position : Vector3{};
}

// 攻撃深度を追従する。
void FearWormEnemy::FollowAttackDepth(float targetZ, float speedRate)
{
    if (segments_.empty()) return;
    const float blend = FearWormTiming::CalculateFollowBlend(moveSpeed_ * speedRate,
        TimeManager::GetInstance()->GetDeltaTime());
    segments_[0].position.z += (targetZ - segments_[0].position.z) * blend;
    transform_.translate = segments_[0].position;
}

// 攻撃ビーム当たり判定を確認する。
void FearWormEnemy::CheckAttackBeamCollision(FearWormBeam& beam) const
{
    beam.CheckCollision(player_);
}

// ミサイルの対象を設定する。
void FearWormEnemy::SetMissileTarget(TrackingEnemyBullet& bullet) const
{
    bullet.SetPlayer(player_);
}

// 攻撃弾を出現させる。
void FearWormEnemy::SpawnAttackBullet(std::unique_ptr<EnemyBullet> bullet)
{
    if (player_ == nullptr) { return; }
    const Vector3 toEnemy = GetPosition() - player_->GetTranslate();
    if (IsEnemyAhead(toEnemy, player_->GetFlightForward()) && Vector3Length(toEnemy) <= GetEnemyShootingRange()) {
        AddEnemyBullet(std::move(bullet));
    }
}
