#include "App/Game/Stage/StageFloor.h"
#include "App/Game/Config/GimmickConfigLoader.h"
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
std::vector<BossSceneryPlacement> GenerateBossSceneryPlacements(
    float bossSpawnDistance, std::mt19937& randomEngine)
{
    const auto& cfg = GimmickConfigLoader::Get().stageFloor;
    const size_t clusterCount = static_cast<size_t>((std::max)(0, cfg.bossSceneryClusterCount));
    if (clusterCount == 0 || cfg.bossSceneryLayouts.empty()) {
        return {};
    }
    std::uniform_real_distribution<float> distanceJitter(-cfg.bossSceneryDistanceJitter, cfg.bossSceneryDistanceJitter);
    std::uniform_real_distribution<float> sideDistance(cfg.bossSceneryMinSideDistance, cfg.bossSceneryMaxSideDistance);
    std::uniform_real_distribution<float> heightOffset(cfg.bossSceneryMinHeightOffset, cfg.bossSceneryMaxHeightOffset);
    std::uniform_real_distribution<float> yaw(-std::numbers::pi_v<float>, std::numbers::pi_v<float>);
    std::uniform_real_distribution<float> scale(cfg.bossSceneryMinScale, cfg.bossSceneryMaxScale);
    std::uniform_real_distribution<float> brightness(cfg.bossSceneryMinBrightness, cfg.bossSceneryMaxBrightness);
    std::uniform_int_distribution<size_t> layoutIndexDist(0, cfg.bossSceneryLayouts.size() - 1);
    std::bernoulli_distribution chooseLeft;

    const float firstDistance = (std::max)(cfg.bossSceneryMinFirstDistance, bossSpawnDistance - cfg.bossSceneryPreSpawnMargin);
    std::vector<BossSceneryPlacement> placements(clusterCount);
    float sideSign = 1.0f;
    for (size_t index = 0; index < placements.size(); ++index) {
        if (index % 2 == 0) {
            sideSign = 1.0f;
            if (chooseLeft(randomEngine)) { sideSign = -1.0f; }
        } else {
            sideSign = -sideSign;
        }
        const size_t chosenLayout = layoutIndexDist(randomEngine);
        const size_t maxPartCount = (std::max)(size_t(1), cfg.bossSceneryLayouts[chosenLayout].size());
        const size_t minPartCount = std::clamp(static_cast<size_t>(cfg.bossSceneryMinPartCount), size_t(1), maxPartCount);
        std::uniform_int_distribution<size_t> partCountDist(minPartCount, maxPartCount);
        placements[index] = {
            firstDistance + static_cast<float>(index) * cfg.bossSceneryClusterSpacing + distanceJitter(randomEngine),
            sideSign * sideDistance(randomEngine),
            heightOffset(randomEngine),
            yaw(randomEngine),
            scale(randomEngine),
            brightness(randomEngine),
            chosenLayout,
            partCountDist(randomEngine),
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

    const auto& cfg = GimmickConfigLoader::Get().stageFloor;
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
        settings.floorTexture, cfg.defaultPlaneTileWidth, cfg.defaultPlaneTileLength);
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

        const auto& layouts = GimmickConfigLoader::Get().stageFloor.bossSceneryLayouts;
        BossSceneryCluster& cluster = bossScenery_.emplace_back();
        cluster.railDistance = placement.railDistance;
        const auto& layout = layouts[placement.layoutIndex];
        cluster.objects.reserve(placement.partCount);
        for (size_t index = 0; index < placement.partCount && index < layout.size(); ++index) {
            const BossSceneryPartConfig& part = layout[index];
            Model* model = ModelManager::GetInstance()->Load(part.modelPath);
            if (model == nullptr) { continue; }
            const Vector3 offset = part.offset * placement.scale;
            const float partScale = part.scale * placement.scale;
            auto object = std::make_unique<Object3d>();
            object->Initialize(Object3dManager::GetInstance());
            object->SetModel(model);
            if (!part.materialPath.empty()) {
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
            cluster.objects.push_back(std::move(object));
        }
    }
}

// へのレールの長さを延長する。
void StageFloor::ExtendToRailLength(float railLength, float cameraFarClip)
{
    if (oceanSurface_) {
        oceanSurface_->SetLength(railLength + cameraFarClip + GimmickConfigLoader::Get().stageFloor.oceanForwardMargin - oceanSurface_->GetStartZ());
    }
    if (plane_) {
        ResizePlane(railLength);
    }
}

// 平面のサイズを変更する。
void StageFloor::ResizePlane(float length)
{
    plane_->SetTranslate({ 0.0f, floorHeight_, length * 0.5f });
    plane_->SetScale({ GimmickConfigLoader::Get().stageFloor.planeWidth, length, 1.0f });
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
    const auto& cfg = GimmickConfigLoader::Get().stageFloor;
    const float maxDrawDistanceAhead =
        (std::max)(cfg.bossSceneryDrawDistanceAhead, camera.GetFarClip() + cfg.bossSceneryFarClipMargin);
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
