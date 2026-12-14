#include "App/Scene/Gameplay/GamePlayScene.h"

#include "Engine/3D/OceanSurface.h"
#include "Engine/Input/Input.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Time/TimeManager.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace {
constexpr float kTrainingRailLength = 940.0f;
constexpr float kTrainingReferenceRailLength = 2550.0f;
constexpr float kTrainingCheckpointScale = kTrainingRailLength / kTrainingReferenceRailLength;
constexpr float kTrainingCruiseSpeed = 0.5f;
constexpr float kGateApproachSpeed = 5.0f;
constexpr float kGateApproachEaseDistance = 140.0f;
constexpr float kGateViewingDistance = 215.0f;
constexpr float kGateOpeningDurationSeconds = 3.25f;
constexpr float kGateOpenHoldSeconds = 0.35f;
constexpr float kGateFlyThroughSpeed = 1.35f;
constexpr float kRetireGeometryDistance = 130.0f;
constexpr float kTrainingRoomRearDepth = 100.0f;
constexpr float kTrainingRoomHalfWidth = 270.0f;
constexpr float kTrainingRoomHalfHeight = 150.0f;
constexpr float kTrainingFloorDrop = 48.0f;
constexpr float kTrainingFloorTileSize = 48.0f;
constexpr float kTrainingRoomWallThickness = 6.0f;
constexpr float kTrainingRiftHalfWidth = kTrainingRoomHalfWidth - kTrainingRoomWallThickness * 0.5f;
constexpr float kTrainingRiftHalfHeight = kTrainingRoomHalfHeight - kTrainingRoomWallThickness * 0.5f;
constexpr Vector4 kRoomColor { 0.009f, 0.023f, 0.052f, 1.0f };
constexpr Vector4 kFloorColor { 0.014f, 0.039f, 0.088f, 1.0f };
constexpr const char* kRiftMaterial = "resources/Shaders/Object3D/TrainingRift";
constexpr const char* kRiftVertexShader = "resources/Shaders/Object3D/TrainingRift/Render.VS.hlsl";
constexpr const char* kTrainingFloorMaterial = "resources/Shaders/Object3D/TrainingFloor";
constexpr const char* kTrainingRingsModel = "Environment/Tutorial/training_rings.obj";

// 訓練オブジェクトを作成する。
std::unique_ptr<Object3d> CreateTrainingObject(Model* model, Camera& camera,
    const Vector3& position, const Vector3& rotation, const Vector3& scale, const Vector4& color)
{
    auto object = std::make_unique<Object3d>();
    object->Initialize(Object3dManager::GetInstance());
    object->SetModel(model);
    object->SetCamera(&camera);
    object->SetTranslate(position);
    object->SetRotate(rotation);
    object->SetScale(scale);
    object->SetColor(color);
    object->SetEnableLighting(false);
    object->SetEnableEnvironmentMap(false);
    object->SetFogEnabled(false);
    object->SetCastShadow(false);
    object->SetReceiveShadow(false);
    object->SetRaytracingEnabled(false);
    object->Update();
    return object;
}
}

// ステージ01訓練を作成する。
std::unique_ptr<GamePlayScene> GamePlayScene::CreateStage01Training()
{
    auto scene = std::make_unique<GamePlayScene>("stage01", true);
    scene->SetResourcePreloadEnabled(true);
    return scene;
}

// 接続済み訓練アセットを予約する。
void GamePlayScene::QueueConnectedTrainingAssets()
{
    loadingAssets_.push_back({ LoadingAssetType::Model, kTrainingRingsModel });
}

// 接続済み訓練を開始する。
void GamePlayScene::BeginConnectedTraining()
{
    const StageRailPose gatePose = stageRail_->GetPose(0.0f);
    trainingGatePose_ = gatePose;
    StageSettings trainingSettings;
    trainingSettings.floorHeight = stageSettings_.floorHeight;
    trainingSettings.railHeightRange = stageSettings_.railHeightRange;
    const Vector3 trainingStart = gatePose.position - gatePose.forward * kTrainingRailLength;
    constexpr int kTrainingRailSegmentCount = 8;
    for (int pointIndex = 0; pointIndex <= kTrainingRailSegmentCount; ++pointIndex) {
        const float progress = static_cast<float>(pointIndex) / kTrainingRailSegmentCount;
        trainingSettings.railControlPoints.push_back(Lerp(trainingStart, gatePose.position, progress));
    }
    auto trainingRail = std::make_unique<StageRail>();
    trainingRail->Initialize(trainingSettings);
    openingRailAfterTraining_ = std::move(stageRail_);
    stageRail_ = std::move(trainingRail);
    if (!mainRailAfterOpening_) {
        mainEnemiesAfterOpening_.swap(enemies_);
        for (const auto& enemy : mainEnemiesAfterOpening_) {
            enemy->PreparePlacementVisual();
        }
    }

    isConnectedTrainingExiting_ = false;
    trainingRiftOpeningSeconds_ = 0.0f;
    railDistance_ = 0.0f;
    player_->SetStageRail(*stageRail_);
    const StageRailPose start = player_->WarpToRail(0.0f);
    player_->SetRotate({ 0.0f, -std::atan2(start.forward.x, start.forward.z), 0.0f });
    ConfigureBossEncounter("None", 0.0f, {}, false);
    stageObjectiveBanner_ = {};
    InitializeTutorialHud();
    CreateConnectedTrainingGeometry(gatePose);

    if (OceanSurface* ocean = stageFloor_.GetOceanSurface()) {
        const StageRail& mainRail = mainRailAfterOpening_ ? *mainRailAfterOpening_ : *openingRailAfterTraining_;
        const float mainLength = (std::max)(stageSettings_.railLength, mainRail.GetTotalLength());
        ocean->SetStartZ(gatePose.position.z);
        stageFloor_.ExtendToRailLength(mainLength, camera_->GetFarClip());
    }
    Logger::Log("[TrainingRift] Training and Stage 1 share the same scene");
}

// 接続済み訓練形状を作成する。
void GamePlayScene::CreateConnectedTrainingGeometry(const StageRailPose& gatePose)
{
    constexpr float kDecorativeCourseScale = 0.22f;
    const float roomLength = kTrainingRailLength + kTrainingRoomRearDepth;
    const float roomWidth = 2.0f * kTrainingRoomHalfWidth + kTrainingRoomWallThickness;
    const float roomHeight = 2.0f * kTrainingRoomHalfHeight + kTrainingRoomWallThickness;
    const Vector3 midPoint = gatePose.position - gatePose.forward * (roomLength * 0.5f);
    const Vector3 rotation {
        -std::atan2(gatePose.forward.y, std::hypot(gatePose.forward.x, gatePose.forward.z)),
        -std::atan2(gatePose.forward.x, gatePose.forward.z), 0.0f
    };
    auto* models = ModelManager::GetInstance();
    Model* wall = models->CreateCube("resources/Textures/white.png");

    for (float direction : {-1.0f, 1.0f}) {
        connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
            midPoint + gatePose.right * (direction * kTrainingRoomHalfWidth), rotation,
            { kTrainingRoomWallThickness, roomHeight, roomLength }, kRoomColor));
    }
    connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
        midPoint + gatePose.up * kTrainingRoomHalfHeight, rotation,
        { roomWidth, kTrainingRoomWallThickness, roomLength }, kRoomColor));
    connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
        gatePose.position - gatePose.forward * roomLength, rotation,
        { roomWidth, roomHeight, kTrainingRoomWallThickness }, kRoomColor));

    const float floorWidth = 2.0f * kTrainingRiftHalfWidth;
    const Vector3 floorRotation { rotation.x + std::numbers::pi_v<float> * 0.5f, rotation.y, rotation.z };
    Vector3 floorCenter = midPoint - gatePose.up * kTrainingFloorDrop;
    if (!mainRailAfterOpening_) {
        floorCenter.y = stageSettings_.floorHeight;
    }
    auto floor = CreateTrainingObject(
        models->CreatePlane("resources/Textures/white.png",
            floorWidth / kTrainingFloorTileSize, roomLength / kTrainingFloorTileSize),
        *camera_, floorCenter, floorRotation,
        { floorWidth, roomLength, 1.0f }, kFloorColor);
    floor->SetMaterial(kTrainingFloorMaterial);
    connectedTrainingObjects_.push_back(std::move(floor));

    // 壁と発光する縁を一枚で描画し、裂け目だけ海が見えるようにする。
    auto rift = CreateTrainingObject(models->CreatePlane("resources/Textures/white.png"), *camera_,
        gatePose.position, rotation, { 2.0f * kTrainingRiftHalfWidth, 2.0f * kTrainingRiftHalfHeight, 1.0f }, kRoomColor);
    rift->SetMaterial(kRiftMaterial);
    rift->SetVertexShaderPath(kRiftVertexShader);
    // 描画済みの壁と深度が一致するところだけ、室内のほかの面と同じように霧を除外する。
    rift->SetVertexShaderParameters({ 0.0f, 0.0f, kTrainingRiftHalfWidth, kTrainingRiftHalfHeight });
    trainingRift_ = rift.get();
    connectedTrainingObjects_.push_back(std::move(rift));

    const Vector3 trainingStart = stageRail_->GetPositionByDistance(0.0f);
    const Vector3 floorOffset = floorCenter - midPoint;
    constexpr Vector4 kMarkerBaseColor { 0.026f, 0.10f, 0.19f, 1.0f };
    constexpr Vector4 kMarkerLightColor { 0.08f, 0.64f, 0.92f, 1.0f };
    for (float distance : { 130.0f, 300.0f, 480.0f, 650.0f, 805.0f }) {
        for (float side : { -1.0f, 1.0f }) {
            const Vector3 floorPosition = trainingStart + gatePose.forward * distance
                + gatePose.right * (side * 48.0f) + floorOffset;
            connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
                floorPosition + gatePose.up * 14.0f, rotation, { 7.0f, 28.0f, 10.0f }, kMarkerBaseColor));
            connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
                floorPosition + gatePose.up * 28.0f, rotation, { 8.0f, 3.0f, 11.0f }, kMarkerLightColor));
        }
    }
    connectedTrainingObjects_.push_back(CreateTrainingObject(models->Load(kTrainingRingsModel), *camera_,
        trainingStart, rotation, { 1.0f, 0.8f, kDecorativeCourseScale }, { 0.08f, 0.34f, 0.52f, 1.0f }));
}

// 接続済み訓練演出を更新する。
void GamePlayScene::UpdateConnectedTrainingPresentation(const Input& input)
{
    const bool shouldSkip = input.IsKeyTrigger(DIK_RETURN) ||
        input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_BACK);
    if (!isConnectedTrainingExiting_ && (shouldSkip || tutorialController_.IsComplete())) {
        isConnectedTrainingExiting_ = true;
        player_->ClearHomingTargets();
        player_->BlockFireUntilRelease();
        enemies_.clear();
        gameplayCollisionSystem_->SyncRaycastTargets(enemies_, nullptr);
    }

    const float deltaTimeSeconds = TimeManager::GetInstance()->GetUnscaledDeltaTime();
    if (isConnectedTrainingExiting_) {
        const float viewingStartDistance = stageRail_->GetTotalLength() - kGateViewingDistance;
        if (railDistance_ >= viewingStartDistance) {
            trainingRiftOpeningSeconds_ = (std::min)(
                trainingRiftOpeningSeconds_ + deltaTimeSeconds, kGateOpeningDurationSeconds + kGateOpenHoldSeconds);
            const float animationSeconds = (std::min)(trainingRiftOpeningSeconds_, kGateOpeningDurationSeconds);
            const float openingProgress = animationSeconds / kGateOpeningDurationSeconds;
            trainingRift_->SetVertexShaderParameters(
                { openingProgress, animationSeconds, kTrainingRiftHalfWidth, kTrainingRiftHalfHeight });
        }
        return;
    }

    tutorialTitleText_->SetText(tutorialController_.GetTitle());
    const char* skipText = "SKIP → STAGE 1 [ENTER]";
    if (input.IsUsingGamepad()) {
        skipText = "SKIP → STAGE 1 [BACK / VIEW]";
    }
    tutorialSkipText_->SetText(skipText);
    tutorialCommPanel_->ShowMessage(tutorialController_.GetInstructionText(input),
        tutorialController_.GetOperation(input, *player_), tutorialController_.GetButtonHints(input),
        tutorialController_.GetHoldProgress());
    tutorialCommPanel_->SetCompact(tutorialController_.IsCompact());
    tutorialCommPanel_->SetProgress(tutorialController_.GetCompletedCount(), TutorialController::kStepCount);
    tutorialCommPanel_->Update(deltaTimeSeconds);
    tutorialTitleText_->Update();
    tutorialSkipText_->Update();
}

// 接続済み訓練の距離を進める。
float GamePlayScene::AdvanceConnectedTrainingDistance(float frameScale) const
{
    const float railLength = stageRail_->GetTotalLength();
    const float viewingStartDistance = railLength - kGateViewingDistance;
    const float pilotStep = player_->GetForwardSpeedMultiplier() * frameScale;
    if (isConnectedTrainingExiting_) {
        if (trainingRiftOpeningSeconds_ < kGateOpeningDurationSeconds + kGateOpenHoldSeconds) {
            const float distanceToView = (std::max)(0.0f, viewingStartDistance - railDistance_);
            const float approach = std::clamp(distanceToView / kGateApproachEaseDistance, 0.0f, 1.0f);
            const float speed = std::lerp(railSpeed_, kGateApproachSpeed, approach);
            return (std::max)(railDistance_, (std::min)(viewingStartDistance, railDistance_ + speed * pilotStep));
        }

        const float remainingDistance = railLength - railDistance_;
        const float approach = std::clamp(remainingDistance / kGateApproachEaseDistance, 0.0f, 1.0f);
        const float speed = std::lerp(railSpeed_, kGateFlyThroughSpeed, approach);
        return (std::min)(railLength, railDistance_ + speed * pilotStep);
    }

    const float nextDistance = (std::min)(viewingStartDistance, railDistance_ + kTrainingCruiseSpeed * pilotStep);
    const float referenceDistance = nextDistance / kTrainingCheckpointScale;
    return (std::max)(railDistance_, tutorialController_.LimitRailDistance(referenceDistance) * kTrainingCheckpointScale);
}

// 接続済み訓練を完了する。
void GamePlayScene::FinishConnectedTraining()
{
    player_->ClearHomingTargets();
    enemies_.clear();
    gameplayCollisionSystem_->SyncRaycastTargets(enemies_, nullptr);
    stageRail_.swap(openingRailAfterTraining_);
    railDistance_ = 0.0f;
    player_->SetStageRail(*stageRail_);
    player_->RefreshRailFrame(railDistance_);
    openingRailAfterTraining_.reset();
    trainingRift_ = nullptr;
    if (mainRailAfterOpening_) {
        const StageOpeningSettings& opening = stageSettings_.opening;
        ConfigureBossEncounter(stageSettings_.bossType, opening.bossSpawnDistance, opening.bossPosition, false);
        Logger::Log("[TrainingRift] Crossed into the opening encounter");
    } else {
        if (OceanSurface* ocean = stageFloor_.GetOceanSurface()) {
            const float farClip = camera_->GetFarClip();
            ocean->SetStartZ(stageRail_->GetPose(0.0f).position.z - farClip);
            stageFloor_.ExtendToRailLength((std::max)(stageSettings_.railLength, stageRail_->GetTotalLength()), farClip);
        }
        mainEnemiesAfterOpening_.swap(enemies_);
        ConfigureBossEncounter(stageSettings_.bossType, stageSettings_.bossSpawnDistance,
            stageSettings_.bossPosition, stageSettings_.bossRailAutoExtension);
        InitializeStageObjectiveBanner();
        Logger::Log("[TrainingRift] Crossed directly into the main stage");
    }
}

// 接続済み訓練形状を描画する。
bool GamePlayScene::ShouldDrawLevelObject(const Object3d& object) const
{
    if (!IsConnectedTrainingActive()) { return true; }
    // 裂け目が開く間は、訓練室に張り出さない本編の地形だけを奥に描く。
    return trainingRiftOpeningSeconds_ > 0.0f &&
        object.IsModelBeyondPlane(trainingGatePose_.position, trainingGatePose_.forward);
}

void GamePlayScene::DrawConnectedTrainingGeometry()
{
    // 通過後も、追従カメラが出口の外へ出るまで訓練室を描画する。
    if (!IsConnectedTrainingActive() && railDistance_ >= kRetireGeometryDistance) {
        return;
    }
    for (const auto& object : connectedTrainingObjects_) {
        object->Draw();
    }
}
