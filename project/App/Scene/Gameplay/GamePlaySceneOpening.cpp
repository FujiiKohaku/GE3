#include "App/Scene/Gameplay/GamePlayScene.h"

#include "App/Game/Boss/Encounter/BossEncounterController.h"
#include "App/Game/Enemy/BaseEnemy.h"
#include "Engine/Camera/Camera.h"
#include "Engine/3D/OceanSurface.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Time/TimeManager.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr float kOpeningJoinPositionTolerance = 0.1f;
constexpr float kOpeningJoinMinimumForwardDot = 0.995f;
constexpr float kOpeningEnemyViewDistance = 650.0f;
}

// ボス遭遇に設定を反映する。
void GamePlayScene::ConfigureBossEncounter(const std::string& bossType, float spawnDistance,
    const Vector3& spawnPosition, bool shouldExtendRail)
{
    bossController_->Initialize(bossType, spawnDistance, spawnPosition, enemyBulletModel_,
        player_.get(), camera_.get(), &stageRail_->GetMainRail(), shouldExtendRail,
        stageSettings_.bossRailExtensionBuffer, stageSettings_.floorHeight);
    bossController_->ConfigurePresentation(bossSpotLightHandle_, bossPointLightHandle_, stageId_ == "stage03");
}

// ステージオープニングを開始する。
void GamePlayScene::BeginStageOpening()
{
    const StageOpeningSettings& opening = stageSettings_.opening;
    if (stageSettings_.allRangeMode || opening.railControlPoints.empty() || stageSettings_.bossType == "None") {
        return;
    }

    Rail openingRail;
    openingRail.Initialize();
    for (const Vector3& point : opening.railControlPoints) { openingRail.AddPoint(point); }
    const float openingLength = openingRail.GetTotalLength();
    const Vector3 openingEnd = openingRail.GetPositionByDistance(openingLength);
    const Vector3 openingForward = Normalize(openingEnd - openingRail.GetPositionByDistance(
        openingLength - StageRail::kDefaultDirectionSampleDistance));
    const StageRailPose mainStart = stageRail_->GetPose(0.0f);
    if (!std::isfinite(openingLength) || opening.retreatDistance >= openingLength ||
        Vector3Length(openingEnd - mainStart.position) > kOpeningJoinPositionTolerance ||
        Dot(openingForward, mainStart.forward) < kOpeningJoinMinimumForwardDot) {
        Logger::Warning("[StageOpening] Opening rail must reach the main rail with an aligned heading");
        return;
    }

    stageRail_->SetOpeningRail(std::move(openingRail), opening.bossSpawnDistance,
        opening.shieldPracticeDistance, opening.retreatDistance);
    isStageOpeningActive_ = true;
    mainEnemiesAfterOpening_.swap(enemies_);
    for (const auto& enemy : mainEnemiesAfterOpening_) {
        enemy->PreparePlacementVisual();
    }
    isStageOpeningRetreating_ = false;
    railDistance_ = stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate);
    const StageRailPose start = player_->WarpToRail(railDistance_);
    player_->SetRotate({ 0.0f, -std::atan2(start.forward.x, start.forward.z), 0.0f });
    gameplayCamera_.Configure({}, false, {});

    // 本編の海面を手前へ広げ、冒頭のレールとボスの足元を覆う。
    if (OceanSurface* oceanSurface = stageFloor_.GetOceanSurface()) {
        float firstRailZ = start.position.z;
        for (const Vector3& point : opening.railControlPoints) {
            firstRailZ = (std::min)(firstRailZ, point.z);
        }
        oceanSurface->SetStartZ((std::min)(oceanSurface->GetStartZ(), firstRailZ - camera_->GetFarClip()));
        const float mainLength = (std::max)(stageSettings_.railLength, stageRail_->GetTotalLength());
        stageFloor_.ExtendToRailLength(mainLength, camera_->GetFarClip());
    }

    // 導入QTE区間ではボスを登場させず、シールドQTE→ホーミングQTEで前衛編隊を突破する。
    ConfigureBossEncounter("None", 0.0f, {}, false);
    ResetOpeningQteState();
    openingQtePhase_ = OpeningQtePhase::ShieldPending;
    stageObjectiveBanner_.Initialize(stageSettings_.name, "シールド防御とホーミングで前衛編隊を突破せよ");
    Logger::Log("[StageOpening] Opening QTE encounter started (boss disabled)");
}

// 描画オープニング敵が必要かを返す。
bool GamePlayScene::ShouldDrawOpeningEnemy(const BaseEnemy& enemy) const
{
    const Vector3 offset = enemy.GetPosition() - camera_->GetTranslate();
    return Dot(offset, offset) <= kOpeningEnemyViewDistance * kOpeningEnemyViewDistance;
}

// ステージオープニング戦闘を消去する。
void GamePlayScene::ClearStageOpeningCombat()
{
    player_->ClearHomingTargets();
    gameplayCollisionSystem_->SyncRaycastTargets(enemies_, nullptr);
    enemyBulletManager_.Clear();
    openingQteFormationEnemies_.clear();
}

// ステージオープニング撤退を開始する。
void GamePlayScene::BeginStageOpeningRetreat()
{
    isStageOpeningRetreating_ = true;
    ClearStageOpeningCombat();
    ConfigureBossEncounter("None", 0.0f, {}, false);
    stageObjectiveBanner_.Initialize(stageSettings_.name, "前衛編隊を突破、本海域へ突入せよ");
    Logger::Log("[StageOpening] Breaking off the opening encounter");
}

// ステージオープニングを完了する。
void GamePlayScene::FinishStageOpening()
{
    if (IsConnectedTrainingActive()) { FinishConnectedTraining(); }
    connectedTrainingObjects_.clear();
    ClearStageOpeningCombat();
    railDistance_ = stageRail_->GetMarkerDistance(StageRailMarker::Stage01Start);
    player_->RefreshRailFrame(railDistance_);
    ConfigureBossEncounter(stageSettings_.bossType, stageSettings_.bossSpawnDistance,
        stageSettings_.bossPosition, stageSettings_.bossRailAutoExtension);
    isStageOpeningActive_ = false;
    ResetOpeningQteState();
    mainEnemiesAfterOpening_.swap(enemies_);
    isStageOpeningRetreating_ = false;
    ConfigureMainGameplayCamera();
    InitializeStageObjectiveBanner();
    Logger::Log("[StageOpening] Rejoined the main rail at the original start");
}
