#pragma once

#include "App/Game/Stage/Rail.h"
#include "App/Game/Stage/RailHeightRange.h"
#include "App/Game/Stage/RailBranchRoute.h"
#include "App/Game/Stage/RuinsBranchRoute.h"

struct StageSettings;

struct StageRailPose {
    Vector3 position{};
    Vector3 forward{};
    Vector3 right{};
    Vector3 up{};
};

// 本線と分岐を管理し、選択中のルート上の位置を返す。
class StageRail {
public:
    void Initialize(const StageSettings& settings);
    void ResetBranches(const RailBranchSettings& lowerSettings, const RuinsBranchSettings& ruinsSettings);
    void UpdateBranches(float previousDistance, float nextDistance,
        const Vector3& playerOffset, bool isSelectionEnabled);
    void UpdateLowerRoute(float previousDistance, float nextDistance, float playerOffsetY, bool isSelectionEnabled);

    Vector3 GetPositionByDistance(float distance) const;
    StageRailPose GetPose(float distance) const;
    RailHeightRange GetHeightRange(float distance, float railHeight) const;
    static void CalculateBasis(const Vector3& forward, Vector3& right, Vector3& up);
    // 現在地点の前後をサンプリングし、選択中のルートの進行方向を求める。
    static constexpr float kDefaultDirectionSampleDistance = 5.0f;
    Vector3 CalculateForward(float distance, const Vector3& railPosition,
        float sampleDistance = kDefaultDirectionSampleDistance) const;
    Vector3 GetMainPositionByDistance(float distance) const { return mainRail_.GetPositionByDistance(distance); }
    float GetTotalLength() const { return mainRail_.GetTotalLength(); }

    bool IsLowerRouteSelected() const { return lowerRoute_.IsLowerRouteSelected(); }
    bool IsLowerRouteActive(float distance) const { return lowerRoute_.IsLowerRouteActive(distance); }
    bool IsLowerRoutePreviewVisible(float distance) const { return lowerRoute_.IsPreviewVisible(distance); }
    float GetLowerRouteHeightOffset(float distance) const { return lowerRoute_.GetOffset(distance).y; }
    bool IsRuinsRouteActive(float distance) const { return ruinsRoute_.IsActive(distance); }
    bool IsRuinsRoutePreviewVisible(float distance) const { return ruinsRoute_.IsPreviewVisible(distance); }

    void DrawMainRailDebug() { mainRail_.DrawDebug(); }
    // ボス戦では本線を延長する。
    Rail& GetMainRail() { return mainRail_; }

private:
    Rail mainRail_;
    RailBranchRoute lowerRoute_;
    RuinsBranchRoute ruinsRoute_;
    RailHeightRangeSettings heightRange_;
    RailHeightRangeSettings lowerHeightRange_;
    std::vector<RailHeightZoneSettings> heightZones_;
    float floorHeight_ = 0.0f;
    float lowerRouteOffsetY_ = 0.0f;
};
