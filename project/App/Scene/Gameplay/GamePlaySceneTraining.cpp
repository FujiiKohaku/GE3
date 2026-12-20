#include "App/Scene/Gameplay/GamePlayScene.h"

#include "App/Game/Enemy/BaseEnemy.h"
#include "App/Game/Tutorial/TutorialCommPanel.h"
#include "App/Game/Config/TutorialSettingsConfig.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/OceanSurface.h"
#include "Engine/Camera/Camera.h"
#include "Engine/debugcamera/DebugCameraController.h"
#include "Engine/CollisionManager/CollisionManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Input/Input.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/WinApp/WinApp.h"
#include "Engine/audio/SoundManager.h"
#include "Engine/math/MathUtility.h"
#include "Engine/math/MatrixMath.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <optional>
#include <utility>

namespace {
constexpr float kTrainingRailLength = 940.0f;
constexpr float kTrainingReferenceRailLength = 2550.0f;
constexpr float kTrainingCheckpointScale = kTrainingRailLength / kTrainingReferenceRailLength;
constexpr float kTrainingRoomRearDepth = 100.0f;
constexpr float kTrainingRoomHalfWidth = 270.0f;
constexpr float kTrainingRoomHalfHeight = 150.0f;
constexpr float kTrainingFloorDrop = 22.0f;
constexpr float kTrainingFloorTileSize = 48.0f;
constexpr float kTrainingRoomWallThickness = 6.0f;
constexpr float kTrainingRiftHalfWidth = kTrainingRoomHalfWidth - kTrainingRoomWallThickness * 0.5f;
constexpr float kTrainingRiftHalfHeight = kTrainingRoomHalfHeight - kTrainingRoomWallThickness * 0.5f;
constexpr Vector4 kRoomColor { 0.009f, 0.023f, 0.052f, 1.0f };
constexpr Vector4 kFloorColor { 0.014f, 0.039f, 0.088f, 1.0f };
constexpr const char* kRiftMaterial = "resources/Shaders/3D/Object3D/TrainingRift";
constexpr const char* kRiftVertexShader = "resources/Shaders/3D/Object3D/TrainingRift/Render.VS.hlsl";
constexpr const char* kTrainingFloorMaterial = "resources/Shaders/3D/Object3D/TrainingFloor";
constexpr const char* kTrainingRingsModel = "Environment/Tutorial/training_rings.obj";
constexpr const char* kQteRingPixelShader = "resources/Shaders/2D/Sprite/QteRing/Sprite.PS.hlsl";
constexpr const char* kQteWeaponIconPixelShader = "resources/Shaders/2D/Sprite/WeaponIcon/Sprite.PS.hlsl";
constexpr const char* kQteFontPath = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr const char* kQteWingFeatherTexture = "resources/Textures/UI/SettingsFeather.png";
constexpr const char* kQteAccentFeatherTexture = "resources/Textures/UI/HudFeatherPip.png";

constexpr size_t kHomingQteFormationCount = 4;

constexpr float kQteActionPress = 0.0f;
constexpr float kQteActionHold = 1.0f;
constexpr float kQteActionRelease = 2.0f;
constexpr float kQteActionSwitch = 3.0f;
constexpr float kQteActionClear = 4.0f;

constexpr float kQteShapeKeycap = 0.0f;
constexpr float kQteShapeGamepadCircle = 1.0f;
constexpr float kQteShapeMouseWheel = 2.0f;
constexpr float kQteShapeMouseLeftClick = 3.0f;
constexpr float kQteShapeGamepadBumper = 4.0f;
constexpr float kQteShapeGamepadTrigger = 5.0f;


// 導入QTE専用の並走ドローン。画面外から弧を描いて侵入し、レールの前方で編隊を組んで飛ぶ。
class OpeningQteEnemy final : public BaseEnemy {
public:
    OpeningQteEnemy(const StageRail* rail, const float* railDistance,
        Vector3 entryOffset, Vector3 localOffset, float phaseOffset,
        float entryDelaySeconds = 0.0f, float entryDurationSeconds = 0.85f)
        : rail_(rail)
        , railDistance_(railDistance)
        , entryOffset_(entryOffset)
        , localOffset_(localOffset)
        , phaseOffset_(phaseOffset)
        , entryDelaySeconds_(entryDelaySeconds)
        , entryDurationSeconds_((std::max)(entryDurationSeconds, 0.05f))
    {
    }

    std::string_view GetAppearanceId() const override { return "NormalEnemy"; }

    void Initialize(Model* model) override
    {
        BaseEnemy::Initialize(model);
        transform_.scale = { 2.2f, 2.2f, 2.2f };
        InitializeHealth(GetTutorialSettingsConfig().openingQte.homing.formationEnemyHp);
        ApplyPoseAtTime(0.0f);
        BaseEnemy::Update();
    }

    void Move() override
    {
        if (rail_ == nullptr || railDistance_ == nullptr) { return; }
        elapsedSeconds_ += TimeManager::GetInstance()->GetDeltaTime();
        ApplyPoseAtTime(elapsedSeconds_);
    }

    void Attack() override {}

private:
    void ApplyPoseAtTime(float timeSeconds)
    {
        if (rail_ == nullptr || railDistance_ == nullptr) { return; }
        const StageRailPose pose = rail_->GetPose(*railDistance_);

        const float entryT = std::clamp(
            (timeSeconds - entryDelaySeconds_) / entryDurationSeconds_, 0.0f, 1.0f);
        const float invT = 1.0f - entryT;
        const float easeOut = 1.0f - invT * invT * invT;
        const float arc = std::sin(entryT * std::numbers::pi_v<float>);
        const float hoverBlend = entryT * entryT;
        const float hoverX = std::sin(timeSeconds * 1.4f + phaseOffset_) * 2.2f * hoverBlend;
        const float hoverY = std::cos(timeSeconds * 1.9f + phaseOffset_) * 1.6f * hoverBlend;

        const Vector3 blendedOffset = Lerp(entryOffset_, localOffset_, easeOut);
        const float currentX = blendedOffset.x + hoverX;
        const float currentY = blendedOffset.y + hoverY + arc * 6.5f;
        const float currentZ = blendedOffset.z;

        const Vector3 targetPos = pose.position
            + pose.forward * currentZ
            + pose.right * currentX
            + pose.up * currentY;
        SetPosition(targetPos);

        const Vector3 travelDelta = localOffset_ - entryOffset_;
        const float bankStrength = invT * invT;
        const float baseYaw = std::atan2(-pose.forward.x, -pose.forward.z);
        const float yawOffset = std::clamp(travelDelta.x * 0.0040f, -0.55f, 0.55f) * bankStrength;
        const float pitch = std::clamp(-travelDelta.y * 0.0038f, -0.35f, 0.35f) * bankStrength;
        const float roll = std::clamp(-travelDelta.x * 0.0046f, -0.68f, 0.68f) * bankStrength;
        SetRotate({ pitch, baseYaw + yawOffset, roll });
    }

    const StageRail* rail_ = nullptr;
    const float* railDistance_ = nullptr;
    Vector3 entryOffset_{};
    Vector3 localOffset_{};
    float phaseOffset_ = 0.0f;
    float entryDelaySeconds_ = 0.0f;
    float entryDurationSeconds_ = 0.85f;
    float elapsedSeconds_ = 0.0f;
};

std::optional<Vector2> ProjectWorldToUi(const Vector3& worldPosition, const Camera& camera)
{
    const Vector3 viewPosition = MatrixMath::Transform(worldPosition, camera.GetViewMatrix());
    if (!std::isfinite(viewPosition.z) || viewPosition.z <= camera.GetNearClip()) {
        return std::nullopt;
    }
    const Vector2 clientPos = camera.WorldToScreen(worldPosition);
    if (!std::isfinite(clientPos.x) || !std::isfinite(clientPos.y)) {
        return std::nullopt;
    }
    return WinApp::GetInstance()->ClientToUi(clientPos);
}

Vector2 ClampUiPoint(const Vector2& pos, float marginX, float marginY)
{
    return MathUtility::Clamp2DWithMargin(
        pos,
        static_cast<float>(WinApp::kClientWidth),
        static_cast<float>(WinApp::kClientHeight),
        marginX,
        marginY);
}

std::unique_ptr<Sprite> CreateQteSprite(float mode, const Vector2& size)
{
    auto sprite = std::make_unique<Sprite>();
    sprite->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    sprite->SetShaderPaths(
        "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl",
        kQteRingPixelShader);
    sprite->SetAnchorPoint({ 0.5f, 0.5f });
    sprite->SetSize(size);
    sprite->SetEffectStrength(mode);
    sprite->Update();
    return sprite;
}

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
    ReloadTutorialSettingsConfig();
    const auto& flow = GetTutorialSettingsConfig().trainingFlow;
    stageRail_->SetTrainingDescent(flow.trainingRoomRise, flow.trainingDescentHorizontalLength);
    const StageRailPose gatePose = stageRail_->GetPose(stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate));
    trainingGatePose_ = gatePose;
    constexpr int kTrainingRailSegmentCount = 8;
    std::array<Vector3, kTrainingRailSegmentCount + 1> trainingPoints{};
    const Vector3 trainingStart = gatePose.position - gatePose.forward * flow.trainingRailLength;
    for (int pointIndex = 0; pointIndex <= kTrainingRailSegmentCount; ++pointIndex) {
        const float progress = static_cast<float>(pointIndex) / kTrainingRailSegmentCount;
        trainingPoints[pointIndex] = Lerp(trainingStart, gatePose.position, progress);
    }
    stageRail_->SetTrainingRail(trainingPoints);
    isConnectedTrainingActive_ = true;
    ResetOpeningQteState();
    if (!isStageOpeningActive_) {
        mainEnemiesAfterOpening_.swap(enemies_);
        for (const auto& enemy : mainEnemiesAfterOpening_) {
            enemy->PreparePlacementVisual();
        }
    }

    isConnectedTrainingExiting_ = false;
    trainingRiftOpeningSeconds_ = 0.0f;
    railDistance_ = stageRail_->GetStartDistance();
    const StageRailPose start = player_->WarpToRail(railDistance_);
    player_->SetRotate({ 0.0f, -std::atan2(start.forward.x, start.forward.z), 0.0f });
    ConfigureBossEncounter("None", 0.0f, {}, false);
    stageObjectiveBanner_ = {};
    InitializeTutorialHud();
    CreateConnectedTrainingGeometry(gatePose);

    if (OceanSurface* ocean = stageFloor_.GetOceanSurface()) {
        const float mainLength = (std::max)(stageSettings_.railLength, stageRail_->GetTotalLength());
        ocean->SetStartZ((std::min)(ocean->GetStartZ(), gatePose.position.z));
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
    const Vector3 floorCenter = midPoint - gatePose.up * kTrainingFloorDrop;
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

    const Vector3 trainingStart = stageRail_->GetPositionByDistance(stageRail_->GetStartDistance());
    const Vector3 floorOffset = floorCenter - midPoint;
    constexpr Vector4 kMarkerBaseColor { 0.026f, 0.10f, 0.19f, 1.0f };
    constexpr Vector4 kMarkerLightColor { 0.08f, 0.64f, 0.92f, 1.0f };
    for (float distance : { 130.0f, 300.0f, 480.0f, 650.0f, 805.0f }) {
        for (float side : { -1.0f, 1.0f }) {
            const Vector3 floorPosition = trainingStart + gatePose.forward * distance
                + gatePose.right * (side * 48.0f) + floorOffset;
            connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
                floorPosition + gatePose.up * 10.0f, rotation, { 7.0f, 20.0f, 10.0f }, kMarkerBaseColor));
            connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
                floorPosition + gatePose.up * 20.0f, rotation, { 8.0f, 3.0f, 11.0f }, kMarkerLightColor));
        }
    }
    connectedTrainingObjects_.push_back(CreateTrainingObject(models->Load(kTrainingRingsModel), *camera_,
        trainingStart + gatePose.up * 8.0f, rotation, { 1.0f, 0.8f, kDecorativeCourseScale }, { 0.08f, 0.34f, 0.52f, 1.0f }));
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

    const auto& flow = GetTutorialSettingsConfig().trainingFlow;
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetUnscaledDeltaTime();
    if (isConnectedTrainingExiting_) {
        const float viewingStartDistance = stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate) - flow.gateViewingDistance;
        if (railDistance_ >= viewingStartDistance) {
            trainingRiftOpeningSeconds_ = (std::min)(
                trainingRiftOpeningSeconds_ + deltaTimeSeconds, flow.gateOpeningDurationSeconds + flow.gateOpenHoldSeconds);
            const float animationSeconds = (std::min)(trainingRiftOpeningSeconds_, flow.gateOpeningDurationSeconds);
            const float openingProgress = animationSeconds / flow.gateOpeningDurationSeconds;
            trainingRift_->SetVertexShaderParameters(
                { openingProgress, animationSeconds, kTrainingRiftHalfWidth, kTrainingRiftHalfHeight });
        }
        return;
    }

    tutorialTitleText_->SetText(tutorialController_.GetTitle());
    const std::string& skipText = input.IsUsingGamepad() ? flow.skipTextGamepad : flow.skipTextKeyboard;
    tutorialSkipText_->SetText(skipText);
    tutorialCommPanel_->ShowMessage(tutorialController_.GetInstructionText(input),
        tutorialController_.GetOperation(input, *player_), tutorialController_.GetButtonHints(input));
    tutorialCommPanel_->SetCompact(tutorialController_.IsCompact());
    tutorialCommPanel_->SetProgress(tutorialController_.GetCompletedCount(), TutorialController::kStepCount);
    tutorialCommPanel_->Update(deltaTimeSeconds);
    tutorialTitleText_->Update();
    tutorialSkipText_->Update();
}

// 接続済み訓練の距離を進める。
float GamePlayScene::AdvanceConnectedTrainingDistance(float frameScale) const
{
    const auto& flow = GetTutorialSettingsConfig().trainingFlow;
    const float gateDistance = stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate);
    const float viewingStartDistance = gateDistance - flow.gateViewingDistance;
    if (isConnectedTrainingExiting_) {
        if (trainingRiftOpeningSeconds_ < flow.gateOpeningDurationSeconds + flow.gateOpenHoldSeconds) {
            const float distanceToView = (std::max)(0.0f, viewingStartDistance - railDistance_);
            const float approach = std::clamp(distanceToView / flow.gateApproachEaseDistance, 0.0f, 1.0f);
            const float speed = std::lerp(railSpeed_, flow.gateApproachSpeed, approach);
            return (std::max)(railDistance_, (std::min)(viewingStartDistance, railDistance_ + speed * frameScale));
        }

        const float remainingDistance = gateDistance - railDistance_;
        const float approach = std::clamp(remainingDistance / flow.gateApproachEaseDistance, 0.0f, 1.0f);
        const float speed = std::lerp(railSpeed_, flow.gateFlyThroughSpeed, approach);
        return (std::min)(gateDistance, railDistance_ + speed * frameScale);
    }

    const float nextDistance = (std::min)(viewingStartDistance, railDistance_ + flow.trainingCruiseSpeed * frameScale);
    const float startDistance = stageRail_->GetStartDistance();
    const float referenceDistance = (nextDistance - startDistance) / kTrainingCheckpointScale;
    return (std::max)(railDistance_, startDistance + tutorialController_.LimitRailDistance(referenceDistance) * kTrainingCheckpointScale);
}

// 接続済み訓練を完了する。
void GamePlayScene::FinishConnectedTraining()
{
    player_->ClearHomingTargets();
    enemies_.clear();
    gameplayCollisionSystem_->SyncRaycastTargets(enemies_, nullptr);
    railDistance_ = stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate);
    player_->RefreshRailFrame(railDistance_);
    isConnectedTrainingActive_ = false;
    trainingRift_ = nullptr;
    if (isStageOpeningActive_) {
        // 導入QTE区間ではボスを出さず、シールドQTE→ホーミングQTEを行う。
        ConfigureBossEncounter("None", 0.0f, {}, false);
        ResetOpeningQteState();
        openingQtePhase_ = OpeningQtePhase::ShieldPending;
        stageObjectiveBanner_.Initialize(stageSettings_.name, "シールド防御とホーミングで前衛編隊を突破せよ");
        Logger::Log("[TrainingRift] Crossed into the opening QTE encounter (boss disabled)");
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

void GamePlayScene::ResetOpeningQteState()
{
    ReloadTutorialSettingsConfig();
    openingQtePhase_ = OpeningQtePhase::Inactive;
    shieldPracticeBullet_.reset();
    openingQteFormationEnemies_.clear();
    isOpeningQteRingVisible_ = false;
    isOpeningQteBadgeVisible_ = false;
    isOpeningQteFeathersVisible_ = false;
    isOpeningQteWeaponPreviewVisible_ = false;
    isOpeningQteAimGuideVisible_ = false;
    openingQteTargetGuideVisible_.fill(false);
    openingQtePhaseSeconds_ = 0.0f;
    openingQteHitstopSeconds_ = 0.0f;
    openingQteVignetteStrength_ = 0.0f;
    openingQteShieldHighlight_ = 0.0f;
    openingQteMissFlashSeconds_ = 0.0f;
    openingQteRumbleRemainingSeconds_ = 0.0f;
    openingQteRumbleLeft_ = 0.0f;
    openingQteRumbleRight_ = 0.0f;
    Input::GetInstance()->StopGamepadVibration();
    shieldPracticeDistance_ = 0.0f;
    openingQteJustChimePlayed_ = false;
    openingQteFullLockChimePlayed_ = false;
    openingQtePreviousLockCount_ = 0;
    openingQteShotsBeforeLock_ = 0;
    if (openingQtePromptText_) {
        openingQtePromptText_->SetText("");
        openingQtePromptText_->Update();
    }
    if (openingQteSubText_) {
        openingQteSubText_->SetText("");
        openingQteSubText_->Update();
    }
    TimeManager::GetInstance()->SetTimeScale(1.0f);
}

void GamePlayScene::EnsureOpeningQteUi()
{
    if (!openingQteRingSprite_) {
        openingQteRingSprite_ = CreateQteSprite(0.0f, { 210.0f, 210.0f });
    }
    if (!openingQteBadgeSprite_) {
        openingQteBadgeSprite_ = CreateQteSprite(2.0f, { 180.0f, 122.0f });
    }
    if (!openingQteSwitchPlateSprite_) {
        openingQteSwitchPlateSprite_ = CreateQteSprite(4.0f, { 448.0f, 122.0f });
    }
    if (!openingQteLeftFeatherSprite_) {
        openingQteLeftFeatherSprite_ = std::make_unique<Sprite>();
        openingQteLeftFeatherSprite_->Initialize(SpriteManager::GetInstance(), kQteWingFeatherTexture);
        openingQteLeftFeatherSprite_->SetAnchorPoint({ 0.90f, 0.52f });
        openingQteLeftFeatherSprite_->SetIsFlipX(true);
        openingQteLeftFeatherSprite_->SetSize({ 84.0f, 42.0f });
        openingQteLeftFeatherSprite_->Update();
    }
    if (!openingQteRightFeatherSprite_) {
        openingQteRightFeatherSprite_ = std::make_unique<Sprite>();
        openingQteRightFeatherSprite_->Initialize(SpriteManager::GetInstance(), kQteWingFeatherTexture);
        openingQteRightFeatherSprite_->SetAnchorPoint({ 0.10f, 0.52f });
        openingQteRightFeatherSprite_->SetIsFlipX(false);
        openingQteRightFeatherSprite_->SetSize({ 84.0f, 42.0f });
        openingQteRightFeatherSprite_->Update();
    }
    if (!openingQteRingFeatherSprite_) {
        openingQteRingFeatherSprite_ = std::make_unique<Sprite>();
        openingQteRingFeatherSprite_->Initialize(SpriteManager::GetInstance(), kQteAccentFeatherTexture);
        openingQteRingFeatherSprite_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteRingFeatherSprite_->SetSize({ 28.0f, 42.0f });
        openingQteRingFeatherSprite_->Update();
    }
    if (!openingQteAssaultIconSprite_) {
        openingQteAssaultIconSprite_ = std::make_unique<Sprite>();
        openingQteAssaultIconSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
        openingQteAssaultIconSprite_->SetShaderPaths(
            "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl", kQteWeaponIconPixelShader);
        openingQteAssaultIconSprite_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteAssaultIconSprite_->SetSize({ 38.0f, 38.0f });
        openingQteAssaultIconSprite_->SetEffectThreshold(0.0f);
        openingQteAssaultIconSprite_->Update();
    }
    if (!openingQteHomingIconSprite_) {
        openingQteHomingIconSprite_ = std::make_unique<Sprite>();
        openingQteHomingIconSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
        openingQteHomingIconSprite_->SetShaderPaths(
            "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl", kQteWeaponIconPixelShader);
        openingQteHomingIconSprite_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteHomingIconSprite_->SetSize({ 46.0f, 46.0f });
        openingQteHomingIconSprite_->SetEffectThreshold(2.0f);
        openingQteHomingIconSprite_->Update();
    }
    if (!openingQteAimGuideSprite_) {
        openingQteAimGuideSprite_ = CreateQteSprite(5.0f, { 136.0f, 136.0f });
    }
    for (size_t i = 0; i < openingQteTargetGuides_.size(); ++i) {
        if (!openingQteTargetGuides_[i]) {
            openingQteTargetGuides_[i] = CreateQteSprite(3.0f, { 68.0f, 68.0f });
        }
    }
    const auto& qteCfg = GetTutorialSettingsConfig().openingQte;
    if (!openingQtePromptText_) {
        openingQtePromptText_ = std::make_unique<Text>();
        openingQtePromptText_->Initialize(kQteFontPath);
        openingQtePromptText_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQtePromptText_->SetOutlineColor(qteCfg.colors.textOutline);
        openingQtePromptText_->SetOutlineWidth(2.4f);
    }
    if (!openingQteSubText_) {
        openingQteSubText_ = std::make_unique<Text>();
        openingQteSubText_->Initialize(kQteFontPath);
        openingQteSubText_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteSubText_->SetOutlineColor(qteCfg.colors.textOutline);
        openingQteSubText_->SetOutlineWidth(2.0f);
    }
    if (!openingQteAimGuideLabelText_) {
        openingQteAimGuideLabelText_ = std::make_unique<Text>();
        openingQteAimGuideLabelText_->Initialize(kQteFontPath);
        openingQteAimGuideLabelText_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteAimGuideLabelText_->SetOutlineColor(qteCfg.colors.textOutline);
        openingQteAimGuideLabelText_->SetOutlineWidth(2.2f);
    }
}

void GamePlayScene::ShowOpeningQteKeycap(
    const Vector2& center,
    const std::string& keyLabel,
    const std::string& counterText,
    float actionMode,
    float inputShape,
    const Vector4& accentColor,
    bool attachWings)
{
    EnsureOpeningQteUi();
    const auto& qteColors = GetTutorialSettingsConfig().openingQte.colors;
    const float popScale = 1.0f + 0.14f * std::exp(-openingQtePhaseSeconds_ * 14.0f);
    const bool isCheckIcon = actionMode >= 3.5f;
    const bool isMouseShape = inputShape >= 1.5f && inputShape < 3.5f;
    const bool isCompactShape = (inputShape >= 0.5f && inputShape < 3.5f) || inputShape >= 4.5f;
    const float baseHeight = isCheckIcon ? 140.0f : (isMouseShape ? 128.0f : 122.0f);
    float baseWidth = isCheckIcon ? 140.0f : 120.0f;
    if (!isCheckIcon) {
        if (!keyLabel.empty()) {
            openingQtePromptText_->SetFontSize(inputShape >= 0.5f && inputShape < 1.5f ? 32.0f : 29.0f);
            openingQtePromptText_->SetColor(qteColors.text);
            openingQtePromptText_->SetText(keyLabel);
            openingQtePromptText_->Update();
            const float labelWidth = openingQtePromptText_->Measure().x;
            baseWidth = isCompactShape
                ? (std::max)(118.0f, labelWidth + 56.0f)
                : (std::max)(182.0f, labelWidth + 78.0f);
        } else {
            baseWidth = 114.0f;
        }
    }
    const float spriteWidth = baseWidth * popScale;
    const float spriteHeight = baseHeight * popScale;

    const Vector2 clampedCenter = ClampUiPoint(center, spriteWidth * 0.5f + 72.0f, spriteHeight * 0.5f + 28.0f);
    openingQteBadgeSprite_->SetEffectStrength(2.0f);
    openingQteBadgeSprite_->SetSize({ spriteWidth, spriteHeight });
    openingQteBadgeSprite_->SetPosition(clampedCenter);
    openingQteBadgeSprite_->SetColor(accentColor);
    openingQteBadgeSprite_->SetEffectAmplitude(actionMode);
    openingQteBadgeSprite_->SetEffectSpeed(inputShape);
    openingQteBadgeSprite_->SetEffectPhase(
        isCheckIcon ? std::clamp(openingQtePhaseSeconds_ / 0.48f, 0.0f, 1.0f) : 1.0f);
    openingQteBadgeSprite_->Update();
    isOpeningQteBadgeVisible_ = true;

    if (attachWings && !isCheckIcon) {
        const float animTime = static_cast<float>(TimeManager::GetInstance()->GetUnscaledTotalTime());
        const float keyAttachX = isCompactShape ? (32.0f * popScale) : (spriteWidth * 0.39f);
        const float keyAttachY = (inputShape >= 1.5f && inputShape < 2.5f) ? 4.0f
            : ((actionMode >= 0.5f && actionMode < 1.5f) ? 20.0f : 14.0f);
        float wingAngle = 0.24f;
        float wingScale = 1.04f * popScale;
        if (actionMode < 0.5f) {
            wingAngle = 0.14f - 0.18f * (0.5f + 0.5f * std::sin(animTime * 7.5f));
        } else if (actionMode < 1.5f) {
            wingAngle = 0.38f + 0.04f * std::sin(animTime * 11.0f);
            wingScale *= 1.08f;
        } else if (actionMode < 2.5f) {
            wingAngle = 0.22f + 0.30f * std::sin(animTime * 6.5f);
            wingScale *= 1.12f;
        } else {
            wingAngle = 0.20f + 0.14f * std::sin(animTime * 7.0f);
        }
        const Vector4 featherTint {
            0.92f + 0.08f * accentColor.x,
            0.96f + 0.04f * accentColor.y,
            1.0f,
            0.98f
        };
        const Vector2 wingSize { 84.0f * wingScale, 42.0f * wingScale };
        openingQteLeftFeatherSprite_->SetSize(wingSize);
        openingQteLeftFeatherSprite_->SetPosition({ clampedCenter.x - keyAttachX, clampedCenter.y + keyAttachY });
        openingQteLeftFeatherSprite_->SetRotation(wingAngle);
        openingQteLeftFeatherSprite_->SetColor(featherTint);
        openingQteLeftFeatherSprite_->Update();

        openingQteRightFeatherSprite_->SetSize(wingSize);
        openingQteRightFeatherSprite_->SetPosition({ clampedCenter.x + keyAttachX, clampedCenter.y + keyAttachY });
        openingQteRightFeatherSprite_->SetRotation(-wingAngle);
        openingQteRightFeatherSprite_->SetColor(featherTint);
        openingQteRightFeatherSprite_->Update();
        isOpeningQteFeathersVisible_ = true;
    }

    if (!isCheckIcon && !keyLabel.empty()) {
        const float labelOffsetY = ((actionMode >= 0.5f && actionMode < 1.5f) ? 20.5f : 14.0f) * popScale;
        openingQtePromptText_->SetPosition({ clampedCenter.x, clampedCenter.y + labelOffsetY });
        openingQtePromptText_->Update();
    } else {
        openingQtePromptText_->SetText("");
        openingQtePromptText_->Update();
    }

    if (!counterText.empty()) {
        openingQteSubText_->SetFontSize(26.0f);
        openingQteSubText_->SetColor(accentColor);
        openingQteSubText_->SetText(counterText);
        openingQteSubText_->SetPosition({ clampedCenter.x, clampedCenter.y + 66.0f });
        openingQteSubText_->Update();
    } else {
        openingQteSubText_->SetText("");
        openingQteSubText_->Update();
    }
}

void GamePlayScene::ClearOpeningQtePromptText()
{
    if (openingQtePromptText_) {
        openingQtePromptText_->SetText("");
        openingQtePromptText_->Update();
    }
    if (openingQteSubText_) {
        openingQteSubText_->SetText("");
        openingQteSubText_->Update();
    }
    if (openingQteAimGuideLabelText_) {
        openingQteAimGuideLabelText_->SetText("");
        openingQteAimGuideLabelText_->Update();
    }
}

void GamePlayScene::UpdateOpeningQteRingFeather(const Vector2& ringCenter, float offsetRadius, const Vector4& tint)
{
    if (!openingQteRingFeatherSprite_) { return; }
    const float animTime = static_cast<float>(TimeManager::GetInstance()->GetUnscaledTotalTime());
    const float bob = std::sin(animTime * 5.0f) * 2.5f;
    openingQteRingFeatherSprite_->SetPosition({
        ringCenter.x - offsetRadius * 0.72f,
        ringCenter.y - offsetRadius * 0.72f + bob
    });
    openingQteRingFeatherSprite_->SetRotation(-0.62f + std::sin(animTime * 4.0f) * 0.08f);
    openingQteRingFeatherSprite_->SetColor(tint);
    openingQteRingFeatherSprite_->Update();
}

void GamePlayScene::TriggerOpeningQteRumble(const Input& input, float leftMotor, float rightMotor, float durationSeconds)
{
    if (!input.IsUsingGamepad()) { return; }
    openingQteRumbleLeft_ = leftMotor;
    openingQteRumbleRight_ = rightMotor;
    openingQteRumbleRemainingSeconds_ = (std::max)(openingQteRumbleRemainingSeconds_, durationSeconds);
}

void GamePlayScene::UpdateOpeningQteShieldPhase(
    const Input& input,
    float unscaledDt,
    float scaledDt,
    float& targetTimeScale,
    float& targetVignette)
{
    const auto& qteCfg = GetTutorialSettingsConfig().openingQte;
    const auto& shieldCfg = qteCfg.shield;
    const auto& qteColors = qteCfg.colors;
    const Vector2 kPrimeQteCenter { static_cast<float>(WinApp::kClientWidth) * 0.5f, 540.0f };

    auto spawnShieldOrb = [&](float spawnDistance) {
        const StageRailPose pose = stageRail_->GetPose(railDistance_);
        shieldPracticeDirection_ = pose.forward;
        shieldPracticeDistance_ = spawnDistance;
        shieldPracticeBullet_ = enemyBulletManager_.AcquireNormalBullet(enemyBulletModel_);
        shieldPracticeBullet_->SetCamera(camera_.get());
        shieldPracticeBullet_->SetScale({ 2.3f, 2.3f, 2.3f });
        shieldPracticeBullet_->SetColor(qteColors.danger);
        shieldPracticeBullet_->SetTranslate(player_->GetTranslate() + shieldPracticeDirection_ * shieldPracticeDistance_);
        openingQteJustChimePlayed_ = false;
        SoundManager::GetInstance()->Play("EnemyShot");
    };

    if (openingQtePhase_ == OpeningQtePhase::ShieldPending) {
        if (railDistance_ >= stageRail_->GetMarkerDistance(StageRailMarker::ShieldPracticeArm)) {
            auto shooter = std::make_unique<OpeningQteEnemy>(
                stageRail_.get(), &railDistance_,
                Vector3{ 165.0f, 72.0f, 128.0f },
                Vector3{ 0.0f, 3.5f, 114.0f },
                0.0f, 0.0f, shieldCfg.entrySeconds);
            shooter->Initialize(enemyModel_);
            enemySpawner_.ConfigureEnemyAppearance(*shooter);
            openingQteFormationEnemies_.clear();
            openingQteFormationEnemies_.push_back(shooter.get());
            enemies_.push_back(std::move(shooter));

            openingQtePhase_ = OpeningQtePhase::ShieldEntry;
            openingQtePhaseSeconds_ = 0.0f;
            ClearOpeningQtePromptText();
            Logger::Log("[OpeningQTE] Shield QTE drone flying in from off-screen");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::ShieldEntry) {
        ClearOpeningQtePromptText();
        if (openingQtePhaseSeconds_ >= shieldCfg.entrySeconds) {
            spawnShieldOrb(shieldCfg.spawnDistance);
            openingQtePhase_ = OpeningQtePhase::ShieldIncoming;
            openingQtePhaseSeconds_ = 0.0f;
            player_->BlockFireUntilRelease();
            Logger::Log("[OpeningQTE] Shield QTE started");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::ShieldIncoming) {
        if (!shieldPracticeBullet_) {
            spawnShieldOrb(shieldCfg.spawnDistance);
        }

        const bool isInSlowZone = shieldPracticeDistance_ <= shieldCfg.slowDistance;
        const bool isHoldingShield = player_->IsShieldActive();
        if (isInSlowZone) {
            targetTimeScale = isHoldingShield ? shieldCfg.holdTimeScale : shieldCfg.slowTimeScale;
            targetVignette = isHoldingShield ? shieldCfg.vignetteStrength * 0.55f : shieldCfg.vignetteStrength;
        }

        const Vector3 previousPos = shieldPracticeBullet_->GetPosition();
        shieldPracticeDistance_ -= shieldCfg.bulletSpeed * scaledDt;
        const Vector3 nextPos = player_->GetTranslate() + shieldPracticeDirection_ * shieldPracticeDistance_;
        const Vector3 movement = nextPos - previousPos;
        const Sphere bulletSphere{ previousPos, shieldPracticeBullet_->GetCollisionRadius() * 0.55f };
        const SweepHit hit = CollisionManager::SweepSphere(bulletSphere, movement, player_->GetShieldCollisionSphere());

        if (isHoldingShield && (hit.isHit || shieldPracticeDistance_ <= 4.2f)) {
            const Vector3 impactPos = hit.isHit ? (previousPos + movement * hit.time) : nextPos;
            player_->OnShieldBulletHit(impactPos, movement, true);
            shieldPracticeBullet_.reset();
            for (BaseEnemy* drone : openingQteFormationEnemies_) {
                const bool isOwned = std::ranges::any_of(enemies_, [drone](const auto& owned) { return owned.get() == drone; });
                if (isOwned && drone && !drone->IsDead()) { drone->SetDead(true); }
            }
            openingQteFormationEnemies_.clear();

            openingQteHitstopSeconds_ = shieldCfg.hitstopSeconds;
            cameraShakeTime_ = 0.18f;
            cameraShakeDuration_ = 0.18f;
            cameraShakeStrength_ = 0.0055f;
            TriggerOpeningQteRumble(input, 0.75f, 0.90f, 0.18f);
            openingQteShieldHighlight_ = 1.0f;
            openingQtePhase_ = OpeningQtePhase::ShieldRelease;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Shield QTE deflect succeeded");
        } else if (shieldPracticeDistance_ <= -2.0f) {
            openingQteMissFlashSeconds_ = 0.55f;
            spawnShieldOrb(shieldCfg.spawnDistance * 0.82f);
        } else {
            shieldPracticeBullet_->SetTranslate(nextPos);
            const float ringProgress = std::clamp(
                1.0f - (shieldPracticeDistance_ - 4.0f) / (shieldCfg.slowDistance - 4.0f), 0.0f, 1.0f);
            if (isInSlowZone && ringProgress >= 0.62f && !openingQteJustChimePlayed_) {
                openingQteJustChimePlayed_ = true;
                SoundManager::GetInstance()->Play("HomingLock");
                TriggerOpeningQteRumble(input, 0.16f, 0.28f, 0.10f);
            }

            if (const auto bulletUi = ProjectWorldToUi(nextPos, *camera_)) {
                EnsureOpeningQteUi();
                const Vector2 ringCenter = ClampUiPoint(*bulletUi, 96.0f, 96.0f);
                const float highlight = isHoldingShield ? 1.0f : (ringProgress >= 0.62f ? 0.55f : 0.0f);
                openingQteRingSprite_->SetEffectStrength(0.0f);
                openingQteRingSprite_->SetSize({ 210.0f, 210.0f });
                openingQteRingSprite_->SetPosition(ringCenter);
                openingQteRingSprite_->SetEffectThreshold(isInSlowZone ? ringProgress : 0.0f);
                openingQteRingSprite_->SetEffectPhase(highlight);
                openingQteRingSprite_->SetColor({ 1.0f, 1.0f, 1.0f, isInSlowZone ? 1.0f : 0.60f });
                openingQteRingSprite_->Update();
                UpdateOpeningQteRingFeather(ringCenter, 64.0f,
                    isHoldingShield ? Vector4{ 1.0f, 0.94f, 0.70f, 1.0f } : Vector4{ 1.0f, 1.0f, 1.0f, isInSlowZone ? 0.96f : 0.55f });
                isOpeningQteRingVisible_ = true;

                if (isInSlowZone) {
                    const bool useGamepad = input.IsUsingGamepad();
                    const std::string keyLabel = useGamepad ? "X" : "SHIFT";
                    const float shape = useGamepad ? kQteShapeGamepadCircle : kQteShapeKeycap;
                    const float actionMode = isHoldingShield ? kQteActionHold : kQteActionPress;
                    const Vector4 accent = isHoldingShield
                        ? qteColors.gold
                        : (openingQteMissFlashSeconds_ > 0.0f ? qteColors.danger : qteColors.cyan);
                    ShowOpeningQteKeycap(kPrimeQteCenter, keyLabel, "", actionMode, shape, accent);
                } else {
                    ClearOpeningQtePromptText();
                }
            }
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::ShieldRelease) {
        if (openingQteHitstopSeconds_ > 0.0f) {
            openingQteHitstopSeconds_ = (std::max)(0.0f, openingQteHitstopSeconds_ - unscaledDt);
            targetTimeScale = shieldCfg.hitstopTimeScale;
            openingQteShieldHighlight_ = 1.0f;
            ShowOpeningQteKeycap(kPrimeQteCenter, "", "", kQteActionClear, kQteShapeKeycap, qteColors.gold);
        } else if (!player_->IsShieldActive() || openingQtePhaseSeconds_ >= shieldCfg.releaseTimeoutSeconds) {
            SoundManager::GetInstance()->Play("HealPickup");
            TriggerOpeningQteRumble(input, 0.15f, 0.30f, 0.08f);
            openingQteShieldHighlight_ = 1.0f;
            openingQtePhase_ = OpeningQtePhase::ShieldSuccess;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Shield released -> recovery confirmed");
        } else {
            targetTimeScale = shieldCfg.releaseSlowTimeScale;
            targetVignette = 0.18f;
            openingQteShieldHighlight_ = 0.55f + 0.45f * std::cos(openingQtePhaseSeconds_ * 14.0f);
            const bool useGamepad = input.IsUsingGamepad();
            const std::string keyLabel = useGamepad ? "X" : "SHIFT";
            const float shape = useGamepad ? kQteShapeGamepadCircle : kQteShapeKeycap;
            ShowOpeningQteKeycap(kPrimeQteCenter, keyLabel, "", kQteActionRelease, shape, qteColors.cyan);
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::ShieldSuccess) {
        const float fade = std::clamp(1.0f - openingQtePhaseSeconds_ / shieldCfg.successSeconds, 0.0f, 1.0f);
        openingQteShieldHighlight_ = fade;
        ShowOpeningQteKeycap(kPrimeQteCenter, "", "", kQteActionClear, kQteShapeKeycap, qteColors.gold);

        if (openingQtePhaseSeconds_ >= shieldCfg.successSeconds) {
            openingQtePhase_ = OpeningQtePhase::HomingPending;
            openingQtePhaseSeconds_ = 0.0f;
            ClearOpeningQtePromptText();
        }
    }
}

void GamePlayScene::UpdateOpeningQteHomingPhase(
    const Input& input,
    float& targetTimeScale,
    float& targetVignette)
{
    const auto& qteCfg = GetTutorialSettingsConfig().openingQte;
    const auto& homingCfg = qteCfg.homing;
    const auto& qteColors = qteCfg.colors;
    const Vector2 kPrimeQteCenter { static_cast<float>(WinApp::kClientWidth) * 0.5f, 540.0f };
    const float popScale = 1.0f + 0.14f * std::exp(-openingQtePhaseSeconds_ * 14.0f);

    if (openingQtePhase_ == OpeningQtePhase::HomingPending) {
        ClearOpeningQtePromptText();
        if (openingQtePhaseSeconds_ >= homingCfg.delaySeconds) {
            openingQteFormationEnemies_.clear();
            constexpr std::array<Vector3, kHomingQteFormationCount> kEntryOffsets {{
                { -165.0f, 62.0f, 98.0f },
                { -155.0f, 34.0f, 72.0f },
                {  155.0f, 34.0f, 72.0f },
                {  165.0f, 62.0f, 98.0f },
            }};
            const std::array<Vector3, kHomingQteFormationCount> formationOffsets {{
                { -26.0f,  6.5f, homingCfg.formationForwardDistance },
                {  -9.0f, -2.5f, homingCfg.formationForwardDistance - 5.0f },
                {   9.0f, -2.5f, homingCfg.formationForwardDistance - 5.0f },
                {  26.0f,  6.5f, homingCfg.formationForwardDistance },
            }};
            const std::array<float, kHomingQteFormationCount> entryDelays {{
                0.00f, 0.14f, 0.14f, homingCfg.entryMaxStaggerSeconds
            }};
            for (size_t i = 0; i < kHomingQteFormationCount; ++i) {
                auto enemy = std::make_unique<OpeningQteEnemy>(
                    stageRail_.get(), &railDistance_,
                    kEntryOffsets[i], formationOffsets[i],
                    static_cast<float>(i) * 1.3f,
                    entryDelays[i], homingCfg.entrySeconds);
                enemy->Initialize(enemyModel_);
                enemySpawner_.ConfigureEnemyAppearance(*enemy);
                openingQteFormationEnemies_.push_back(enemy.get());
                enemies_.push_back(std::move(enemy));
            }
            openingQtePhase_ = OpeningQtePhase::HomingEntry;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Homing formation flying in from off-screen");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::HomingEntry) {
        ClearOpeningQtePromptText();
        std::erase_if(openingQteFormationEnemies_, [this](BaseEnemy* ptr) {
            return ptr == nullptr || ptr->IsDead() ||
                std::ranges::none_of(enemies_, [ptr](const auto& owned) { return owned.get() == ptr; });
        });
        if (openingQteFormationEnemies_.empty()) {
            openingQtePhase_ = OpeningQtePhase::HomingClear;
            openingQtePhaseSeconds_ = 0.0f;
        } else if (openingQtePhaseSeconds_ >= homingCfg.entrySeconds + homingCfg.entryMaxStaggerSeconds) {
            player_->ResetHomingCooldown();
            openingQteFullLockChimePlayed_ = false;
            openingQtePreviousLockCount_ = 0;
            openingQteShotsBeforeLock_ = player_->GetShotsFired();
            openingQtePhase_ = player_->IsHomingMissileSelected()
                ? OpeningQtePhase::HomingLock
                : OpeningQtePhase::HomingSwitchWeapon;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Homing Missile QTE started");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::HomingSwitchWeapon ||
        openingQtePhase_ == OpeningQtePhase::HomingLock) {
        std::erase_if(openingQteFormationEnemies_, [this](BaseEnemy* ptr) {
            return ptr == nullptr || ptr->IsDead() ||
                std::ranges::none_of(enemies_, [ptr](const auto& owned) { return owned.get() == ptr; });
        });
        if (openingQteFormationEnemies_.empty()) {
            openingQtePhase_ = OpeningQtePhase::HomingClear;
            openingQtePhaseSeconds_ = 0.0f;
            return;
        }

        player_->ResetHomingCooldown();
        targetTimeScale = homingCfg.slowTimeScale;
        targetVignette = homingCfg.vignetteStrength;

        const Vector2 aimUi = ClampUiPoint(
            WinApp::GetInstance()->ClientToUi(player_->GetAimScreenPosition()), 88.0f, 88.0f);

        std::vector<Vector3> lockedPositions;
        player_->GetHomingLockPositions(lockedPositions);
        EnsureOpeningQteUi();
        for (size_t i = 0; i < openingQteFormationEnemies_.size() && i < openingQteTargetGuides_.size(); ++i) {
            const Vector3 enemyPos = openingQteFormationEnemies_[i]->GetPosition();
            const bool alreadyLocked = std::ranges::any_of(lockedPositions, [&](const Vector3& lockedPos) {
                const Vector3 diff = lockedPos - enemyPos;
                return Dot(diff, diff) < 36.0f;
            });
            if (alreadyLocked) { continue; }
            if (const auto enemyUi = ProjectWorldToUi(enemyPos, *camera_)) {
                openingQteTargetGuides_[i]->SetEffectStrength(3.0f);
                openingQteTargetGuides_[i]->SetPosition(*enemyUi);
                openingQteTargetGuides_[i]->SetColor(qteColors.homing);
                openingQteTargetGuides_[i]->Update();
                openingQteTargetGuideVisible_[i] = true;
            }
        }

        if (openingQtePhase_ == OpeningQtePhase::HomingSwitchWeapon) {
            if (player_->IsHomingMissileSelected()) {
                TriggerOpeningQteRumble(input, 0.22f, 0.35f, 0.09f);
                openingQtePhase_ = OpeningQtePhase::HomingLock;
                openingQtePhaseSeconds_ = 0.0f;
                openingQteShotsBeforeLock_ = player_->GetShotsFired();
            } else {
                openingQteRingSprite_->SetEffectStrength(1.0f);
                openingQteRingSprite_->SetSize({ 166.0f, 166.0f });
                openingQteRingSprite_->SetPosition(aimUi);
                openingQteRingSprite_->SetEffectThreshold(0.0f);
                openingQteRingSprite_->SetEffectAmplitude(static_cast<float>(openingQteFormationEnemies_.size()));
                openingQteRingSprite_->SetEffectPhase(0.45f);
                openingQteRingSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 0.90f });
                openingQteRingSprite_->Update();
                UpdateOpeningQteRingFeather(aimUi, 60.0f, { 0.86f, 0.94f, 1.0f, 0.95f });
                isOpeningQteRingVisible_ = true;

                const bool useGamepad = input.IsUsingGamepad();
                const float animTime = static_cast<float>(TimeManager::GetInstance()->GetUnscaledTotalTime());
                const float pulse = 0.5f + 0.5f * std::sin(animTime * 8.0f);
                const Vector2 plateCenter = kPrimeQteCenter;
                const float plateWidth = 448.0f * popScale;
                const float plateHeight = 122.0f * popScale;
                openingQteSwitchPlateSprite_->SetEffectStrength(4.0f);
                openingQteSwitchPlateSprite_->SetSize({ plateWidth, plateHeight });
                openingQteSwitchPlateSprite_->SetPosition(plateCenter);
                openingQteSwitchPlateSprite_->SetColor(qteColors.homing);
                openingQteSwitchPlateSprite_->Update();

                const float wingAngle = 0.22f + 0.14f * std::sin(animTime * 6.5f);
                const Vector2 wingSize { 88.0f * popScale, 44.0f * popScale };
                openingQteLeftFeatherSprite_->SetSize(wingSize);
                openingQteLeftFeatherSprite_->SetPosition({ plateCenter.x - plateWidth * 0.47f, plateCenter.y });
                openingQteLeftFeatherSprite_->SetRotation(wingAngle);
                openingQteLeftFeatherSprite_->SetColor({ 0.94f, 0.98f, 1.0f, 0.98f });
                openingQteLeftFeatherSprite_->Update();

                openingQteRightFeatherSprite_->SetSize(wingSize);
                openingQteRightFeatherSprite_->SetPosition({ plateCenter.x + plateWidth * 0.47f, plateCenter.y });
                openingQteRightFeatherSprite_->SetRotation(-wingAngle);
                openingQteRightFeatherSprite_->SetColor({ 0.94f, 0.98f, 1.0f, 0.98f });
                openingQteRightFeatherSprite_->Update();
                isOpeningQteFeathersVisible_ = true;

                if (useGamepad) {
                    ShowOpeningQteKeycap({ plateCenter.x, plateCenter.y - 14.0f }, "RB", "",
                        kQteActionSwitch, kQteShapeGamepadBumper, qteColors.cyan, false);
                } else {
                    ShowOpeningQteKeycap({ plateCenter.x, plateCenter.y - 4.0f }, "", "",
                        kQteActionSwitch, kQteShapeMouseWheel, qteColors.cyan, false);
                }

                openingQteAssaultIconSprite_->SetSize({ 54.0f * popScale, 54.0f * popScale });
                openingQteAssaultIconSprite_->SetPosition({ plateCenter.x - 154.0f * popScale, plateCenter.y });
                openingQteAssaultIconSprite_->SetColor({ 0.65f, 0.50f, 0.36f, 0.62f });
                openingQteAssaultIconSprite_->Update();

                const float homingSize = (72.0f + pulse * 8.0f) * popScale;
                openingQteHomingIconSprite_->SetSize({ homingSize, homingSize });
                openingQteHomingIconSprite_->SetPosition({ plateCenter.x + 154.0f * popScale, plateCenter.y });
                openingQteHomingIconSprite_->SetColor({ 0.55f + 0.42f * pulse, 0.85f + 0.15f * pulse, 1.0f, 1.0f });
                openingQteHomingIconSprite_->Update();
                isOpeningQteWeaponPreviewVisible_ = true;
            }
            return;
        }

        // HomingLock
        if (!player_->IsHomingMissileSelected()) {
            openingQtePhase_ = OpeningQtePhase::HomingSwitchWeapon;
            openingQtePhaseSeconds_ = 0.0f;
            return;
        }

        const size_t targetCount = openingQteFormationEnemies_.size();
        const size_t lockedCount = (std::min)(lockedPositions.size(), targetCount);
        const bool isFullLock = targetCount > 0 && lockedCount >= targetCount;
        if (lockedCount > openingQtePreviousLockCount_) {
            TriggerOpeningQteRumble(input, 0.18f, 0.42f, 0.07f);
        }
        if (isFullLock && !openingQteFullLockChimePlayed_) {
            openingQteFullLockChimePlayed_ = true;
            SoundManager::GetInstance()->Play("HomingLock");
            TriggerOpeningQteRumble(input, 0.35f, 0.58f, 0.14f);
        } else if (!isFullLock) {
            openingQteFullLockChimePlayed_ = false;
        }

        const uint64_t currentShots = player_->GetShotsFired();
        const bool didFireHoming = currentShots > openingQteShotsBeforeLock_;
        if (didFireHoming && openingQtePreviousLockCount_ >= 1) {
            targetTimeScale = 1.0f;
            targetVignette = 0.0f;
            cameraShakeTime_ = 0.16f;
            cameraShakeDuration_ = 0.16f;
            cameraShakeStrength_ = 0.0045f;
            TriggerOpeningQteRumble(input, 0.65f, 0.82f, 0.22f);
            openingQtePhase_ = OpeningQtePhase::HomingBarrage;
            openingQtePhaseSeconds_ = 0.0f;
            ClearOpeningQtePromptText();
            Logger::Log("[OpeningQTE] Homing barrage launched");
            return;
        }

        openingQteShotsBeforeLock_ = currentShots;
        openingQtePreviousLockCount_ = lockedCount;

        const float progress = targetCount > 0
            ? static_cast<float>(lockedCount) / static_cast<float>(targetCount)
            : 1.0f;
        openingQteRingSprite_->SetEffectStrength(1.0f);
        openingQteRingSprite_->SetSize({ 172.0f, 172.0f });
        openingQteRingSprite_->SetPosition(aimUi);
        openingQteRingSprite_->SetEffectThreshold(progress);
        openingQteRingSprite_->SetEffectAmplitude(static_cast<float>(targetCount));
        openingQteRingSprite_->SetEffectPhase(isFullLock ? 1.0f : 0.0f);
        openingQteRingSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
        openingQteRingSprite_->Update();
        UpdateOpeningQteRingFeather(aimUi, 62.0f,
            isFullLock ? Vector4{ 1.0f, 0.95f, 0.72f, 1.0f } : Vector4{ 0.92f, 0.98f, 1.0f, 0.98f });
        isOpeningQteRingVisible_ = true;

        const bool isFireHeld = input.IsKeyPressed(DIK_SPACE)
            || input.IsMousePressed(MouseButton::Left)
            || input.IsGamepadButtonPressed(XINPUT_GAMEPAD_A)
            || input.IsGamepadRightTriggerPressed();
        const bool useGamepad = input.IsUsingGamepad();
        const std::string keyLabel = useGamepad ? "RT" : "";
        const float shape = useGamepad ? kQteShapeGamepadTrigger : kQteShapeMouseLeftClick;
        const std::string counter = std::format("{}/{}", lockedCount, targetCount);
        if (isFullLock) {
            if (openingQteAimGuideLabelText_) {
                openingQteAimGuideLabelText_->SetText("");
                openingQteAimGuideLabelText_->Update();
            }
            ShowOpeningQteKeycap(kPrimeQteCenter, keyLabel, counter, kQteActionRelease, shape, qteColors.gold);
        } else {
            const float animTime = static_cast<float>(TimeManager::GetInstance()->GetUnscaledTotalTime());
            const float actionMode = isFireHeld ? kQteActionHold : kQteActionPress;
            const Vector2 fireCenter { kPrimeQteCenter.x - 86.0f, kPrimeQteCenter.y };
            const Vector2 aimGuideCenter { kPrimeQteCenter.x + 86.0f, kPrimeQteCenter.y };

            // 左側: 長押しボタン（RT / マウス左クリック）
            ShowOpeningQteKeycap(fireCenter, keyLabel, "", actionMode, shape, qteColors.cyan, false);

            // 右側: スティック / マウスを動かしてエイムするガイド
            const float guideSize = 136.0f * popScale;
            openingQteAimGuideSprite_->SetEffectStrength(5.0f);
            openingQteAimGuideSprite_->SetSize({ guideSize, guideSize });
            openingQteAimGuideSprite_->SetPosition(aimGuideCenter);
            openingQteAimGuideSprite_->SetColor(qteColors.cyan);
            openingQteAimGuideSprite_->SetEffectAmplitude(animTime);
            openingQteAimGuideSprite_->SetEffectSpeed(useGamepad ? 0.0f : 1.0f);
            openingQteAimGuideSprite_->SetEffectPhase(isFireHeld ? 1.0f : 0.45f);
            openingQteAimGuideSprite_->Update();
            isOpeningQteAimGuideVisible_ = true;

            if (openingQteAimGuideLabelText_) {
                if (useGamepad) {
                    const float stickOffsetX = std::sin(animTime * 3.2f) * 11.5f * popScale;
                    const float stickOffsetY = (6.0f + std::sin(animTime * 6.4f) * 0.48f * 9.0f) * popScale;
                    openingQteAimGuideLabelText_->SetFontSize(26.0f);
                    openingQteAimGuideLabelText_->SetColor(qteColors.text);
                    openingQteAimGuideLabelText_->SetText("L");
                    openingQteAimGuideLabelText_->SetPosition({
                        aimGuideCenter.x + stickOffsetX,
                        aimGuideCenter.y + stickOffsetY
                    });
                    openingQteAimGuideLabelText_->Update();
                } else {
                    openingQteAimGuideLabelText_->SetText("");
                    openingQteAimGuideLabelText_->Update();
                }
            }

            // 2つの操作アイコン全体を包むように左右外側へ羽根を配置
            const float wingAngle = 0.22f + 0.12f * std::sin(animTime * 6.5f);
            const Vector2 wingSize { 84.0f * popScale, 42.0f * popScale };
            openingQteLeftFeatherSprite_->SetSize(wingSize);
            openingQteLeftFeatherSprite_->SetPosition({ kPrimeQteCenter.x - 160.0f * popScale, kPrimeQteCenter.y + 10.0f });
            openingQteLeftFeatherSprite_->SetRotation(wingAngle);
            openingQteLeftFeatherSprite_->SetColor({ 0.94f, 0.98f, 1.0f, 0.98f });
            openingQteLeftFeatherSprite_->Update();

            openingQteRightFeatherSprite_->SetSize(wingSize);
            openingQteRightFeatherSprite_->SetPosition({ kPrimeQteCenter.x + 160.0f * popScale, kPrimeQteCenter.y + 10.0f });
            openingQteRightFeatherSprite_->SetRotation(-wingAngle);
            openingQteRightFeatherSprite_->SetColor({ 0.94f, 0.98f, 1.0f, 0.98f });
            openingQteRightFeatherSprite_->Update();
            isOpeningQteFeathersVisible_ = true;

            // ロック数カウンターは2つの操作の中央下に表示
            if (openingQteSubText_) {
                openingQteSubText_->SetFontSize(26.0f);
                openingQteSubText_->SetColor(qteColors.cyan);
                openingQteSubText_->SetText(counter);
                openingQteSubText_->SetPosition({ kPrimeQteCenter.x, kPrimeQteCenter.y + 72.0f });
                openingQteSubText_->Update();
            }
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::HomingBarrage) {
        std::erase_if(openingQteFormationEnemies_, [this](BaseEnemy* ptr) {
            return ptr == nullptr || ptr->IsDead() ||
                std::ranges::none_of(enemies_, [ptr](const auto& owned) { return owned.get() == ptr; });
        });
        if (openingQteFormationEnemies_.empty() || openingQtePhaseSeconds_ >= homingCfg.barrageTimeoutSeconds) {
            for (BaseEnemy* remaining : openingQteFormationEnemies_) {
                if (remaining && !remaining->IsDead()) { remaining->SetDead(true); }
            }
            openingQteFormationEnemies_.clear();
            openingQtePhase_ = OpeningQtePhase::HomingClear;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Homing Missile QTE cleared");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::HomingClear) {
        ShowOpeningQteKeycap(kPrimeQteCenter, "", "", kQteActionClear, kQteShapeKeycap, qteColors.gold);
        if (openingQtePhaseSeconds_ >= homingCfg.clearSeconds) {
            openingQtePhase_ = OpeningQtePhase::Completed;
            openingQtePhaseSeconds_ = 0.0f;
            ClearOpeningQtePromptText();
        }
    }
}

void GamePlayScene::UpdateOpeningQte(const Input& input)
{
    isOpeningQteRingVisible_ = false;
    isOpeningQteBadgeVisible_ = false;
    isOpeningQteFeathersVisible_ = false;
    isOpeningQteWeaponPreviewVisible_ = false;
    isOpeningQteAimGuideVisible_ = false;
    openingQteTargetGuideVisible_.fill(false);
    openingQteShieldHighlight_ = 0.0f;

    if (!isStageOpeningActive_ || IsConnectedTrainingActive() ||
        openingQtePhase_ == OpeningQtePhase::Inactive ||
        openingQtePhase_ == OpeningQtePhase::Completed ||
        debugCameraController_->GetDebugMode() ||
        player_ == nullptr || player_->IsDead()) {
        openingQteVignetteStrength_ = 0.0f;
        TimeManager::GetInstance()->SetTimeScale(1.0f);
        return;
    }

    const float unscaledDt = TimeManager::GetInstance()->GetUnscaledDeltaTime();
    const float scaledDt = TimeManager::GetInstance()->GetDeltaTime();
    openingQtePhaseSeconds_ += unscaledDt;
    openingQteMissFlashSeconds_ = (std::max)(0.0f, openingQteMissFlashSeconds_ - unscaledDt);

    float targetTimeScale = 1.0f;
    float targetVignette = 0.0f;

    switch (openingQtePhase_) {
    case OpeningQtePhase::ShieldPending:
    case OpeningQtePhase::ShieldEntry:
    case OpeningQtePhase::ShieldIncoming:
    case OpeningQtePhase::ShieldRelease:
    case OpeningQtePhase::ShieldSuccess:
        UpdateOpeningQteShieldPhase(input, unscaledDt, scaledDt, targetTimeScale, targetVignette);
        break;
    case OpeningQtePhase::HomingPending:
    case OpeningQtePhase::HomingEntry:
    case OpeningQtePhase::HomingSwitchWeapon:
    case OpeningQtePhase::HomingLock:
    case OpeningQtePhase::HomingBarrage:
    case OpeningQtePhase::HomingClear:
        UpdateOpeningQteHomingPhase(input, targetTimeScale, targetVignette);
        break;
    default:
        break;
    }

    // コントローラー振動の更新（QTEイベント中の触覚フィードバック）。
    if (openingQteRumbleRemainingSeconds_ > 0.0f) {
        openingQteRumbleRemainingSeconds_ = (std::max)(0.0f, openingQteRumbleRemainingSeconds_ - unscaledDt);
        if (openingQteRumbleRemainingSeconds_ > 0.0f && input.IsUsingGamepad()) {
            Input::GetInstance()->SetGamepadVibration(openingQteRumbleLeft_, openingQteRumbleRight_);
        } else {
            openingQteRumbleRemainingSeconds_ = 0.0f;
            Input::GetInstance()->StopGamepadVibration();
        }
    }

    // タイムスケールとビネットを滑らかに追従させる。
    const auto& shieldCfg = GetTutorialSettingsConfig().openingQte.shield;
    const float currentScale = TimeManager::GetInstance()->GetTimeScale();
    const float scaleRate = targetTimeScale < currentScale ? 18.0f : 12.0f;
    const float nextScale = targetTimeScale == shieldCfg.hitstopTimeScale
        ? targetTimeScale
        : currentScale + (targetTimeScale - currentScale) * std::clamp(unscaledDt * scaleRate, 0.0f, 1.0f);
    TimeManager::GetInstance()->SetTimeScale(nextScale);

    openingQteVignetteStrength_ += (targetVignette - openingQteVignetteStrength_) *
        std::clamp(unscaledDt * 10.0f, 0.0f, 1.0f);
    if (openingQteVignetteStrength_ < 0.005f) { openingQteVignetteStrength_ = 0.0f; }
}

void GamePlayScene::DrawOpeningQteSprites() const
{
    if (!IsOpeningQteRunning()) { return; }
    for (size_t i = 0; i < openingQteTargetGuides_.size(); ++i) {
        if (openingQteTargetGuideVisible_[i] && openingQteTargetGuides_[i]) {
            openingQteTargetGuides_[i]->Draw();
        }
    }
    if (isOpeningQteRingVisible_ && openingQteRingSprite_) {
        openingQteRingSprite_->Draw();
        if (openingQteRingFeatherSprite_) {
            openingQteRingFeatherSprite_->Draw();
        }
    }
    if (isOpeningQteFeathersVisible_) {
        if (openingQteLeftFeatherSprite_) { openingQteLeftFeatherSprite_->Draw(); }
        if (openingQteRightFeatherSprite_) { openingQteRightFeatherSprite_->Draw(); }
    }
    if (isOpeningQteWeaponPreviewVisible_ && openingQteSwitchPlateSprite_) {
        openingQteSwitchPlateSprite_->Draw();
    }
    if (isOpeningQteBadgeVisible_ && openingQteBadgeSprite_) {
        openingQteBadgeSprite_->Draw();
    }
    if (isOpeningQteAimGuideVisible_ && openingQteAimGuideSprite_) {
        openingQteAimGuideSprite_->Draw();
    }
    if (isOpeningQteWeaponPreviewVisible_) {
        if (openingQteAssaultIconSprite_) { openingQteAssaultIconSprite_->Draw(); }
        if (openingQteHomingIconSprite_) { openingQteHomingIconSprite_->Draw(); }
    }
}

void GamePlayScene::DrawOpeningQteText() const
{
    if (!IsOpeningQteRunning()) { return; }
    if (openingQtePromptText_) { openingQtePromptText_->Draw(); }
    if (openingQteSubText_) { openingQteSubText_->Draw(); }
    if (isOpeningQteAimGuideVisible_ && openingQteAimGuideLabelText_) { openingQteAimGuideLabelText_->Draw(); }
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
    if (!IsConnectedTrainingActive() && railDistance_ >= GetTutorialSettingsConfig().trainingFlow.retireGeometryDistance) {
        return;
    }
    for (const auto& object : connectedTrainingObjects_) {
        object->Draw();
    }
}
