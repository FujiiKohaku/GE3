// 敵タイプ名（ステージ配置JSONの fileName）から具象エネミーを生成する登録型 Factory。
// 新規エネミー追加時に EnemySpawner 側の分岐ロジックを修正せず Register() で拡張できる（開放閉鎖の原則）。
#pragma once

#include "Engine/LevelEditor/LevelData.h"
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class BaseEnemy;
class Model;
class NormalEnemyLevelTable;
class Player;

// 敵生成時に各クリエイターへ渡す共通コンテキスト。
struct EnemySpawnContext {
    const std::string& stageId;
    Model* defaultEnemyModel = nullptr;
    Model* enemyBulletModel = nullptr;
    Player* player = nullptr;
    const NormalEnemyLevelTable& levelTable;
    std::function<void(BaseEnemy&)> configureAppearance;
};

// 敵タイプ名と生成関数を紐づけて管理するファクトリー。
class EnemyFactory {
public:
    using EnemyList = std::vector<std::unique_ptr<BaseEnemy>>;
    using Creator = std::function<void(
        const EnemySpawnContext& context, const LevelData::ObjectData& placement, EnemyList& outEnemies)>;

    inline static constexpr const char* kTurretModelPaths[] = {
        "Enemy/Turret/TurretBase.obj",
        "Enemy/Turret/TurretYaw.obj",
        "Enemy/Turret/TurretBarrel.obj",
    };

    // 既定の全敵タイプを登録した状態でファクトリーを構築する。
    EnemyFactory();

    // 指定した敵タイプ名に対応する生成関数を登録する。
    void Register(const std::string& typeName, Creator creator);
    // 未登録の敵タイプ名が来た際に使用するフォールバック生成関数を設定する。
    void SetFallback(Creator creator);
    // 指定した敵タイプ名が登録済みかを返す。
    bool HasCreator(const std::string& typeName) const;

    // 敵タイプ名に対応する生成関数を実行し、生成した敵を outEnemies に追加する。
    void Create(const std::string& typeName, const EnemySpawnContext& context,
        const LevelData::ObjectData& placement, EnemyList& outEnemies) const;

    // ステージに応じた横移動敵のモデルパスを返す。
    static const char* GetStrafeModelPath(const std::string& stageId);

private:
    void RegisterDefaultCreators();

    std::unordered_map<std::string, Creator> creators_;
    Creator fallbackCreator_;
};
