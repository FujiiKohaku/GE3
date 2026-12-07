#pragma once

#include "App/Game/Stage/NormalEnemyLevelTable.h"
#include "Engine/LevelEditor/LevelData.h"
#include <memory>
#include <string>
#include <vector>

class BaseEnemy;
class Model;
class Player;
enum class SwarmFormationType;

// 配置データから敵を生成し、レール距離に応じて編隊を出現させる。
class EnemySpawner {
    using EnemyList = std::vector<std::unique_ptr<BaseEnemy>>;

public:
    static const char* GetStrafeModelPath(const std::string& stageId);
    inline static constexpr const char* kTurretModelPaths[] = {
        "Enemy/Turret/TurretBase.obj", "Enemy/Turret/TurretYaw.obj", "Enemy/Turret/TurretBarrel.obj",
    };

    void Initialize(const std::string& stageId, Model* enemyModel, Model* enemyBulletModel, Player* player);
    void SpawnLevelEnemy(const LevelData::ObjectData& placement, EnemyList& enemies) const;
    void SpawnPaintEnemy(const Vector3& position, EnemyList& enemies) const;
    void UpdateSwarmWaves(float railDistance, float railHeight, const std::vector<LevelData::SwarmWaveData>& waves,
        bool isBossSpawned, EnemyList& enemies);
    void SyncSwarmWavesAfterWarp(float railDistance, const std::vector<LevelData::SwarmWaveData>& waves);

private:
    void SpawnSwarmWave(SwarmFormationType formationType, int32_t travelDirection, float swarmHeight,
        const LevelData::SwarmWaveData& wave, EnemyList& enemies) const;
    void SpawnLoopEnemies(const Vector3& position, const Vector3& rotation,
        const LevelData::LoopEnemySpawnData& settings, EnemyList& enemies) const;
    void SpawnPaceEnemy(const Vector3& position, const Vector3& rotation,
        const LevelData::PaceEnemySpawnData& settings, int enemyLevel, EnemyList& enemies) const;
    void SpawnTurretEnemy(const Vector3& position, const Vector3& rotation, int enemyLevel, EnemyList& enemies) const;
    void SpawnDashEnemy(const Vector3& position, const LevelData::DashEnemySpawnData& settings, EnemyList& enemies) const;
    void SpawnStrafeEnemy(const Vector3& position, const Vector3& rotation,
        const LevelData::StrafeEnemySpawnData& settings, int enemyLevel, EnemyList& enemies) const;
    void ConfigureEnemyAppearance(BaseEnemy& enemy) const;

    NormalEnemyLevelTable normalEnemyLevels_;
    std::string stageId_;
    Model* enemyModel_ = nullptr;
    Model* enemyBulletModel_ = nullptr;
    Player* player_ = nullptr;
    size_t nextSwarmWaveIndex_ = 0;
};
