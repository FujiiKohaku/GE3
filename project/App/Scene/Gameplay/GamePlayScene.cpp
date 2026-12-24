#include "App/Game/Common/GameTiming.h"
#include "App/Game/Config/GameplayConfigLoader.h"
#include "App/Game/Config/GimmickConfigLoader.h"
#include "App/Game/Config/VolumetricCloudConfigLoader.h"
#include "App/Game/Player/PlayerBullet/PlayerBullet.h"
#include "App/Game/Config/TutorialConfigLoader.h"
#include "Engine/Math/Easing.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Screenshot/ScreenshotManager.h"
// ステージ進行の中心。プレイヤー・敵・ボス・背景・HUD・演出を組み合わせて更新する。
#include "Engine/PostEffect/Volumetric/VolumetricLightRenderer.h"
#include "Engine/PostEffect/PostEffectManager.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/3D/OceanSurface.h"
#include "App/Scene/Gameplay/GamePlayScene.h"
#include "App/Game/Config/AudioConfigLoader.h"
#include "App/Game/Boss/Common/BaseBoss.h"
#include "App/Game/Boss/Encounter/BossEncounterController.h"
#include "App/Game/Boss/FearWormEnemy/FearWormEnemy.h"
#include "App/Game/Enemy/ArmoredEnemy/ArmoredEnemy.h"
#include "App/Game/Enemy/BaseEnemy.h"
#include "App/Game/Config/EnemyConfigLoader.h"
#include "App/Game/Enemy/Bullet/Types/PaintBullet.h"
#include "App/Game/Enemy/DashEnemy/DashEnemy.h"
#include "App/Game/Enemy/MoveEnemy/MoveEnemy.h"
#include "App/Game/Enemy/NormalEnemy/NormalEnemy.h"
#include "App/Game/Enemy/TutorialTarget/TutorialTarget.h"
#include "App/Game/Gimmick/ElectricGate.h"
#include "App/Game/Gimmick/WaterPillars.h"
#include "App/Game/Gimmick/SavePoint.h"
#include "App/Game/Tutorial/TutorialCommPanel.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/FontManager.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/SkinningObject3d.h"
#include "Engine/3D/SkinningObject3dManager.h"
#include "Engine/3D/SkyBox/SkyBox.h"
#include "Engine/3D/SkyBox/SkyBoxManager.h"
#include "Engine/Animation/AnimationLoder.h"
#include "Engine/Camera/Camera.h"
#include "Engine/CollisionManager/CollisionManager.h"
#include "Engine/EditorManager/EditorManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Light/LightManager.h"
#include "Engine/SceneObjectManager/SceneObjectManager.h"
#include "Engine/TextureManager/TextureManager.h"
#include "Engine/audio/SoundManager.h"
#include "Engine/debugcamera/DebugCameraController.h"
#include "Engine/math/MathStruct.h"
#include <random>
#include <numbers>

#include "App/Scene/Common/SceneManager.h"

#include "externals/json.hpp"
#include "Engine/PostEffect/PostEffectType.h"
#include "App/Game/Config/VisualPresetLibrary.h"
#include "App/Game/Stage/EnemyAppearanceTable.h"
#include "App/Game/Stage/EnemyAppearanceParts.h"
#include <fstream>
#include <string_view>

#include "Engine/LevelEditor/LevelDataLoader.h"
#include "Engine/CollisionManager/BoxCollider.h"

#include "Engine/Debug/DebugRenderer.h"
#include "Engine/Debug/Profiler/FpsMonitor.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Input/Input.h"
#include "Engine/Math/Easing.h"
#include "Engine/Math/MathUtility.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Development/DevelopmentToolWindow.h"
#include "Engine/Development/DevelopmentWebPanel.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <unordered_set>

namespace {
constexpr const char* kDefaultFont = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr const char* kWeaponFont = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";

// Named tuning values; keep literals and their types unchanged.
constexpr Vector3 kInitializeCameraTranslate = { 0.0f, 3.0f, -30.0f };
constexpr Vector3 kInitializeAimCameraTranslate = { 0.0f, 3.0f, -30.0f };
constexpr Vector4 kUpdateObjectColor = { 0.6f, 2.0f, 1.3f, 1.0f };
constexpr Vector4 kInitializeTutorialPresentationTextColor = { 0.35f, 0.90f, 1.0f, 1.0f };
constexpr Vector4 kInitializeTutorialPresentationTutorialExitOverlayColor = { 0.015f, 0.02f, 0.04f, 0.0f };
constexpr Vector4 kFrozenObjectColor = { 0.82f, 0.94f, 1.0f, 1.0f };
constexpr Vector4 kDestructibleObjectColor = { 0.30f, 0.20f, 0.14f, 1.0f };
constexpr Vector4 kLaserHazardColor = { 1.0f, 0.03f, 0.02f, 1.0f };
constexpr Vector4 kFieldTriggerColor = { 0.15f, 0.75f, 1.0f, 0.65f };
constexpr Vector3 kFallbackFirstRecoveryPosition = { -5.0f, 1.5f, 410.0f };
constexpr Vector3 kFallbackSecondRecoveryPosition = { 5.0f, 1.5f, 1040.0f };
constexpr Vector3 kFallbackFinalRecoveryPosition = { 0.0f, 5.0f, 1700.0f };
constexpr Vector3 kInitializetScale = { 100.0f, 100.0f, 100.0f };
constexpr Vector3 kInitializeLightMistCenter = Vector3 { 0.0f, 25.0f, 0.0f };
constexpr Vector4 kInitializeTutorialPresentationSetSceneClearColor = { 0.005f, 0.012f, 0.035f, 1.0f };
constexpr Vector3 kTutorialIntroCameraEye = Vector3 { 0.0f, 10.0f, -55.0f };
constexpr Vector4 kTrainingArchitectureColor = { 0.008f, 0.022f, 0.050f, 1.0f };
constexpr Vector4 kTrainingEdgesColor = { 0.10f, 1.2f, 1.6f, 1.0f };
constexpr Vector4 kTrainingRingsColor = { 0.12f, 1.6f, 2.0f, 1.0f };
constexpr Vector4 kTrainingLaunchGateColor = { 0.04f, 0.12f, 0.18f, 1.0f };
constexpr float kFallbackFirstSwarmDistance = 260.0f;
constexpr float kFallbackSecondSwarmDistance = 620.0f;
constexpr float kFallbackThirdSwarmDistance = 980.0f;
constexpr float kFallbackFourthSwarmDistance = 1340.0f;
constexpr float kFallbackFifthSwarmDistance = 1560.0f;
constexpr float kFallbackFinalSwarmDistance = 1740.0f;
constexpr int kInitializeCenterMousePositionXDivisor = 2;
constexpr int kInitializeCenterMousePositionYDivisor = 2;
constexpr float kInitializeFogPresetParametersNoiseScaleDefault = 0.025f;
constexpr float kInitializeFogPresetParametersBaseHeightOffset = 6.0f;
constexpr float kInitializeFogPresetParametersHeightFalloffDefault = 0.16f;
constexpr float kInitializeFootFogCenterY = 4.0f;
constexpr float kInitializeGetFlightForwardMultiplier = 60.0f;
constexpr float kInitializeSideOffsetOffset = 8.0f;

// ステージ別のフォグ・ライト・カメラ初期定数
constexpr float kDefaultVolumetricFogDensity = 0.003f;
constexpr float kDefaultVolumetricFogMaxDistance = 240.0f;
constexpr float kTutorialVolumetricFogDensity = 0.0002f;
constexpr float kStage04VolumetricFogMaxDistance = 1000.0f;
constexpr Vector3 kStage04FogColor { 0.66f, 0.82f, 0.88f };
constexpr float kStage04FogBaseHeightOffset = 6.0f;
constexpr float kStage04FogHeightFalloff = 0.10f;
constexpr float kStage04FogNoiseScale = 0.045f;
constexpr float kStage04FogNoiseStrength = 0.9f;
constexpr Vector3 kStage04FogNoiseVelocity { 4.0f, 0.35f, 1.5f };
constexpr float kStage04CenterMistHeightOffset = 18.0f;
constexpr float kStage04CenterMistZ = 20.0f;
constexpr Vector3 kStage04CenterMistHalfExtents { 100.0f, 28.0f, 85.0f };
constexpr float kStage04CenterMistDensity = 0.012f;
constexpr float kStage04CenterMistSoftness = 25.0f;
constexpr float kStage04WestMistX = -250.0f;
constexpr float kStage04WestMistHeightOffset = 12.0f;
constexpr float kStage04WestMistZ = -70.0f;
constexpr Vector3 kStage04WestMistHalfExtents { 110.0f, 18.0f, 90.0f };
constexpr float kStage04WestMistDensity = 0.007f;
constexpr float kStage04WestMistSoftness = 16.0f;
constexpr float kStage04EastMistX = 280.0f;
constexpr float kStage04EastMistHeightOffset = 38.0f;
constexpr float kStage04EastMistZ = 150.0f;
constexpr Vector3 kStage04EastMistHalfExtents { 95.0f, 40.0f, 110.0f };
constexpr float kStage04EastMistDensity = 0.009f;
constexpr float kStage04EastMistSoftness = 32.0f;
constexpr float kStage04CenterBillowX = 35.0f;
constexpr float kStage04CenterBillowHeightOffset = 32.0f;
constexpr float kStage04CenterBillowZ = 40.0f;
constexpr float kStage04CenterBillowRadius = 45.0f;
constexpr float kStage04CenterBillowDensity = 0.006f;
constexpr float kStage04CenterBillowSoftness = 28.0f;
constexpr float kStage04EastBillowX = 250.0f;
constexpr float kStage04EastBillowHeightOffset = 58.0f;
constexpr float kStage04EastBillowZ = 175.0f;
constexpr float kStage04EastBillowRadius = 50.0f;
constexpr float kStage04EastBillowDensity = 0.005f;
constexpr float kStage03VolumetricFogDensity = 0.0006f;
constexpr float kStage03FogNoiseStrength = 0.10f;
constexpr Vector3 kStage03FootFogHalfExtents { 75.0f, 5.0f, 75.0f };
constexpr float kStage03FootFogDensity = 0.0018f;
constexpr float kStage03FootFogSoftness = 10.0f;
constexpr Vector3 kStage03LightMistHalfExtents { 45.0f, 35.0f, 45.0f };
constexpr float kStage03LightMistDensity = 0.0012f;
constexpr float kStage03LightMistSoftness = 15.0f;
constexpr float kStage03BossSpotCosFalloffStart = 0.90f;
constexpr float kAllRangeCameraFarClip = 4000.0f;

// 死亡・レール進行・水柱・雲航跡・射線判定定数
constexpr float kPlayerDeathExplosionShakeStrength = 0.018f;
constexpr float kProgressPercentScale = 100.0f;
constexpr float kReferenceFramesPerSecond = GameTiming::kReferenceFramesPerSecond;
constexpr float kRuinsEntryCaptureRatio = 0.56f;
constexpr float kWaterPillarAheadDistance = 200.0f;
constexpr float kBulletTrailMinStepSquared = 0.000001f;
constexpr float kLowCloudHeightOffset = 16.0f;
constexpr float kLowCloudEllipsoidReach = 65.0f;
constexpr float kBulletTrailMaxDeviationRatioSquared = 0.25f;
constexpr float kDefaultAssaultBlockFloorHeight = -30.0f;

// チュートリアルHUD・演出定数
constexpr Vector2 kTutorialTitlePosition { 640.0f, 90.0f };
constexpr float kTutorialTitleFontSize = 24.0f;
constexpr Vector2 kTutorialSkipPosition { 1240.0f, 700.0f };
constexpr float kTutorialSkipFontSize = 18.0f;
constexpr Vector2 kTutorialExitOverlaySize { 1280.0f, 720.0f };
constexpr float kTutorialBuildStartZ = -400.0f;
constexpr float kTutorialBuildSpanZ = 4500.0f;
constexpr float kTutorialExitFadeDurationSeconds = 0.45f;

// ペイント被弾演出の乱数シード定数
constexpr int kPaintSeedMax = 9999;
constexpr float kPaintSeedScale = 0.137f;

// 被弾・シールド演出（振動・色収差・走査線・ひび割れ・ハニカムバイザー）定数
constexpr float kDamageRumbleLeft = 0.75f;
constexpr float kDamageRumbleRight = 0.45f;
constexpr float kDamageRumbleSeconds = 0.22f;
constexpr float kShieldDeflectRumbleLeft = 0.22f;
constexpr float kShieldDeflectRumbleRight = 0.48f;
constexpr float kShieldDeflectRumbleSeconds = 0.09f;
constexpr float kShieldBreakRumbleLeft = 0.85f;
constexpr float kShieldBreakRumbleRight = 0.70f;
constexpr float kShieldBreakRumbleSeconds = 0.28f;
constexpr float kChromaticAberrationMaxStrength = 1.25f;
constexpr float kCyberScanlineMaxStrength = 0.72f;
constexpr float kGlassCrackLowHpBaseIntensity = 0.45f;
constexpr float kGlassCrackLowHpSeverityScale = 0.35f;
constexpr float kGlassCrackFlashHpRatioThreshold = 0.65f;
constexpr float kGlassCrackFlashMaxIntensity = 0.55f;
constexpr float kGlassCrackVisibilityThreshold = 0.01f;
constexpr float kGlassCrackMaxIntensity = 0.90f;
constexpr float kShieldVisorFollowRate = 12.0f;
constexpr float kShieldBreakMinProgress = 0.002f;
constexpr float kShieldVisorVisibilityThreshold = 0.01f;
constexpr float kShieldBreakVisibilityThreshold = 0.001f;
constexpr float kShieldVisorGlowScale = 0.55f;

// グランドテンプル装飾パーツの質感定数
constexpr float kGrandTempleColumnNormalMapStrength = 0.20f;
constexpr float kGrandTempleInlayRoughness = 0.50f;
constexpr float kInitializeSideOffsetDefault = 8.0f;
constexpr float kInitializePaintEnemyPositionMultiplier = 2.0f;
constexpr auto kStageAssetLoadBudget = std::chrono::milliseconds(4);
constexpr const char* kFlightModelPath = "Characters/AI_Android/AI_Android_Game_Cruise_White_Wings.glb";
// The unsplit authored model remains the collision source for the Stage 01 temple.
constexpr const char* kGrandTempleSource = "Environment/Ocean/RuinsFieldAlpha/RuinsFieldGrandTemple.obj";
constexpr const char* kGrandTempleBody = "Environment/Ocean/RuinsFieldAlpha/GrandTemple_Body.obj";
constexpr const char* kGrandTempleColumns = "Environment/Ocean/RuinsFieldAlpha/GrandTemple_Columns.obj";
constexpr const char* kGrandTempleInlays = "Environment/Ocean/RuinsFieldAlpha/GrandTemple_Inlays.obj";
constexpr const char* kGrandTempleNormalMap = "resources/Models/Environment/Ocean/RuinsFieldAlpha/GrandTemple_Columns_Normal.png";
constexpr const char* kCommonStageModelPreloadPaths[] = {
    kFlightModelPath,
    "fish/fish.obj",
    "Debug/BaikinMusi/baikinMusi.obj",
    "Enemy/Bullet/LowPolySphere/lowPolySphere.obj",
    "Player/ShieldShard.obj",
    "Player/WingPod.obj",
};
constexpr const char* kFearWormBossModelPreloadPaths[] = {
    "Boss/FearWorm/HpGear/Frame.obj",
    "Boss/FearWorm/HpGear/FrameHalf.obj",
    "Boss/FearWorm/HpGear/HpSegment.obj",
    "Boss/FearWorm/HpGear/ShieldSegment.obj",
};
constexpr const char* kStage01UiTexturePreloadPaths[] = {
    "resources/Textures/UI/VictoryClear.png",
    "resources/Textures/UI/VictoryStars.png",
    "resources/Textures/UI/VictoryFeatherBands.png",
    "resources/Textures/UI/HudScoreFrame.png",
    "resources/Textures/UI/HudWeaponFrame.png",
    "resources/Textures/UI/HudTutorialFrame.png",
    "resources/Textures/UI/HudTutorialCompactFrame.png",
    "resources/Textures/UI/HudFeatherPip.png",
    "resources/Textures/UI/HudBossGearIcon.png",
    "resources/Textures/UI/HudCircuitWingLeft.png",
    "resources/Textures/UI/HudCircuitWingRight.png",
    "resources/Textures/UI/HudCircuitNodeGlow.png",
    "resources/Textures/UI/SettingsFeather.png",
    "resources/Textures/UI/SettingsSelectedFeather.png",
    "resources/Textures/UI/SettingsRightWing.png",
    "resources/Textures/UI/SettingsWingHandoff.png",
};
constexpr float kUpdateTutorialGateDistanceOffset = 150.0f;
constexpr float kUpdateObjectTranslateZ = 3400.0f;
constexpr float kUpdateForwardMultiplier = 20.0f;
constexpr float kForwardDebugLineWidth = 3.0f;
constexpr float kPointRadiusMinimum = 0.1f;
constexpr float kPointRadiusMaximum = 30.0f;
constexpr float kSpotDistanceMinimum = 0.1f;
constexpr float kSpotDistanceMaximum = 30.0f;
constexpr float kUpdateTutorialPresentationTutorialExitOverlayColorRed = 0.015f;
constexpr float kUpdateTutorialPresentationTutorialExitOverlayColorGreen = 0.02f;
constexpr float kUpdateTutorialPresentationTutorialExitOverlayColorBlue = 0.04f;
constexpr float kTrainingDefaultRed = 0.08f;
constexpr float kTrainingDefaultGreen = 0.60f;
constexpr float kTrainingDefaultBlue = 0.95f;
constexpr float kRuinsRotorRoughness = 0.90f;
constexpr float kRuinsRotorSpecularStrength = 0.20f;
constexpr float kRuinsRotorShininess = 48.0f;
constexpr float kFrozenObjectRoughness = 0.78f;
constexpr float kFrozenObjectSpecularStrength = 0.25f;
constexpr float kFrozenObjectShininess = 24.0f;
}

namespace {
// 機能色。ゲーム内エフェクトとHUDで同じ意味に同じ色を使う。
constexpr Vector4 kDangerVermilion { 1.000f, 0.353f, 0.239f, 1.0f };


}

// 分岐・合流の案内やHUD・クリア画面に使う文字を、プレイ開始前にまとめて作成する。
void GamePlayScene::PrepareLoadingFont() const
{
    RailBranchHud::PrepareFont(kDefaultFont);
    BossNamePresentation::PrepareFont(kDefaultFont);
    if (FontManager* fontManager = FontManager::GetInstance()) {
        const FontHandle fontHandle = fontManager->LoadFont(kDefaultFont);
        fontManager->EnsureGlyphs(fontHandle,
            "STAGE CLEAR SCORE WEAPON FEAR WORM SHIELD CORE PAUSE MENU CHECKPOINT "
            "SHIFT CLICK WHEEL LB RB RT X / 0123456789 "
            "撃破数 タイトルへ戻る 作戦目標 セーブポイント通過 "
            "[ENTER / SPACE] [A / B] ゲーム再開 リトライ 設定 音量 BGM音量 SE音量 戻る "
            "コントローラー 上下操作 マウス感度 通常 反転 照準感度");
    }
}

// ステージの設定を読み込む。
void GamePlayScene::LoadStageSettings()
{
    StageCatalog* stageCatalog = StageCatalog::GetInstance();
    if (!stageCatalog->Load()) {
        Logger::Log(stageCatalog->GetLastError());
    }
    const StageSettings* selectedStage = stageCatalog->Find(stageId_);
    if (selectedStage == nullptr) {
        selectedStage = stageCatalog->Find("stage01");
    }
    if (selectedStage != nullptr) {
        stageSettings_ = *selectedStage;
        stageId_ = stageSettings_.id;
    } else {
        stageSettings_.id = "stage01";
        stageSettings_.layoutFile = "resources/SettingsJson/Stages/Stage01/Layout.json";
        stageSettings_.bossRailAutoExtension = true;
        stageSettings_.swarmWaveDistances = {
            kFallbackFirstSwarmDistance, kFallbackSecondSwarmDistance, kFallbackThirdSwarmDistance,
            kFallbackFourthSwarmDistance, kFallbackFifthSwarmDistance, kFallbackFinalSwarmDistance };
        stageSettings_.recoveryItemPositions = {
            kFallbackFirstRecoveryPosition, kFallbackSecondRecoveryPosition, kFallbackFinalRecoveryPosition };
    }
    hasLoadedStageSettings_ = true;
}

// ロードリソースを開始する。
void GamePlayScene::BeginLoadingResources()
{
    if (!isResourcePreloadEnabled_ || hasLoadedStageSettings_) {
        return;
    }

    FpsScope scope("Loading.StageAssetPlan");
    LoadStageSettings();
    preparedLevelData_ = std::make_unique<LevelData>(LevelDataLoader{}.Load(stageSettings_.layoutFile));

    if (!stageSettings_.skybox.empty()) {
        loadingAssets_.push_back({ LoadingAssetType::Texture, stageSettings_.skybox });
    }
    loadingAssets_.push_back({ LoadingAssetType::Texture, "resources/Textures/aim.png" });
    for (const char* path : kStage01UiTexturePreloadPaths) {
        loadingAssets_.push_back({ LoadingAssetType::Texture, path });
    }
    loadingAssets_.push_back({ LoadingAssetType::LinearTexture, "resources/Textures/Normals/metal_detail.png" });
    if (!stageSettings_.savePointDistances.empty()) {
        loadingAssets_.push_back({ LoadingAssetType::Model, "Environment/SavePoint/SavePointBody.obj" });
        loadingAssets_.push_back({ LoadingAssetType::Model, "Environment/SavePoint/SavePointGlow.obj" });
    }
    if (!stageSettings_.electricGateDistances.empty()) {
        loadingAssets_.push_back({ LoadingAssetType::Model, "Environment/ElectricGate/ElectricGateBody.obj" });
        loadingAssets_.push_back({ LoadingAssetType::Model, "Environment/ElectricGate/ElectricGateEmitters.obj" });
    }
    for (const char* path : kCommonStageModelPreloadPaths) {
        loadingAssets_.push_back({ LoadingAssetType::Model, path });
    }
    if (stageSettings_.bossType == "FearWorm") {
        for (const char* path : kFearWormBossModelPreloadPaths) {
            loadingAssets_.push_back({ LoadingAssetType::Model, path });
        }
    }
    if (shouldStartInTraining_) { QueueConnectedTrainingAssets(); }
    if (!stageSettings_.recoveryItemPositions.empty() || !stageSettings_.recoveryItemDistances.empty()) {
        loadingAssets_.push_back({ LoadingAssetType::Model, RecoveryItems::kModelPath });
    }
    loadingAssets_.push_back({ LoadingAssetType::FlightAnimation, kFlightModelPath });

    const auto& enemyAppearances = EnemyConfigLoader::Get().appearances;
    for (const EnemyAppearanceModelConfig& appearance : enemyAppearances.stageModels) {
        if (appearance.stage == stageId_) {
            loadingAssets_.push_back({ LoadingAssetType::Model, appearance.model });
        }
    }
    for (const EnemyAppearancePartConfig& part : enemyAppearances.parts) {
        loadingAssets_.push_back({ LoadingAssetType::Model, part.model });
    }

    std::unordered_set<std::string> queuedModelPaths;
    for (const auto& asset : loadingAssets_) {
        if (asset.type == LoadingAssetType::Model) {
            queuedModelPaths.insert(asset.path);
        }
    }
    for (const auto& object : preparedLevelData_->objects) {
        if (object.disabled) { continue; }
        if (object.type == "MESH" && !object.fileName.empty()) {
            if (queuedModelPaths.insert(object.fileName).second) {
                loadingAssets_.push_back({ LoadingAssetType::Model, object.fileName });
                if (stageId_ == "stage01" && object.fileName == kGrandTempleSource) {
                    for (const char* path : { kGrandTempleBody, kGrandTempleColumns, kGrandTempleInlays }) {
                        if (queuedModelPaths.insert(path).second) {
                            loadingAssets_.push_back({ LoadingAssetType::Model, path });
                        }
                    }
                    loadingAssets_.push_back({ LoadingAssetType::LinearTexture, kGrandTempleNormalMap });
                }
            }
        } else if (object.type == "EnemySpawn" && object.fileName == "TurretEnemy") {
            for (const char* path : EnemySpawner::kTurretModelPaths) {
                if (queuedModelPaths.insert(path).second) {
                    loadingAssets_.push_back({ LoadingAssetType::Model, path });
                }
            }
        }
    }
}

// ロードリソースを更新する。
void GamePlayScene::UpdateLoadingResources()
{
    if (AreLoadingResourcesReady()) { return; }

    FpsScope scope("Loading.StageAssets");
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const auto deadline = start + kStageAssetLoadBudget;
    auto itemStart = start;
    do {
        const auto& asset = loadingAssets_[nextLoadingAssetIndex_];
        switch (asset.type) {
        case LoadingAssetType::Texture:
            TextureManager::GetInstance()->LoadTexture(asset.path);
            break;
        case LoadingAssetType::LinearTexture:
            TextureManager::GetInstance()->LoadLinearTexture(asset.path);
            break;
        case LoadingAssetType::Model:
            ModelManager::GetInstance()->Load(asset.path);
            break;
        case LoadingAssetType::FlightAnimation:
            preparedFlightAnimation_ = AnimationLoder::LoadAnimationFile("resources/Models", asset.path);
            break;
        }
        ++nextLoadingAssetIndex_;
        const auto itemEnd = Clock::now();
        const double itemMs = std::chrono::duration<double, std::milli>(itemEnd - itemStart).count();
        if (itemMs > maxLoadingAssetCpuMs_) {
            maxLoadingAssetCpuMs_ = itemMs;
            slowestLoadingAsset_ = asset.path;
        }
        itemStart = itemEnd;
    } while (!AreLoadingResourcesReady() && itemStart < deadline);
    loadingAssetCpuMs_ += std::chrono::duration<double, std::milli>(itemStart - start).count();
    if (AreLoadingResourcesReady()) {
        Logger::Log(std::format("[StageAssetWarmUp] stage={} assets={} cpuMs={:.3f} maxAssetCpuMs={:.3f} maxAsset={}",
            stageId_, loadingAssets_.size(), loadingAssetCpuMs_, maxLoadingAssetCpuMs_, slowestLoadingAsset_));
    }
}

// ロードリソースの進行度を返す。
float GamePlayScene::GetLoadingResourceProgress() const
{
    if (loadingAssets_.empty()) { return 1.0f; }
    return static_cast<float>(nextLoadingAssetIndex_) / static_cast<float>(loadingAssets_.size());
}

// ロードリソースの準備ができているかを返す。
bool GamePlayScene::AreLoadingResourcesReady() const
{
    return nextLoadingAssetIndex_ == loadingAssets_.size();
}

// 敵弾軌跡を準備する。
void GamePlayScene::PrepareEnemyBulletTrails()
{
    if (hasPreparedEnemyBulletTrails_) { return; }
    enemyBulletTrailRenderer_.Initialize();
    hasPreparedEnemyBulletTrails_ = true;
}

GamePlayScene::GamePlayScene(const std::string& stageId, bool shouldStartInTraining, bool shouldStartInOpening)
    : stageId_(stageId), shouldStartInTraining_(shouldStartInTraining),
      shouldStartInOpening_(shouldStartInOpening) {}

GamePlayScene::~GamePlayScene() = default;

GamePlayScene::SavedCheckpoint GamePlayScene::savedCheckpoint_ {};

void GamePlayScene::ClearCheckpoint()
{
    savedCheckpoint_ = {};
}

// ステージ設定を読み、機体・敵・ボス・背景・UIと演出をプレイ開始状態へ揃える。
void GamePlayScene::Initialize()
{
    cloudWake_ = {};
    const auto initializationStart = std::chrono::steady_clock::now();
    Renderer* renderer = SceneManager::GetInstance()->GetRenderer();
    if (renderer != nullptr) {
        renderer->PrepareDlaaForGameplay();
    }
    EnemyConfigLoader::Reload();
    AudioConfigLoader::Reload();
    RegisterAudioSoundGroup("Gameplay");
    BaseEnemy::SetBulletManager(&enemyBulletManager_);
    enemyBulletManager_.Clear();
    if (!hasLoadedStageSettings_) { LoadStageSettings(); }
    railSpeed_ = stageSettings_.railSpeed;
    underwaterPresentation_.Configure(stageId_ == "stage01", stageSettings_.floorHeight);

    editorManager_ = std::make_unique<EditorManager>();
    editorManager_->Initialize();
    sceneObjectManager_ = std::make_unique<SceneObjectManager>();
    gameplayCollisionSystem_ = std::make_unique<GameplayCollisionSystem>(isEnemyBulletObstacleBroadPhaseEnabled_);
    stageRail_ = std::make_unique<StageRail>();
    stageRail_->Initialize(stageSettings_);
    ConfigureMainGameplayCamera();
    // 通常画面は輪郭・霧・ブルームだけに固定する。
    ConfigureGameplayPostEffects();
    // Camera
    Logger::Log("GamePlayScene::Initialize: Starting camera initialization");
    camera_ = std::make_unique<Camera>();
    camera_->Initialize();
    PrepareEnemyBulletTrails();
    camera_->SetTranslate(kInitializeCameraTranslate);
    camera_->SetRotate({ 0.0f, 0.0f, 0.0f });
    cameraPreferences_.Load();
    gameplayCamera_.SetBackwardOffset(cameraPreferences_.distance);
    camera_->SetFovY(cameraPreferences_.FovRadians());
    gameplayCamera_.SetFovY(camera_->GetFovY());

    Logger::Log("GamePlayScene::Initialize: Starting aimCamera initialization");
    aimCamera_ = std::make_unique<Camera>();
    aimCamera_->Initialize();
    aimCamera_->SetTranslate(kInitializeAimCameraTranslate);
    aimCamera_->SetRotate({ 0.0f, 0.0f, 0.0f });
    if (stageId_ == "stage01") {
        const auto& lightCfg = GameplayConfigLoader::Get().lightingAndFog;
        camera_->SetFarClip(lightCfg.stage01CameraFarClip);
        camera_->SetNearClip(lightCfg.stage01CameraNearClip);
        aimCamera_->SetFarClip(lightCfg.stage01CameraFarClip);
        aimCamera_->SetNearClip(lightCfg.stage01CameraNearClip);
    }
    Logger::Log("GamePlayScene::Initialize: aimCamera initialized successfully");

    POINT centerMousePosition;
    centerMousePosition.x = WinApp::GetInstance()->GetClientWidth() / kInitializeCenterMousePositionXDivisor;
    centerMousePosition.y = WinApp::GetInstance()->GetClientHeight() / kInitializeCenterMousePositionYDivisor;

    ClientToScreen(WinApp::GetInstance()->GetHwnd(), &centerMousePosition);
    SetCursorPos(centerMousePosition.x, centerMousePosition.y);
    debugCameraController_ = std::make_unique<DebugCameraController>();
    debugCameraController_->SetTargetCamera(camera_.get());

    SkinningObject3dManager::GetInstance()->SetDefaultCamera(camera_.get());
    Object3dManager::GetInstance()->SetDefaultCamera(camera_.get());
    // Managers
    // EffectManager本体はゲーム起動時に初期化済みなので、
    // このシーンで使用するカメラだけを設定する。
    EffectManager::GetInstance()->SetCamera(camera_.get());
    EffectManager::GetInstance()->SetGameplayLighting(true);
    // SkinningObject3d

    TextureManager::GetInstance()->LoadTexture("resources/Textures/BaseColor_Cube.png");
    TextureManager::GetInstance()->LoadTexture(stageSettings_.skybox);
    TextureManager::GetInstance()->LoadTexture("resources/Textures/aim.png");

    // nodeLoad
    Model* playerModel = ModelManager::GetInstance()->Load("fish/fish.obj");
    clearPlayerBoundsCenter_ = playerModel->GetBoundsCenter();
    clearPlayerBoundsRadius_ = playerModel->GetBoundsRadius();

    // エネミー・弾モデル
    enemyModel_ = ModelManager::GetInstance()->Load("Debug/BaikinMusi/baikinMusi.obj");
    if (stageId_ == "stage01") {
        const auto& enemyAppearances = EnemyConfigLoader::Get().appearances;
        for (const EnemyAppearanceModelConfig& appearance : enemyAppearances.stageModels) {
            if (appearance.stage == stageId_) {
                ModelManager::GetInstance()->Load(appearance.model);
            }
        }
        for (const EnemyAppearancePartConfig& part : enemyAppearances.parts) {
            ModelManager::GetInstance()->Load(part.model);
        }
    }
    enemyBulletModel_ = ModelManager::GetInstance()->Load("Enemy/Bullet/LowPolySphere/lowPolySphere.obj");
    // Particle

    EulerTransform t { };
    t.translate = { 0.0f, 0.0f, 0.0f };
    t.scale = kInitializetScale;
    Vector3 position { 0.0f, 1.0f, 0.0f };

    // Light

    ApplyStageVisualPreset();

    // フローズンステージの敵弾は、ボス・通常敵ともに霧から除外する。
    enemyBulletManager_.SetFogExclusionEnabled(stageId_ == "stage03");
    const auto& lightCfg = GameplayConfigLoader::Get().lightingAndFog;
    AtmospherePreset atmosphere = VisualPresetLibrary::GetInstance().GetAtmosphere(stageId_);
    if (stageId_ == "stage01" && !lightCfg.stage01FogEnabled) { atmosphere.distanceFog.density = 0.0f; }
    SceneManager::GetInstance()->ApplyAtmospherePreset(atmosphere);
    FogVolumeManager* fogVolumeManager = SceneManager::GetInstance()->GetFogVolumeManager();
    if (VolumetricLightRenderer* volume = SceneManager::GetInstance()->GetVolumetricLightRenderer();
        volume != nullptr && fogVolumeManager != nullptr) {
        FogPreset fogPreset;
        volume->SetFogDensity(kDefaultVolumetricFogDensity);
        volume->SetMaxDistance(kDefaultVolumetricFogMaxDistance);
        if (stageId_ == "tutorial") {
            volume->SetFogDensity(kTutorialVolumetricFogDensity);
        }
        if (stageId_ == "stage01") {
            if (!lightCfg.stage01FogEnabled) {
                volume->SetFogDensity(0.0f);
            } else {
                volume->SetFogDensity(lightCfg.stage01SurfaceVolumetricFogDensity);
                volume->SetMaxDistance(lightCfg.stage01SurfaceVolumetricFogMaxDistance);
            }
            fogPreset.parameters.isEnabled = lightCfg.stage01FogEnabled;
            fogPreset.parameters.color = lightCfg.stage01SurfaceFogColor;
            fogPreset.parameters.noiseScale = kInitializeFogPresetParametersNoiseScaleDefault;
            fogPreset.parameters.baseHeight = stageSettings_.floorHeight + kInitializeFogPresetParametersBaseHeightOffset;
            fogPreset.parameters.heightDensity = 0.0f;
            fogPreset.parameters.heightFalloff = kInitializeFogPresetParametersHeightFalloffDefault;
        } else if (stageId_ == "stage04") {
            // OPEN OCEAN: 全体の霧を止め、局所的な海霧の濃淡を確認する。
            volume->SetFogDensity(0.0f);
            volume->SetMaxDistance(kStage04VolumetricFogMaxDistance);
            fogPreset.parameters.isEnabled = true;
            fogPreset.parameters.color = kStage04FogColor;
            fogPreset.parameters.baseHeight = stageSettings_.floorHeight + kStage04FogBaseHeightOffset;
            fogPreset.parameters.heightDensity = 0.0f;
            fogPreset.parameters.heightFalloff = kStage04FogHeightFalloff;
            // 大きな濃淡が横風と緩い上昇流で動くようにする。
            fogPreset.parameters.noiseScale = kStage04FogNoiseScale;
            fogPreset.parameters.noiseStrength = kStage04FogNoiseStrength;
            fogPreset.parameters.noiseVelocity = kStage04FogNoiseVelocity;

            FogVolumeSettings& centerMist = fogPreset.volumes[0];
            centerMist.isEnabled = true;
            centerMist.shape = FogVolumeShape::Box;
            centerMist.center = { 0.0f, stageSettings_.floorHeight + kStage04CenterMistHeightOffset, kStage04CenterMistZ };
            centerMist.halfExtents = kStage04CenterMistHalfExtents;
            centerMist.density = kStage04CenterMistDensity;
            centerMist.edgeSoftness = kStage04CenterMistSoftness;

            FogVolumeSettings& westMist = fogPreset.volumes[1];
            westMist = centerMist;
            westMist.center = { kStage04WestMistX, stageSettings_.floorHeight + kStage04WestMistHeightOffset, kStage04WestMistZ };
            westMist.halfExtents = kStage04WestMistHalfExtents;
            westMist.density = kStage04WestMistDensity;
            westMist.edgeSoftness = kStage04WestMistSoftness;

            FogVolumeSettings& eastMist = fogPreset.volumes[2];
            eastMist = centerMist;
            eastMist.center = { kStage04EastMistX, stageSettings_.floorHeight + kStage04EastMistHeightOffset, kStage04EastMistZ };
            eastMist.halfExtents = kStage04EastMistHalfExtents;
            eastMist.density = kStage04EastMistDensity;
            eastMist.edgeSoftness = kStage04EastMistSoftness;

            // 球状の霧を重ね、平らな上端に盛り上がりと濃い部分を作る。
            FogVolumeSettings& centerBillow = fogPreset.volumes[3];
            centerBillow.isEnabled = true;
            centerBillow.shape = FogVolumeShape::Sphere;
            centerBillow.center = { kStage04CenterBillowX, stageSettings_.floorHeight + kStage04CenterBillowHeightOffset, kStage04CenterBillowZ };
            centerBillow.radius = kStage04CenterBillowRadius;
            centerBillow.density = kStage04CenterBillowDensity;
            centerBillow.edgeSoftness = kStage04CenterBillowSoftness;

            FogVolumeSettings& eastBillow = fogPreset.volumes[4];
            eastBillow = centerBillow;
            eastBillow.center = { kStage04EastBillowX, stageSettings_.floorHeight + kStage04EastBillowHeightOffset, kStage04EastBillowZ };
            eastBillow.radius = kStage04EastBillowRadius;
            eastBillow.density = kStage04EastBillowDensity;
        } else if (stageId_ == "stage03") {
            // Keep the ice air clear while retaining a faint cold haze.
            volume->SetFogDensity(kStage03VolumetricFogDensity);
            fogPreset.parameters.isEnabled = true;
            fogPreset.parameters.color = lightCfg.frozenFogColor;
            fogPreset.parameters.noiseScale = kInitializeFogPresetParametersNoiseScaleDefault;
            fogPreset.parameters.noiseStrength = kStage03FogNoiseStrength;
            fogPreset.parameters.noiseVelocity = lightCfg.frozenFogNoiseVelocity;
            FogVolumeSettings& footFog = fogPreset.volumes[0];
            footFog.isEnabled = true;
            footFog.shape = FogVolumeShape::Box;
            footFog.center = { stageSettings_.bossPosition.x, kInitializeFootFogCenterY, stageSettings_.bossPosition.z };
            footFog.halfExtents = kStage03FootFogHalfExtents;
            footFog.density = kStage03FootFogDensity;
            footFog.edgeSoftness = kStage03FootFogSoftness;
            FogVolumeSettings& lightMist = fogPreset.volumes[1];
            lightMist.isEnabled = true;
            lightMist.shape = FogVolumeShape::Box;
            lightMist.center = stageSettings_.bossPosition + kInitializeLightMistCenter;
            lightMist.halfExtents = kStage03LightMistHalfExtents;
            lightMist.density = kStage03LightMistDensity;
            lightMist.edgeSoftness = kStage03LightMistSoftness;
        }
        fogVolumeManager->ApplyPreset(fogPreset);
    }
    if (stageId_ == "stage03") {
        auto* lights = LightManager::GetInstance();
        const Vector3 bossPosition = stageSettings_.bossPosition;
        bossSpotLightHandle_ = lights->AddSpotLight(lightCfg.bossSpotLightColor,
            bossPosition + lightCfg.bossSpotLightOffset, lightCfg.bossSpotLightDirection, lightCfg.bossSpotLightIntensity, lightCfg.bossSpotLightDistance, lightCfg.bossSpotLightDecay, lightCfg.bossSpotLightCosAngle);
        lights->SetSpotLightCosFalloffStart(bossSpotLightHandle_, kStage03BossSpotCosFalloffStart);
        lights->SetSpotLightShadowEnabled(bossSpotLightHandle_, true);
        lights->SetSpotLightVolumetricEnabled(bossSpotLightHandle_, true);
        bossPointLightHandle_ = lights->AddPointLight(lightCfg.bossPointLightColor,
            bossPosition + lightCfg.bossPointLightOffset, lightCfg.bossPointLightIntensity, lightCfg.bossPointLightRadius, lightCfg.bossPointLightDecay);
        lights->SetPointLightShadowEnabled(bossPointLightHandle_, true);
    }

    // Sound
    PlayAudioBgm("Gameplay");


    playerHud_.InitializeReticles();

    pauseMenu_.Initialize(kDefaultFont, {
        .adjustMouseSensitivity = std::bind_front(&GamePlayScene::AdjustPauseMouseSensitivity, this),
        .toggleControlMode = std::bind_front(&GamePlayScene::TogglePauseControlMode, this),
        .cycleCameraPreset = std::bind_front(&GamePlayScene::CyclePauseCameraPreset, this),
        .adjustCameraDistance = std::bind_front(&GamePlayScene::AdjustPauseCameraDistance, this),
        .adjustCameraFov = std::bind_front(&GamePlayScene::AdjustPauseCameraFov, this)
    });

    playerHud_.InitializeWeaponPanel(kDefaultFont, kWeaponFont);
    railBranchHud_.Initialize(kDefaultFont, stageSettings_.railBranch.isEnabled);

    scoreHud_.Initialize(kDefaultFont);
    bossHpHud_.Initialize(kDefaultFont);
    bossNamePresentation_.Initialize(kDefaultFont);
    // サーキットバイザーHUD（CombatFlow.json の EnableCircuitVisorHud で制御）。
    if (GameplayConfigLoader::Get().damageAndFeedback.enableCircuitVisorHud) {
        circuitVisorHud_.Initialize();
    }

    playerHud_.InitializeGauges();

    Logger::Log("GamePlayScene::Initialize: Allocating skyBox");
    skyBox_ = std::make_unique<SkyBox>();
    Logger::Log("GamePlayScene::Initialize: Initializing skyBox");
    skyBox_->Initialize(DirectXCommon::GetInstance());
    skyBox_->SetOceanSkyEnabled(stageId_ == "stage01");
    skyBox_->SetOceanCloudsEnabled(false);
    Logger::Log("GamePlayScene::Initialize: Setting skyBox texture");
    skyBox_->SetTexture(stageSettings_.skybox);
    Logger::Log("GamePlayScene::Initialize: skyBox initialization finished");

    // Playerクラス
    Logger::Log("GamePlayScene::Initialize: Starting player initialization");
    player_ = std::make_unique<Player>();
    player_->SetStageRail(*stageRail_);
    player_->Initialize(playerModel, kFlightModelPath, std::move(preparedFlightAnimation_));
    player_->SetAssaultSight(this);
    preparedFlightAnimation_.reset();
    player_->BlockFireUntilRelease();
    player_->SetCamera(camera_.get());
    player_->SetDebugCameraController(debugCameraController_.get());
    mouseSensitivity_ = PauseMenu::GetSharedMouseSensitivity();
    player_->SetControlMode(controlMode_);
    player_->SetMouseSensitivity(mouseSensitivity_);
    playerHud_.InitializePlayerState(*player_, kWeaponFont);
    lastPlayerHp_ = player_->GetCurrentHp();
    damageFlashRemainingSeconds_ = 0.0f;
    damageChromaticRemainingSeconds_ = 0.0f;
    visorGlitchRemainingSeconds_ = 0.0f;
    visorGlitchDamageTint_ = 0.0f;
    visorCrackFlashRemainingSeconds_ = 0.0f;
    shieldVisorGlow_ = 0.0f;
    shieldDeflectPulseRemainingSeconds_ = 0.0f;
    shieldBreakEffectRemainingSeconds_ = 0.0f;
    lastShieldDeflectCount_ = player_->GetShieldDeflectCount();
    lastShieldBreakCount_ = player_->GetShieldBreakCount();
    hasLastShieldCounters_ = true;
    electricGateShockRemainingSeconds_ = 0.0f;
    lowHpPulseElapsedSeconds_ = 0.0f;
    gameplayRumbleRemainingSeconds_ = 0.0f;
    gameplayRumbleLeft_ = 0.0f;
    gameplayRumbleRight_ = 0.0f;

    Vector3 playerStartPos = { 0.0f, 0.0f, 0.0f };
    Vector3 playerStartRot = { 0.0f, 0.0f, 0.0f };

    if (!preparedLevelData_) {
        preparedLevelData_ = std::make_unique<LevelData>(LevelDataLoader{}.Load(stageSettings_.layoutFile));
    }
    const LevelData& levelData = *preparedLevelData_;
    swarmWaves_.clear();
    if (levelData.swarmWaves) {
        swarmWaves_ = *levelData.swarmWaves;
    } else {
        for (float distance : stageSettings_.swarmWaveDistances) {
            swarmWaves_.push_back({distance});
        }
    }

    if (!levelData.playerSpawns.empty()) {
        const LevelData::PlayerSpawnData& spawn = levelData.playerSpawns[0];
        playerStartPos = spawn.translation;
        playerStartRot = spawn.rotation;
    }

    if (stageId_ == "stage01" && !stageSettings_.allRangeMode) {
        playerStartPos = stageRail_->GetPositionByDistance(0.0f);
    }
    player_->SetTranslate(playerStartPos);
    player_->SetRotate(playerStartRot);
    player_->SetRailFrame(playerStartPos, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f });
    if (!stageSettings_.allRangeMode) {
        player_->UpdateRailHeightRange(0.0f);
    }
    if (stageSettings_.allRangeMode) {
        player_->EnableAllRangeMode(stageSettings_.flightAreaRadius,
            stageSettings_.flightMinHeight, stageSettings_.flightMaxHeight);
        camera_->SetFarClip(kAllRangeCameraFarClip);
        camera_->LookAt(playerStartPos - player_->GetFlightForward() * gameplayCamera_.GetBackwardOffset() +
            Vector3 { 0.0f, GameplayCameraController::kAllRangeUpwardOffset, 0.0f }, playerStartPos + player_->GetFlightForward() * kInitializeGetFlightForwardMultiplier);
        camera_->Update();
    }

    bossController_ = std::make_unique<BossEncounterController>();
    ConfigureBossEncounter(stageSettings_.bossType, stageSettings_.bossSpawnDistance,
        stageSettings_.bossPosition, stageSettings_.bossRailAutoExtension);

    Logger::Log("GamePlayScene::Initialize: player initialized successfully");
    if (!stageSettings_.recoveryItemDistances.empty()) {
        stageSettings_.recoveryItemPositions.clear();
        for (float distance : stageSettings_.recoveryItemDistances) {
            stageSettings_.recoveryItemPositions.push_back(
                stageRail_->GetPositionByDistance(distance));
        }
    }
    recoveryItems_.Initialize(stageSettings_.recoveryItemPositions);
    InitializeSavePoints();
    InitializeElectricGates();
    if (stageId_ == "stage03") {
        EffectManager::GetInstance()->AttachEffect("IceMotes", player_.get());
    }
    player_->StartEngineEffects();

    enemySpawner_.Initialize(stageId_, enemyModel_, enemyBulletModel_, player_.get());
    CreateLevelObjects(levelData);
    preparedLevelData_.reset();
    loadingAssets_.clear();

    // ペイント弾を撃つ敵を、レールの左右へ交互に配置する。
    for (size_t enemyIndex = 0; enemyIndex < stageSettings_.paintEnemyDistances.size(); ++enemyIndex) {
        const float distance = stageSettings_.paintEnemyDistances[enemyIndex];
        const StageRailPose pose = stageRail_->GetPose(distance);
        float sideOffset = kInitializeSideOffsetDefault;
        if (enemyIndex % 2 == 0) {
            sideOffset = -kInitializeSideOffsetOffset;
        }
        enemySpawner_.SpawnPaintEnemy(
            pose.position + pose.right * sideOffset + pose.up * kInitializePaintEnemyPositionMultiplier, enemies_);
    }

    editorManager_->SetSceneObjectManager(sceneObjectManager_.get());

    stageFloor_.Initialize(stageSettings_, stageId_, *camera_, *stageRail_,
        isOceanFrustumCullingEnabled_, isOceanFineWaveLodEnabled_);
    if (stageId_ == "stage01" && stageFloor_.GetOceanSurface()) {
        waterPillars_ = std::make_unique<WaterPillars>(*camera_);
        fishSchool_.Initialize();
        seabirds_.Initialize();
        InitializeWaterPillars();
    }

    InitializeTutorialPresentation();
    InitializeStageObjectiveBanner();
    if (stageId_ == "stage01" &&
        std::wstring(GetCommandLineW()).find(L"--verify-coil-performance") != std::wstring::npos) {
        // 実際の描画オブジェクトを使い、回収と状態初期化を検証する。
        auto pooledBullet = enemyBulletManager_.AcquireNormalBullet(enemyBulletModel_);
        const auto* originalBullet = pooledBullet.get();
        pooledBullet->SetDamage(9);
        pooledBullet->SetCollisionRadius(9.0f);
        pooledBullet->SetScale({ 2.0f, 2.0f, 2.0f });
        pooledBullet->SetFogEnabled(false);
        pooledBullet->SetDead();
        enemyBulletManager_.Add(std::move(pooledBullet));
        enemyBulletManager_.Update({}, { 0.0f, 0.0f, 1.0f });
        auto reusedBullet = enemyBulletManager_.AcquireNormalBullet(enemyBulletModel_);
        const Vector3 scale = reusedBullet->GetObject3d()->GetScale();
        if (reusedBullet.get() != originalBullet || !reusedBullet->IsAlive() ||
            reusedBullet->GetDamage() != 1 || reusedBullet->GetCollisionRadius() != 1.5f ||
            !reusedBullet->IsFogEnabled() || std::abs(scale.x - 0.70f) > 0.0001f ||
            std::abs(scale.y - 0.70f) > 0.0001f || std::abs(scale.z - 0.70f) > 0.0001f) {
            throw std::runtime_error("Normal enemy bullet pool reuse verification failed");
        }
        Logger::Log("[CoilPerformance] PASS: normal bullet recycled and reset");
        railDistance_ = stageSettings_.bossSpawnDistance;
        const Vector3 position = stageRail_->GetPositionByDistance(railDistance_);
        player_->SetRailFrame(position, { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 });
        player_->SetTranslate(position);
        Logger::Log("[CoilPerformance] verification started near boss");
    }
    isDashVerification_ = stageId_ == "stage01" &&
        std::wstring(GetCommandLineW()).find(L"--verify-dash-enemy") != std::wstring::npos;
    if (isDashVerification_) {
        const bool underwater = std::wstring(GetCommandLineW()).find(L"--dash-underwater") != std::wstring::npos;
        railDistance_ = underwater ? 2800.0f : 850.0f;
        if (underwater) { stageRail_->UpdateLowerRoute(0.0f, railDistance_, -1.0f, true); }
        const Vector3 position = stageRail_->GetPositionByDistance(railDistance_);
        player_->SetRailFrame(position, { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 });
        player_->SetTranslate(position);
        debugCameraController_->SetDebugMode(true);
        camera_->LookAt(position + Vector3 { 0, 8, -35 }, position + Vector3 { 0, 0, 110 });
        camera_->Update();
        Logger::Log("[DashSmoke] Started near DASHENEMY");
    }
    if (stageId_ == "stage01" &&
        std::wstring(GetCommandLineW()).find(L"--verify-underwater-atmosphere") != std::wstring::npos) {
        debugCameraController_->SetDebugMode(true);
        camera_->LookAt({ 12.0f, -77.0f, 2020.0f }, { 0.0f, -83.0f, 2180.0f });
        camera_->Update();
        Logger::Log("[UnderwaterSmoke] Fixed underwater verification camera");
    }
    if (stageId_ == "stage01" &&
        std::wstring_view(GetCommandLineW()).find(L"--verify-ruins-entry") != std::wstring_view::npos) {
        railDistance_ = GameplayConfigLoader::Get().ruinsAndFlow.ruinsEntryCameraStartDistance - 12.0f;
        const StageRailPose pose = player_->RefreshRailFrame(railDistance_);
        player_->SetRotate({ 0.0f, -std::atan2(pose.forward.x, pose.forward.z), 0.0f });
        player_->SetTranslate(pose.position);
        Logger::Log("[RuinsEntrySmoke] Started before the grand temple");
    }
    const bool shouldResumeFromCheckpoint = !shouldStartInTraining_ && !shouldStartInOpening_
        && savedCheckpoint_.isActive
        && savedCheckpoint_.stageId == stageId_
        && std::wstring_view(GetCommandLineW()).find(L"--verify-") == std::wstring_view::npos;
    if (shouldResumeFromCheckpoint) {
        railDistance_ = savedCheckpoint_.railDistance;
        const StageRailPose pose = player_->WarpToRail(railDistance_);
        enemySpawner_.SyncSwarmWavesAfterWarp(railDistance_, swarmWaves_);
        InitializeSavePoints();
        gameplayCamera_.ResetFollow();
        UpdateCamera(pose.position, pose.forward, pose.right, pose.up, railDistance_);
        UpdateRailBranchPresentation(railDistance_);
        Logger::Log("[SavePoint] Resumed from checkpoint at distance " + std::to_string(railDistance_));
    } else if (stageId_ == "stage01" &&
        std::wstring_view(GetCommandLineW()).find(L"--verify-") == std::wstring_view::npos) {
        if (isStageOpeningEnabled_ && (shouldStartInTraining_ || shouldStartInOpening_)) { BeginStageOpening(); }
        if (shouldStartInTraining_) { BeginConnectedTraining(); }
    }
    if (!shouldResumeFromCheckpoint && !stageSettings_.allRangeMode && !debugCameraController_->GetDebugMode()) {
        // 初回の機体更新が、ステージと無関係な初期カメラで画面内補正しないようにする。
        const StageRailPose pose = stageRail_->GetPose(railDistance_);
        gameplayCamera_.ResetFollow();
        UpdateCamera(pose.position, pose.forward, pose.right, pose.up, railDistance_);
    }
    Logger::Log("GamePlayScene::Initialize: Completed successfully");
    if (stageId_ == "stage01") {
        const double elapsedMs = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - initializationStart).count();
        Logger::Log(std::format("[StageInitialize] stage={} cpuWallMs={:.3f}", stageId_, elapsedMs));
    }
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    RegisterSplineWarpTool();
#endif
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    RegisterDevelopmentPanel();
#endif
}

// エンカウンターが所有しているボスを参照する。シーン自身はボスを所有しない。
BaseBoss* GamePlayScene::GetActiveBoss() const
{
    if (bossController_ == nullptr) {
        return nullptr;
    }
    return bossController_->GetActiveBoss();
}

// ポーズや演出の状態を確認し、レール・機体・敵・判定・カメラ・UIを更新する。
void GamePlayScene::Update()
{
    auto& fpsMonitor = FpsMonitor::GetInstance();
    fpsMonitor.SetContext(stageId_);
    EffectManager::GetInstance()->BeginLightFrame(GameplayConfigLoader::Get().effectLightPool);
    fpsMonitor.SetCounter("Enemies", enemies_.size());
    fpsMonitor.SetCounter("EnemyBullets", enemyBulletManager_.GetBullets().size());
    fpsMonitor.SetCounter("StageObjects", levelObjects_.size());
    Input* input = Input::GetInstance();
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    if (input && input->IsKeyTrigger(DIK_F4) &&
        (enemyPlacementOpen_ || (!isPaused_ && (!player_ || !player_->IsClearing())))) {
        SetEnemyPlacementMode(!enemyPlacementOpen_);
    }
    if (enemyPlacementOpen_) {
        if (!ImGui::GetIO().WantTextInput) enemyPlacementCamera_.Update();
        camera_->Update();
        return;
    }
    if (input && input->IsKeyTrigger(DIK_END) && !ImGui::GetIO().WantTextInput &&
        !isPaused_ && player_ && !player_->IsDead() && !player_->IsClearing()) {
        BeginClearPresentation();
    }
#endif
    if (player_ && player_->IsClearing()) {
        EffectManager::GetInstance()->Update();
        UpdateClearPresentation();
        return;
    }
    if (UpdateTutorialPresentation()) return;
    // TABキーによるポーズメニュー（Pause Menu）切り替え
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    if (input != nullptr && input->IsKeyTrigger(DIK_F6)) {
        isDevelopmentPaused_ = !isDevelopmentPaused_;
        stepDevelopmentFrame_ = false;
    }
    if (isDevelopmentPaused_ && input != nullptr && input->IsKeyTrigger(DIK_F7) &&
        (input->IsKeyPressed(DIK_LSHIFT) || input->IsKeyPressed(DIK_RSHIFT))) {
        stepDevelopmentFrame_ = true;
    }
    if (isDevelopmentPaused_ && !stepDevelopmentFrame_) {
        debugCameraController_->Update();
        camera_->Update();
        return;
    }
    stepDevelopmentFrame_ = false;
#endif
    PauseRequest pauseRequest = PauseMenu::GetPauseRequest(input);
    if (pauseRequest == PauseRequest::Toggle && isPaused_ &&
        pauseMenu_.GetSettingsTransitionProgress() < 1.0f) {
        pauseRequest = PauseRequest::None;
    }
    const bool hasPauseRequest = pauseRequest != PauseRequest::None;
    if (pauseRequest == PauseRequest::ControllerDisconnected) {
        SetPaused(true);
    } else if (pauseRequest == PauseRequest::Toggle) {
        SetPaused(!isPaused_);
        SoundManager::GetInstance()->Play("PauseToggle");
        if ((stageId_ == "tutorial" || IsConnectedTrainingActive()) && isPaused_) {
            tutorialController_.NotifyManualPauseOpened();
        }
    }
    if (hasPauseRequest) {
        pauseMenu_.Reset(pauseRequest == PauseRequest::Toggle && isPaused_);
        if (player_) player_->BlockFireUntilRelease();
    }

    SceneManager::GetInstance()->SetPauseMenuOpen(isPaused_);
    if (isPaused_) {
        if (!hasPauseRequest && input) {
            HandlePauseMenuAction(pauseMenu_.HandleInput(*input));
        }
        pauseMenu_.UpdateSettingsTransition(TimeManager::GetInstance()->GetUnscaledDeltaTime(), camera_->GetFovY());
        const bool isSettingsAnimationActive = pauseMenu_.IsSettingsAnimationActive();
        if (isPaused_ && player_) {
            player_->SetSettingsPresentation(pauseMenu_.GetSettingsAnimationProgress(), isSettingsAnimationActive);
            if (const auto match = player_->GetSettingsWingScreenMatch()) {
                pauseMenu_.SetSettingsWingScreenMatch(*match);
            }
        }
        pauseMenu_.UpdateDisplay(input, mouseSensitivity_, cameraPreferences_, cameraSaveSucceeded_);

        if (isPaused_) {
            SceneManager::GetInstance()->SetPostEffectEnabled(PostEffectType::GaussianFilter, !isSettingsAnimationActive);
            SceneManager::GetInstance()->SetPostEffectEnabled(PostEffectType::GrayScale, !isSettingsAnimationActive);
            SceneManager::GetInstance()->SetCameraShakeStrength(0.0f);
            SceneManager::GetInstance()->RemovePostEffect(PostEffectType::CameraShake);
        }
        SceneManager::GetInstance()->SetPauseMenuOpen(isPaused_);
        // ポーズ中はゲームオブジェクトの更新を停止する。
        debugCameraController_->Update();
        camera_->Update();
        return;
    }
    // 時間停止中はゲーム世界を更新しない。
    // チュートリアルUIは、今後この判定より前でUnscaledDeltaTimeを使って更新する。
    if (TimeManager::GetInstance()->GetDeltaTime() <= 0.0f) {
        debugCameraController_->Update();
        camera_->Update();
        return;
    }

    // HPが尽きた後は通常のゲーム進行を止め、落下と爆発だけを更新する。
    if (player_ && player_->IsDead()) {
        TimeManager::GetInstance()->SetTimeScale(1.0f);
        openingQteVignetteStrength_ = 0.0f;
        playerHud_.HideGauges();
        player_->Update();

        // 落下するPlayerとの距離を保ちながら、カメラも滑らかに追従する。
        if (camera_) {
            gameplayCamera_.UpdateDeathFollow(
                *camera_, player_->GetTranslate(), TimeManager::GetInstance()->GetDeltaTime());
        }

        if (player_->IsDeathExplosionReady()) {
            const auto& damageCfg = GameplayConfigLoader::Get().damageAndFeedback;
            if (player_->TryPlayDeathExplosion()) {
                cameraShakeTime_ = damageCfg.cameraShakeTimeSeconds;
                cameraShakeDuration_ = damageCfg.cameraShakeDurationSeconds;
                cameraShakeStrength_ = kPlayerDeathExplosionShakeStrength;
            }

            playerDeathAfterExplosionTimer_ +=
                TimeManager::GetInstance()->GetDeltaTime();
            if (playerDeathAfterExplosionTimer_ >= damageCfg.playerDeathAfterExplosionDelaySeconds) {
                ResetGameplayPostEffects();
                const float totalLength = stageRail_ ? stageRail_->GetTotalLength() : 0.0f;
                const float progressPercent = totalLength > 0.0f
                    ? std::clamp(railDistance_ / totalLength * kProgressPercentScale, 0.0f, kProgressPercentScale)
                    : 0.0f;
                SceneManager::GetInstance()->RequestGameOverScene(stageId_, scoreHud_.GetScore(), progressPercent, isStageOpeningActive_);
                return;
            }
        }

        EffectManager::GetInstance()->Update();
        UpdatePlayerDamagePostEffects();
        UpdateCameraShakePostEffect();
        return;
    }
    if (IsConnectedTrainingActive() && railDistance_ >= stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate)) {
        FinishConnectedTraining();
    } else if (isStageOpeningActive_ && railDistance_ >= stageRail_->GetMarkerDistance(StageRailMarker::Stage01Start)) {
        FinishStageOpening();
    }
    /* ステージ確認用のワープ入力を無効化。
    // F3: 浮上完了地点へワープ。
    if (Input::GetInstance()->IsKeyTrigger(DIK_F3)) {
        WarpToSurfaceExit();
    }
    */
    // V: ボスの登場直前まで進む。
    const float bossWarpDistance = (std::max)(0.0f, stageSettings_.bossSpawnDistance - GameplayConfigLoader::Get().ruinsAndFlow.bossWarpLeadDistance);
    if (input && input->IsKeyTrigger(DIK_V) && stageSettings_.bossType != "None" &&
        (IsConnectedTrainingActive() || isStageOpeningActive_ || railDistance_ < bossWarpDistance)) {
        if (IsConnectedTrainingActive()) { FinishConnectedTraining(); }
        if (isStageOpeningActive_) { FinishStageOpening(); }
        player_->EndCinematic();
        stageRail_->ResetBranches(stageSettings_.railBranch, stageSettings_.ruinsBranch);
        railDistance_ = bossWarpDistance;
        player_->ClearHomingTargets();
        enemyBulletManager_.Clear();
        const StageRailPose pose = player_->WarpToRail(railDistance_);
        enemySpawner_.SyncSwarmWavesAfterWarp(railDistance_, swarmWaves_);
        debugCameraController_->SetDebugMode(false);
        gameplayCamera_.ResetFollow();
        cameraShakeTime_ = cameraShakeDuration_ = cameraShakeStrength_ = 0.0f;
        UpdateCamera(pose.position, pose.forward, pose.right, pose.up, railDistance_);
        UpdateRailBranchPresentation(railDistance_);
    }
    // 遺跡突入中も戦闘を進め、自機の操縦だけを演出に切り替える。
    const auto& ruinsFlow = GameplayConfigLoader::Get().ruinsAndFlow;
    const bool isRuinsEntry = stageId_ == "stage01" && !IsConnectedTrainingActive() && !isStageOpeningActive_ &&
        railDistance_ >= ruinsFlow.ruinsEntryStartDistance && railDistance_ < ruinsFlow.ruinsEntryEndDistance &&
        stageRail_->IsRuinsRouteActive(railDistance_) && !debugCameraController_->GetDebugMode();
    if (!isRuinsEntry) { player_->EndCinematic(); }
    if (!IsConnectedTrainingActive()) {
        stageObjectiveBanner_.Update(TimeManager::GetInstance()->GetDeltaTime());
    }

    // 敵全体の更新
    {
        FpsScope fpsScope("Gameplay.Enemies");
        const float enemyDeltaSeconds = TimeManager::GetInstance()->GetDeltaTime();
        for (std::unique_ptr<BaseEnemy>& enemy : enemies_) {
            if (enemy->IsFallingOut()) {
                enemy->UpdateFallOut(camera_.get());
                continue;
            }
            if (stageId_ == "stage01") { enemy->SetAppearanceTarget(player_->GetTranslate()); }
            const Vector3 startPosition = enemy->GetPosition();
            enemy->Update();
            enemy->RecordMotion(startPosition, enemyDeltaSeconds);
        }

        std::erase_if(enemies_, [](const std::unique_ptr<BaseEnemy>& enemy) {
            return enemy->ShouldRemove();
        });
    }
    const Vector3 currentRailPosition =
        stageRail_->GetPositionByDistance(railDistance_);
    Vector3 currentRailForward =
        stageRail_->CalculateForward(railDistance_, currentRailPosition);
    if (stageSettings_.allRangeMode) {
        currentRailForward = player_->GetFlightForward();
    }
    enemyBulletManager_.Update(
        player_->GetTranslate(),
        currentRailForward);

    if (!IsConnectedTrainingActive() && !isStageOpeningActive_) {
        enemySpawner_.UpdateSwarmWaves(railDistance_, currentRailPosition.y, swarmWaves_,
            bossController_->IsSpawned(), enemies_);
    }

    // ボスを更新し、このフレームの演出を反映する。
    bossController_->Update(railDistance_);
    if (isStageOpeningActive_ && !IsConnectedTrainingActive() && !isStageOpeningRetreating_) {
        const BaseBoss* activeBoss = GetActiveBoss();
        if (!IsOpeningQteRunning() &&
            (railDistance_ >= stageRail_->GetMarkerDistance(StageRailMarker::OpeningRetreat) ||
                (activeBoss != nullptr && activeBoss->IsDead()))) {
            BeginStageOpeningRetreat();
        }
    }
    bossController_->ApplyPresentation(cameraShakeTime_, cameraShakeDuration_, cameraShakeStrength_);
    if (bossController_->DidExtendRailThisFrame()) {
        stageFloor_.ExtendToRailLength(stageRail_->GetTotalLength(), camera_->GetFarClip());
    }

    // ボスの死亡演出後、機体を映すカメラ演出と暗転を経てクリアへ遷移。
    if (const BaseBoss* activeBoss = GetActiveBoss();
        !isStageOpeningActive_ && activeBoss != nullptr && activeBoss->IsDead()) {
        // 撃破演出ではゲージの追従更新が止まるため、直前の位置に描画しない。
        playerHud_.HideGauges();
        // 残存する敵弾を即座に消去し、すり抜けや余計な被弾を防ぐ。
        enemyBulletManager_.Clear();
        ClearCheckpoint();

        if (activeBoss->IsDeathSequenceFinished()) {
            EffectManager::GetInstance()->Update();
            UpdateClearPresentation();
            return;
        }

        // 死亡演出中も自機・海面・魚群・海鳥・カメラ・エフェクトを動かし続け、世界のフリーズを防ぐ。
        const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
        const float nextRailDistance = AdvanceRailDistance();
        const auto [currentPosition, forward, railRight, railUp] = UpdatePlayerTransform(nextRailDistance);
        railDistance_ = nextRailDistance;
        UpdateCamera(currentPosition, forward, railRight, railUp, nextRailDistance);
        player_->UpdateAfterCamera(deltaTimeSeconds);
        UpdateCloudWake(deltaTimeSeconds);
        player_->UpdateEngineEffects();
        skyBox_->Update(camera_.get());
        if (OceanSurface* oceanSurface = stageFloor_.GetOceanSurface()) {
            oceanSurface->Update(deltaTimeSeconds);
            if (!IsConnectedTrainingActive()) {
                oceanSurface->UpdatePlayerWake(player_->GetTranslate(), player_->GetFlightForward(),
                    !player_->IsDead(), deltaTimeSeconds);
            }
            if (auto* fearWorm = dynamic_cast<FearWormEnemy*>(GetActiveBoss())) {
                fearWorm->UpdateOceanInteraction(*oceanSurface, deltaTimeSeconds);
            }
        }
        if (stageFloor_.GetOceanSurface() && player_ && !IsConnectedTrainingActive()) {
            const float seaHeight = stageSettings_.floorHeight;
            fishSchool_.UpdateMotion(currentPosition, forward, railRight, seaHeight, deltaTimeSeconds);
            seabirds_.UpdateMotion(currentPosition, forward, railRight, seaHeight, deltaTimeSeconds);
            fishSchool_.UpdateModels();
            seabirds_.UpdateModels();
        }
        stageFloor_.UpdatePlane();
        EffectManager::GetInstance()->Update();
        playerHud_.UpdateWeaponIcons(*player_, *camera_, true);
        bossHpHud_.Update(GetActiveBoss(), *camera_, deltaTimeSeconds);
        bossNamePresentation_.Update(GetActiveBoss(), deltaTimeSeconds);
        UpdateCameraShakePostEffect();
        return;
    }

    // エディターマネージャーの更新にカメラを渡す
    editorManager_->Update(camera_.get());

    // 分岐を確定してから、その距離のレール情報をプレイヤーが取得する。
    float nextRailDistance = AdvanceRailDistance();
    if (isRuinsEntry) {
        nextRailDistance = (std::min)(nextRailDistance, ruinsFlow.ruinsEntryEndDistance);
    }

    if (stageId_ == "stage02" && stageSettings_.bossType == "None"
        && nextRailDistance >= stageRail_->GetTotalLength()) {
        if (!stageSettings_.allRangeMode) {
            player_->UpdateRailHeightRange(nextRailDistance);
        }
        UpdateClearPresentation();
        return;
    }

    // 静的フラグ（初回フレームのログ出力用）
    static bool isFirstFrame = true;
#ifdef _DEBUG
    if (isFirstFrame) {
        Logger::Log("GamePlayScene::Update: First frame start");
    }
#endif

    gameplayCollisionSystem_->SyncRaycastTargets(
        enemies_,
        GetActiveBoss());

    // プレイヤーの位置・回転などのワールドトランスフォームの確定
    const Vector3 previousPlayerPosition = player_->GetTranslate();
    const auto [currentPosition, forward, railRight, railUp] = UpdatePlayerTransform(nextRailDistance, isRuinsEntry);
    const Vector3 playerPosition = player_->GetTranslate();
    enemyBulletManager_.UpdateApproachWarnings(playerPosition, forward, playerPosition - previousPlayerPosition,
        TimeManager::GetInstance()->GetDeltaTime());

    // 進行距離を更新
    railDistance_ = nextRailDistance;

    if (!IsConnectedTrainingActive() && !isStageOpeningActive_) {
        for (const auto& savePoint : savePoints_) {
            if (savePoint->Update(player_->GetTranslate(), TimeManager::GetInstance()->GetDeltaTime())) {
                savedCheckpoint_ = { stageId_, railDistance_, true };
                player_->Heal(player_->GetMaxHp());
                SoundManager::GetInstance()->Play("HealPickup");
                EffectManager::GetInstance()->PlayEffect("HealPickup", player_->GetTranslate());
                Logger::Log("[SavePoint] Checkpoint saved in " + stageId_ + " at distance " + std::to_string(railDistance_));
            }
        }

        for (const auto& gate : electricGates_) {
            gate->Update(player_->GetTranslate(), TimeManager::GetInstance()->GetDeltaTime());
            if (gate->CheckCollision(previousPlayerPosition, player_->GetTranslate()) &&
                player_->ApplyDamage(GimmickConfigLoader::Get().electricGate.contactDamage)) {
                electricGateShockRemainingSeconds_ = GameplayConfigLoader::Get().damageAndFeedback.electricGateShockDurationSeconds;
                EffectManager::GetInstance()->PlayEffect("DamageHit", player_->GetTranslate());
            }
        }
    }

    // 描画用カメラと仮想カメラの同期・更新
    UpdateCamera(currentPosition, forward, railRight, railUp, nextRailDistance);
    player_->UpdateAfterCamera(TimeManager::GetInstance()->GetDeltaTime());
    UpdateCloudWake(TimeManager::GetInstance()->GetDeltaTime());
    if (!IsConnectedTrainingActive() && !isStageOpeningActive_) { UpdateRailBranchPresentation(nextRailDistance); }
    const bool isPracticing = stageId_ == "tutorial" ||
        (IsConnectedTrainingActive() && !isConnectedTrainingExiting_);
    if (isPracticing && input && !debugCameraController_->GetDebugMode()) {
        UpdateTutorialPractice(*input);
    }
    if (IsConnectedTrainingActive() && input) {
        UpdateConnectedTrainingPresentation(*input);
    }
    if (stageFloor_.GetOceanSurface() && player_ && !IsConnectedTrainingActive()) {
        const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
        const float seaHeight = stageSettings_.floorHeight;
        fishSchool_.UpdateMotion(currentPosition, forward, railRight, seaHeight, deltaTimeSeconds);
        seabirds_.UpdateMotion(currentPosition, forward, railRight, seaHeight, deltaTimeSeconds);
    }

#ifdef _DEBUG
    if (isFirstFrame) {
        Logger::Log("GamePlayScene::Update: First frame completed successfully");
        isFirstFrame = false;
    }
#endif

    // デバッグ用の進行方向ライン描画 (緑色)
#ifdef _DEBUG
    DebugRenderer::GetInstance()->AddLine(
        currentPosition,
        currentPosition + forward * kUpdateForwardMultiplier,
        { 0.0f, 1.0f, 0.0f, 1.0f },
        kForwardDebugLineWidth);
#endif

    player_->UpdateEngineEffects();
    ConfigureGameplayPostEffects();

    // ペイントポストエフェクトのタイマー更新（時間経過で垂れて落ちる）
    if (isPaintEffectActive_) {
        paintEffectTimer_ += TimeManager::GetInstance()->GetDeltaTime();
        float progress = paintEffectTimer_ / paintEffectDuration_;
        if (progress >= 1.0f) {
            isPaintEffectActive_ = false;
            paintEffectTimer_ = 0.0f;
            SceneManager::GetInstance()->RemovePostEffect(PostEffectType::Paint);
            SceneManager::GetInstance()->RemovePostEffect(PostEffectType::smoothing);
            SceneManager::GetInstance()->SetPostEffectParameters(PostEffectType::smoothing, { 0.0f, 0.0f, 0.0f });
            SceneManager::GetInstance()->SetPaintProgress(0.0f);
            SceneManager::GetInstance()->SetPaintIntensity(0.0f);
        } else {
            // 時間経過に伴い 1.0f -> 0.0f へ徐々にフェードアウトする BoxFilter ブラー強度（被弾ビネットと独立）
            float boxFilterFade = 1.0f - progress;
            SceneManager::GetInstance()->SetPostEffectParameters(PostEffectType::smoothing, { boxFilterFade, 0.0f, 0.0f });

            SceneManager::GetInstance()->AddPostEffect(
                PostEffectType::Paint,
                PostEffectStage::AfterParticle);
            SceneManager::GetInstance()->AddPostEffect(
                PostEffectType::smoothing,
                PostEffectStage::AfterParticle);
            SceneManager::GetInstance()->SetPaintProgress(progress);
            SceneManager::GetInstance()->SetPaintIntensity(1.0f);
        }
    }

    UpdateWaterDropEffect();

    playerHud_.UpdateWeaponIcons(*player_, *camera_, GetActiveBoss() && GetActiveBoss()->IsDead());
    playerHud_.UpdateReticles(*player_, *camera_);

    // スカイボックスの更新
    skyBox_->Update(camera_.get());

    if (OceanSurface* oceanSurface = stageFloor_.GetOceanSurface()) {
        const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
        oceanSurface->Update(deltaTimeSeconds);
        if (!IsConnectedTrainingActive()) {
            oceanSurface->UpdatePlayerWake(player_->GetTranslate(), player_->GetFlightForward(),
                !player_->IsDead() && !player_->IsCinematic(), deltaTimeSeconds);
        }
        if (auto* fearWorm = dynamic_cast<FearWormEnemy*>(GetActiveBoss())) {
            fearWorm->UpdateOceanInteraction(*oceanSurface, deltaTimeSeconds);
        }
    }

    // 各種マネージャー、オブジェクト、コリジョンの更新
    EffectManager::GetInstance()->Update();
    sceneObjectManager_->Update();
    {
        FpsScope fpsScope("Scene.LevelObjects");
        const bool shouldReuseLevelMeshTransforms = isLevelMeshTransformCachingEnabled_ && stageId_ == "stage01";
        for (const auto& levelObject : levelObjects_) {
            if (shouldReuseLevelMeshTransforms && !levelObject->NeedsWorldUpdate()) { continue; }
            levelObject->Update();
        }
    }
    fishSchool_.UpdateModels();
    seabirds_.UpdateModels();
    if (!IsConnectedTrainingActive() && !isStageOpeningActive_ && waterPillars_ && waterPillars_->Update(
        railDistance_, TimeManager::GetInstance()->GetDeltaTime(), *player_)) {
        StartWaterDropEffect();
    }
    if (!IsConnectedTrainingActive()) {
        recoveryItems_.Update(*player_, TimeManager::GetInstance()->GetDeltaTime());
    }
    stageFloor_.UpdatePlane();


    // コリジョン判定の実行
    CheckCollision(previousPlayerPosition);
    if (input) {
        UpdateOpeningQte(*input);
    }
    playerHud_.UpdateGauges(*player_, *camera_, openingQteShieldHighlight_);
    const float hudDeltaTime = TimeManager::GetInstance()->GetDeltaTime();
    bossHpHud_.Update(GetActiveBoss(), *camera_, hudDeltaTime);
    bossNamePresentation_.Update(GetActiveBoss(), hudDeltaTime);
    if (isDashVerification_) {
        for (const auto& enemy : enemies_) {
            const auto* dash = dynamic_cast<const DashEnemy*>(enemy.get());
            if (!dash || !dash->GetMotion().IsVisible()) { continue; }
            const auto phase = dash->GetMotion().phase;
            if (dashVerificationPhase_ != static_cast<int>(phase)) {
                dashVerificationPhase_ = static_cast<int>(phase);
                if (phase == DashPhase::Tracking || phase == DashPhase::Locked ||
                    phase == DashPhase::Dash || phase == DashPhase::Recovery) {
                    ScreenshotManager::GetInstance()->RequestCapture(true, false);
                    Logger::Log("[DashSmoke] Capture phase=" + std::to_string(dashVerificationPhase_));
                }
            }
            break;
        }
    }
    UpdatePlayerDamagePostEffects();
    UpdateCameraShakePostEffect();

#pragma region
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    ApplyDevelopmentLighting();
#elif defined(USE_IMGUI)


    // Lighting Panel（ライト操作パネル）
    ImGui::Begin("Lighting Control");

    // ---- ライトの ON / OFF ----
    bool& lightEnabled = isLightEnabled_;
    ImGui::Checkbox("Enable Light", &lightEnabled);

    // ---- ライトの色 ----
    Vector4& lightColor = lightColor_;
    ImGui::ColorEdit3("Light Color", (float*)&lightColor);

    // ---- 明るさ（強さ） ----
    float& lightIntensity = lightIntensity_;
    ImGui::SliderFloat("Intensity", &lightIntensity, 0.0f, 5.0f);

    // ---- 光の向き ----
    Vector3& lightDir = lightDir_;
    ImGui::SliderFloat3("Direction", &lightDir.x, -1.0f, 1.0f);

    // ---- 正規化 ----
    Vector3 normalizedDir = Normalize(lightDir);

    float intensity = lightIntensity;
    if (!lightEnabled) {
        intensity = 0.0f; // OFF のときは光なし
    }

    LightManager::GetInstance()->SetDirectional(
        { lightColor.x, lightColor.y, lightColor.z, 1.0f },
        normalizedDir,
        intensity);

    Vector4& ambientColor = ambientColor_;

    // ---- リセットボタン（向きだけ元に戻す）---
    if (ImGui::Button("Reset Direction")) {
        lightDir = VisualPresetLibrary::GetInstance().GetLighting(stageId_).direction;
    }

    ImGui::SameLine();

    // ---- ライトを完全初期化 ----
    if (ImGui::Button("Reset Light")) {
        lightEnabled = true;
        ApplyStageVisualPreset();
    }

    ImGui::ColorEdit3("Ambient Color", &ambientColor.x);
    ImGui::SliderFloat("Ambient Intensity", &ambientColor.w, 0.0f, 1.0f);
    LightManager::GetInstance()->SetAmbientColor({ ambientColor.x, ambientColor.y, ambientColor.z });
    LightManager::GetInstance()->SetAmbientIntensity(ambientColor.w);

    ImGui::End();

    // Point Light コントロール
    ImGui::Begin("Point Light Control");
    bool& pointEnabled = pointEnabled_;
    ImGui::Checkbox("Enable Point Light", &pointEnabled);

    Vector4& pointColor = pointColor_;
    ImGui::ColorEdit3("Point Color", (float*)&pointColor);

    Vector3& pointPos = pointPos_;
    ImGui::SliderFloat3("Point Position", &pointPos.x, -10.0f, 10.0f);

    float& pointIntensity = pointIntensity_;
    ImGui::SliderFloat("Point Intensity", &pointIntensity, 0.0f, 5.0f);

    float& pointRadius = pointRadius_;
    float& pointDecay = pointDecay_;
    ImGui::SliderFloat("Point Radius", &pointRadius, kPointRadiusMinimum, kPointRadiusMaximum);
    ImGui::SliderFloat("Point Decay", &pointDecay, 0.1f, 5.0f);

    float pI = 0.0f;
    if (pointEnabled) {
        pI = pointIntensity;
    }
    LightManager::GetInstance()->SetPointRadius(pointRadius);
    LightManager::GetInstance()->SetPointDecay(pointDecay);
    LightManager::GetInstance()->SetPointLight(pointColor, pointPos, pI);

    ImGui::End();

    // Spot Light コントロール
    ImGui::Begin("Spot Light Control");
    bool& spotEnabled = spotEnabled_;
    ImGui::Checkbox("Enable Spot Light", &spotEnabled);

    // 色
    Vector4& spotColor = spotColor_;
    ImGui::ColorEdit3("Spot Color", (float*)&spotColor);

    // 位置
    Vector3& spotPos = spotPos_;
    ImGui::SliderFloat3("Spot Position", &spotPos.x, -10.0f, 10.0f);

    // 方向
    Vector3& spotDir = spotDir_;
    ImGui::SliderFloat3("Spot Direction", &spotDir.x, -1.0f, 1.0f);
    Vector3 normalizedSpotDir = Normalize(spotDir);

    // 強さ
    float& spotIntensity = spotIntensity_;
    ImGui::SliderFloat("Spot Intensity", &spotIntensity, 0.0f, 10.0f);

    // 距離・減衰
    float& spotDistance = spotDistance_;
    float& spotDecay = spotDecay_;
    ImGui::SliderFloat("Spot Distance", &spotDistance, kSpotDistanceMinimum, kSpotDistanceMaximum);
    ImGui::SliderFloat("Spot Decay", &spotDecay, 0.1f, 5.0f);

    // 角度（度数で操作し、cos に変換）
    float& spotAngleDeg = spotAngleDeg_;
    float& spotFalloffStartDeg = spotFalloffStartDeg_;

    ImGui::SliderFloat("Spot Angle (deg)", &spotAngleDeg, 2.0f, 90.0f);
    ImGui::SliderFloat("Falloff Start (deg)", &spotFalloffStartDeg, 1.0f, spotAngleDeg - 1.0f);

    // cos に変換
    float cosAngle = std::cos(MathUtility::DegreesToRadians(spotAngleDeg));
    float cosFalloffStart = std::cos(MathUtility::DegreesToRadians(spotFalloffStartDeg));

    // OFF のとき
    float sI = 0.0f;
    if (spotEnabled) {
        sI = spotIntensity;
    }

    // LightManager に反映
    auto* lm = LightManager::GetInstance();
    lm->SetSpotLightColor(spotColor);
    lm->SetSpotLightPosition(spotPos);
    lm->SetSpotLightDirection(normalizedSpotDir);
    lm->SetSpotLightIntensity(sI);
    lm->SetSpotLightDistance(spotDistance);
    lm->SetSpotLightDecay(spotDecay);
    lm->SetSpotLightCosAngle(cosAngle);
    lm->SetSpotLightCosFalloffStart(cosFalloffStart);

    ImGui::End();

    // 反映
#else
    ApplyStageVisualPreset();
#endif // USE_IMGUI

    underwaterPresentation_.ApplyLighting(GetSurfaceLightingSettings());

#pragma endregion
}

// 速度と進行状態から次のレール距離を求め、チュートリアル中の進行制限も反映する。
float GamePlayScene::AdvanceRailDistance()
{
    if (stageSettings_.allRangeMode) {
        return railDistance_;
    }
    // 次フレームのレール上の進行距離を計算
    const float frameScale = TimeManager::GetInstance()->GetDeltaTime() * kReferenceFramesPerSecond;
    if (IsConnectedTrainingActive()) {
        return AdvanceConnectedTrainingDistance(frameScale);
    }
    float nextDistance = railDistance_ +
        railSpeed_ * frameScale;
    if (stageId_ == "tutorial") {
        nextDistance = (std::max)(railDistance_, tutorialController_.LimitRailDistance(nextDistance));
    }
    if (nextDistance > stageRail_->GetTotalLength()) {
        nextDistance = stageRail_->GetTotalLength();
    }
    if (isStageOpeningActive_) {
        const float maxOpeningDistance = IsOpeningQteRunning()
            ? stageRail_->GetMarkerDistance(StageRailMarker::OpeningRetreat)
            : stageRail_->GetMarkerDistance(StageRailMarker::Stage01Start);
        return (std::min)(nextDistance, maxOpeningDistance);
    }

    const bool isBranchSelectionEnabled = player_->GetCurrentHp() > 0 && !debugCameraController_->GetDebugMode();
    stageRail_->UpdateBranches(railDistance_, nextDistance, player_->GetRailOffset(), isBranchSelectionEnabled);
    if (stageSettings_.railBranch.isEnabled && railDistance_ < stageSettings_.railBranch.startDistance &&
        nextDistance >= stageSettings_.railBranch.startDistance && nextDistance < stageSettings_.railBranch.endDistance) {
        if (stageRail_->IsLowerRouteSelected()) {
            Logger::Log("[RailBranch] Lower route selected");
        } else {
            Logger::Log("[RailBranch] Surface route selected");
        }
    }
    if (stageRail_->IsLowerRouteSelected() && railDistance_ < stageSettings_.railBranch.endDistance &&
        nextDistance >= stageSettings_.railBranch.endDistance) {
        Logger::Log("[RailBranch] Rejoined surface route");
    }
    return nextDistance;
}

// ステージ1の浮上完了地点へ移動する確認用処理。
void GamePlayScene::WarpToSurfaceExit()
{
    if (stageId_ != "stage01" || !stageSettings_.railBranch.isEnabled || player_ == nullptr) { return; }
    if (isStageOpeningActive_) { FinishStageOpening(); }
    player_->EndCinematic();
    stageRail_->ResetBranches(stageSettings_.railBranch, stageSettings_.ruinsBranch);
    railDistance_ = stageSettings_.railBranch.endDistance;
    player_->ClearHomingTargets();
    enemyBulletManager_.Clear();
    if (bossController_ && bossController_->IsSpawned()) {
        ConfigureBossEncounter(stageSettings_.bossType, stageSettings_.bossSpawnDistance,
            stageSettings_.bossPosition, stageSettings_.bossRailAutoExtension);
        stageRail_->GetMainRail().StopAutoExtension();
    }
    const StageRailPose pose = player_->WarpToRail(railDistance_);
    enemySpawner_.SyncSwarmWavesAfterWarp(railDistance_, swarmWaves_);
    debugCameraController_->SetDebugMode(false);
    gameplayCamera_.ResetFollow();
    cameraShakeTime_ = cameraShakeDuration_ = cameraShakeStrength_ = 0.0f;
    UpdateCamera(pose.position, pose.forward, pose.right, pose.up, railDistance_);
    UpdateRailBranchPresentation(railDistance_);
    Logger::Log("[SurfaceWarp] F3: warped to surface exit at " + std::to_string(railDistance_));
}

// レール上の基準姿勢とプレイヤー操作を合わせて機体の位置・向きを更新する。
StageRailPose GamePlayScene::UpdatePlayerTransform(float railDistance, bool isRuinsEntry)
{
    std::vector<CombatTarget*> homingTargets;
    homingTargets.reserve(enemies_.size() + 1);
    for (const std::unique_ptr<BaseEnemy>& enemy : enemies_) {
        if (!enemy->IsDead()) {
            homingTargets.push_back(enemy.get());
        }
    }
    if (BaseBoss* boss = GetActiveBoss(); boss != nullptr && !boss->IsDead()) {
        homingTargets.push_back(boss);
    }
    player_->SetHomingTargets(homingTargets);

    if (isRuinsEntry) { return UpdateRuinsEntry(railDistance); }

    if (!stageSettings_.allRangeMode) {
        const StageRailPose pose = player_->UpdateRailFlight(railDistance);
        playerHud_.UpdateWeaponName(*player_);
        return pose;
    }

    player_->Update();
    playerHud_.UpdateWeaponName(*player_);
    StageRailPose flightPose;
    flightPose.position = player_->GetTranslate();
    flightPose.forward = player_->GetFlightForward();
    StageRail::CalculateBasis(flightPose.forward, flightPose.right, flightPose.up);
    return flightPose;
}

// 大遺跡の手前で、既存の進路に沿いながら機体を縦の弧で飛ばす。
StageRailPose GamePlayScene::UpdateRuinsEntry(float nextRailDistance)
{
    const auto& flowCfg = GameplayConfigLoader::Get().ruinsAndFlow;

    if (!player_->IsCinematic()) {
        ruinsEntryStartOffset_ = player_->GetRailOffset();
        if (Input* input = Input::GetInstance()) {
            input->StopGamepadVibration();
        }
        if (OceanSurface* oceanSurface = stageFloor_.GetOceanSurface()) {
            oceanSurface->ResetPlayerWake();
        }
        Logger::Log("[RuinsEntry] Vertical loop approach started");
    }

    const float entryLength = flowCfg.ruinsEntryEndDistance - flowCfg.ruinsEntryStartDistance;
    const float progress = (nextRailDistance - flowCfg.ruinsEntryStartDistance) / entryLength;
    const StageRailPose pose = stageRail_->GetPose(nextRailDistance);
    const auto& [railPosition, forward, right, up] = pose;

    constexpr float kLoopRadius = 18.0f;
    constexpr float kLoopStart = 0.12f;
    constexpr float kLoopEnd = 0.84f;
    constexpr float kFullTurn = MathUtility::kTwoPi;
    const float centeredProgress = Easing::SmoothStep(progress);
    const Vector3 railOffset = ruinsEntryStartOffset_ * (1.0f - centeredProgress);
    const float loopProgress = Easing::InverseLerp(kLoopStart, kLoopEnd, progress);
    // 頂点を後ろにずらして上りを長めに取り、下りに勢いをつける。
    constexpr float kDescentBias = 0.45f;
    const float easedProgress = loopProgress * std::lerp(1.0f - kDescentBias, 1.0f, loopProgress);
    const float easedRate = 1.0f - kDescentBias + 2.0f * kDescentBias * loopProgress;
    const float phase = kFullTurn * Easing::SmoothStep(easedProgress);
    const float phaseRate = kFullTurn * 6.0f * easedProgress * (1.0f - easedProgress) * easedRate /
        ((kLoopEnd - kLoopStart) * entryLength);
    const float loopForward = kLoopRadius * std::sin(phase);
    const float loopHeight = kLoopRadius * (1.0f - std::cos(phase));
    const float forwardSlope = 1.0f + kLoopRadius * std::cos(phase) * phaseRate;
    const float verticalSlope = kLoopRadius * std::sin(phase) * phaseRate -
        6.0f * progress * (1.0f - progress) * ruinsEntryStartOffset_.y / entryLength;
    const float railPitch = std::atan2(forward.y, std::hypot(forward.x, forward.z));
    const Vector3 rotation {
        -railPitch - std::atan2(verticalSlope, forwardSlope),
        -std::atan2(forward.x, forward.z), 0.0f
    };
    const Vector3 position = railPosition + forward * loopForward + right * railOffset.x +
        up * (railOffset.y + loopHeight);
    player_->SetCinematicPose(position, rotation, loopProgress, ruinsEntryStartOffset_.x >= 0.0f);
    player_->SetRailFrame(railPosition, right, up, forward);

    static const bool shouldCaptureRuinsEntry =
        std::wstring_view(GetCommandLineW()).find(L"--verify-ruins-entry") != std::wstring_view::npos;
    const float captureDistance = flowCfg.ruinsEntryStartDistance + entryLength * kRuinsEntryCaptureRatio;
    if (shouldCaptureRuinsEntry && railDistance_ < captureDistance && nextRailDistance >= captureDistance) {
        Logger::Log("[RuinsEntrySmoke] Capture the top of the vertical loop");
        ScreenshotManager::GetInstance()->RequestCapture(true, false);
    }
    if (nextRailDistance >= flowCfg.ruinsEntryEndDistance) {
        player_->ResetRailMovementForWarp();
        player_->RefreshRailFrame(nextRailDistance);
        player_->BlockFireUntilRelease();
        Logger::Log("[RuinsEntry] Player and camera joined the rail before the entrance");
        if (shouldCaptureRuinsEntry) {
            Logger::Log("[RuinsEntrySmoke] Capture the camera handoff");
            ScreenshotManager::GetInstance()->RequestCapture(true, false);
        }
    }

    return pose;
}

// 機体とレールに追従する視点を作り、旋回によるカメラ演出を加える。
void GamePlayScene::ConfigureMainGameplayCamera()
{
    const auto& flowCfg = GameplayConfigLoader::Get().ruinsAndFlow;
    gameplayCamera_.Configure(stageSettings_.cameraRailPoints, stageSettings_.allRangeMode,
        { stageId_ == "stage01", flowCfg.ruinsEntryCameraStartDistance, flowCfg.ruinsEntryEndDistance });
}

// 機体とレールに追従する視点を作り、旋回によるカメラ演出を加える。
void GamePlayScene::UpdateCamera(const Vector3& position, const Vector3& forward,
    const Vector3& railRight, const Vector3& railUp, float railDistance)
{
    debugCameraController_->Update();
    const GameplayCameraFrame frame{
        .position = position,
        .forward = forward,
        .railRight = railRight,
        .railUp = railUp,
        .playerRailOffset = player_->GetRailOffset(),
        .railDistance = railDistance,
        .deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime(),
        .isDebugMode = debugCameraController_->GetDebugMode()
    };
    gameplayCamera_.Update(*camera_, *aimCamera_, *stageRail_, frame);
}

// ステージ内で出現する水柱の配置と出現条件を準備する。
void GamePlayScene::InitializeWaterPillars()
{
    struct Placement {
        float triggerDistance;
        float sideOffset;
        float delaySeconds;
    };
    constexpr Placement kPlacements[] = {
        { 1320.0f, -13.0f, 0.0f },
        { 1320.0f, 0.0f, 0.45f },
        { 1320.0f, 13.0f, 0.90f },
        { 1480.0f, 9.0f, 0.0f },
        { 1480.0f, -9.0f, 0.65f },
    };

    for (const Placement& placement : kPlacements) {
        const float pillarDistance = placement.triggerDistance + kWaterPillarAheadDistance +
            placement.delaySeconds * railSpeed_ * kReferenceFramesPerSecond;
        const StageRailPose pose = stageRail_->GetPose(pillarDistance);
        Vector3 position = pose.position + pose.right * placement.sideOffset;
        position.y = stageSettings_.floorHeight;
        waterPillars_->Add(position, placement.triggerDistance, placement.delaySeconds);
    }
}

namespace {
void UpdateBulletTrails(CloudWake& wake, const Player& player, const VolumetricCloudSettings& clouds,
    float seaLevel, float deltaTimeSeconds)
{
    if (clouds.bulletHoleRadius <= 0.0f) {
        wake.bullets = {};
        return;
    }
    for (auto& trail : wake.bullets) {
        trail.strength = (std::max)(0.0f, trail.strength - deltaTimeSeconds / clouds.bulletRecoverySeconds);
    }
    for (const auto& bullet : player.GetBullets()) {
        if (!bullet || !bullet->IsAlive()) { continue; }
        const Vector3 start = bullet->GetPreviousPosition();
        const Vector3 end = bullet->GetPosition();
        const Vector3 step = end - start;
        const float stepSquared = Dot(step, step);
        if (stepSquared < kBulletTrailMinStepSquared) { continue; }
        const float radius = clouds.bulletHoleRadius;
        const bool crossesUpper = (std::max)(start.y, end.y) + radius >= seaLevel + clouds.bottomHeight &&
            (std::min)(start.y, end.y) - radius <= seaLevel + clouds.topHeight;
        const Vector3 center {0, seaLevel + kLowCloudHeightOffset, clouds.lowCloudCenterZ};
        const Vector3 offset = center - start;
        const Vector3 closest = offset - step * std::clamp(Dot(offset, step) / stepSquared, 0.0f, 1.0f);
        // Enclose the low cloud ellipsoid and include the edge of the projectile wake.
        const float reach = kLowCloudEllipsoidReach + radius;
        const bool crossesLow = clouds.lowCloudCenterZ >= 0 && Dot(closest, closest) <= reach * reach;
        if (!crossesLow && !crossesUpper) { continue; }

        auto* slot = &wake.bullets.front();
        Vector3 origin = start;
        constexpr float kTrailGapSquaredEpsilon = 0.0001f;
        for (auto& trail : wake.bullets) {
            if (trail.strength < slot->strength) { slot = &trail; }
            const Vector3 gap = start - trail.end;
            if (trail.strength <= 0 || Dot(gap, gap) > kTrailGapSquaredEpsilon) { continue; }
            // Split a homing missile's track when the chord would cut across its turn.
            const Vector3 path = start - trail.start;
            const float projection = Dot(path, step);
            const float deviationSquared = Dot(path, path) - projection * projection / stepSquared;
            if (projection >= 0 && deviationSquared < radius * radius * kBulletTrailMaxDeviationRatioSquared) {
                slot = &trail;
                origin = trail.start;
                break;
            }
        }
        *slot = {origin, 1.0f, end, radius};
    }
}
}

bool GamePlayScene::IsAssaultPathBlocked(const Sphere& bullet, const Vector3& movement)
{
    if (!gameplayCollisionSystem_ || !stageRail_) { return true; }
    const auto* floor = stageFloor_.GetCollisionPlane();
    float floorHeight = kDefaultAssaultBlockFloorHeight;
    if (floor) { floorHeight = floor->GetTranslate().y; }
    return gameplayCollisionSystem_->IsPlayerShotBlocked(bullet, movement, destructibleLevelObjects_,
        floorHeight, !stageRail_->IsLowerRouteActive(railDistance_), levelObjects_);
}

void GamePlayScene::UpdateCloudWake(float deltaTimeSeconds)
{
    if (stageId_ != "stage01" || IsConnectedTrainingActive() || player_->IsDead() ||
        !GameplayConfigLoader::Get().lightingAndFog.stage01OceanCloudsEnabled) {
        cloudWake_ = {};
        return;
    }
    const auto& clouds = VolumetricCloudConfigLoader::Get();
    if (!clouds.isEnabled || clouds.density <= 0.0f || clouds.coverage <= 0.0f) {
        cloudWake_ = {};
        return;
    }
    const Vector3 position = player_->GetTranslate();
    const Vector4 head { position.x, position.y, position.z, 1.0f };
    const Vector3 movement = position - Vector3 { cloudWake_.player[0].x, cloudWake_.player[0].y, cloudWake_.player[0].z };
    constexpr float kTeleportDistance = 50.0f;
    if (cloudWake_.player[0].w == 0.0f || Dot(movement, movement) > kTeleportDistance * kTeleportDistance) {
        cloudWake_.bullets = {};
        cloudWake_.player.fill(head);
        return;
    }
    const float elapsed = (std::max)(0.0f, deltaTimeSeconds) / clouds.recoverySeconds;
    // Keep the oldest segment until its start has fully faded.
    constexpr float kInterval = 0.5f;
    if (cloudWake_.player[1].w <= 1.0f - kInterval) {
        cloudWake_.player[3] = cloudWake_.player[2];
        cloudWake_.player[2] = cloudWake_.player[1];
        cloudWake_.player[1] = cloudWake_.player[0];
    }
    for (auto& point : cloudWake_.player) {
        point.w -= elapsed;
    }
    cloudWake_.player[0] = head;
    UpdateBulletTrails(cloudWake_, *player_, clouds, stageSettings_.floorHeight, (std::max)(deltaTimeSeconds, 0.0f));
}

// シーン内の3D要素を描画する。
void GamePlayScene::Draw3D()
{
    auto* renderer = SceneManager::GetInstance()->GetRenderer();
    SkyBoxManager::GetInstance()->PreDraw();
    if (stageId_ != "tutorial") {
        skyBox_->Draw(DirectXCommon::GetInstance()->GetCommandList());
    }

    // OceanSurface owns a dedicated root signature and PSO, so draw it
    // before restoring the regular Object3d pipeline for gameplay objects.
    if (stageId_ == "stage01") {
        const auto& clouds = VolumetricCloudConfigLoader::Get();
        const auto& settings = GameplayConfigLoader::Get().lightingAndFog;
        const bool areCloudsEnabled = settings.stage01OceanCloudsEnabled && clouds.isEnabled &&
            clouds.density > 0.0f && clouds.coverage > 0.0f;
        const bool isTrainingRoomClosed = IsConnectedTrainingActive() && trainingRiftOpeningSeconds_ <= 0.0f;
        if (renderer && areCloudsEnabled && !isTrainingRoomClosed) {
            Vector4 cloudEntryPlane {};
            // プレイヤーの通過後も追従カメラがゲートを抜けるまで室内を除外する。
            if (!connectedTrainingObjects_.empty() &&
                (IsConnectedTrainingActive() || railDistance_ < TutorialConfigLoader::Get().trainingFlow.retireGeometryDistance)) {
                const Vector3& forward = trainingGatePose_.forward;
                const float distanceToGate = Dot(trainingGatePose_.position - camera_->GetTranslate(), forward);
                if (distanceToGate > 0.0f) {
                    cloudEntryPlane = { forward.x, forward.y, forward.z, distanceToGate };
                }
            }
            renderer->GetPostEffectManager()->SubmitCloudLayer(*camera_, stageSettings_.floorHeight, clouds, cloudEntryPlane, cloudWake_);
        }
        if (OceanSurface* ocean = stageFloor_.GetOceanSurface()) {
            float strength = 0.0f;
            if (settings.isCloudShadowEnabled && areCloudsEnabled) {
                strength = settings.cloudShadowStrength;
            }
            ocean->SetCloudShadow(strength, settings.cloudShadowScale, settings.cloudShadowSoftness,
                settings.cloudShadowDirectionXz, settings.cloudShadowSpeedPerSecond);
        }
    }
    if (OceanSurface* ocean = stageFloor_.GetOceanSurface()) {
        ocean->SetEffectLights(EffectManager::GetInstance()->GetLightPool());
    }
    stageFloor_.DrawOcean(renderer);

    Object3dManager::GetInstance()->PreDraw();

    const bool showStageObjects = !IsConnectedTrainingActive();
    if (showStageObjects) {
        for (const auto& savePoint : savePoints_) { savePoint->Draw3D(); }
        for (const auto& gate : electricGates_) { gate->Draw(); }
    }
    GpuTimestampTimer* levelMeshTimer = nullptr;
    if (renderer) { levelMeshTimer = renderer->GetStageLevelMeshTimer(); }
    if (levelMeshTimer) { levelMeshTimer->Begin(); }
    const bool shouldCullLevelMeshes = isLevelMeshCullingEnabled_ && stageId_ == "stage01";
    size_t submittedLevelMeshCount = 0;
    for (const auto& levelObject : levelObjects_) {
        if (!ShouldDrawLevelObject(*levelObject)) { continue; }
        if (shouldCullLevelMeshes && !levelObject->IsVisible(*camera_)) { continue; }
        levelObject->Draw();
        ++submittedLevelMeshCount;
    }
    if (levelMeshTimer) {
        levelMeshTimer->End();
        renderer->SetStageSubmittedLevelMeshCount(submittedLevelMeshCount);
    }
    DrawConnectedTrainingGeometry();
    if (showStageObjects) { recoveryItems_.Draw(); }
    player_->Draw();
    if (showStageObjects) {
        sceneObjectManager_->Draw();
        stageFloor_.DrawPlane();
        stageFloor_.DrawBossScenery(*camera_, railDistance_);
    }
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    if (enemyPlacementOpen_ && strafePreviewVisible_ && strafePreviewModel_) {
        Object3dManager::GetInstance()->PreDraw();
        strafePreviewModel_->Draw();
    }
#endif
    if (!IsConnectedTrainingActive()) {
        fishSchool_.Draw();
        seabirds_.Draw();
    }
    const bool shouldRecordEnemyGpuTime = renderer && renderer->IsDetailedStageGpuBenchmarkEnabled();
    if (shouldRecordEnemyGpuTime) {
        renderer->SetDetailedStagePosition(railDistance_, enemyBulletManager_.GetBullets().size());
        renderer->GetStageEnemyTimer().Begin();
    }
    for (std::unique_ptr<BaseEnemy>& enemy : enemies_) {
        if (enemy->IsFallingOut()) {
            enemy->DrawFallOut();
        } else {
            enemy->Draw();
        }
    }
    if (showStageObjects) {
        for (const auto& enemy : mainEnemiesAfterOpening_) {
            if (ShouldDrawOpeningEnemy(*enemy)) { enemy->Draw(); }
        }
    }
    enemyBulletManager_.Draw();
    if (shieldPracticeBullet_) { shieldPracticeBullet_->Draw(); }

    if (GetActiveBoss() != nullptr) {
        GetActiveBoss()->Draw();
    }
    if (shouldRecordEnemyGpuTime) { renderer->GetStageEnemyTimer().End(); }

    // 不透明物の深度がそろってから水柱を合成する。
    if (showStageObjects && waterPillars_) {
        waterPillars_->Draw();
        Object3dManager::GetInstance()->PreDraw();
    }
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    if (enemyPlacementOpen_) return;
#endif
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    if (DebugRenderer::GetInstance()->IsVisible()) {
        if (showRailDebug_) {
            stageRail_->DrawMainRailDebug();
        }
        if (showCollisionDebug_) {
            DrawCollisionDebug();
        }
    }
#endif

}

// レイトレーシングに参加する立体物を登録する。通常描画の可視判定とは別に扱う。
bool GamePlayScene::SubmitRaytracingScene(DxrRenderer& renderer) {
    for (const auto& object : levelObjects_) {
        if (object && ShouldDrawLevelObject(*object)) { object->SubmitRaytracing(renderer); }
    }
    if (!IsConnectedTrainingActive()) {
        recoveryItems_.SubmitRaytracing(renderer);
        fishSchool_.SubmitRaytracing(renderer);
        seabirds_.SubmitRaytracing(renderer);
        if (sceneObjectManager_) { sceneObjectManager_->SubmitRaytracing(renderer); }
        for (const auto& enemy : mainEnemiesAfterOpening_) {
            if (ShouldDrawOpeningEnemy(*enemy)) { enemy->SubmitRaytracing(renderer); }
        }
    }
    stageFloor_.SubmitRaytracing(renderer);
    if (player_) { player_->SubmitRaytracing(renderer); }
    for (const auto& enemy : enemies_) {
        if (enemy) { enemy->SubmitRaytracing(renderer); }
    }
    for (const auto& bullet : enemyBulletManager_.GetBullets()) {
        if (bullet) { bullet->SubmitRaytracing(renderer); }
    }
    if (GetActiveBoss()) { GetActiveBoss()->SubmitRaytracing(renderer); }
    return true;
}

// このシーンで使用するパーティクルを描画する。
void GamePlayScene::DrawParticle()
{
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    if (enemyPlacementOpen_) return;
#endif
    enemyBulletTrailRenderer_.Draw(*camera_, enemyBulletManager_.GetBullets());
    EffectManager::GetInstance()->PreDraw();
    EffectManager::GetInstance()->Draw();
}

// レールの向きと床の高さに合わせて、通過式チェックポイントを配置する。
void GamePlayScene::InitializeSavePoints()
{
    savePoints_.clear();
    savePoints_.reserve(stageSettings_.savePointDistances.size());
    for (float distance : stageSettings_.savePointDistances) {
        SavePointSettings settings;
        settings.position = stageRail_->GetMainPositionByDistance(distance);
        settings.position.y = stageSettings_.floorHeight;
        const Vector3 forward = stageRail_->GetMainPositionByDistance(distance + 1.0f)
            - stageRail_->GetMainPositionByDistance(distance - 1.0f);
        settings.yawRadians = std::atan2(forward.x, forward.z);
        std::unique_ptr<SavePoint> savePoint = std::make_unique<SavePoint>();
        savePoint->Initialize(settings, player_->GetTranslate());
        savePoints_.push_back(std::move(savePoint));
    }
}

// レールに直交する向きで、電撃ゲートの見た目確認用オブジェクトを配置する。
void GamePlayScene::InitializeElectricGates()
{
    constexpr float kDisplayScale = 5.0f;
    constexpr float kBaseSubmersion = 4.0f;
    electricGates_.clear();
    electricGates_.reserve(stageSettings_.electricGateDistances.size());
    for (float distance : stageSettings_.electricGateDistances) {
        Vector3 position = stageRail_->GetMainPositionByDistance(distance);
        position.y = stageSettings_.floorHeight - kBaseSubmersion;
        const Vector3 forward = stageRail_->GetMainPositionByDistance(distance + 1.0f)
            - stageRail_->GetMainPositionByDistance(distance - 1.0f);
        std::unique_ptr<ElectricGate> gate = std::make_unique<ElectricGate>();
        gate->Initialize(position, -std::atan2(forward.x, forward.z), kDisplayScale,
            stageSettings_.electricGateCycle);
        electricGates_.push_back(std::move(gate));
    }
}

// 回復アイテムのモデルと配置状態を準備する。
void GamePlayScene::InitializeStageObjectiveBanner()
{
    if (stageId_ == "tutorial") {
        stageObjectiveBanner_ = {};
        return;
    }

    std::string stageName = stageSettings_.name;
    if (stageName.empty()) { stageName = stageId_; }

    std::string objective = stageSettings_.objective;
    if (objective.empty()) {
        if (stageSettings_.allRangeMode) {
            objective = "周囲を警戒し、エリアを探索せよ";
        } else if (stageSettings_.bossType != "None") {
            objective = "敵の攻撃を突破し、ボスを撃破せよ";
        } else {
            objective = "障害物と敵の攻撃を避け、終点へ到達せよ";
        }
    }
    stageObjectiveBanner_.Initialize(stageName, objective);
}

// 画面に重ねる2D要素を描画する。
void GamePlayScene::Draw2D()
{
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    if (enemyPlacementOpen_) return;
#endif
    SpriteManager::GetInstance()->PreDraw();
    if (player_ && player_->IsClearing()) {
        DrawClearPresentation();
        return;
    }
    if (player_ && player_->IsCinematic() && !isPaused_) { return; }
    if (isPaused_) {
        pauseMenu_.DrawSprites();
        TextRenderer::GetInstance()->PreDraw();
        pauseMenu_.DrawText();
        SpriteManager::GetInstance()->PreDraw();
        pauseMenu_.DrawSettingsTransition();
        return;
    }
    const bool shouldDrawRailBranch = !IsConnectedTrainingActive() && !isStageOpeningActive_ &&
        player_ && player_->GetCurrentHp() > 0;
    if (shouldDrawRailBranch) {
        railBranchHud_.DrawSprites(*stageRail_, railDistance_);
    }
    if (GetActiveBoss() == nullptr || !GetActiveBoss()->IsDead()) {
        bossHpHud_.DrawSprites();
        bossNamePresentation_.DrawSprites();
        playerHud_.DrawReticles(*player_);
    }

    scoreHud_.DrawSprites();
    playerHud_.DrawSprites(false);
    DrawOpeningQteSprites();
    const bool shouldDrawStageObjective = !IsConnectedTrainingActive() && player_ && !player_->IsDead();
    if (shouldDrawStageObjective) {
        stageObjectiveBanner_.DrawSprites();
    }


    if (!IsConnectedTrainingActive()) {
        for (const auto& savePoint : savePoints_) { savePoint->DrawArrivalPanel(); }
    }
    TextRenderer::GetInstance()->PreDraw();
    if (!IsConnectedTrainingActive()) {
        for (const auto& savePoint : savePoints_) { savePoint->Draw2D(); }
    }
    if (shouldDrawStageObjective) {
        stageObjectiveBanner_.DrawText();
    }
    playerHud_.DrawText();
    DrawOpeningQteText();
    if (shouldDrawRailBranch) {
        railBranchHud_.DrawText(*stageRail_, railDistance_);
    }
    scoreHud_.DrawText();
    if (GetActiveBoss() == nullptr || !GetActiveBoss()->IsDead()) {
        bossHpHud_.DrawText();
        bossNamePresentation_.DrawText();
        if (bossNamePresentation_.IsLightSweepVisible()) {
            SpriteManager::GetInstance()->PreDraw();
            bossNamePresentation_.DrawLightSweep();
        }
    }
    const bool shouldDrawTutorial = stageId_ == "tutorial" ||
        (IsConnectedTrainingActive() && !isConnectedTrainingExiting_);
    if (shouldDrawTutorial) {
        TextRenderer::GetInstance()->PreDraw();
        if (tutorialTitleText_) tutorialTitleText_->Draw();
        if (tutorialExitTime_ < 0.0f) {
            if (tutorialCommPanel_) tutorialCommPanel_->Draw();
            TextRenderer::GetInstance()->PreDraw();
            if (tutorialSkipText_) tutorialSkipText_->Draw();
        }
        if (tutorialExitTime_ >= 0.0f && tutorialExitOverlay_) {
            SpriteManager::GetInstance()->PreDraw();
            tutorialExitOverlay_->Draw();
        }
    }
}

// チュートリアルHUDを初期化する。
void GamePlayScene::InitializeTutorialHud()
{
    tutorialTitleText_ = std::make_unique<Text>();
    tutorialTitleText_->Initialize(kDefaultFont);
    tutorialTitleText_->SetPosition(kTutorialTitlePosition);
    tutorialTitleText_->SetAnchorPoint({ 0.5f, 0.5f });
    tutorialTitleText_->SetFontSize(kTutorialTitleFontSize);
    tutorialTitleText_->SetColor(kInitializeTutorialPresentationTextColor);

    tutorialCommPanel_ = std::make_unique<TutorialCommPanel>();
    tutorialCommPanel_->Initialize();
    tutorialController_.Initialize();
    tutorialCommPanel_->SetProgress(0, TutorialController::kStepCount);

    tutorialSkipText_ = std::make_unique<Text>();
    tutorialSkipText_->Initialize(kDefaultFont);
    tutorialSkipText_->SetPosition(kTutorialSkipPosition);
    tutorialSkipText_->SetAnchorPoint({ 1.0f, 0.5f });
    tutorialSkipText_->SetFontSize(kTutorialSkipFontSize);
    tutorialSkipText_->SetColor(kInitializeTutorialPresentationTextColor);
}

// チュートリアル練習を更新する。
void GamePlayScene::UpdateTutorialPractice(const Input& input)
{
    int defeatedTargets = 0;
    if (tutorialDefeatedTargets_ && tutorialTargetStep_ == tutorialController_.GetCompletedCount()) {
        defeatedTargets = *tutorialDefeatedTargets_;
    }
    tutorialController_.SetDefeatedTargets(defeatedTargets);
    tutorialController_.Update(input, *player_, TimeManager::GetInstance()->GetDeltaTime());
    const int targetCount = tutorialController_.GetTargetCount();
    const int step = tutorialController_.GetCompletedCount();
    if (targetCount > 0 && tutorialTargetStep_ != step) {
        tutorialTargetStep_ = step;
        tutorialDefeatedTargets_ = std::make_shared<int>(0);
        for (int slot = 0; slot < targetCount; ++slot) {
            auto target = std::make_unique<TutorialTarget>(player_.get(), tutorialDefeatedTargets_,
                slot, targetCount, tutorialController_.HasMovingTargets());
            target->Initialize(enemyBulletModel_);
            enemies_.push_back(std::move(target));
        }
    }
    if (stageId_ == "tutorial" && tutorialController_.IsComplete() && tutorialGateDistance_ < 0.0f) {
        // 単体の訓練シーンでは、完了地点の少し先にゲートを表示する。
        tutorialGateDistance_ = railDistance_ + kUpdateTutorialGateDistanceOffset;
        for (auto& object : levelObjects_) {
            if (object->GetModelFilePath() == "Environment/Tutorial/launch_gate.obj") {
                object->SetTranslate({ 0.0f, 0.0f, tutorialGateDistance_ - kUpdateObjectTranslateZ });
                object->SetColor(kUpdateObjectColor);
                object->Update();
            }
        }
    }
}

// 訓練の開始・成功・完了を示す表示と演出を準備する。
void GamePlayScene::InitializeTutorialPresentation()
{
    if (stageId_ != "tutorial") return;
    SceneManager::GetInstance()->SetSceneClearColor(kInitializeTutorialPresentationSetSceneClearColor);
    InitializeTutorialHud();
    tutorialExitOverlay_ = std::make_unique<Sprite>();
    tutorialExitOverlay_->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    tutorialExitOverlay_->SetSize(kTutorialExitOverlaySize);
    tutorialExitOverlay_->SetColor(kInitializeTutorialPresentationTutorialExitOverlayColor);
    tutorialExitOverlay_->Update();
    // 最初の描画からデータ空間を構築中の状態にする。
    for (auto& object : levelObjects_) {
        if (object->GetModelFilePath().starts_with("Environment/Tutorial/")) {
            object->SetVertexShaderPath("resources/Shaders/3D/Object3D/TutorialBuild.VS.hlsl");
            object->SetVertexShaderParameters({ kTutorialBuildStartZ, 0.0f, 0.0f, 0.0f });
        }
    }
    UpdateTutorialPresentation();
}

// チュートリアルの進行に合わせて案内を切り替え、開始や完了の演出を進める。
bool GamePlayScene::UpdateTutorialPresentation()
{
    if (stageId_ != "tutorial" || !tutorialTitleText_) return false;
    auto* input = Input::GetInstance();
    const auto& flowCfg = GameplayConfigLoader::Get().ruinsAndFlow;
    const bool pad = input->IsUsingGamepad();
    std::string titleText = tutorialController_.GetTitle();
    if (tutorialExitTime_ >= 0.0f) {
        titleText = "トレーニング完了 // ステージ1へ出撃";
    } else if (tutorialIntroTime_ < flowCfg.tutorialInitializingEndSeconds) {
        titleText = "トレーニング準備中";
    } else if (tutorialIntroTime_ < flowCfg.tutorialStartTitleEndSeconds) {
        titleText = "トレーニング開始";
    }
    tutorialTitleText_->SetText(titleText);
    if (tutorialIntroTime_ >= flowCfg.tutorialControlsEnableSeconds && tutorialExitTime_ < 0.0f && !isPaused_) {
        tutorialCommPanel_->ShowMessage(tutorialController_.GetInstructionText(*input),
            tutorialController_.GetOperation(*input, *player_), tutorialController_.GetButtonHints(*input));
        tutorialCommPanel_->SetCompact(tutorialController_.IsCompact());
        tutorialCommPanel_->SetProgress(tutorialController_.GetCompletedCount(), TutorialController::kStepCount);
    } else {
        tutorialCommPanel_->Hide();
    }
    tutorialCommPanel_->Update(isPaused_ ? 0.0f : TimeManager::GetInstance()->GetUnscaledDeltaTime());
    tutorialSkipText_->SetText(pad ? "SKIP → STAGE 1 [BACK / VIEW]" : "SKIP → STAGE 1 [ENTER]");
    tutorialTitleText_->Update();
    tutorialSkipText_->Update();
    // ポーズのEnter決定をSKIPとして扱わない。終点・SKIPの両方から同じ出撃処理へ進む。
    const bool skip = !isPaused_ && (input->IsKeyTrigger(DIK_RETURN) ||
        input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_BACK));
    const bool reachedGate = tutorialController_.IsComplete() && tutorialGateDistance_ >= 0.0f &&
        railDistance_ >= tutorialGateDistance_;
    if (tutorialExitTime_ < 0.0f && (skip || (!isPaused_ && reachedGate))) {
        tutorialExitTime_ = 0.0f;
        if (player_) player_->BlockFireUntilRelease();
    }
    if (tutorialExitTime_ < 0.0f) {
        if (isPaused_) return false;
        const float introDuration = flowCfg.tutorialIntroDurationSeconds;
        const float previousTime = tutorialIntroTime_;
        tutorialIntroTime_ += TimeManager::GetInstance()->GetUnscaledDeltaTime();
        if (previousTime < introDuration) {
            const float progress = Easing::Clamp01(tutorialIntroTime_ / introDuration);
            const float eased = Easing::SmoothStep(progress);
            const float buildZ = kTutorialBuildStartZ + kTutorialBuildSpanZ * eased;
            for (auto& object : levelObjects_) {
                if (object->GetModelFilePath().starts_with("Environment/Tutorial/")) {
                    object->SetVertexShaderParameters({ buildZ, 0.0f, 0.0f, 0.0f });
                    if (progress >= 1.0f) {
                        object->SetVertexShaderPath("resources/Shaders/3D/Object3D/Object3d.VS.hlsl");
                        object->ResetMotionHistory();
                    }
                }
            }
            camera_->LookAt(Lerp(kTutorialIntroCameraEye,
                Vector3 { 0.0f, GameplayCameraController::kRailUpwardOffset, -gameplayCamera_.GetBackwardOffset() }, eased),
                { 0.0f, 0.0f, GameplayCameraController::kLookAheadDistance });
            camera_->Update();
            aimCamera_->LookAt(camera_->GetTranslate(), { 0.0f, 0.0f, GameplayCameraController::kLookAheadDistance });
            aimCamera_->Update();
            gameplayCamera_.SeedFollow(camera_->GetTranslate(),
                { 0.0f, 0.0f, GameplayCameraController::kLookAheadDistance });
            for (auto& object : levelObjects_) object->Update();
            if (player_) player_->SetTranslate(player_->GetTranslate());
            if (player_) player_->BlockFireUntilRelease();
            return true;
        }
        return false;
    }
    tutorialExitTime_ += TimeManager::GetInstance()->GetUnscaledDeltaTime();
    const float progress = Easing::Clamp01(tutorialExitTime_ / kTutorialExitFadeDurationSeconds);
    const float alpha = Easing::SmoothStep(progress);
    tutorialExitOverlay_->SetColor({ kUpdateTutorialPresentationTutorialExitOverlayColorRed, kUpdateTutorialPresentationTutorialExitOverlayColorGreen, kUpdateTutorialPresentationTutorialExitOverlayColorBlue, alpha });
    tutorialExitOverlay_->Update();
    if (progress >= 1.0f && !tutorialExitQueued_) {
        tutorialExitQueued_ = true;
        ResetGameplayPostEffects();
        SceneManager::GetInstance()->RequestGamePlaySceneWithLoading("stage01", false, true);
    }
    return true;
}

// ボスの部位HPを表示用の割合へ変換し、HPバーの表示状態を更新する。

// ポーズ前の画面効果を保存し、再開時に登録順・有効状態も復元する。
void GamePlayScene::SetPaused(bool isPaused)
{
    if (isPaused_ == isPaused) {
        return;
    }
    SceneManager* sceneManager = SceneManager::GetInstance();
    if (isPaused) {
        TimeManager::GetInstance()->SetTimeScale(1.0f);
        prePausePostEffects_ = sceneManager->GetPostEffects();
        sceneManager->AddPostEffect(PostEffectType::GaussianFilter, PostEffectStage::BeforeParticle);
        sceneManager->AddPostEffect(PostEffectType::GrayScale, PostEffectStage::BeforeParticle);
        sceneManager->SetPostEffectEnabled(PostEffectType::GaussianFilter, true);
        sceneManager->SetPostEffectEnabled(PostEffectType::GrayScale, true);
    } else {
        if (player_) { player_->SetSettingsPresentation(1.0f); }
        sceneManager->ApplyPostEffectChain(prePausePostEffects_);
        prePausePostEffects_.clear();
    }
    isPaused_ = isPaused;
    sceneManager->SetPauseMenuOpen(isPaused_);
}

// ポーズメニュー行動を処理する。
void GamePlayScene::HandlePauseMenuAction(PauseMenuAction action)
{
    switch (action) {
    case PauseMenuAction::None:
        return;
    case PauseMenuAction::Resume:
        SetPaused(false);
        if (player_) player_->BlockFireUntilRelease();
        SoundManager::GetInstance()->Play("PauseToggle");
        return;
    case PauseMenuAction::Retry:
        SetPaused(false);
        ResetGameplayPostEffects();
        SceneManager::GetInstance()->RequestGamePlaySceneWithLoading(
            stageId_, IsConnectedTrainingActive(), isStageOpeningActive_);
        return;
    case PauseMenuAction::ReturnToTitle:
        SetPaused(false);
        ResetGameplayPostEffects();
        ClearCheckpoint();
        SceneManager::GetInstance()->RequestTitleScene();
        return;
    }
}

// ポーズマウス感度を調整する。
void GamePlayScene::AdjustPauseMouseSensitivity(float amount)
{
    mouseSensitivity_ = PauseMenu::AdjustSharedMouseSensitivity(amount);
    if (player_) player_->SetMouseSensitivity(mouseSensitivity_);
}

// ポーズ操作のモードのオンとオフを切り替える。
void GamePlayScene::TogglePauseControlMode()
{
    if (controlMode_ == Player::ControlMode::KeyboardAndMouse) {
        controlMode_ = Player::ControlMode::Controller;
    } else {
        controlMode_ = Player::ControlMode::KeyboardAndMouse;
    }
    if (player_) player_->SetControlMode(controlMode_);
}

// ポーズカメラプリセットを順に切り替える。
void GamePlayScene::CyclePauseCameraPreset(int direction)
{
    cameraPreferences_.CyclePreset(direction);
    ApplyCameraPreferences();
}

// ポーズカメラの距離を調整する。
void GamePlayScene::AdjustPauseCameraDistance(float amount)
{
    cameraPreferences_.AdjustDistance(amount);
    ApplyCameraPreferences();
}

// ポーズカメラ視野角を調整する。
void GamePlayScene::AdjustPauseCameraFov(float amount)
{
    cameraPreferences_.AdjustFov(amount);
    ApplyCameraPreferences();
}

// カメラ環境設定を適用する。
void GamePlayScene::ApplyCameraPreferences()
{
    const float fovY = cameraPreferences_.FovRadians();
    gameplayCamera_.SetBackwardOffset(cameraPreferences_.distance);
    gameplayCamera_.SetFovY(fovY);
    gameplayCamera_.ResetFollow();
    cameraSaveSucceeded_ = cameraPreferences_.Save();
    if (!cameraSaveSucceeded_) Logger::Warning("Camera settings could not be saved");
    if (camera_) camera_->SetFovY(fovY);
    if (aimCamera_) aimCamera_->SetFovY(fovY);
}


// 衝突システムの結果を受け取り、得点・ダメージ演出・ステージイベントへ反映する。
void GamePlayScene::CheckCollision(const Vector3& previousPlayerPosition)
{
    FpsScope fpsScope("Gameplay.Collision");

    if (IsConnectedTrainingActive() && gameplayCollisionSystem_) {
        std::vector<DestructibleLevelObject> noDestructibles;
        const GameplayCollisionEvents trainingEvents = gameplayCollisionSystem_->UpdatePlayerBulletCollisions(
            *player_, enemies_, nullptr, noDestructibles, nullptr, false, {});
        if (trainingEvents.playerBulletDefeatedEnemy) {
            playerHud_.TriggerHitMarker(PlayerHud::HitMarkerKind::Kill);
        } else if (trainingEvents.playerBulletHitEnemy) {
            playerHud_.TriggerHitMarker(PlayerHud::HitMarkerKind::Normal);
        } else if (trainingEvents.playerBulletGuarded) {
            playerHud_.TriggerHitMarker(PlayerHud::HitMarkerKind::Guarded);
        }
        return;
    }

    if (gameplayCollisionSystem_ != nullptr) {
        gameplayCollisionSystem_->UpdateEnemyMovementCollisions(enemies_, levelObjects_);
        gameplayCollisionSystem_->UpdateStageCollisions(
            *player_,
            levelObjects_);
    }

    if (gameplayCollisionSystem_ != nullptr) {
        const GameplayCollisionEvents events =
            gameplayCollisionSystem_->UpdatePlayerBulletCollisions(
                *player_,
                enemies_,
                GetActiveBoss(),
                destructibleLevelObjects_,
                stageFloor_.GetCollisionPlane(), !stageRail_->IsLowerRouteActive(railDistance_), levelObjects_);
        if (!IsConnectedTrainingActive()) {
            scoreHud_.AddScore(events.scoreAwarded);
            defeatedTargetCount_ += events.defeatedTargetCount;
        }
        if (events.playerBulletDefeatedEnemy) {
            playerHud_.TriggerHitMarker(PlayerHud::HitMarkerKind::Kill);
        } else if (events.playerBulletHitEnemy) {
            playerHud_.TriggerHitMarker(PlayerHud::HitMarkerKind::Normal);
        } else if (events.playerBulletGuarded) {
            playerHud_.TriggerHitMarker(PlayerHud::HitMarkerKind::Guarded);
        }
        const BaseBoss* activeBoss = GetActiveBoss();
        const bool enemyBulletsCollideWithObstacles = activeBoss == nullptr || activeBoss->IsDead();
        const GameplayCollisionEvents combatEvents =
            gameplayCollisionSystem_->UpdateCombatCollisions(
                *player_, enemies_, enemyBulletManager_.GetBullets(), levelObjects_, &previousPlayerPosition,
                enemyBulletsCollideWithObstacles);
        if (combatEvents.paintBulletHitPlayer) {
            StartPaintHitEffect();
        }
        if (combatEvents.hasShieldDeflectedBullet && shieldShakeCooldownSeconds_ <= 0.0f &&
            (cameraShakeTime_ <= 0.0f || cameraShakeStrength_ < kShieldDeflectShakeStrength)) {
            shieldShakeCooldownSeconds_ = kShieldDeflectShakeCooldownSeconds;
            cameraShakeTime_ = kShieldDeflectShakeDurationSeconds;
            cameraShakeDuration_ = kShieldDeflectShakeDurationSeconds;
            cameraShakeStrength_ = kShieldDeflectShakeStrength;
        }
    }

    if (gameplayCollisionSystem_ != nullptr) {
        gameplayCollisionSystem_->UpdateTriggers(*player_, stageTriggers_);
    }

}

// ペイント弾の命中を受けて、画面に付着したような表示を開始する。
void GamePlayScene::StartPaintHitEffect()
{
    if (isPaintEffectActive_) {
        return;
    }

    isPaintEffectActive_ = true;
    paintEffectTimer_ = 0.0f;
    static const Vector3 kPaintColors[] = {
        { 0.98f, 0.12f, 0.60f },
        { 0.10f, 0.88f, 0.95f },
        { 0.98f, 0.88f, 0.10f },
        { 0.20f, 0.95f, 0.35f },
        { 0.98f, 0.42f, 0.10f },
        { 0.72f, 0.15f, 0.98f }
    };
    constexpr int kPaintPatternRollMax = 9;
    constexpr int kPaintPatternOneThreshold = 3;
    constexpr int kPaintPatternTwoThreshold = 5;
    constexpr int kPaintPatternThreeThreshold = 7;
    constexpr int kPaintPatternDefault = 0;
    constexpr int kPaintPatternOne = 1;
    constexpr int kPaintPatternTwo = 2;
    constexpr int kPaintPatternThree = 3;

    static std::mt19937 randomEngine(std::random_device {}());
    std::uniform_int_distribution<int> colorDistribution(0, static_cast<int>(std::size(kPaintColors)) - 1);
    std::uniform_int_distribution<int> seedDistribution(0, kPaintSeedMax);
    std::uniform_int_distribution<int> patternDistribution(0, kPaintPatternRollMax);
    const int colorIndex = colorDistribution(randomEngine);
    const float randomSeed =
        static_cast<float>(seedDistribution(randomEngine)) * kPaintSeedScale;

    int patternType = kPaintPatternDefault;
    const int roll = patternDistribution(randomEngine);
    if (roll < kPaintPatternOneThreshold) {
        patternType = kPaintPatternOne;
    } else if (roll < kPaintPatternTwoThreshold) {
        patternType = kPaintPatternTwo;
    } else if (roll < kPaintPatternThreeThreshold) {
        patternType = kPaintPatternThree;
    }

    SceneManager::GetInstance()->SetPaintColor(kPaintColors[colorIndex]);
    SceneManager::GetInstance()->SetPaintSeed(randomSeed);
    SceneManager::GetInstance()->SetPaintPatternType(patternType);
    SceneManager::GetInstance()->AddPostEffect(
        PostEffectType::Paint,
        PostEffectStage::AfterParticle);
    SceneManager::GetInstance()->SetPaintProgress(0.0f);
    SceneManager::GetInstance()->SetPaintIntensity(1.0f);
}

// 水滴が画面に付く演出を開始する。
void GamePlayScene::StartWaterDropEffect()
{
    waterDropEffectTimer_ = kWaterDropEffectDuration;
    SceneManager::GetInstance()->SetWaterEffectIntensity(1.0f);
}

// 水滴演出の経過時間と表示の強さを更新する。
void GamePlayScene::UpdateWaterDropEffect()
{
    SceneManager* sceneManager = SceneManager::GetInstance();
    if (waterDropEffectTimer_ <= 0.0f) {
        waterDropEffectTimer_ = 0.0f;
        sceneManager->SetWaterEffectIntensity(0.0f);
        sceneManager->RemovePostEffect(PostEffectType::RainDrops);
        return;
    }

    waterDropEffectTimer_ -= TimeManager::GetInstance()->GetDeltaTime();
    if (waterDropEffectTimer_ < 0.0f) {
        waterDropEffectTimer_ = 0.0f;
    }

    const float fadeDuration = 2.0f;
    float intensity = 1.0f;
    if (waterDropEffectTimer_ < fadeDuration) {
        intensity = waterDropEffectTimer_ / fadeDuration;
    }
    sceneManager->SetWaterEffectIntensity(intensity);

    sceneManager->AddPostEffect(
        PostEffectType::RainDrops,
        PostEffectStage::AfterParticle);
}

// プレイ専用の演出や外部登録を終了し、シーンのリソースを片付ける。
void GamePlayScene::Finalize()
{
    SoundManager::GetInstance()->StopBgm();
    SetPaused(false);
    SceneManager::GetInstance()->SetPauseMenuOpen(false);
    LightManager::GetInstance()->RemoveSpotLight(bossSpotLightHandle_);
    LightManager::GetInstance()->RemovePointLight(bossPointLightHandle_);
    bossSpotLightHandle_ = kInvalidSpotLightHandle;
    bossPointLightHandle_ = kInvalidPointLightHandle;
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    DevelopmentToolWindow::GetInstance().ClearSplineWarpProvider(this);
    DevelopmentToolWindow::GetInstance().ClearCombatCallbacks(this);
#endif
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    DevelopmentWebPanel::GetInstance().UnregisterOwner(this);
#endif
    BaseEnemy::SetBulletManager(nullptr);
    enemyBulletManager_.Clear();
    CollisionManager::GetInstance()->ClearRaycastSphereTargets();
    CollisionManager::GetInstance()->ClearRaycastObbTargets();
    ClearLevelObjects();
    ResetOpeningQteState();
    ResetGameplayPostEffects();

    // シーン内で再生していたエフェクトだけを停止する。
    // シェーダーやパイプラインは次回のゲームシーンで再利用する。
    if (player_) { player_->StopEngineEffects(); }
    EffectManager::GetInstance()->StopAllEffects();
    EffectManager::GetInstance()->SetGameplayLighting(false);
    EffectManager::GetInstance()->SetCamera(nullptr);
    SkinningObject3dManager::GetInstance()->SetDefaultCamera(nullptr);
    Object3dManager::GetInstance()->SetDefaultCamera(nullptr);

}

// プレイ中の画面効果を組み合わせる。
void GamePlayScene::ConfigureGameplayPostEffects()
{
    std::string presetId = "default";
    if (stageId_ == "tutorial") { presetId = "tutorial"; }
    SceneManager* sceneManager = SceneManager::GetInstance();
    sceneManager->ApplyPostEffectChain(VisualPresetLibrary::GetInstance().GetPostEffects(presetId));
    if ((stageId_ == "stage01" && !GameplayConfigLoader::Get().lightingAndFog.stage01FogEnabled) || stageId_ == "stage04") {
        sceneManager->RemovePostEffect(PostEffectType::Fog);
    }
    Vector3 heatParameters {};
    if (player_) {
        heatParameters = player_->UpdateWeaponHeatEffects(TimeManager::GetInstance()->GetDeltaTime());
    }
    sceneManager->SetPostEffectParameters(PostEffectType::ToneMap, heatParameters);
    sceneManager->SetPostEffectParameters(PostEffectType::FXAA, heatParameters);
}

// 開発用パネルで指定した照明設定を描画へ反映する。
void GamePlayScene::ApplyDevelopmentLighting()
{
    LightManager* lightManager = LightManager::GetInstance();
    if (lightManager == nullptr) return;
    constexpr float kLightDirectionSumEpsilon = 0.001f;
    Vector3 direction = Normalize(lightDir_);
    if (std::abs(direction.x) + std::abs(direction.y) + std::abs(direction.z) < kLightDirectionSumEpsilon) {
        direction = VisualPresetLibrary::GetInstance().GetLighting(stageId_).direction;
    }
    lightManager->SetDirectional(lightColor_, direction, isLightEnabled_ ? lightIntensity_ : 0.0f);
    lightManager->SetAmbientColor({ ambientColor_.x, ambientColor_.y, ambientColor_.z });
    lightManager->SetAmbientIntensity(ambientColor_.w);
    lightManager->SetPointRadius(pointRadius_);
    lightManager->SetPointDecay(pointDecay_);
    lightManager->SetPointLight(pointColor_, pointPos_, pointEnabled_ ? pointIntensity_ : 0.0f);
    direction = Normalize(spotDir_);
    if (std::abs(direction.x) + std::abs(direction.y) + std::abs(direction.z) < kLightDirectionSumEpsilon) {
        direction = { -1.0f, 0.0f, 0.0f };
    }
    lightManager->SetSpotLightColor(spotColor_);
    lightManager->SetSpotLightPosition(spotPos_);
    lightManager->SetSpotLightDirection(direction);
    lightManager->SetSpotLightIntensity(spotEnabled_ ? spotIntensity_ : 0.0f);
    lightManager->SetSpotLightDistance(spotDistance_);
    lightManager->SetSpotLightDecay(spotDecay_);
    lightManager->SetSpotLightCosAngle(std::cos(MathUtility::DegreesToRadians(spotAngleDeg_)));
    lightManager->SetSpotLightCosFalloffStart(std::cos(MathUtility::DegreesToRadians(
        std::clamp(spotFalloffStartDeg_, 1.0f, (std::max)(1.0f, spotAngleDeg_ - 1.0f)))));
}

// ステージに指定された照明・霧・画面効果のプリセットを適用する。
void GamePlayScene::ApplyStageVisualPreset()
{
    const LightingPreset lighting = VisualPresetLibrary::GetInstance().GetLighting(stageId_);
    lightColor_ = lighting.color;
    lightDir_ = lighting.direction;
    lightIntensity_ = lighting.intensity;
    ambientColor_ = lighting.ambient;
    LightManager::GetInstance()->ApplyLightingPreset(VisualPresetLibrary::GetInstance().GetLighting(stageId_));
}

// プレイ専用の画面効果を解除し、次の画面へ設定を残さないようにする。
void GamePlayScene::ResetGameplayPostEffects()
{
    underwaterPresentation_.Reset(GetSurfaceLightingSettings());
    if (player_) {
        player_->ResetWeaponHeatEffects();
    }
    SceneManager::GetInstance()->SetPostEffectParameters(PostEffectType::ToneMap, {});
    SceneManager::GetInstance()->SetPostEffectParameters(PostEffectType::FXAA, {});
    SceneManager::GetInstance()->SetPostEffectParameters(PostEffectType::ElectricGateShock, {});
    SceneManager::GetInstance()->SetPostEffectParameters(PostEffectType::ChromaticAberration, {});
    SceneManager::GetInstance()->SetPostEffectParameters(PostEffectType::CyberScanline, {});
    SceneManager::GetInstance()->SetPostEffectParameters(PostEffectType::GlassCrack, {});
    SceneManager::GetInstance()->SetPostEffectParameters(PostEffectType::HexShield, {});
    SceneManager::GetInstance()->ClearPostEffects();
    SceneManager::GetInstance()->SetPostEffectCenter({ 0.5f, 0.5f });
    SceneManager::GetInstance()->SetRadialBlurSettings({});
    SceneManager::GetInstance()->SetBoostSparkIntensity(0.0f);
    SceneManager::GetInstance()->SetBoostSparkElapsedSeconds(0.0f);
    SceneManager::GetInstance()->SetCameraShakeStrength(
        SceneManager::kDefaultCameraShakeStrength);

    cameraShakeTime_ = 0.0f;
    cameraShakeDuration_ = 0.0f;
    cameraShakeStrength_ = 0.0f;
    shieldShakeCooldownSeconds_ = 0.0f;
    waterDropEffectTimer_ = 0.0f;
    damageFlashRemainingSeconds_ = 0.0f;
    damageChromaticRemainingSeconds_ = 0.0f;
    visorGlitchRemainingSeconds_ = 0.0f;
    visorGlitchDamageTint_ = 0.0f;
    visorCrackFlashRemainingSeconds_ = 0.0f;
    shieldVisorGlow_ = 0.0f;
    shieldDeflectPulseRemainingSeconds_ = 0.0f;
    shieldBreakEffectRemainingSeconds_ = 0.0f;
    hasLastShieldCounters_ = false;
    electricGateShockRemainingSeconds_ = 0.0f;
    lowHpPulseElapsedSeconds_ = 0.0f;
    if (gameplayRumbleRemainingSeconds_ > 0.0f) {
        gameplayRumbleRemainingSeconds_ = 0.0f;
        Input::GetInstance()->StopGamepadVibration();
    }
    gameplayRumbleLeft_ = 0.0f;
    gameplayRumbleRight_ = 0.0f;
    SceneManager::GetInstance()->SetVignetteStrength(0.0f);
    SceneManager::GetInstance()->SetWaterEffectIntensity(0.0f);
}

void GamePlayScene::TriggerGameplayRumble(float leftMotor, float rightMotor, float durationSeconds)
{
    Input* input = Input::GetInstance();
    if (!input || !input->IsUsingGamepad()) { return; }
    gameplayRumbleLeft_ = (std::max)(gameplayRumbleLeft_, leftMotor);
    gameplayRumbleRight_ = (std::max)(gameplayRumbleRight_, rightMotor);
    gameplayRumbleRemainingSeconds_ = (std::max)(gameplayRumbleRemainingSeconds_, durationSeconds);
}

// 同じフレームの全衝突を処理した後に、実際のHP減少とシールド状態変化を演出へ反映する。
void GamePlayScene::UpdatePlayerDamagePostEffects()
{
    SceneManager* sceneManager = SceneManager::GetInstance();
    if (player_ == nullptr) {
        sceneManager->RemovePostEffect(PostEffectType::Vignette);
        sceneManager->RemovePostEffect(PostEffectType::ElectricGateShock);
        sceneManager->RemovePostEffect(PostEffectType::ChromaticAberration);
        sceneManager->RemovePostEffect(PostEffectType::CyberScanline);
        sceneManager->RemovePostEffect(PostEffectType::GlassCrack);
        sceneManager->RemovePostEffect(PostEffectType::HexShield);
        return;
    }

    const auto& damageCfg = GameplayConfigLoader::Get().damageAndFeedback;
    const float deltaTimeSeconds = (std::max)(TimeManager::GetInstance()->GetDeltaTime(), 0.0f);
    if (electricGateShockRemainingSeconds_ > 0.0f) {
        const float progress = 1.0f - electricGateShockRemainingSeconds_ / damageCfg.electricGateShockDurationSeconds;
        sceneManager->SetPostEffectParameters(PostEffectType::ElectricGateShock, { progress, 0.0f, 0.0f });
        sceneManager->AddPostEffect(PostEffectType::ElectricGateShock, PostEffectStage::AfterParticle);
        electricGateShockRemainingSeconds_ = (std::max)(0.0f, electricGateShockRemainingSeconds_ - deltaTimeSeconds);
    } else {
        sceneManager->RemovePostEffect(PostEffectType::ElectricGateShock);
    }

    constexpr float kDamageChromaticDuration = 0.24f;
    constexpr float kShieldBreakChromaticDuration = 0.30f;
    constexpr float kDamageGlitchDuration = 0.20f;
    constexpr float kShieldBreakGlitchDuration = 0.28f;
    constexpr float kVisorCrackFlashDuration = 0.45f;
    constexpr float kShieldDeflectPulseDuration = 0.26f;
    constexpr float kShieldBreakEffectDuration = 0.65f;
    constexpr float kShieldBreakShakeDuration = 0.24f;
    constexpr float kShieldBreakShakeStrength = 0.0065f;

    const int currentHp = player_->GetCurrentHp();
    const int maxHp = (std::max)(1, player_->GetMaxHp());
    const bool hasTakenDamage = currentHp < lastPlayerHp_;
    damageFlashRemainingSeconds_ = (std::max)(0.0f, damageFlashRemainingSeconds_ - deltaTimeSeconds);
    damageChromaticRemainingSeconds_ = (std::max)(0.0f, damageChromaticRemainingSeconds_ - deltaTimeSeconds);
    visorGlitchRemainingSeconds_ = (std::max)(0.0f, visorGlitchRemainingSeconds_ - deltaTimeSeconds);
    visorCrackFlashRemainingSeconds_ = (std::max)(0.0f, visorCrackFlashRemainingSeconds_ - deltaTimeSeconds);
    shieldDeflectPulseRemainingSeconds_ = (std::max)(0.0f, shieldDeflectPulseRemainingSeconds_ - deltaTimeSeconds);
    shieldBreakEffectRemainingSeconds_ = (std::max)(0.0f, shieldBreakEffectRemainingSeconds_ - deltaTimeSeconds);

    if (hasTakenDamage) {
        damageFlashRemainingSeconds_ = kPlayerDamageFlashDurationSeconds;
        damageChromaticRemainingSeconds_ = (std::max)(damageChromaticRemainingSeconds_, kDamageChromaticDuration);
        visorGlitchRemainingSeconds_ = (std::max)(visorGlitchRemainingSeconds_, kDamageGlitchDuration);
        visorGlitchDamageTint_ = 1.0f;
        visorCrackFlashRemainingSeconds_ = kVisorCrackFlashDuration;
        TriggerGameplayRumble(kDamageRumbleLeft, kDamageRumbleRight, kDamageRumbleSeconds);
        // ボス演出など、すでに強い揺れがある場合は弱い被弾シェイクで上書きしない。
        if (cameraShakeTime_ <= 0.0f || cameraShakeStrength_ <= kPlayerDamageShakeStrength) {
            cameraShakeTime_ = kPlayerDamageShakeDurationSeconds;
            cameraShakeDuration_ = kPlayerDamageShakeDurationSeconds;
            cameraShakeStrength_ = kPlayerDamageShakeStrength;
        }
        if (currentHp <= damageCfg.lowHpWarningThreshold && lastPlayerHp_ > damageCfg.lowHpWarningThreshold) {
            SoundManager::GetInstance()->Play("LowHpWarning");
        }
    }
    lastPlayerHp_ = currentHp;

    // シールド弾き・ブレイクの検知と演出トリガー
    const uint64_t deflectCount = player_->GetShieldDeflectCount();
    const uint64_t breakCount = player_->GetShieldBreakCount();
    if (hasLastShieldCounters_) {
        if (deflectCount > lastShieldDeflectCount_) {
            shieldDeflectPulseRemainingSeconds_ = kShieldDeflectPulseDuration;
            TriggerGameplayRumble(kShieldDeflectRumbleLeft, kShieldDeflectRumbleRight, kShieldDeflectRumbleSeconds);
        }
        if (breakCount > lastShieldBreakCount_) {
            shieldBreakEffectRemainingSeconds_ = kShieldBreakEffectDuration;
            damageChromaticRemainingSeconds_ = (std::max)(damageChromaticRemainingSeconds_, kShieldBreakChromaticDuration);
            visorGlitchRemainingSeconds_ = (std::max)(visorGlitchRemainingSeconds_, kShieldBreakGlitchDuration);
            if (!hasTakenDamage) {
                visorGlitchDamageTint_ = 0.0f;
            }
            TriggerGameplayRumble(kShieldBreakRumbleLeft, kShieldBreakRumbleRight, kShieldBreakRumbleSeconds);
            if (cameraShakeTime_ <= 0.0f || cameraShakeStrength_ <= kShieldBreakShakeStrength) {
                cameraShakeTime_ = kShieldBreakShakeDuration;
                cameraShakeDuration_ = kShieldBreakShakeDuration;
                cameraShakeStrength_ = kShieldBreakShakeStrength;
            }
        }
    }
    lastShieldDeflectCount_ = deflectCount;
    lastShieldBreakCount_ = breakCount;
    hasLastShieldCounters_ = true;

    // 赤ビネット（低HP脈動＋被弾フラッシュ＋QTE）
    float vignetteStrength = 0.0f;
    if (currentHp > 0 && currentHp <= damageCfg.lowHpWarningThreshold) {
        lowHpPulseElapsedSeconds_ += deltaTimeSeconds;
        vignetteStrength = damageCfg.damageVignetteBaseStrength + damageCfg.damageVignettePulseOffset * std::sin(lowHpPulseElapsedSeconds_ * damageCfg.damageVignettePulseFrequency);
    } else {
        lowHpPulseElapsedSeconds_ = 0.0f;
    }
    if (damageFlashRemainingSeconds_ > 0.0f) {
        const float flashRatio = damageFlashRemainingSeconds_ / kPlayerDamageFlashDurationSeconds;
        vignetteStrength = (std::max)(vignetteStrength, kPlayerDamageFlashStrength * flashRatio);
    }
    vignetteStrength = (std::max)(vignetteStrength, openingQteVignetteStrength_);
    if (vignetteStrength > 0.0f) {
        sceneManager->SetVignetteStrength(vignetteStrength);
        sceneManager->AddPostEffect(PostEffectType::Vignette, PostEffectStage::BeforeParticle);
    } else {
        sceneManager->RemovePostEffect(PostEffectType::Vignette);
    }

    // 被弾・シールドブレイク時の短いRGB色収差
    if (damageChromaticRemainingSeconds_ > 0.0f) {
        const float chromaticRatio = std::clamp(damageChromaticRemainingSeconds_ / kShieldBreakChromaticDuration, 0.0f, 1.0f);
        sceneManager->SetPostEffectParameters(PostEffectType::ChromaticAberration, { chromaticRatio * kChromaticAberrationMaxStrength, 0.0f, 0.0f });
        sceneManager->AddPostEffect(PostEffectType::ChromaticAberration, PostEffectStage::AfterParticle);
    } else {
        sceneManager->RemovePostEffect(PostEffectType::ChromaticAberration);
    }

    // 被弾・シールドブレイク時の走査線ノイズ
    if (visorGlitchRemainingSeconds_ > 0.0f) {
        const float glitchRatio = std::clamp(visorGlitchRemainingSeconds_ / kShieldBreakGlitchDuration, 0.0f, 1.0f);
        sceneManager->SetPostEffectParameters(PostEffectType::CyberScanline, { glitchRatio * kCyberScanlineMaxStrength, visorGlitchDamageTint_, 0.0f });
        sceneManager->AddPostEffect(PostEffectType::CyberScanline, PostEffectStage::AfterParticle);
    } else {
        visorGlitchDamageTint_ = 0.0f;
        sceneManager->RemovePostEffect(PostEffectType::CyberScanline);
    }

    // 低HP時・中盤以降の被弾直後にバイザー端へひび割れ（回復すると自動消去）
    float glassCrackIntensity = 0.0f;
    const float hpRatio = static_cast<float>(currentHp) / static_cast<float>(maxHp);
    if (currentHp > 0 && currentHp <= damageCfg.lowHpWarningThreshold) {
        const float lowHpSeverity = 1.0f - std::clamp(
            static_cast<float>(currentHp - 1) / static_cast<float>((std::max)(1, damageCfg.lowHpWarningThreshold)),
            0.0f, 1.0f);
        glassCrackIntensity = kGlassCrackLowHpBaseIntensity + kGlassCrackLowHpSeverityScale * lowHpSeverity;
    }
    if (visorCrackFlashRemainingSeconds_ > 0.0f && currentHp > 0 && hpRatio <= kGlassCrackFlashHpRatioThreshold) {
        const float flashRatio = visorCrackFlashRemainingSeconds_ / kVisorCrackFlashDuration;
        glassCrackIntensity = (std::max)(glassCrackIntensity, kGlassCrackFlashMaxIntensity * flashRatio);
    }
    if (glassCrackIntensity > kGlassCrackVisibilityThreshold) {
        sceneManager->SetPostEffectParameters(PostEffectType::GlassCrack, { std::clamp(glassCrackIntensity, 0.0f, kGlassCrackMaxIntensity), 0.0f, 0.0f });
        sceneManager->AddPostEffect(PostEffectType::GlassCrack, PostEffectStage::AfterParticle);
    } else {
        sceneManager->RemovePostEffect(PostEffectType::GlassCrack);
    }

    // シールド展開・弾き・ブレイク破砕時の画面端ハニカムバイザー演出
    const float shieldVisorTarget = player_->IsShieldActive() ? 1.0f : 0.0f;
    shieldVisorGlow_ = MathUtility::ApproachExp(
        shieldVisorGlow_, shieldVisorTarget, kShieldVisorFollowRate, deltaTimeSeconds);
    const float deflectPulse = shieldDeflectPulseRemainingSeconds_ / kShieldDeflectPulseDuration;
    const float breakProgress = (shieldBreakEffectRemainingSeconds_ > 0.0f)
        ? std::clamp(1.0f - (shieldBreakEffectRemainingSeconds_ / kShieldBreakEffectDuration), kShieldBreakMinProgress, 1.0f)
        : 0.0f;
    if (shieldVisorGlow_ > kShieldVisorVisibilityThreshold || deflectPulse > kShieldVisorVisibilityThreshold ||
        breakProgress > kShieldBreakVisibilityThreshold) {
        sceneManager->SetPostEffectParameters(
            PostEffectType::HexShield,
            { shieldVisorGlow_ * kShieldVisorGlowScale, deflectPulse, breakProgress });
        sceneManager->AddPostEffect(PostEffectType::HexShield, PostEffectStage::AfterParticle);
    } else {
        sceneManager->RemovePostEffect(PostEffectType::HexShield);
    }

    // ゲームプレイ振動の更新（QTE振動が動いている間はそちらを優先）
    if (gameplayRumbleRemainingSeconds_ > 0.0f) {
        gameplayRumbleRemainingSeconds_ = (std::max)(0.0f, gameplayRumbleRemainingSeconds_ - deltaTimeSeconds);
        if (openingQteRumbleRemainingSeconds_ <= 0.0f) {
            Input* input = Input::GetInstance();
            if (gameplayRumbleRemainingSeconds_ > 0.0f && input && input->IsUsingGamepad()) {
                input->SetGamepadVibration(gameplayRumbleLeft_, gameplayRumbleRight_);
            } else {
                gameplayRumbleRemainingSeconds_ = 0.0f;
                gameplayRumbleLeft_ = 0.0f;
                gameplayRumbleRight_ = 0.0f;
                if (input) { input->StopGamepadVibration(); }
            }
        }
    }
}

// 被弾や演出による揺れの強さを更新し、画面効果に反映する。
void GamePlayScene::UpdateCameraShakePostEffect()
{
    SceneManager* sceneManager = SceneManager::GetInstance();
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetDeltaTime();
    shieldShakeCooldownSeconds_ = (std::max)(0.0f, shieldShakeCooldownSeconds_ - deltaTimeSeconds);
    if (cameraShakeTime_ <= 0.0f ||
        cameraShakeDuration_ <= 0.0f ||
        cameraShakeStrength_ <= 0.0f) {
        cameraShakeTime_ = 0.0f;
        cameraShakeDuration_ = 0.0f;
        cameraShakeStrength_ = 0.0f;
        sceneManager->SetCameraShakeStrength(0.0f);
        sceneManager->RemovePostEffect(PostEffectType::CameraShake);
        return;
    }

    cameraShakeTime_ -= deltaTimeSeconds;
    if (cameraShakeTime_ < 0.0f) {
        cameraShakeTime_ = 0.0f;
    }

    float fadeDuration = cameraShakeDuration_;
    if (fadeDuration > kCameraShakeFadeDuration) {
        fadeDuration = kCameraShakeFadeDuration;
    }

    float fadeRatio = 1.0f;
    if (cameraShakeTime_ < fadeDuration) {
        fadeRatio = cameraShakeTime_ / fadeDuration;
    }

    float currentStrength = cameraShakeStrength_ * fadeRatio;
    sceneManager->SetCameraShakeStrength(currentStrength);
    if (currentStrength > 0.0f) {
        sceneManager->AddPostEffect(
            PostEffectType::CameraShake,
            PostEffectStage::BeforeParticle);
    } else {
        cameraShakeDuration_ = 0.0f;
        cameraShakeStrength_ = 0.0f;
        sceneManager->RemovePostEffect(PostEffectType::CameraShake);
    }
}

// 配置データの種類に応じてモデル・障害物・トリガーなどを生成する。
void GamePlayScene::CreateLevelObjects(const LevelData& levelData)
{
    gameplayCamera_.ClearCameraPoint();

    for (const LevelData::ObjectData& objData : levelData.objects) {
        if (objData.disabled) {
            continue;
        }

        if (objData.cameraPoint.exists) {
            gameplayCamera_.SetCameraPoint(objData.translation, objData.cameraPoint.target, objData.cameraPoint.moveTime);
        }

        if (objData.type == "MESH") {
            if (objData.fileName.empty()) {
                continue;
            }
            const Model* model = ModelManager::GetInstance()->Load(objData.fileName);

            const bool isGrandTemple = stageId_ == "stage01" && objData.fileName == kGrandTempleSource;
            const auto createVisual = [&](const std::string& path) {
                if (path != objData.fileName) { ModelManager::GetInstance()->Load(path); }
                auto visual = std::make_unique<Object3d>();
                visual->Initialize(Object3dManager::GetInstance());
                visual->SetModel(path);
                visual->SetTranslate(objData.translation);
                visual->SetRotate(objData.rotation);
                visual->SetScale(objData.scale);
                return visual;
            };
            auto levelObject = isGrandTemple ? createVisual(kGrandTempleBody) : createVisual(objData.fileName);
            if (stageId_ == "tutorial" && objData.fileName.starts_with("Environment/Tutorial/")) {
                levelObject->SetEnableLighting(false);
                levelObject->SetEnableEnvironmentMap(false);
                levelObject->SetCastShadow(false);
                levelObject->SetReceiveShadow(false);
                levelObject->SetRaytracingEnabled(false);
                Vector4 color { kTrainingDefaultRed, kTrainingDefaultGreen, kTrainingDefaultBlue, 1.0f };
                if (objData.name == "data_architecture") color = kTrainingArchitectureColor;
                if (objData.name == "data_edges") color = kTrainingEdgesColor;
                if (objData.name == "training_rings") color = kTrainingRingsColor;
                if (objData.name == "launch_gate") color = kTrainingLaunchGateColor;
                levelObject->SetColor(color);
            }

            const bool isIceModel = objData.fileName.starts_with("Environment/Ice/") ||
                objData.fileName == "IceSpike.obj";
            const auto applyLevelShadows = [&](Object3d& visual) {
                if (!stageSettings_.shadows.enabled || (objData.hazard.exists && objData.hazard.type == "LASER")) { return; }
                visual.SetMaterial("resources/Shaders/3D/Object3D/ShadowToon");
                visual.SetCastShadow(true);
                visual.SetReceiveShadow(true);
            };
            applyLevelShadows(*levelObject);
            if (objData.fileName == "Environment/MountainRuins/rock_mountain_ruins.obj") {
                levelObject->SetShadingMode(MaterialShadingMode::Standard);
                // SetShadingMode selects a default PS; assign the custom PS afterward.
                levelObject->SetMaterial("resources/Shaders/3D/Object3D/MountainRuins");
                levelObject->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
                levelObject->SetSurfaceProperties(kRuinsRotorRoughness, 0.0f, kRuinsRotorSpecularStrength);
                levelObject->SetShininess(kRuinsRotorShininess);
                levelObject->SetEnvironmentMapStrength(0.0f);
                levelObject->SetNormalMapStrength(0.0f);
            }
            if (objData.fileName == "Environment/Ocean/FloatingRuins/floating_earth_wall_masonry.obj" ||
                objData.fileName == "Environment/Ocean/FloatingRuins/floating_slalom_wall_masonry.obj" ||
                objData.fileName.starts_with("Environment/Ocean/FloatingRuins/floating_gate_")) {
                levelObject->SetMaterial("resources/Shaders/3D/Object3D/FloatingRuins");
                levelObject->SetSurfaceProperties(kFrozenObjectRoughness, 0.0f, kFrozenObjectSpecularStrength);
                levelObject->SetShininess(kFrozenObjectShininess);
            }
            if (stageId_ == "stage03" && isIceModel) {
                levelObject->SetColor(kFrozenObjectColor);
                levelObject->SetShadingMode(MaterialShadingMode::Ice);
                levelObject->SetMaterial(VisualPresetLibrary::GetInstance().GetMaterial(objData.fileName));
                levelObject->SetShininess(VisualPresetLibrary::GetInstance().GetShininess("ice"));
                levelObject->SetEnableEnvironmentMap(false);
                levelObject->SetEnvironmentMapStrength(0.0f);
                levelObject->SetCastShadow(true);
                levelObject->SetReceiveShadow(true);
            }

            if (objData.gimmick.exists) {
                levelObject->SetGimmick(objData.gimmick);
            }

            if (objData.destructible.exists) {
                if (objData.fileName == "Environment/Ocean/FloatingRock/floating_rock.obj") {
                    levelObject->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
                } else {
                    levelObject->SetColor(kDestructibleObjectColor);
                }
                destructibleLevelObjects_.push_back({
                    levelObject.get(),
                    (std::max)(objData.destructible.hp, 1.0f),
                    false
                });
            }

            if (objData.hazard.exists) {
                levelObject->SetCollisionDamage(objData.hazard.damage);
                if (objData.hazard.type == "LASER") {
                    if (objData.fileName.starts_with("Environment/Ocean/RuinsRotor/")) {
                        levelObject->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
                        levelObject->SetMaterial("resources/Shaders/3D/Object3D/RuinsRotor");
                        levelObject->SetCastShadow(stageSettings_.shadows.enabled);
                        levelObject->SetReceiveShadow(stageSettings_.shadows.enabled);
                    } else {
                        levelObject->SetColor(kLaserHazardColor);
                        levelObject->SetEnableLighting(false);
                    }
                }
            }

            if (objData.trigger.exists &&
                (objData.trigger.type == "WIND" ||
                 objData.trigger.type == "GRAVITY")) {
                levelObject->SetColor(kFieldTriggerColor);
                levelObject->SetEnableLighting(false);
            }

            if (objData.trigger.exists) {
                stageTriggers_.push_back({
                    levelObject.get(),
                    objData.trigger.type,
                    objData.trigger.name,
                    objData.trigger.center,
                    objData.trigger.size,
                    objData.trigger.force,
                    false
                });
            }

            if (objData.collider.exists) {
                if (objData.collider.type == "BOX") {
                    std::unique_ptr<BoxCollider> collider = std::make_unique<BoxCollider>();
                    Vector3 center = {
                        objData.translation.x + objData.collider.center.x,
                        objData.translation.y + objData.collider.center.y,
                        objData.translation.z + objData.collider.center.z
                    };
                    collider->SetCenter(center);
                    collider->SetSize(objData.collider.size);

                    BoxCollider* registeredCollider = CollisionManager::GetInstance()->RegisterCollider(std::move(collider));
                    levelObject->SetCollider(registeredCollider, objData.collider.rotateOffset);
                }
            }

            for (const LevelData::ObjectData::ColliderData& colliderData : objData.colliders) {
                if (!colliderData.exists || colliderData.type != "BOX") { continue; }
                std::unique_ptr<BoxCollider> collider = std::make_unique<BoxCollider>();
                collider->SetCenter(objData.translation + colliderData.center);
                collider->SetSize(colliderData.size);
                BoxCollider* registeredCollider = CollisionManager::GetInstance()->RegisterCollider(std::move(collider));
                levelObject->AddCollider(registeredCollider, colliderData.rotateOffset);
            }
            const bool hasRuinsBulletCollision = stageId_ == "stage01" && model != nullptr &&
                objData.fileName.starts_with("Environment/Ocean/RuinsFieldAlpha/");
            if (hasRuinsBulletCollision ||
                (stageId_ == "stage01" && isLevelMeshTransformCachingEnabled_ && !objData.gimmick.exists)) {
                levelObject->Update();
            }
            if (hasRuinsBulletCollision && gameplayCollisionSystem_ != nullptr) {
                gameplayCollisionSystem_->AddPlayerBulletMesh(model->GetModelData(), levelObject->GetWorldMatrix());
            }
            levelObjects_.push_back(std::move(levelObject));

            // Render-only parts: do not register the original temple's colliders a second time.
            if (isGrandTemple) {
                auto columns = createVisual(kGrandTempleColumns);
                columns->SetNormalMap(kGrandTempleNormalMap, kGrandTempleColumnNormalMapStrength);
                auto inlays = createVisual(kGrandTempleInlays);
                inlays->SetRoughness(kGrandTempleInlayRoughness);
                for (Object3d* part : { columns.get(), inlays.get() }) {
                    applyLevelShadows(*part);
                    part->Update();
                }
                levelObjects_.push_back(std::move(columns));
                levelObjects_.push_back(std::move(inlays));
            }
        }
        else if (objData.type == "EnemySpawn") {
            enemySpawner_.SpawnLevelEnemy(objData, enemies_);
        }
    }
}

// レベルから生成したオブジェクトと、それに付随する判定情報を破棄する。
void GamePlayScene::ClearLevelObjects()
{
    if (gameplayCollisionSystem_ != nullptr) { gameplayCollisionSystem_->ClearPlayerBulletMeshes(); }
    stageTriggers_.clear();
    destructibleLevelObjects_.clear();
    for (std::unique_ptr<Object3d>& obj : levelObjects_) {
        for (size_t colliderIndex = 0; colliderIndex < obj->GetColliderCount(); ++colliderIndex) {
            CollisionManager::GetInstance()->UnregisterCollider(obj->GetCollider(colliderIndex));
        }
        obj->ClearColliders();
    }
    levelObjects_.clear();
}

// 影を落とす対象のモデルを、影用の描画処理へ渡す。
void GamePlayScene::DrawShadow(ShadowMapRenderer& renderer)
{
    for (const auto& object : levelObjects_) {
        if (ShouldDrawLevelObject(*object)) { object->DrawShadow(renderer); }
    }
    if (!IsConnectedTrainingActive()) {
        for (const auto& enemy : mainEnemiesAfterOpening_) {
            if (ShouldDrawOpeningEnemy(*enemy)) { enemy->DrawShadow(renderer); }
        }
    }
    if (player_) { player_->DrawShadow(renderer); }
    for (const auto& enemy : enemies_) { enemy->DrawShadow(renderer); }
    if (GetActiveBoss() != nullptr) { GetActiveBoss()->DrawShadow(renderer); }
}

// HUD と水中演出を、カメラ更新後の情報で更新する。
void GamePlayScene::UpdateRailBranchPresentation(float distance)
{
    if (!stageSettings_.railBranch.isEnabled || camera_ == nullptr || player_ == nullptr) {
        return;
    }
    railBranchHud_.Update(*stageRail_, stageSettings_.railBranch, distance, player_->GetRailOffset(), *camera_);
    underwaterPresentation_.UpdateFog(
        camera_->GetTranslate().y, TimeManager::GetInstance()->GetDeltaTime(), GameplayConfigLoader::Get().lightingAndFog.stage01FogEnabled);
}

// 水面照明の設定を返す。
StageUnderwaterLightingSettings GamePlayScene::GetSurfaceLightingSettings() const
{
    return { lightColor_, lightDir_, lightIntensity_, ambientColor_, isLightEnabled_ };
}
