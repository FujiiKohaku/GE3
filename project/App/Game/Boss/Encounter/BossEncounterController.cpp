// 指定した進行距離でボスを生成・所有し、戦闘更新とレール延長を仲介する。
#include "BossEncounterController.h"
#include "Engine/Time/TimeManager.h"

#include "App/Game/Boss/FearWormEnemy/FearWormEnemy.h"
#include "App/Game/Boss/IceJellyfish/IceJellyfish.h"
#include <utility>
#include "App/Game/Boss/Common/BaseBoss.h"
#include "App/Game/Stage/Rail.h"
#include "App/Scene/Common/SceneManager.h"
#include "Engine/Logger/Logger.h"
#include "Engine/PostEffect/Volumetric/FogVolumeManager.h"
// ボス遭遇コントローラーのインスタンスを作る。
BossEncounterController::BossEncounterController() = default;
// ボス遭遇コントローラーのインスタンスを破棄する。
BossEncounterController::~BossEncounterController() = default;

// ボス名と出現条件、外部オブジェクトへの参照を記録し、前回のボスを破棄する。
void BossEncounterController::Initialize(
    const std::string& bossType,
    float spawnDistance,
    const Vector3& spawnPosition,
    Model* enemyBulletModel,
    Player* player,
    Camera* camera,
    Rail* rail,
    bool enableRailAutoExtension,
    float railExtensionBuffer,
    float waterHeight)
{
   
    bossType_ = bossType;
    // 未登録のボスタイプが指定された場合はNoneに置き換える
    if (bossType_ != "None"
        && bossType_ != "IceJellyfish"
        && bossType_ != "FearWorm") {
        Logger::Log("Unknown boss type: " + bossType_);
        bossType_ = "None";
    }
    spawnDistance_ = spawnDistance;
    spawnPosition_ = spawnPosition;
    enemyBulletModel_ = enemyBulletModel;
    player_ = player;
    camera_ = camera;
    rail_ = rail;
    enableRailAutoExtension_ = enableRailAutoExtension;
    railExtensionBuffer_ = railExtensionBuffer;
    waterHeight_ = waterHeight;
    activeBoss_.reset();
    isSpawned_ = false;
    didSpawnThisFrame_ = false;
    didEnterMadModeThisFrame_ = false;
    didExtendRailThisFrame_ = false;
}

// 生存・死亡を問わずボスを1回更新し、状態変化とレール延長を管理する。
void BossEncounterController::Update(float railDistance)
{
    didSpawnThisFrame_ = false;
    didEnterMadModeThisFrame_ = false;
    didExtendRailThisFrame_ = false;

    // ボスが存在しない場合は何もしない
    if (bossType_ == "None") {
        return;
    }

    
    if (!isSpawned_ && railDistance >= spawnDistance_) {
        SpawnBoss();
    }

    if (activeBoss_ == nullptr) {
        return;
    }

    const bool wasMadMode = activeBoss_->IsMadModeActive();
    const Vector3 startPosition = activeBoss_->GetPosition();
    activeBoss_->Update();
    activeBoss_->RecordMotion(startPosition, TimeManager::GetInstance()->GetDeltaTime());
    didEnterMadModeThisFrame_ = activeBoss_->IsMadModeActive() && !wasMadMode;

    if (activeBoss_->IsDead()) {
        if (rail_ != nullptr) {
            rail_->StopAutoExtension();
        }
        return;
    }

    if (rail_ != nullptr) {
        didExtendRailThisFrame_ = rail_->UpdateAutoExtension(railDistance);
    }
}

// ステージが確保したライトを使い、必要なステージでは霧も追従させる。
void BossEncounterController::ConfigurePresentation(SpotLightHandle spotLightHandle,
    PointLightHandle pointLightHandle, bool shouldUpdateFog)
{
    spotLightHandle_ = spotLightHandle;
    pointLightHandle_ = pointLightHandle;
    shouldUpdateFog_ = shouldUpdateFog;
}

// 演出を適用する。
void BossEncounterController::ApplyPresentation(
    float& shakeTimeSeconds, float& shakeDurationSeconds, float& shakeStrength) const
{
    if (activeBoss_ == nullptr) {
        return;
    }

    const BossPresentation presentation = activeBoss_->GetPresentation(didEnterMadModeThisFrame_);
    if (presentation.positions) {
        const BossPresentationPositions& positions = *presentation.positions;
        auto* lights = LightManager::GetInstance();
        lights->SetSpotLightPosition(spotLightHandle_, positions.spotLightPosition);
        lights->SetPointLightPosition(pointLightHandle_, positions.pointLightPosition);
        if (shouldUpdateFog_) {
            if (auto* fogVolumeManager = SceneManager::GetInstance()->GetFogVolumeManager()) {
                const auto& volumes = fogVolumeManager->GetVolumes();
                for (uint32_t index = 0; index < positions.fogCenters.size() && index < volumes.size(); ++index) {
                    auto fog = volumes[index];
                    fog.center = positions.fogCenters[index];
                    fogVolumeManager->SetVolume(index, fog);
                }
            }
        }
    }

    if (presentation.shakeDurationSeconds > 0.0f) {
        shakeTimeSeconds = presentation.shakeDurationSeconds;
        shakeDurationSeconds = presentation.shakeDurationSeconds;
        shakeStrength = presentation.shakeStrength;
    }
    if (presentation.soundId != nullptr) {
        SoundManager::GetInstance()->Play(presentation.soundId);
    }
    if (presentation.sustainedShakeDurationSeconds > 0.0f &&
        (shakeTimeSeconds < presentation.sustainedShakeDurationSeconds ||
            shakeStrength < presentation.sustainedShakeStrength)) {
        shakeTimeSeconds = presentation.sustainedShakeDurationSeconds;
        shakeDurationSeconds = presentation.sustainedShakeDurationSeconds;
        shakeStrength = presentation.sustainedShakeStrength;
    }

    if (activeBoss_->IsDead()) {
        shakeTimeSeconds = 0.0f;
        shakeDurationSeconds = 0.0f;
        shakeStrength = 0.0f;
        auto* sceneManager = SceneManager::GetInstance();
        sceneManager->SetCameraShakeStrength(presentation.deathShakeStrength);
        sceneManager->RemovePostEffect(PostEffectType::CameraShake);
        if (presentation.deathShakeStrength > 0.0f) {
            sceneManager->AddPostEffect(PostEffectType::CameraShake, PostEffectStage::AfterParticle);
        }
    }
}

// 現在所有しているボスを返す。呼び出し元へ所有権は渡さない。
BaseBoss* BossEncounterController::GetActiveBoss() const
{
    return activeBoss_.get();
}

// ボスの生成が完了しているかを返す。現在の生存状態とは別の情報。
bool BossEncounterController::IsSpawned() const
{
    return isSpawned_;
}

// 出現した瞬間だけを通知し、登場演出を重複して開始しないようにする。
bool BossEncounterController::DidSpawnThisFrame() const
{
    return didSpawnThisFrame_;
}

// 激昂へ切り替わったフレームを、効果音や演出の開始条件として返す。
bool BossEncounterController::DidEnterMadModeThisFrame() const
{
    return didEnterMadModeThisFrame_;
}

// ビームがプレイヤーに当たっているかを返す。
bool BossEncounterController::IsBeamHittingPlayer() const
{
    return activeBoss_ != nullptr && activeBoss_->IsBeamHittingPlayer();
}

// この更新でレールが延びたかを返し、シーン側の追従処理につなげる。
bool BossEncounterController::DidExtendRailThisFrame() const
{
    return didExtendRailThisFrame_;
}



// ボスの種類が少なく、生成箇所もここだけなのでif文で分岐する。
// 生成処理が複雑化・重複した場合はFactoryへの分離を検討する。
void BossEncounterController::SpawnBoss()
{
    
    if (bossType_ == "None") { 
        return;
    } 
    if (bossType_ == "IceJellyfish") {
        auto boss = std::make_unique<IceJellyfish>();
        boss->Initialize(camera_, enemyBulletModel_, player_);
        activeBoss_ = std::move(boss);
    } else if(bossType_ == "FearWorm") {
        auto boss = std::make_unique<FearWormEnemy>();
        boss->Initialize(enemyBulletModel_, player_);
        boss->SetEntryWaterHeight(waterHeight_);
        activeBoss_ = std::move(boss);
    } else {
        return; // 未登録なら生成しない
    }

    activeBoss_->SetPosition(spawnPosition_);
    isSpawned_ = true;
    didSpawnThisFrame_ = true;

    if (enableRailAutoExtension_ && rail_ != nullptr) {
        rail_->StartAutoExtension(railExtensionBuffer_);
    }
}
