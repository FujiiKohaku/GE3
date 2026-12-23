// 編隊内の担当位置へ移動する敵。編隊の形・進行・射撃を個体ごとに計算する。
#include "App/Game/Enemy/SwarmEnemy/SwarmEnemy.h"
#include "App/Game/Config/EnemySettingsConfig.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Enemy/EnemyShootingRange.h"

#include "App/Game/Enemy/Bullet/Types/SwarmPulseBullet.h"
#include "App/Game/Player/Player.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/math/MathStruct.h"
#include "Engine/Time/TimeManager.h"
#include <cmath>
#include <numbers>

namespace {
// 攻撃タイミング・ロール揺れ定数
constexpr int32_t kInitialAttackDelayCycleCount = 6;
constexpr float kInitialAttackDelaySlotStepSeconds = 0.13f;
constexpr int32_t kStage01ShooterGroupSize = 3;
constexpr int32_t kStage01ShooterSlotRemainder = 1;
constexpr int32_t kAttackIntervalCycleCount = 4;
constexpr float kAttackIntervalSlotStepSeconds = 0.12f;
constexpr float kRollSwingFreq = 4.0f;
constexpr float kRollSwingSlotPhaseStep = 0.25f;
constexpr float kRollSwingAmpRadians = 0.28f;
constexpr float kBulletWavePhaseStep = 0.72f;

// Spiral 編隊定数
constexpr float kSpiralSpinSpeed = 2.4f;
constexpr float kSpiralRadiusX = 4.5f;
constexpr float kSpiralRadiusY = 8.0f;
constexpr float kSpiralDepthZ = 3.0f;

// Wall 編隊定数
constexpr float kWallCenterColumnIndex = 2.5f;
constexpr float kWallSpacingX = 2.5f;
constexpr float kWallSpacingY = 6.0f;
constexpr float kWallWaveFreqZ = 3.0f;
constexpr float kWallWaveAmpZ = 1.2f;

// Glyph 編隊定数
constexpr float kGlyphHalfWidth = 9.0f;
constexpr float kGlyphTopY = 8.0f;
constexpr float kGlyphBottomY = -6.0f;
constexpr float kGlyphHeightSpan = 14.0f;
constexpr float kGlyphWaveFreqY = 3.2f;
constexpr float kGlyphWavePhaseStepY = 0.35f;
constexpr float kGlyphWaveAmpY = 0.45f;
constexpr float kGlyphWaveFreqZ = 2.0f;
constexpr float kGlyphWavePhaseStepZ = 0.22f;
constexpr float kGlyphWaveAmpZ = 1.3f;

// Diamond 編隊定数
constexpr int32_t kDiamondRow0Count = 2;
constexpr int32_t kDiamondRow1Start = 2;
constexpr int32_t kDiamondRow1Count = 4;
constexpr int32_t kDiamondRow2Start = 6;
constexpr int32_t kDiamondRow2Count = 6;
constexpr int32_t kDiamondRow3Start = 12;
constexpr int32_t kDiamondRow3Count = 4;
constexpr int32_t kDiamondRow4Start = 16;
constexpr int32_t kDiamondRow4Count = 2;
constexpr float kDiamondSpacingX = 2.6f;
constexpr float kDiamondTopY = 8.0f;
constexpr float kDiamondSpacingY = 4.0f;
constexpr float kDiamondWaveFreqZ = 2.4f;
constexpr float kDiamondWaveRowPhaseStepZ = 0.6f;
constexpr float kDiamondWaveAmpZ = 0.8f;

// Wave 編隊定数
constexpr float kWaveSlotPhaseStep = 0.72f;
constexpr float kWaveTimeSpeed = 2.8f;
constexpr float kWaveSpacingX = 1.45f;
constexpr float kWaveAmpY = 6.5f;
constexpr float kWaveAmpZ = 2.2f;

// Arrow 編隊定数
constexpr float kArrowBaseOffsetX = -10.0f;
constexpr float kArrowSpanX = 13.0f;
constexpr float kArrowHalfHeightY = 8.0f;
constexpr float kArrowWaveFreqY = 3.0f;
constexpr float kArrowWavePhaseStepY = 0.3f;
constexpr float kArrowWaveAmpY = 0.35f;
constexpr float kArrowWaveFreqZ = 2.2f;
constexpr float kArrowWavePhaseStepZ = 0.2f;
constexpr float kArrowWaveAmpZ = 1.1f;

// 編隊カラー定数
constexpr Vector4 kGlyphArrowFormationColor { 1.0f, 0.25f, 0.82f, 1.0f };
constexpr Vector4 kDiamondFormationColor { 1.0f, 0.82f, 0.18f, 1.0f };
constexpr Vector4 kWaveFormationColor { 0.35f, 1.0f, 0.30f, 1.0f };
constexpr Vector4 kDefaultFormationColor { 0.20f, 0.95f, 1.0f, 1.0f };
}

// 編隊の基準位置・個体番号・進行方向などを記録し、群れの一体として配置する。
void SwarmEnemy::Initialize(
    Model* model,
    Model* bulletModel,
    const Player* player,
    const std::shared_ptr<SwarmGroupState>& groupState,
    SwarmFormationType formationType,
    int32_t slotIndex,
    int32_t travelDirection,
    float baseHeight,
    float forwardDistance,
    float crossingSpeed,
    bool isStage01)
{
    BaseEnemy::Initialize(model);

    bulletModel_ = bulletModel;
    SetPlayer(player);
    groupState_ = groupState;
    formationType_ = formationType;
    slotIndex_ = slotIndex;
    travelDirection_ = travelDirection;
    baseHeight_ = baseHeight;
    forwardDistance_ = forwardDistance;
    crossingSpeed_ = crossingSpeed;
    isStage01_ = isStage01;
    if (player != nullptr) {
        if (isStage01_) {
            baseHeight_ -= player->GetRailBasePosition().y;
        }
        previousPlayerPositionZ_ = player->GetTranslate().z;
        forwardPositionZ_ = previousPlayerPositionZ_ + forwardDistance_;
    }
    const auto& cfg = GetEnemySettingsConfig().swarm;
    SetHealth(cfg.hp);
    transform_.scale = cfg.scale;
    attackTimer_ =
        cfg.initialAttackDelayBaseSeconds +
        static_cast<float>(slotIndex_ % kInitialAttackDelayCycleCount) * kInitialAttackDelaySlotStepSeconds;

    if (isStage01_) {
        // 3機ごとの中央機だけが、横切る間に順番に撃つ。
        constexpr float kFirstShotDelaySeconds = 0.65f;
        constexpr float kShotSpacingSeconds = 0.25f;
        attackTimer_ = kFirstShotDelaySeconds + static_cast<float>(slotIndex_ / kStage01ShooterGroupSize) * kShotSpacingSeconds;
    }

    centerStartX_ = -cfg.startX;
    if (travelDirection_ < 0) {
        centerStartX_ = cfg.startX;
        transform_.rotate.y = std::numbers::pi_v<float>;
    }

    if (object_ != nullptr) {
        object_->SetScale(transform_.scale);
        object_->SetEnableLighting(false);

        baseColor_ = GetFormationColor(formationType_);
        object_->SetColor(baseColor_);
    }

    Move();
    if (object_ != nullptr) {
        object_->SetScale(transform_.scale);
        object_->SetRotate(transform_.rotate);
        object_->SetTranslate(transform_.translate);
        object_->Update();
    }
}

Vector3 SwarmEnemy::PredictDisplacement(float flightSeconds) const
{
    const Player* player = GetPlayer();
    if (!player) { return {}; }
    const Vector3 forward = player->GetFlightForward();
    Vector3 right {1, 0, 0};
    if (isStage01_) { right = Normalize(Cross(Vector3 {0, 1, 0}, forward)); }
    const Vector3 drift = CalculateFormationOffset(formationType_,
        {slotIndex_, travelDirection_, moveTime_ + flightSeconds}) - CalculateFormationOffset();
    const float lateral = static_cast<float>(travelDirection_) * crossingSpeed_ * flightSeconds;
    return right * (lateral + drift.x) + Vector3 {0, drift.y, 0} + forward * drift.z +
        player->GetAutomaticWorldVelocity() * (flightSeconds * GameTiming::kReferenceFramesPerSecond);
}

// 編隊内の移動と射撃を、基底クラスの更新経路で進める。
void SwarmEnemy::Update()
{
    BaseEnemy::Update();
}

// 当たり判定に使うパーツを出力先に追加する。
void SwarmEnemy::GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const
{
    if (isFading_) {
        return;
    }

    EnemyCollisionPart part {};
    part.position = transform_.translate;
    part.radius = GetEnemySettingsConfig().swarm.collisionRadius;
    part.partIndex = 0;
    parts.push_back(part);
}

// 移動処理を進めて位置を更新する。
void SwarmEnemy::Move()
{
    const Player* player = GetPlayer();
    if (player == nullptr) {
        return;
    }

    const auto& cfg = GetEnemySettingsConfig().swarm;
    if (isFading_) {
        fadeTimer_ += TimeManager::GetInstance()->GetDeltaTime();
        float fadeRatio = 1.0f - fadeTimer_ / cfg.fadeOutDurationSeconds;
        if (fadeRatio < 0.0f) {
            fadeRatio = 0.0f;
        }

        if (object_ != nullptr) {
            Vector4 fadeColor = baseColor_;
            fadeColor.w = fadeRatio;
            object_->SetColor(fadeColor);
        }

        if (fadeTimer_ >= cfg.fadeOutDurationSeconds) {
            hasEscaped_ = true;
            SetDead(true);
        }
        return;
    }

    moveTime_ += TimeManager::GetInstance()->GetDeltaTime();

    float centerX = centerStartX_;
    centerX += static_cast<float>(travelDirection_) * crossingSpeed_ * moveTime_;

    Vector3 formationOffset = CalculateFormationOffset();
    const float lateralOffset = centerX + formationOffset.x;
    if (isStage01_) {
        // 海底・遺跡の分岐でも、選んだレールの正面を横切る。
        const Vector3 forward = player->GetFlightForward();
        const Vector3 right = Normalize(Cross(Vector3 {0, 1, 0}, forward));
        transform_.translate = player->GetRailBasePosition() + right * lateralOffset +
            forward * (forwardDistance_ + formationOffset.z);
        transform_.translate.y += baseHeight_ + formationOffset.y;
    } else {
        const float playerPositionZ = player->GetTranslate().z;
        forwardPositionZ_ += playerPositionZ - previousPlayerPositionZ_;
        previousPlayerPositionZ_ = playerPositionZ;
        transform_.translate = { lateralOffset, baseHeight_ + formationOffset.y, forwardPositionZ_ + formationOffset.z };
    }
    transform_.rotate.z =
        std::sin(moveTime_ * kRollSwingFreq + static_cast<float>(slotIndex_) * kRollSwingSlotPhaseStep) * kRollSwingAmpRadians;

    bool passedExit = false;
    if (travelDirection_ > 0 && lateralOffset > cfg.exitX) {
        passedExit = true;
    }
    if (travelDirection_ < 0 && lateralOffset < -cfg.exitX) {
        passedExit = true;
    }

    if (passedExit) {
        isFading_ = true;
        fadeTimer_ = 0.0f;
    }
}

// 外見を変更し、群れの表示に必要な設定を反映する。
void SwarmEnemy::SetAppearance(Model* model)
{
    BaseEnemy::SetAppearance(model);
    // フェードアウト中も、隊形の色で氷のテクスチャを上書きしない。
    baseColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
}

// 攻撃の発動条件を確認し、この敵の攻撃処理を進める。
void SwarmEnemy::Attack()
{
    const Player* player = GetPlayer();
    if (IsDead()) {
        return;
    }
    if (isFading_) {
        return;
    }
    if (player == nullptr || bulletModel_ == nullptr) {
        return;
    }
    const Vector3 toEnemy = transform_.translate - player->GetTranslate();
    if (!IsEnemyAhead(toEnemy, player->GetFlightForward()) || !(Vector3Length(toEnemy) <= kEnemyShootingRange)) {
        return;
    }
    const auto& cfg = GetEnemySettingsConfig().swarm;
    if (isStage01_ && (slotIndex_ % kStage01ShooterGroupSize != kStage01ShooterSlotRemainder || shotsFired_ >= 1)) { return; }
    if (shotsFired_ >= cfg.maximumShots) {
        return;
    }

    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    if (deltaTimeSeconds <= 0.0f) {
        return;
    }
    attackTimer_ -= deltaTimeSeconds;
    if (attackTimer_ > 0.0f) {
        return;
    }

    FireMovingBullet();
    shotsFired_ += 1;
    const float intervalSeconds =
        cfg.attackIntervalBaseSeconds +
        static_cast<float>(slotIndex_ % kAttackIntervalCycleCount) * kAttackIntervalSlotStepSeconds;
    // 発射は1更新1回に制限し、周期の端数だけを次へ引き継ぐ。
    attackTimer_ = intervalSeconds - std::fmod(-attackTimer_, intervalSeconds);
}

// 群れの一体を撃破した際の演出を開始する。
void SwarmEnemy::OnDeath()
{
    if (!groupState_) {
        return;
    }

    groupState_->RecordRemoval(hasEscaped_);
    if (hasEscaped_) { return; }

    BaseEnemy::OnDeath();
}

// 群れの進行方向などをもとに、揺れながら飛ぶ弾を発射する。
void SwarmEnemy::FireMovingBullet()
{
    const Player* player = GetPlayer();
    if (player == nullptr) {
        return;
    }
    if (bulletModel_ == nullptr) {
        return;
    }

    Vector3 targetPosition = player->GetTranslate();

    const float swarmBulletSpeed = GetEnemySettingsConfig().swarm.bulletSpeed;
    // 群れ全体が正確になりすぎないよう、通常弾より控えめに45%先読みする。
    constexpr float kPredictionRatio = 0.45f;
    const float distance = Vector3Length(
        targetPosition - transform_.translate);
    if (swarmBulletSpeed > 0.0f) {
        const float flightFrames = distance / swarmBulletSpeed;
        targetPosition += player->GetAutomaticWorldVelocity() *
            (flightFrames * kPredictionRatio);
    }

    Vector3 direction = Normalize(targetPosition - transform_.translate);
    Vector3 velocity = direction * swarmBulletSpeed;

    std::unique_ptr<SwarmPulseBullet> bullet =
        std::make_unique<SwarmPulseBullet>();
    bullet->Initialize(bulletModel_);
    bullet->SetTranslate(transform_.translate);
    bullet->SetSwarmVelocity(velocity);
    bullet->SetWavePhase(static_cast<float>(slotIndex_) * kBulletWavePhaseStep);

    AddEnemyBullet(std::move(bullet));
    EffectManager::GetInstance()->PlayEffect("WormShotFlash", transform_.translate);
}

// 現在の編隊形状における、この個体の相対位置を求める。
Vector3 SwarmEnemy::CalculateFormationOffset() const
{
    const FormationContext context { slotIndex_, travelDirection_, moveTime_ };
    return CalculateFormationOffset(formationType_, context);
}

// 個体番号を角度へ割り当て、渦状の編隊内の位置を求める。
Vector3 SwarmEnemy::CalculateSpiralOffset(const FormationContext& context)
{
    float slotRate =
        static_cast<float>(context.slotIndex) / static_cast<float>(kSwarmMemberCount);
    float angle = slotRate * std::numbers::pi_v<float> * 2.0f;
    angle += context.elapsedSeconds * kSpiralSpinSpeed;

    Vector3 offset {};
    offset.x = std::cos(angle) * kSpiralRadiusX;
    offset.y = std::sin(angle) * kSpiralRadiusY;
    offset.z = std::sin(angle * 2.0f) * kSpiralDepthZ;
    return offset;
}

// 個体を行と列へ割り当て、壁状の編隊内の位置を求める。
Vector3 SwarmEnemy::CalculateWallOffset(const FormationContext& context)
{
    constexpr int32_t kColumnCount = 6;
    int32_t column = context.slotIndex % kColumnCount;
    int32_t row = context.slotIndex / kColumnCount;

    Vector3 offset {};
    offset.x = (static_cast<float>(column) - kWallCenterColumnIndex) * kWallSpacingX;
    offset.y = (static_cast<float>(row) - 1.0f) * kWallSpacingY;
    offset.z =
        std::sin(context.elapsedSeconds * kWallWaveFreqZ + static_cast<float>(column) * 0.5f) * kWallWaveAmpZ;
    return offset;
}

// 文字や記号を形作る編隊内の位置を求める。
Vector3 SwarmEnemy::CalculateGlyphOffset(const FormationContext& context)
{
    constexpr int32_t kLeftBranchCount = 9;
    Vector3 offset {};
    float branchRate = 0.0f;

    if (context.slotIndex < kLeftBranchCount) {
        branchRate =
            static_cast<float>(context.slotIndex) /
            static_cast<float>(kLeftBranchCount - 1);
        offset.x = -kGlyphHalfWidth + branchRate * kGlyphHalfWidth;
        offset.y = kGlyphTopY - branchRate * kGlyphHeightSpan;
    } else {
        int32_t rightIndex = context.slotIndex - kLeftBranchCount;
        branchRate =
            static_cast<float>(rightIndex) /
            static_cast<float>(kSwarmMemberCount - kLeftBranchCount - 1);
        offset.x = branchRate * kGlyphHalfWidth;
        offset.y = kGlyphBottomY + branchRate * kGlyphHeightSpan;
    }

    offset.y +=
        std::sin(context.elapsedSeconds * kGlyphWaveFreqY + static_cast<float>(context.slotIndex) * kGlyphWavePhaseStepY) *
        kGlyphWaveAmpY;
    offset.z =
        std::cos(context.elapsedSeconds * kGlyphWaveFreqZ + static_cast<float>(context.slotIndex) * kGlyphWavePhaseStepZ) *
        kGlyphWaveAmpZ;
    return offset;
}

// 菱形に広がる編隊内の位置を求める。
Vector3 SwarmEnemy::CalculateDiamondOffset(const FormationContext& context)
{
    int32_t row = 0;
    int32_t indexInRow = context.slotIndex;
    int32_t rowCount = kDiamondRow0Count;

    if (context.slotIndex >= kDiamondRow1Start && context.slotIndex < kDiamondRow2Start) {
        row = 1;
        indexInRow = context.slotIndex - kDiamondRow1Start;
        rowCount = kDiamondRow1Count;
    }
    if (context.slotIndex >= kDiamondRow2Start && context.slotIndex < kDiamondRow3Start) {
        row = 2;
        indexInRow = context.slotIndex - kDiamondRow2Start;
        rowCount = kDiamondRow2Count;
    }
    if (context.slotIndex >= kDiamondRow3Start && context.slotIndex < kDiamondRow4Start) {
        row = 3;
        indexInRow = context.slotIndex - kDiamondRow3Start;
        rowCount = kDiamondRow3Count;
    }
    if (context.slotIndex >= kDiamondRow4Start) {
        row = 4;
        indexInRow = context.slotIndex - kDiamondRow4Start;
        rowCount = kDiamondRow4Count;
    }

    Vector3 offset {};
    offset.x =
        (static_cast<float>(indexInRow) -
         static_cast<float>(rowCount - 1) * 0.5f) *
        kDiamondSpacingX;
    offset.y = kDiamondTopY - static_cast<float>(row) * kDiamondSpacingY;
    offset.z =
        std::sin(context.elapsedSeconds * kDiamondWaveFreqZ + static_cast<float>(row) * kDiamondWaveRowPhaseStepZ) *
        kDiamondWaveAmpZ;
    return offset;
}

// 波状に並ぶ編隊内の位置を求める。
Vector3 SwarmEnemy::CalculateWaveOffset(const FormationContext& context)
{
    float slotCenter =
        static_cast<float>(context.slotIndex) -
        static_cast<float>(kSwarmMemberCount - 1) * 0.5f;
    float wavePhase =
        static_cast<float>(context.slotIndex) * kWaveSlotPhaseStep +
        context.elapsedSeconds * kWaveTimeSpeed;

    Vector3 offset {};
    offset.x = slotCenter * kWaveSpacingX;
    offset.y = std::sin(wavePhase) * kWaveAmpY;
    offset.z = std::cos(wavePhase) * kWaveAmpZ;
    return offset;
}

// 矢印状に並ぶ編隊内の位置を求める。
Vector3 SwarmEnemy::CalculateArrowOffset(const FormationContext& context)
{
    constexpr int32_t kWingCount = 9;
    int32_t wingIndex = context.slotIndex;
    float verticalDirection = 1.0f;

    if (context.slotIndex >= kWingCount) {
        wingIndex = context.slotIndex - kWingCount;
        verticalDirection = -1.0f;
    }

    float wingRate =
        static_cast<float>(wingIndex) /
        static_cast<float>(kWingCount - 1);

    Vector3 offset {};
    offset.x =
        static_cast<float>(context.travelDirection) *
        (kArrowBaseOffsetX + wingRate * kArrowSpanX);
    offset.y = verticalDirection * (kArrowHalfHeightY - wingRate * kArrowHalfHeightY);
    offset.y +=
        std::sin(context.elapsedSeconds * kArrowWaveFreqY + static_cast<float>(context.slotIndex) * kArrowWavePhaseStepY) *
        kArrowWaveAmpY;
    offset.z =
        std::cos(context.elapsedSeconds * kArrowWaveFreqZ + static_cast<float>(context.slotIndex) * kArrowWavePhaseStepZ) *
        kArrowWaveAmpZ;
    return offset;
}

// 現在の編隊形状における、この個体の相対位置を求める。
Vector3 SwarmEnemy::CalculateFormationOffset(SwarmFormationType type, const FormationContext& context)
{
    switch (type) {
    case SwarmFormationType::Wall: return CalculateWallOffset(context);
    case SwarmFormationType::Glyph: return CalculateGlyphOffset(context);
    case SwarmFormationType::Diamond: return CalculateDiamondOffset(context);
    case SwarmFormationType::Wave: return CalculateWaveOffset(context);
    case SwarmFormationType::Arrow: return CalculateArrowOffset(context);
    case SwarmFormationType::Spiral:
    default: return CalculateSpiralOffset(context);
    }
}

// 編隊の種類に対応する表示色を返す。
Vector4 SwarmEnemy::GetFormationColor(SwarmFormationType type)
{
    switch (type) {
    case SwarmFormationType::Glyph:
    case SwarmFormationType::Arrow: return kGlyphArrowFormationColor;
    case SwarmFormationType::Diamond: return kDiamondFormationColor;
    case SwarmFormationType::Wave: return kWaveFormationColor;
    case SwarmFormationType::Wall:
    case SwarmFormationType::Spiral:
    default: return kDefaultFormationColor;
    }
}
