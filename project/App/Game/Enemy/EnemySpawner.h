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
    // 横移動モデルの経路を返す。
    static const char* GetStrafeModelPath(const std::string& stageId);
    inline static constexpr const char* kTurretModelPaths[] = {
        "Enemy/Turret/TurretBase.obj", "Enemy/Turret/TurretYaw.obj", "Enemy/Turret/TurretBarrel.obj",
    };

    // 敵Spawnerを初期化する。
    void Initialize(const std::string& stageId, Model* enemyModel, Model* enemyBulletModel, Player* player);
    // レベル敵を出現させる。
    void SpawnLevelEnemy(const LevelData::ObjectData& placement, EnemyList& enemies) const;
    // ペイント敵を出現させる。
    void SpawnPaintEnemy(const Vector3& position, EnemyList& enemies) const;
    // 群れ波を更新する。
    void UpdateSwarmWaves(float railDistance, float railHeight, const std::vector<LevelData::SwarmWaveData>& waves,
        bool isBossSpawned, EnemyList& enemies);
    // 群れ波後のワープを同期する。
    void SyncSwarmWavesAfterWarp(float railDistance, const std::vector<LevelData::SwarmWaveData>& waves);

private:
    // 群れ波を出現させる。
    void SpawnSwarmWave(SwarmFormationType formationType, int32_t travelDirection, float swarmHeight,
        const LevelData::SwarmWaveData& wave, EnemyList& enemies) const;
    // 一つの配置点から、同じ軌道を時間差で飛ぶ編隊を生成する。
    void SpawnLoopEnemies(const Vector3& position, const Vector3& rotation,
        const LevelData::LoopEnemySpawnData& settings, EnemyList& enemies) const;
    // 往復敵を出現させる。
    void SpawnPaceEnemy(const Vector3& position, const Vector3& rotation,
        const LevelData::PaceEnemySpawnData& settings, int enemyLevel, EnemyList& enemies) const;
    // 砲台敵を出現させる。
    void SpawnTurretEnemy(const Vector3& position, const Vector3& rotation, int enemyLevel, EnemyList& enemies) const;
    // 突進敵を出現させる。
    void SpawnDashEnemy(const Vector3& position, const LevelData::DashEnemySpawnData& settings, EnemyList& enemies) const;
    // 横移動敵を出現させる。
    void SpawnStrafeEnemy(const Vector3& position, const Vector3& rotation,
        const LevelData::StrafeEnemySpawnData& settings, int enemyLevel, EnemyList& enemies) const;
    // ステージごとの外見と描画設定を適用する。
    void ConfigureEnemyAppearance(BaseEnemy& enemy) const;

    NormalEnemyLevelTable normalEnemyLevels_;
    std::string stageId_;
    Model* enemyModel_ = nullptr;
    Model* enemyBulletModel_ = nullptr;
    Player* player_ = nullptr;
    size_t nextSwarmWaveIndex_ = 0;
};
