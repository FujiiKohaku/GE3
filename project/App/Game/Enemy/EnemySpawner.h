#pragma once

#include "App/Game/Enemy/EnemyFactory.h"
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
// 個別の具象エネミー生成は EnemyFactory へ委譲し、スポナーは出現制御に専念する。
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
    // ステージごとの外見と描画設定を適用する。
    void ConfigureEnemyAppearance(BaseEnemy& enemy) const;
    // テストや拡張用に内部ファクトリーへアクセスする。
    EnemyFactory& GetFactory() { return factory_; }

private:
    // 群れ波を出現させる。
    void SpawnSwarmWave(SwarmFormationType formationType, int32_t travelDirection, float swarmHeight,
        const LevelData::SwarmWaveData& wave, EnemyList& enemies) const;

    EnemyFactory factory_;
    NormalEnemyLevelTable normalEnemyLevels_;
    std::string stageId_;
    Model* enemyModel_ = nullptr;
    Model* enemyBulletModel_ = nullptr;
    Player* player_ = nullptr;
    size_t nextSwarmWaveIndex_ = 0;
};
