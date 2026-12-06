#pragma once

#include <array>
#include <memory>
#include <string_view>
#include <vector>

class Camera;
class DxrRenderer;
class Object3d;
class OceanSurface;
class Renderer;
struct StageSettings;
class StageRail;

class StageFloor {
public:
    StageFloor();
    ~StageFloor();

    void Initialize(const StageSettings& settings, std::string_view stageId, Camera& camera,
        const StageRail& rail, bool isOceanFrustumCullingEnabled, bool isOceanFineWaveLodEnabled);
    void ExtendToRailLength(float railLength, float cameraFarClip);
    void UpdatePlane();
    void DrawOcean(Renderer* renderer);
    void DrawPlane();
    void DrawBossScenery(const Camera& camera, float railDistance);
    void SubmitRaytracing(DxrRenderer& renderer);

    OceanSurface* GetOceanSurface() const { return oceanSurface_.get(); }
    Object3d* GetCollisionPlane() const { return plane_.get(); }

private:
    struct BossSceneryCluster {
        float railDistance = 0.0f;
        std::array<std::unique_ptr<Object3d>, 3> objects;
    };

    void ResizePlane(float length);
    void InitializeBossScenery(const StageRail& rail, float bossSpawnDistance);

    std::unique_ptr<OceanSurface> oceanSurface_;
    std::unique_ptr<Object3d> plane_;
    std::vector<BossSceneryCluster> bossScenery_;
    float floorHeight_ = 0.0f;
};
