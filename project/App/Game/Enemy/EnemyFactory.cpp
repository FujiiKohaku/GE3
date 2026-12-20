// 敵タイプ名から具象エネミーを組み立てる登録型 Factory の実装。
#include "App/Game/Enemy/EnemyFactory.h"

#include "App/Game/Enemy/ArmoredEnemy/ArmoredEnemy.h"
#include "App/Game/Enemy/DashEnemy/DashEnemy.h"
#include "App/Game/Enemy/LoopEnemy/LoopEnemy.h"
#include "App/Game/Enemy/MoveEnemy/MoveEnemy.h"
#include "App/Game/Enemy/NormalEnemy/NormalEnemy.h"
#include "App/Game/Enemy/PaceEnemy/PaceEnemy.h"
#include "App/Game/Enemy/StrafeEnemy/StrafeEnemy.h"
#include "App/Game/Enemy/TurretEnemy/TurretEnemy.h"
#include "App/Game/Stage/NormalEnemyLevelTable.h"
#include "Engine/3D/ModelManager.h"
#include <utility>

namespace {
constexpr float kFallbackEnemySwayAmplitude = 8.0f;
constexpr float kFallbackEnemyMoveSpeed = 2.0f;

// 一つの配置点から、同じ軌道を時間差で飛ぶ編隊を生成する。
void CreateLoopEnemies(const EnemySpawnContext& ctx, const LevelData::ObjectData& placement, EnemyFactory::EnemyList& outEnemies)
{
    Model* model = ModelManager::GetInstance()->Load(ctx.stageId == "stage03"
        ? "Enemy/Frozen/SwarmEnemy.obj" : "Enemy/Ruins/SwarmEnemy.obj");
    const auto& settings = placement.loopEnemy;
    for (int enemyIndex = 0; enemyIndex < settings.count; ++enemyIndex) {
        auto enemy = std::make_unique<LoopEnemy>();
        enemy->Initialize(model, ctx.enemyBulletModel, ctx.player);
        enemy->SetPosition(placement.translation);
        enemy->SetRotate(placement.rotation);
        enemy->ConfigureFlight(settings.isEnteringFromLeft,
            settings.spawnIntervalSeconds * static_cast<float>(enemyIndex), settings.activationDistance, settings);
        outEnemies.push_back(std::move(enemy));
    }
}

void CreatePaceEnemy(const EnemySpawnContext& ctx, const LevelData::ObjectData& placement, EnemyFactory::EnemyList& outEnemies)
{
    Model* model = ModelManager::GetInstance()->Load(ctx.stageId == "stage03"
        ? "Enemy/Frozen/NormalEnemy.obj" : "Enemy/Ruins/NormalEnemy.obj");
    auto enemy = std::make_unique<PaceEnemy>();
    enemy->Initialize(model, ctx.enemyBulletModel, ctx.player);
    enemy->ApplySettings(ctx.levelTable.GetSettings(placement.enemyLevel));
    enemy->SetRadialShotEnabled(false);
    enemy->SetPosition(placement.translation);
    enemy->SetRotate(placement.rotation);
    enemy->ConfigureFlight(placement.paceEnemy);
    outEnemies.push_back(std::move(enemy));
}

void CreateTurretEnemy(const EnemySpawnContext& ctx, const LevelData::ObjectData& placement, EnemyFactory::EnemyList& outEnemies)
{
    ModelManager* modelManager = ModelManager::GetInstance();
    Model* baseModel = modelManager->Load(EnemyFactory::kTurretModelPaths[0]);
    Model* yawModel = modelManager->Load(EnemyFactory::kTurretModelPaths[1]);
    Model* barrelModel = modelManager->Load(EnemyFactory::kTurretModelPaths[2]);
    auto enemy = std::make_unique<TurretEnemy>();
    enemy->Initialize(baseModel, yawModel, barrelModel, ctx.enemyBulletModel, ctx.player,
        ctx.levelTable.GetSettings(placement.enemyLevel));
    enemy->SetPosition(placement.translation);
    enemy->SetRotate(placement.rotation);
    outEnemies.push_back(std::move(enemy));
}

void CreateDashEnemy(const EnemySpawnContext& ctx, const LevelData::ObjectData& placement, EnemyFactory::EnemyList& outEnemies)
{
    auto enemy = std::make_unique<DashEnemy>();
    auto* models = ModelManager::GetInstance();
    const char* bodyPath = "Enemy/Ruins/ArmoredEnemy.obj";
    if (ctx.stageId == "stage01") { bodyPath = "Boss/FearWorm/Head/FearWormHead_0.obj"; }
    if (ctx.stageId == "stage03") { bodyPath = "Enemy/Frozen/ArmoredEnemy.obj"; }
    enemy->Initialize(models->Load(bodyPath), models->CreateCube("resources/Textures/white.png"),
        ctx.player, placement.dashEnemy);
    enemy->SetPosition(placement.translation);
    outEnemies.push_back(std::move(enemy));
}

void CreateStrafeEnemy(const EnemySpawnContext& ctx, const LevelData::ObjectData& placement, EnemyFactory::EnemyList& outEnemies)
{
    Model* model = ModelManager::GetInstance()->Load(EnemyFactory::GetStrafeModelPath(ctx.stageId));
    auto enemy = std::make_unique<StrafeEnemy>();
    enemy->Initialize(model, ctx.enemyBulletModel, ctx.player, ctx.levelTable.GetSettings(placement.enemyLevel));
    enemy->SetPosition(placement.translation);
    enemy->SetRotate(placement.rotation);
    enemy->ConfigureFlight(placement.strafeEnemy);
    outEnemies.push_back(std::move(enemy));
}

void CreateMoveEnemy(const EnemySpawnContext& ctx, const LevelData::ObjectData& placement, EnemyFactory::EnemyList& outEnemies)
{
    auto enemy = std::make_unique<MoveEnemy>();
    enemy->Initialize(ctx.defaultEnemyModel, ctx.enemyBulletModel, ctx.player);
    enemy->SetPosition(placement.translation);
    enemy->SetRotate(placement.rotation);
    enemy->SetMovePattern(MovePattern::LeftRight);
    enemy->SetAmplitude(kFallbackEnemySwayAmplitude);
    enemy->SetMoveSpeed(kFallbackEnemyMoveSpeed);
    if (placement.patrolRoute.exists) {
        enemy->SetPatrolWaypoints(placement.patrolRoute.waypoints);
    }
    if (ctx.configureAppearance) { ctx.configureAppearance(*enemy); }
    outEnemies.push_back(std::move(enemy));
}

void CreateArmoredEnemy(const EnemySpawnContext& ctx, const LevelData::ObjectData& placement, EnemyFactory::EnemyList& outEnemies)
{
    auto enemy = std::make_unique<ArmoredEnemy>();
    enemy->Initialize(ctx.defaultEnemyModel, ctx.enemyBulletModel, ctx.player);
    enemy->SetPosition(placement.translation);
    enemy->SetRotate(placement.rotation);
    if (placement.patrolRoute.exists) {
        enemy->SetPatrolWaypoints(placement.patrolRoute.waypoints);
    }
    if (ctx.configureAppearance) { ctx.configureAppearance(*enemy); }
    outEnemies.push_back(std::move(enemy));
}

void CreateNormalEnemy(const EnemySpawnContext& ctx, const LevelData::ObjectData& placement, EnemyFactory::EnemyList& outEnemies)
{
    auto enemy = std::make_unique<NormalEnemy>();
    enemy->Initialize(ctx.defaultEnemyModel, ctx.enemyBulletModel, ctx.player);
    enemy->ApplySettings(ctx.levelTable.GetSettings(placement.enemyLevel));
    if (ctx.stageId == "stage01") {
        enemy->SetRadialShotEnabled(false);
    }
    enemy->SetPosition(placement.translation);
    enemy->SetRotate(placement.rotation);
    if (placement.patrolRoute.exists) {
        enemy->SetPatrolWaypoints(placement.patrolRoute.waypoints);
    }
    if (ctx.configureAppearance) { ctx.configureAppearance(*enemy); }
    outEnemies.push_back(std::move(enemy));
}
} // namespace

EnemyFactory::EnemyFactory()
{
    RegisterDefaultCreators();
}

void EnemyFactory::Register(const std::string& typeName, Creator creator)
{
    creators_[typeName] = std::move(creator);
}

void EnemyFactory::SetFallback(Creator creator)
{
    fallbackCreator_ = std::move(creator);
}

bool EnemyFactory::HasCreator(const std::string& typeName) const
{
    return creators_.contains(typeName);
}

void EnemyFactory::Create(const std::string& typeName, const EnemySpawnContext& context,
    const LevelData::ObjectData& placement, EnemyList& outEnemies) const
{
    if (const auto it = creators_.find(typeName); it != creators_.end() && it->second) {
        it->second(context, placement, outEnemies);
        return;
    }
    if (fallbackCreator_) {
        fallbackCreator_(context, placement, outEnemies);
    }
}

const char* EnemyFactory::GetStrafeModelPath(const std::string& stageId)
{
    return stageId == "stage03" ? "Enemy/Frozen/MoveEnemy.obj" : "Enemy/Ruins/MoveEnemy.obj";
}

void EnemyFactory::RegisterDefaultCreators()
{
    Register("LoopEnemy", &CreateLoopEnemies);
    Register("PaceEnemy", &CreatePaceEnemy);
    Register("TurretEnemy", &CreateTurretEnemy);
    Register("DASHENEMY", &CreateDashEnemy);
    Register("StrafeEnemy", &CreateStrafeEnemy);
    Register("MoveEnemy", &CreateMoveEnemy);
    Register("ArmoredEnemy", &CreateArmoredEnemy);
    Register("NormalEnemy", &CreateNormalEnemy);
    SetFallback(&CreateNormalEnemy);
}
