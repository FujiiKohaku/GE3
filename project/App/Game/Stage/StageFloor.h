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
    // ステージの床のインスタンスを作る。
    StageFloor();
    // ステージの床のインスタンスを破棄する。
    ~StageFloor();

    // ステージの床を初期化する。
    void Initialize(const StageSettings& settings, std::string_view stageId, Camera& camera,
        const StageRail& rail, bool isOceanFrustumCullingEnabled, bool isOceanFineWaveLodEnabled);
    // へのレールの長さを延長する。
    void ExtendToRailLength(float railLength, float cameraFarClip);
    // 平面を更新する。
    void UpdatePlane();
    // 海を描画する。
    void DrawOcean(Renderer* renderer);
    // 平面を描画する。
    void DrawPlane();
    // ボス背景を描画する。
    void DrawBossScenery(const Camera& camera, float railDistance);
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer);

    // 海水面を返す。
    OceanSurface* GetOceanSurface() const { return oceanSurface_.get(); }
    // 当たり判定平面を返す。
    Object3d* GetCollisionPlane() const { return plane_.get(); }

private:
    struct BossSceneryCluster {
        float railDistance = 0.0f;
        std::array<std::unique_ptr<Object3d>, 3> objects;
    };

    // 平面のサイズを変更する。
    void ResizePlane(float length);
    // ボス背景を初期化する。
    void InitializeBossScenery(const StageRail& rail, float bossSpawnDistance);

    std::unique_ptr<OceanSurface> oceanSurface_;
    std::unique_ptr<Object3d> plane_;
    std::vector<BossSceneryCluster> bossScenery_;
    float floorHeight_ = 0.0f;
};
