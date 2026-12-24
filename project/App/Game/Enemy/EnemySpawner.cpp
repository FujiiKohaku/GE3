#include "EnemySpawner.h"

#include "App/Game/Enemy/PaintEnemy/PaintShooterEnemy.h"
#include "App/Game/Enemy/SwarmEnemy/SwarmEnemy.h"
#include "App/Game/Player/Player.h"
#include "App/Game/Config/EnemyConfigLoader.h"
#include "App/Game/Enemy/EnemyAppearanceMotion.h"
#include "Engine/3D/ModelManager.h"
#include <algorithm>
#include <iterator>
#include <utility>

namespace {
constexpr float kSwarmRailHeightOffset = 2.0f;
constexpr float kSwarmFallbackHeight = 2.0f;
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

// レベル敵を出現させる（具象生成は EnemyFactory へ委譲）。
void EnemySpawner::SpawnLevelEnemy(const LevelData::ObjectData& placement, EnemyList& enemies) const
{
    const EnemySpawnContext context {
        stageId_,
        enemyModel_,
        enemyBulletModel_,
        player_,
        normalEnemyLevels_,
        [this](BaseEnemy& enemy) { ConfigureEnemyAppearance(enemy); },
    };
    factory_.Create(placement.fileName, context, placement, enemies);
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
        ? nextSwarmWaveIndex_ % std::size(kSwarmFormations)
        : static_cast<size_t>(wave.formation) % std::size(kSwarmFormations);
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
            slotIndex, travelDirection, swarmHeight, wave.forwardDistance, wave.crossingSpeed, stageId_ == "stage01");
        ConfigureEnemyAppearance(*enemy);
        enemies.push_back(std::move(enemy));
    }
}

// 横移動モデルの経路を返す。
const char* EnemySpawner::GetStrafeModelPath(const std::string& stageId)
{
    return EnemyFactory::GetStrafeModelPath(stageId);
}

namespace {
EnemyAppearancePart ParseEnemyAppearanceMotion(std::string_view motion)
{
    if (motion == "Eye") { return EnemyAppearancePart::Eye; }
    if (motion == "Left") { return EnemyAppearancePart::Left; }
    if (motion == "Right") { return EnemyAppearancePart::Right; }
    if (motion == "Tail") { return EnemyAppearancePart::Tail; }
    if (motion == "Cannon") { return EnemyAppearancePart::Cannon; }
    return EnemyAppearancePart::Tank;
}
}

// ステージごとの外見と描画設定を適用する。
void EnemySpawner::ConfigureEnemyAppearance(BaseEnemy& enemy) const
{
    const auto& appearances = EnemyConfigLoader::Get().appearances;
    const std::string_view modelPath = appearances.FindModel(stageId_, enemy.GetAppearanceId());
    if (modelPath.empty()) return;
    // ModelManagerが共有・キャッシュするため、同じ種類の出現ごとに読み込み直さない。
    Model* model = ModelManager::GetInstance()->Load(std::string(modelPath));
    enemy.SetAppearance(model);
    if (stageId_ == "stage01") {
        enemy.SetAppearanceMaterial("resources/Shaders/3D/Object3D/RuinsEnemy");
        for (const EnemyAppearancePartConfig& part : appearances.parts) {
            if (part.appearance == enemy.GetAppearanceId()) {
                enemy.AddAppearancePart(
                    ModelManager::GetInstance()->Load(part.model),
                    ParseEnemyAppearanceMotion(part.motion));
            }
        }
        enemy.SetAppearanceTarget(player_->GetTranslate());
    }
}
