#include "App/Game/Stage/StageFloor.h"
#include "App/Game/Config/GimmickSettingsConfig.h"
#include "App/Game/Stage/StageCatalog.h"
#include "App/Game/Stage/StageRail.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/OceanSurface.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Renderer/Renderer.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>
#include <random>

namespace {
constexpr size_t kBossSceneryClusterCount = 20;
constexpr float kBossSceneryDistanceJitter = 46.0f;
constexpr float kBossSceneryMinSideDistance = 72.0f;
constexpr float kBossSceneryMaxSideDistance = 142.0f;
constexpr float kBossSceneryMinHeightOffset = 0.35f;
constexpr float kBossSceneryMaxHeightOffset = 1.40f;
constexpr float kBossSceneryMinScale = 0.80f;
constexpr float kBossSceneryMaxScale = 1.55f;
constexpr float kBossSceneryMinBrightness = 0.72f;
constexpr float kBossSceneryMaxBrightness = 0.96f;
constexpr size_t kBossSceneryMinPartCount = 2;
constexpr float kBossSceneryMinFirstDistance = 46.0f;
constexpr float kBossSceneryPreSpawnMargin = 90.0f;
constexpr float kBossSceneryFarClipMargin = 120.0f;
constexpr float kDefaultPlaneTileWidth = 100.0f;
constexpr float kDefaultPlaneTileLength = 360.0f;
constexpr const char* kReefClusterModel = "Environment/Ocean/reef_cluster.obj";
constexpr const char* kCoralGardenModel = "Environment/Ocean/coral_garden.obj";
constexpr const char* kRockArchModel = "Environment/Ocean/rock_arch.obj";
constexpr const char* kStoneGateModel = "Environment/Ocean/FloatingRuins/floating_gate_offsetgate.obj";
constexpr const char* kStoneWallModel = "Environment/Ocean/FloatingRuins/floating_slalom_wall_masonry.obj";
constexpr const char* kFloatingRuinsMaterial = "resources/Shaders/3D/Object3D/FloatingRuins";

struct BossSceneryPart {
    const char* modelPath;
    Vector3 offset;
    float scale;
    const char* materialPath = nullptr;
};

constexpr BossSceneryPart kBossSceneryLayouts[][3] = {
    {
        { kReefClusterModel, { 0.0f, -1.5f, 0.0f }, 1.45f },
        { kCoralGardenModel, { 15.0f, -1.5f, -10.0f }, 1.25f },
        { kStoneWallModel, { -13.0f, -2.0f, 14.0f }, 1.3f, kFloatingRuinsMaterial },
    },
    {
        { kStoneGateModel, { 0.0f, 5.0f, 0.0f }, 0.95f, kFloatingRuinsMaterial },
        { kCoralGardenModel, { -15.0f, -1.0f, 12.0f }, 1.35f },
        { kStoneWallModel, { 15.0f, -1.5f, -15.0f }, 1.05f, kFloatingRuinsMaterial },
    },
    {
        { kRockArchModel, {}, 1.25f },
        { kReefClusterModel, { 12.0f, -1.5f, 12.0f }, 1.05f },
        { kCoralGardenModel, { -12.0f, -1.5f, -14.0f }, 1.2f },
    },
};

struct BossSceneryPlacement {
    float railDistance;
    float sideOffset;
    float waterHeightOffset;
    float yawRadians;
    float scale;
    float brightness;
    size_t layoutIndex;
    size_t partCount;
};

// 間隔に余裕を持たせ、隣り合う2組を左右に分けてから個々の配置を変える。
std::array<BossSceneryPlacement, kBossSceneryClusterCount> GenerateBossSceneryPlacements(
    float bossSpawnDistance, std::mt19937& randomEngine)
{
    std::uniform_real_distribution<float> distanceJitter(-kBossSceneryDistanceJitter, kBossSceneryDistanceJitter);
    std::uniform_real_distribution<float> sideDistance(kBossSceneryMinSideDistance, kBossSceneryMaxSideDistance);
    std::uniform_real_distribution<float> heightOffset(kBossSceneryMinHeightOffset, kBossSceneryMaxHeightOffset);
    std::uniform_real_distribution<float> yaw(-std::numbers::pi_v<float>, std::numbers::pi_v<float>);
    std::uniform_real_distribution<float> scale(kBossSceneryMinScale, kBossSceneryMaxScale);
    std::uniform_real_distribution<float> brightness(kBossSceneryMinBrightness, kBossSceneryMaxBrightness);
    std::uniform_int_distribution<size_t> layoutIndex(0, std::size(kBossSceneryLayouts) - 1);
    std::uniform_int_distribution<size_t> partCount(kBossSceneryMinPartCount, std::size(kBossSceneryLayouts[0]));
    std::bernoulli_distribution chooseLeft;

    const float firstDistance = (std::max)(kBossSceneryMinFirstDistance, bossSpawnDistance - kBossSceneryPreSpawnMargin);
    std::array<BossSceneryPlacement, kBossSceneryClusterCount> placements {};
    float sideSign = 1.0f;
    for (size_t index = 0; index < placements.size(); ++index) {
        if (index % 2 == 0) {
            sideSign = 1.0f;
            if (chooseLeft(randomEngine)) { sideSign = -1.0f; }
        } else {
            sideSign = -sideSign;
        }
        placements[index] = {
            firstDistance + static_cast<float>(index) * GetGimmickSettingsConfig().stageFloor.bossSceneryClusterSpacing + distanceJitter(randomEngine),
            sideSign * sideDistance(randomEngine),
            heightOffset(randomEngine),
            yaw(randomEngine),
            scale(randomEngine),
            brightness(randomEngine),
            layoutIndex(randomEngine),
            partCount(randomEngine),
        };
    }
    return placements;
}
}

// ステージの床のインスタンスを作る。
StageFloor::StageFloor() = default;
// ステージの床のインスタンスを破棄する。
StageFloor::~StageFloor() = default;

// ステージの床を初期化する。
void StageFloor::Initialize(const StageSettings& settings, std::string_view stageId, Camera& camera,
    const StageRail& rail, bool isOceanFrustumCullingEnabled, bool isOceanFineWaveLodEnabled)
{
    oceanSurface_.reset();
    plane_.reset();
    bossScenery_.clear();
    floorHeight_ = settings.floorHeight;
    if (!settings.floorEnabled) {
        return;
    }

    const auto& cfg = GetGimmickSettingsConfig().stageFloor;
    if (stageId == "stage01" || settings.allRangeMode) {
        oceanSurface_ = std::make_unique<OceanSurface>();
        const float farClip = camera.GetFarClip();
        float width = 2.0f * (farClip + cfg.stage01OceanSideMargin);
        // 描画距離より先まで海を用意し、レール終端を見せない。
        float startZ = -farClip;
        float length = (std::max)(settings.railLength, rail.GetTotalLength()) + farClip + cfg.oceanForwardMargin - startZ;
        if (settings.allRangeMode) {
            width = settings.flightAreaRadius * cfg.openOceanRadiusMultiplier + cfg.openOceanWidthPadding;
            length = width;
            startZ = -length * 0.5f;
        }
        oceanSurface_->Initialize(&camera, width, length, floorHeight_);
        oceanSurface_->SetStartZ(startZ);
        oceanSurface_->SetFrustumCullingEnabled(stageId == "stage01" && isOceanFrustumCullingEnabled);
        oceanSurface_->SetFineWaveLodEnabled(stageId == "stage01" && isOceanFineWaveLodEnabled);
        if (settings.allRangeMode) {
            oceanSurface_->SetWaveAmplitude(cfg.openOceanWaveAmplitude);
        }
        if (stageId == "stage01" && !settings.allRangeMode && settings.bossType == "FearWorm") {
            InitializeBossScenery(rail, settings.bossSpawnDistance);
        }
        return;
    }

    Model* model = ModelManager::GetInstance()->CreatePlane(
        settings.floorTexture, kDefaultPlaneTileWidth, kDefaultPlaneTileLength);
    plane_ = std::make_unique<Object3d>();
    plane_->Initialize(Object3dManager::GetInstance());
    plane_->SetModel(model);
    plane_->SetSurfaceProperties(cfg.planeRoughness, 0.0f, cfg.planeSpecularStrength);
    plane_->SetRotate({ std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f });
    ResizePlane(settings.railLength);
    if (settings.shadows.enabled) {
        plane_->SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
        plane_->SetReceiveShadow(true);
    }
    if (stageId == "stage03") {
        plane_->SetColor(cfg.iceColor);
        plane_->SetShadingMode(MaterialShadingMode::Ice);
        plane_->SetMaterial("resources/Shaders/3D/Object3D/StageIceFloor");
        plane_->SetSurfaceProperties(cfg.iceRoughness, 0.0f, cfg.iceSpecularStrength);
        plane_->SetShininess(0.0f);
        plane_->SetEnableEnvironmentMap(false);
        plane_->SetEnvironmentMapStrength(0.0f);
        plane_->SetReceiveShadow(true);
    }
}

// ボス背景を初期化する。
void StageFloor::InitializeBossScenery(const StageRail& rail, float bossSpawnDistance)
{
    std::mt19937 randomEngine(std::random_device {}());
    const auto placements = GenerateBossSceneryPlacements(bossSpawnDistance, randomEngine);
    const float railLength = rail.GetTotalLength();
    bossScenery_.reserve(placements.size());
    for (const BossSceneryPlacement& placement : placements) {
        const float sampleDistance = (std::min)(placement.railDistance, railLength);
        const StageRailPose pose = rail.GetPose(sampleDistance);
        const Vector3 forward = Normalize(Vector3 { pose.forward.x, 0.0f, pose.forward.z });
        const Vector3 right { forward.z, 0.0f, -forward.x };
        // ボス戦で延長される区間には、現時点のレール終端と同じ方向で配置する。
        Vector3 center = pose.position + pose.forward * (placement.railDistance - sampleDistance) +
            right * placement.sideOffset;
        center.y = floorHeight_ + placement.waterHeightOffset;
        const float sinYaw = std::sin(placement.yawRadians);
        const float cosYaw = std::cos(placement.yawRadians);
        const Vector3 objectRight { cosYaw, 0.0f, -sinYaw };
        const Vector3 objectForward { sinYaw, 0.0f, cosYaw };

        BossSceneryCluster& cluster = bossScenery_.emplace_back();
        cluster.railDistance = placement.railDistance;
        const auto& layout = kBossSceneryLayouts[placement.layoutIndex];
        for (size_t index = 0; index < placement.partCount; ++index) {
            const BossSceneryPart& part = layout[index];
            Model* model = ModelManager::GetInstance()->Load(part.modelPath);
            if (model == nullptr) { continue; }
            const Vector3 offset = part.offset * placement.scale;
            const float partScale = part.scale * placement.scale;
            auto object = std::make_unique<Object3d>();
            object->Initialize(Object3dManager::GetInstance());
            object->SetModel(model);
            if (part.materialPath != nullptr) {
                object->SetMaterial(part.materialPath);
            }
            object->SetTranslate(center + objectRight * offset.x + objectForward * offset.z +
                Vector3 { 0.0f, offset.y, 0.0f });
            object->SetRotate({ 0.0f, placement.yawRadians, 0.0f });
            object->SetScale({ partScale, partScale, partScale });
            object->SetColor({ placement.brightness, placement.brightness, placement.brightness, 1.0f });
            object->SetCastShadow(false);
            object->SetReceiveShadow(false);
            object->SetRaytracingEnabled(false);
            object->Update();
            cluster.objects[index] = std::move(object);
        }
    }
}

// へのレールの長さを延長する。
void StageFloor::ExtendToRailLength(float railLength, float cameraFarClip)
{
    if (oceanSurface_) {
        oceanSurface_->SetLength(railLength + cameraFarClip + GetGimmickSettingsConfig().stageFloor.oceanForwardMargin - oceanSurface_->GetStartZ());
    }
    if (plane_) {
        ResizePlane(railLength);
    }
}

// 平面のサイズを変更する。
void StageFloor::ResizePlane(float length)
{
    plane_->SetTranslate({ 0.0f, floorHeight_, length * 0.5f });
    plane_->SetScale({ GetGimmickSettingsConfig().stageFloor.planeWidth, length, 1.0f });
}

// 平面を更新する。
void StageFloor::UpdatePlane()
{
    if (plane_) {
        plane_->Update();
    }
}

// 海を描画する。
void StageFloor::DrawOcean(Renderer* renderer)
{
    if (!oceanSurface_) {
        return;
    }

    GpuTimestampTimer* oceanTimer = nullptr;
    if (renderer) { oceanTimer = renderer->GetStageOceanTimer(); }
    if (oceanTimer) { oceanTimer->Begin(); }
    oceanSurface_->Draw();
    if (oceanTimer) {
        oceanTimer->End();
        renderer->SetStageOceanSubmissionCounts(
            oceanSurface_->GetSubmittedTriangleCount(), oceanSurface_->GetDrawCallCount());
    }
}

// 平面を描画する。
void StageFloor::DrawPlane()
{
    if (plane_) {
        plane_->Draw();
    }
}

// ボス背景を描画する。
void StageFloor::DrawBossScenery(const Camera& camera, float railDistance)
{
    const auto& cfg = GetGimmickSettingsConfig().stageFloor;
    const float maxDrawDistanceAhead =
        (std::max)(cfg.bossSceneryDrawDistanceAhead, camera.GetFarClip() + kBossSceneryFarClipMargin);
    for (const BossSceneryCluster& cluster : bossScenery_) {
        const float distanceAhead = cluster.railDistance - railDistance;
        if (distanceAhead > maxDrawDistanceAhead) { break; }
        if (distanceAhead < -cfg.bossSceneryDrawDistanceBehind) { continue; }
        for (const auto& object : cluster.objects) {
            if (object && object->IsVisible(camera)) {
                object->Draw();
            }
        }
    }
}

// レイトレーシングの描画対象に登録する。
void StageFloor::SubmitRaytracing(DxrRenderer& renderer)
{
    if (plane_) {
        plane_->SubmitRaytracing(renderer);
    }
}
