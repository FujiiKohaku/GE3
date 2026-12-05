#pragma once

#include <memory>
#include <string_view>

class Camera;
class DxrRenderer;
class Object3d;
class OceanSurface;
class Renderer;
struct StageSettings;

class StageFloor {
public:
    StageFloor();
    ~StageFloor();

    void Initialize(const StageSettings& settings, std::string_view stageId, Camera& camera,
        float railLength, bool isOceanFrustumCullingEnabled, bool isOceanFineWaveLodEnabled);
    void ExtendToRailLength(float railLength, float cameraFarClip);
    void UpdatePlane();
    void DrawOcean(Renderer* renderer);
    void DrawPlane();
    void SubmitRaytracing(DxrRenderer& renderer);

    OceanSurface* GetOceanSurface() const { return oceanSurface_.get(); }
    Object3d* GetCollisionPlane() const { return plane_.get(); }

private:
    void ResizePlane(float length);

    std::unique_ptr<OceanSurface> oceanSurface_;
    std::unique_ptr<Object3d> plane_;
    float floorHeight_ = 0.0f;
};
