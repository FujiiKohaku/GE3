#include "EnemySpawner.h"

#include "App/Game/Enemy/ArmoredEnemy/ArmoredEnemy.h"
#include "App/Game/Enemy/DashEnemy/DashEnemy.h"
#include "App/Game/Enemy/LoopEnemy/LoopEnemy.h"
#include "App/Game/Enemy/MoveEnemy/MoveEnemy.h"
#include "App/Game/Enemy/PaceEnemy/PaceEnemy.h"
#include "App/Game/Enemy/PaintEnemy/PaintShooterEnemy.h"
#include "App/Game/Enemy/StrafeEnemy/StrafeEnemy.h"
#include "App/Game/Enemy/SwarmEnemy/SwarmEnemy.h"
#include "App/Game/Enemy/TurretEnemy/TurretEnemy.h"
#include "App/Game/Player/Player.h"
#include "App/Game/Stage/EnemyAppearanceParts.h"
#include "App/Game/Stage/EnemyAppearanceTable.h"
#include "Engine/3D/ModelManager.h"
#include <algorithm>
#include <iterator>
#include <utility>

namespace {
constexpr float kSwarmRailHeightOffset = 2.0f;
constexpr float kSwarmFallbackHeight = 2.0f;
constexpr float kFallbackEnemySwayAmplitude = 8.0f;
constexpr float kFallbackEnemyMoveSpeed = 2.0f;
constexpr SwarmFormationType kSwarmFormations[] = {
    SwarmFormationType::Spiral,
    SwarmFormationType::Wall,
    SwarmFormationType::Glyph,
    SwarmFormationType::Diamond,
    SwarmFormationType::Wave,
    SwarmFormationType::Arrow
};
}

// 敵Spawnerを初期化する。
void EnemySpawner::Initialize(const std::string& stageId, Model* enemyModel, Model* enemyBulletModel, Player* player)
{
    stageId_ = stageId;
    enemyModel_ = enemyModel;
    enemyBulletModel_ = enemyBulletModel;
    player_ = player;
    nextSwarmWaveIndex_ = 0;
    normalEnemyLevels_.Load();
}

// レベル敵を出現させる。
void EnemySpawner::SpawnLevelEnemy(const LevelData::ObjectData& placement, EnemyList& enemies) const
{
    if (placement.fileName == "LoopEnemy") {
        SpawnLoopEnemies(placement.translation, placement.rotation, placement.loopEnemy, enemies);
    } else if (placement.fileName == "PaceEnemy") {
        SpawnPaceEnemy(placement.translation, placement.rotation, placement.paceEnemy, placement.enemyLevel, enemies);
    } else if (placement.fileName == "TurretEnemy") {
        SpawnTurretEnemy(placement.translation, placement.rotation, placement.enemyLevel, enemies);
    } else if (placement.fileName == "DASHENEMY") {
        SpawnDashEnemy(placement.translation, placement.dashEnemy, enemies);
    } else if (placement.fileName == "StrafeEnemy") {
        SpawnStrafeEnemy(placement.translation, placement.rotation, placement.strafeEnemy, placement.enemyLevel, enemies);
    } else if (placement.fileName == "MoveEnemy") {
        std::unique_ptr<MoveEnemy> enemy = std::make_unique<MoveEnemy>();
        enemy->Initialize(enemyModel_, enemyBulletModel_, player_);
        enemy->SetPosition(placement.translation);
        enemy->SetRotate(placement.rotation);

        enemy->SetMovePattern(MovePattern::LeftRight);
        enemy->SetAmplitude(kFallbackEnemySwayAmplitude);
        enemy->SetMoveSpeed(kFallbackEnemyMoveSpeed);

        if (placement.patrolRoute.exists) {
            enemy->SetPatrolWaypoints(placement.patrolRoute.waypoints);
        }

        ConfigureEnemyAppearance(*enemy);
        enemies.push_back(std::move(enemy));
    } else if (placement.fileName == "ArmoredEnemy") {
        std::unique_ptr<ArmoredEnemy> enemy =
            std::make_unique<ArmoredEnemy>();
        enemy->Initialize(
            enemyModel_,
            enemyBulletModel_,
            player_);
        enemy->SetPosition(placement.translation);
        enemy->SetRotate(placement.rotation);

        if (placement.patrolRoute.exists) {
            enemy->SetPatrolWaypoints(
                placement.patrolRoute.waypoints);
        }

        ConfigureEnemyAppearance(*enemy);
        enemies.push_back(std::move(enemy));
    } else {
        std::unique_ptr<NormalEnemy> enemy = std::make_unique<NormalEnemy>();
        enemy->Initialize(enemyModel_, enemyBulletModel_, player_);
        enemy->ApplySettings(normalEnemyLevels_.GetSettings(placement.enemyLevel));
        enemy->SetPosition(placement.translation);
        enemy->SetRotate(placement.rotation);

        if (placement.patrolRoute.exists) {
            enemy->SetPatrolWaypoints(placement.patrolRoute.waypoints);
        }

        ConfigureEnemyAppearance(*enemy);
        enemies.push_back(std::move(enemy));
    }
}

// ペイント敵を出現させる。
void EnemySpawner::SpawnPaintEnemy(const Vector3& position, EnemyList& enemies) const
{
    auto enemy = std::make_unique<PaintShooterEnemy>();
    enemy->Initialize(enemyModel_, enemyBulletModel_, player_);
    enemy->SetPosition(position);
    ConfigureEnemyAppearance(*enemy);
    enemies.push_back(std::move(enemy));
}

// 群れ波を更新する。
void EnemySpawner::UpdateSwarmWaves(float railDistance, float railHeight, const std::vector<LevelData::SwarmWaveData>& waves,
    bool isBossSpawned, EnemyList& enemies)
{
    if (player_ == nullptr || player_->IsDead() || isBossSpawned || nextSwarmWaveIndex_ >= waves.size()) {
        return;
    }

    while (nextSwarmWaveIndex_ + 1 < waves.size() &&
        railDistance >= waves[nextSwarmWaveIndex_ + 1].distance &&
        waves[nextSwarmWaveIndex_].distance < waves[nextSwarmWaveIndex_ + 1].distance) {
        ++nextSwarmWaveIndex_;
    }
    const auto& wave = waves[nextSwarmWaveIndex_];
    if (railDistance < wave.distance) {
        return;
    }

    const size_t formationIndex = wave.formation < 0
        ? nextSwarmWaveIndex_ % std::size(kSwarmFormations) : static_cast<size_t>(wave.formation);
    const SwarmFormationType formationType = kSwarmFormations[formationIndex];
    const int32_t travelDirection = wave.direction != 0 ? wave.direction : (nextSwarmWaveIndex_ % 2 == 0 ? 1 : -1);
    float swarmHeight = kSwarmFallbackHeight;
    if (stageId_ == "stage01") {
        swarmHeight = railHeight + kSwarmRailHeightOffset;
    }
    SpawnSwarmWave(formationType, travelDirection, swarmHeight + wave.heightOffset, wave, enemies);
    ++nextSwarmWaveIndex_;
}

// 群れ波後のワープを同期する。
void EnemySpawner::SyncSwarmWavesAfterWarp(float railDistance, const std::vector<LevelData::SwarmWaveData>& waves)
{
    nextSwarmWaveIndex_ = static_cast<size_t>(
        std::upper_bound(waves.begin(), waves.end(), railDistance,
            [](float distance, const auto& wave) { return distance < wave.distance; }) - waves.begin());
}

// 群れ波を出現させる。
void EnemySpawner::SpawnSwarmWave(SwarmFormationType formationType, int32_t travelDirection, float swarmHeight,
    const LevelData::SwarmWaveData& wave, EnemyList& enemies) const
{
    if (enemyModel_ == nullptr || enemyBulletModel_ == nullptr) {
        return;
    }

    const auto groupState = std::make_shared<SwarmGroupState>(wave.count);
    for (int32_t slotIndex = 0; slotIndex < wave.count; ++slotIndex) {
        auto enemy = std::make_unique<SwarmEnemy>();
        enemy->Initialize(enemyModel_, enemyBulletModel_, player_, groupState, formationType,
            slotIndex, travelDirection, swarmHeight, wave.forwardDistance, wave.crossingSpeed);
        ConfigureEnemyAppearance(*enemy);
        enemies.push_back(std::move(enemy));
    }
}

// 一つの配置点から、同じ軌道を時間差で飛ぶ編隊を生成する。
void EnemySpawner::SpawnLoopEnemies(const Vector3& position, const Vector3& rotation,
    const LevelData::LoopEnemySpawnData& settings, EnemyList& enemies) const
{
    Model* model = ModelManager::GetInstance()->Load(stageId_ == "stage03"
        ? "Enemy/Frozen/SwarmEnemy.obj" : "Enemy/Ruins/SwarmEnemy.obj");
    for (int enemyIndex = 0; enemyIndex < settings.count; ++enemyIndex) {
        std::unique_ptr<LoopEnemy> enemy = std::make_unique<LoopEnemy>();
        enemy->Initialize(model, enemyBulletModel_, player_);
        enemy->SetPosition(position);
        enemy->SetRotate(rotation);
        enemy->ConfigureFlight(settings.isEnteringFromLeft,
            settings.spawnIntervalSeconds * static_cast<float>(enemyIndex), settings.activationDistance, settings);
        enemies.push_back(std::move(enemy));
    }
}

// 往復敵を出現させる。
void EnemySpawner::SpawnPaceEnemy(const Vector3& position, const Vector3& rotation,
    const LevelData::PaceEnemySpawnData& settings, int enemyLevel, EnemyList& enemies) const
{
    Model* model = ModelManager::GetInstance()->Load(stageId_ == "stage03"
        ? "Enemy/Frozen/NormalEnemy.obj" : "Enemy/Ruins/NormalEnemy.obj");
    std::unique_ptr<PaceEnemy> enemy = std::make_unique<PaceEnemy>();
    enemy->Initialize(model, enemyBulletModel_, player_);
    enemy->ApplySettings(normalEnemyLevels_.GetSettings(enemyLevel));
    enemy->SetRadialShotEnabled(false);
    enemy->SetPosition(position);
    enemy->SetRotate(rotation);
    enemy->ConfigureFlight(settings);
    enemies.push_back(std::move(enemy));
}

// 砲台敵を出現させる。
void EnemySpawner::SpawnTurretEnemy(const Vector3& position, const Vector3& rotation, int enemyLevel, EnemyList& enemies) const
{
    ModelManager* modelManager = ModelManager::GetInstance();
    Model* baseModel = modelManager->Load(kTurretModelPaths[0]);
    Model* yawModel = modelManager->Load(kTurretModelPaths[1]);
    Model* barrelModel = modelManager->Load(kTurretModelPaths[2]);
    std::unique_ptr<TurretEnemy> enemy = std::make_unique<TurretEnemy>();
    enemy->Initialize(baseModel, yawModel, barrelModel, enemyBulletModel_, player_,
        normalEnemyLevels_.GetSettings(enemyLevel));
    enemy->SetPosition(position);
    enemy->SetRotate(rotation);
    enemies.push_back(std::move(enemy));
}

// 突進敵を出現させる。
void EnemySpawner::SpawnDashEnemy(const Vector3& position, const LevelData::DashEnemySpawnData& settings, EnemyList& enemies) const
{
    auto enemy = std::make_unique<DashEnemy>();
    auto* models = ModelManager::GetInstance();
    const char* bodyPath = "Enemy/Ruins/ArmoredEnemy.obj";
    if (stageId_ == "stage01") { bodyPath = "Boss/FearWorm/Head/FearWormHead_0.obj"; }
    if (stageId_ == "stage03") { bodyPath = "Enemy/Frozen/ArmoredEnemy.obj"; }
    enemy->Initialize(models->Load(bodyPath), models->CreateCube("resources/Textures/white.png"), player_, settings);
    enemy->SetPosition(position);
    enemies.push_back(std::move(enemy));
}

// 横移動モデルの経路を返す。
const char* EnemySpawner::GetStrafeModelPath(const std::string& stageId)
{
    return stageId == "stage03" ? "Enemy/Frozen/MoveEnemy.obj" : "Enemy/Ruins/MoveEnemy.obj";
}

// 横移動敵を出現させる。
void EnemySpawner::SpawnStrafeEnemy(const Vector3& position, const Vector3& rotation,
    const LevelData::StrafeEnemySpawnData& settings, int enemyLevel, EnemyList& enemies) const
{
    Model* model = ModelManager::GetInstance()->Load(GetStrafeModelPath(stageId_));
    std::unique_ptr<StrafeEnemy> enemy = std::make_unique<StrafeEnemy>();
    enemy->Initialize(model, enemyBulletModel_, player_, normalEnemyLevels_.GetSettings(enemyLevel));
    enemy->SetPosition(position);
    enemy->SetRotate(rotation);
    enemy->ConfigureFlight(settings);
    enemies.push_back(std::move(enemy));
}

// ステージごとの外見と描画設定を適用する。
void EnemySpawner::ConfigureEnemyAppearance(BaseEnemy& enemy) const
{
    const std::string_view modelPath = FindEnemyAppearance(stageId_, enemy.GetAppearanceId());
    if (modelPath.empty()) return;
    // ModelManagerが共有・キャッシュするため、同じ種類の出現ごとに読み込み直さない。
    Model* model = ModelManager::GetInstance()->Load(std::string(modelPath));
    enemy.SetAppearance(model);
    if (stageId_ == "stage01") {
        enemy.SetAppearanceMaterial("resources/Shaders/3D/Object3D/RuinsEnemy");
        for (const EnemyAppearancePartEntry& part : kEnemyAppearanceParts) {
            if (part.appearance == enemy.GetAppearanceId()) {
                enemy.AddAppearancePart(ModelManager::GetInstance()->Load(std::string(part.model)), part.motion);
            }
        }
        enemy.SetAppearanceTarget(player_->GetTranslate());
    }
}
