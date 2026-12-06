#include "App/Game/Stage/StageFloor.h"
#include "App/Game/Stage/StageCatalog.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/OceanSurface.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Renderer/Renderer.h"
#include <algorithm>
#include <numbers>

namespace {
constexpr float kOceanWidth = 1000.0f;
constexpr float kOceanForwardMargin = 1000.0f;
constexpr float kOpenOceanRadiusMultiplier = 2.0f;
constexpr float kOpenOceanWidthPadding = 2000.0f;
constexpr float kOpenOceanWaveAmplitude = 0.65f;
constexpr float kPlaneWidth = 1000.0f;
constexpr float kPlaneRoughness = 0.90f;
constexpr float kPlaneSpecularStrength = 0.10f;
constexpr float kIceRoughness = 0.18f;
constexpr float kIceSpecularStrength = 0.65f;
constexpr Vector4 kIceColor = { 0.54f, 0.73f, 0.86f, 1.0f };
}

StageFloor::StageFloor() = default;
StageFloor::~StageFloor() = default;

void StageFloor::Initialize(const StageSettings& settings, std::string_view stageId, Camera& camera,
    float railLength, bool isOceanFrustumCullingEnabled, bool isOceanFineWaveLodEnabled)
{
    oceanSurface_.reset();
    plane_.reset();
    floorHeight_ = settings.floorHeight;
    if (!settings.floorEnabled) {
        return;
    }

    if (stageId == "stage01" || settings.allRangeMode) {
        oceanSurface_ = std::make_unique<OceanSurface>();
        float width = kOceanWidth;
        // 描画距離より先まで海を用意し、レール終端を見せない。
        float length = (std::max)(settings.railLength, railLength) + camera.GetFarClip() + kOceanForwardMargin;
        if (settings.allRangeMode) {
            width = settings.flightAreaRadius * kOpenOceanRadiusMultiplier + kOpenOceanWidthPadding;
            length = width;
        }
        oceanSurface_->Initialize(&camera, width, length, floorHeight_);
        oceanSurface_->SetFrustumCullingEnabled(stageId == "stage01" && isOceanFrustumCullingEnabled);
        oceanSurface_->SetFineWaveLodEnabled(stageId == "stage01" && isOceanFineWaveLodEnabled);
        if (settings.allRangeMode) {
            oceanSurface_->SetStartZ(-length * 0.5f);
            oceanSurface_->SetWaveAmplitude(kOpenOceanWaveAmplitude);
        }
        return;
    }

    Model* model = ModelManager::GetInstance()->CreatePlane(settings.floorTexture, 100.0f, 360.0f);
    plane_ = std::make_unique<Object3d>();
    plane_->Initialize(Object3dManager::GetInstance());
    plane_->SetModel(model);
    plane_->SetSurfaceProperties(kPlaneRoughness, 0.0f, kPlaneSpecularStrength);
    plane_->SetRotate({ std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f });
    ResizePlane(settings.railLength);
    if (settings.shadows.enabled) {
        plane_->SetMaterial("resources/Shaders/Object3D/ShadowStandard");
        plane_->SetReceiveShadow(true);
    }
    if (stageId == "stage03") {
        plane_->SetColor(kIceColor);
        plane_->SetShadingMode(MaterialShadingMode::Ice);
        plane_->SetMaterial("resources/Shaders/Object3D/StageIceFloor");
        plane_->SetSurfaceProperties(kIceRoughness, 0.0f, kIceSpecularStrength);
        plane_->SetShininess(0.0f);
        plane_->SetEnableEnvironmentMap(false);
        plane_->SetEnvironmentMapStrength(0.0f);
        plane_->SetReceiveShadow(true);
    }
}

void StageFloor::ExtendToRailLength(float railLength, float cameraFarClip)
{
    if (oceanSurface_) {
        oceanSurface_->SetLength(railLength + cameraFarClip + kOceanForwardMargin - oceanSurface_->GetStartZ());
    }
    if (plane_) {
        ResizePlane(railLength);
    }
}

void StageFloor::ResizePlane(float length)
{
    plane_->SetTranslate({ 0.0f, floorHeight_, length * 0.5f });
    plane_->SetScale({ kPlaneWidth, length, 1.0f });
}

void StageFloor::UpdatePlane()
{
    if (plane_) {
        plane_->Update();
    }
}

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

void StageFloor::DrawPlane()
{
    if (plane_) {
        plane_->Draw();
    }
}

void StageFloor::SubmitRaytracing(DxrRenderer& renderer)
{
    if (plane_) {
        plane_->SubmitRaytracing(renderer);
    }
}
