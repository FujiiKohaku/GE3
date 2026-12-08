#include "App/Scene/Gameplay/GamePlayScene.h"

#include "Engine/3D/OceanSurface.h"
#include "Engine/Logger/Logger.h"
#include <algorithm>
#include <cmath>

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

    StageSettings openingRailSettings;
    openingRailSettings.railControlPoints = opening.railControlPoints;
    openingRailSettings.railHeightRange = stageSettings_.railHeightRange;
    openingRailSettings.floorHeight = stageSettings_.floorHeight;
    auto openingRail = std::make_unique<StageRail>();
    openingRail->Initialize(openingRailSettings);

    const float openingLength = openingRail->GetTotalLength();
    const StageRailPose openingEnd = openingRail->GetPose(openingLength);
    const StageRailPose mainStart = stageRail_->GetPose(0.0f);
    if (!std::isfinite(openingLength) || opening.retreatDistance >= openingLength ||
        Vector3Length(openingEnd.position - mainStart.position) > kOpeningJoinPositionTolerance ||
        Dot(openingEnd.forward, mainStart.forward) < kOpeningJoinMinimumForwardDot) {
        Logger::Warning("[StageOpening] Opening rail must reach the main rail with an aligned heading");
        return;
    }

    mainRailAfterOpening_ = std::move(stageRail_);
    stageRail_ = std::move(openingRail);
    mainEnemiesAfterOpening_.swap(enemies_);
    for (const auto& enemy : mainEnemiesAfterOpening_) {
        enemy->PreparePlacementVisual();
    }
    isStageOpeningRetreating_ = false;
    railDistance_ = 0.0f;
    player_->SetStageRail(*stageRail_);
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
        const float mainLength = (std::max)(stageSettings_.railLength, mainRailAfterOpening_->GetTotalLength());
        stageFloor_.ExtendToRailLength(mainLength, camera_->GetFarClip());
    }

    ConfigureBossEncounter(stageSettings_.bossType, opening.bossSpawnDistance, opening.bossPosition, false);
    stageObjectiveBanner_.Initialize(stageSettings_.name, "操舵で攻撃をかわし、照準を合わせて応戦せよ");
    Logger::Log("[StageOpening] Opening encounter started");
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
}

// ステージオープニング撤退を開始する。
void GamePlayScene::BeginStageOpeningRetreat()
{
    isStageOpeningRetreating_ = true;
    ClearStageOpeningCombat();
    ConfigureBossEncounter("None", 0.0f, {}, false);
    stageObjectiveBanner_.Initialize(stageSettings_.name, "離脱ルートを通り、本隊と合流せよ");
    Logger::Log("[StageOpening] Breaking off the opening encounter");
}

// ステージオープニングを完了する。
void GamePlayScene::FinishStageOpening()
{
    if (IsConnectedTrainingActive()) { FinishConnectedTraining(); }
    connectedTrainingObjects_.clear();
    ClearStageOpeningCombat();
    stageRail_.swap(mainRailAfterOpening_);
    player_->SetStageRail(*stageRail_);
    railDistance_ = 0.0f;
    player_->RefreshRailFrame(railDistance_);
    ConfigureBossEncounter(stageSettings_.bossType, stageSettings_.bossSpawnDistance,
        stageSettings_.bossPosition, stageSettings_.bossRailAutoExtension);
    mainRailAfterOpening_.reset();
    mainEnemiesAfterOpening_.swap(enemies_);
    isStageOpeningRetreating_ = false;
    ConfigureMainGameplayCamera();
    InitializeStageObjectiveBanner();
    Logger::Log("[StageOpening] Rejoined the main rail at the original start");
}
