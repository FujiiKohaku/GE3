// ステージ・敵・弾・トリガーの衝突を調べ、得点や被弾演出に必要な結果を呼び出し元へ返す。
#pragma once

#include "App/Game/Collision/PlayerBulletMesh.h"
#include "Engine/Math/MathStruct.h"
#include "Engine/CollisionManager/CollisionManager.h"

#include <memory>
#include <cstdint>
#include <string>
#include <vector>

class Object3d;
class Player;
class BaseEnemy;
class CombatTarget;
class EnemyBullet;

struct DestructibleLevelObject {
    Object3d* object = nullptr;
    float hp = 1.0f;
    bool destroyed = false;
};

// 衝突によって発生した通知。得点や画面演出への反映はシーン側で行う。
struct GameplayCollisionEvents {
    bool paintBulletHitPlayer = false;
    bool hasShieldDeflectedBullet = false;
    bool playerBulletHitEnemy = false;
    bool playerBulletDefeatedEnemy = false;
    bool playerBulletGuarded = false;
    uint32_t scoreAwarded = 0;
    std::uint32_t defeatedTargetCount = 0;
    std::vector<std::string> enteredTriggers;
    std::vector<std::string> exitedTriggers;
};

struct StageTrigger {
    Object3d* object = nullptr;
    std::string type;
    std::string name;
    Vector3 centerOffset = { 0.0f, 0.0f, 0.0f };
    Vector3 size = { 1.0f, 1.0f, 1.0f };
    Vector3 force = { 0.0f, 0.0f, 0.0f };
    bool wasInside = false;
};

class GameplayCollisionSystem {
public:
    // ゲームプレイ当たり判定システムのインスタンスを作る。
    GameplayCollisionSystem() = default;
    // ゲームプレイ当たり判定システムのインスタンスを作る。
    explicit GameplayCollisionSystem(bool isEnemyBulletObstacleBroadPhaseEnabled)
        : isEnemyBulletObstacleBroadPhaseEnabled_(isEnemyBulletObstacleBroadPhaseEnabled) {}

    // 自機弾メッシュを追加する。
    void AddPlayerBulletMesh(const ModelData& model, const Matrix4x4& world);
    // 自機弾メッシュを消去する。
    void ClearPlayerBulletMeshes();
    bool IsPlayerShotBlocked(const Sphere& bullet, const Vector3& movement,
        std::vector<DestructibleLevelObject>& destructibles, float floorHeight, bool shouldCollideWithFloor,
        const std::vector<std::unique_ptr<Object3d>>& levelObjects) const;

    // 突進の移動を障害物で止め、射撃判定より先に実際の軌道を確定する。
    void UpdateEnemyMovementCollisions(
        std::vector<std::unique_ptr<BaseEnemy>>& enemies,
        const std::vector<std::unique_ptr<Object3d>>& levelObjects);
    // プレイヤーとステージ障害物の接触に対応する。
    void UpdateStageCollisions(
        Player& player,
        const std::vector<std::unique_ptr<Object3d>>& levelObjects);

    // 弾ごとに敵・障害物・破壊可能物・床の接触時刻を比較し、最初の命中だけを処理する。
    GameplayCollisionEvents UpdatePlayerBulletCollisions(
        Player& player,
        const std::vector<std::unique_ptr<BaseEnemy>>& enemies,
        CombatTarget* boss,
        std::vector<DestructibleLevelObject>& destructibles,
        Object3d* floorObject, bool shouldCollideWithFloor = true,
        const std::vector<std::unique_ptr<Object3d>>& levelObjects = {});

    // 敵本体と敵弾のプレイヤーへの接触を調べ、障害物が手前なら敵弾を遮る。
    GameplayCollisionEvents UpdateCombatCollisions(
        Player& player,
        std::vector<std::unique_ptr<BaseEnemy>>& enemies,
        const std::vector<std::unique_ptr<EnemyBullet>>& independentBullets,
        const std::vector<std::unique_ptr<Object3d>>& levelObjects = {},
        const Vector3* previousPlayerPosition = nullptr,
        bool enemyBulletsCollideWithObstacles = true);

    // ステージ内のトリガーとの接触を調べ、ゲーム進行に使うイベントを返す。
    GameplayCollisionEvents UpdateTriggers(
        Player& player,
        std::vector<StageTrigger>& triggers);

    // 照準が参照するレイ判定の対象を、現在の障害物・敵・ボスの配置で登録し直す。
    void SyncRaycastTargets(
        const std::vector<std::unique_ptr<BaseEnemy>>& enemies,
        const CombatTarget* boss);

private:
    // ゲームプレイ当たり判定テストを実行する。
    friend bool RunGameplayCollisionTests();
    bool isEnemyBulletObstacleBroadPhaseEnabled_ = true;
    std::vector<PlayerBulletMesh> playerBulletMeshes_;

    struct PlayerBulletHit {
        SweepHit hit {};
        CombatTarget* enemy = nullptr;
        DestructibleLevelObject* destructible = nullptr;
        int32_t partIndex = 0;
        bool isMeshHit = false;
    };

    // 最初自機弾ヒットを探す。
    static PlayerBulletHit FindFirstPlayerBulletHit(
        const Sphere& bullet, const Vector3& movement,
        const std::vector<std::unique_ptr<BaseEnemy>>& enemies,
        CombatTarget* boss, std::vector<DestructibleLevelObject>& destructibles,
        float floorHeight, bool shouldCollideWithFloor = true,
        const std::vector<std::unique_ptr<Object3d>>& levelObjects = {},
        const std::vector<PlayerBulletMesh>& playerBulletMeshes = {});
};
