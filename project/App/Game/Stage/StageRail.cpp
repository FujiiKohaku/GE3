#include "App/Game/Stage/StageRail.h"
#include "App/Game/Stage/StageCatalog.h"
#include <algorithm>

// ステージのレールを初期化する。
void StageRail::Initialize(const StageSettings& settings)
{
    heightRange_ = settings.railHeightRange;
    lowerHeightRange_ = settings.railLowerHeightRange;
    heightZones_ = settings.railHeightZones;
    floorHeight_ = settings.floorHeight;
    ResetBranches(settings.railBranch, settings.ruinsBranch);
    mainRail_.Initialize();

    if (!settings.railControlPoints.empty()) {
        for (const Vector3& point : settings.railControlPoints) {
            mainRail_.AddPoint(point);
        }
        return;
    }

    for (float distance = 0.0f; distance < settings.railLength; distance += settings.railPointInterval) {
        mainRail_.AddPoint({ 0.0f, 0.0f, distance });
    }
    if (settings.railLength > 0.0f) {
        mainRail_.AddPoint({ 0.0f, 0.0f, settings.railLength });
    }
}

// 分岐を初期状態に戻す。
void StageRail::ResetBranches(const RailBranchSettings& lowerSettings, const RuinsBranchSettings& ruinsSettings)
{
    lowerRouteOffsetY_ = lowerSettings.offset.y;
    lowerRoute_.Initialize(lowerSettings);
    ruinsRoute_.Initialize(ruinsSettings);
}

// 分岐を更新する。
void StageRail::UpdateBranches(float previousDistance, float nextDistance,
    const Vector3& playerOffset, bool isSelectionEnabled)
{
    UpdateLowerRoute(previousDistance, nextDistance, playerOffset.y, isSelectionEnabled);
    ruinsRoute_.Update(previousDistance, nextDistance, playerOffset.x, isSelectionEnabled);
}

// 下限のルートを更新する。
void StageRail::UpdateLowerRoute(float previousDistance, float nextDistance, float playerOffsetY, bool isSelectionEnabled)
{
    lowerRoute_.Update(previousDistance, nextDistance, playerOffsetY, isSelectionEnabled);
}

// 位置別の距離を返す。
Vector3 StageRail::GetPositionByDistance(float distance) const
{
    const Vector3 positionWithLowerOffset = mainRail_.GetPositionByDistance(distance) + lowerRoute_.GetOffset(distance);
    return ruinsRoute_.GetPosition(distance, positionWithLowerOffset);
}

// 前方を計算する。
Vector3 StageRail::CalculateForward(float distance, const Vector3& railPosition, float sampleDistance) const
{
    float previousDistance = distance - sampleDistance;
    if (previousDistance < 0.0f) {
        previousDistance = 0.0f;
    }

    float nextDistance = distance + sampleDistance;
    const float totalLength = GetTotalLength();
    if (nextDistance > totalLength) {
        nextDistance = totalLength;
    }

    const Vector3 previousPosition = GetPositionByDistance(previousDistance);
    const Vector3 nextPosition = GetPositionByDistance(nextDistance);
    Vector3 forward = Normalize(nextPosition - previousPosition);

    if (IsNearlyZero(forward)) {
        forward = Normalize(nextPosition - railPosition);
    }

    if (IsNearlyZero(forward)) {
        forward = Normalize(railPosition - previousPosition);
    }

    if (IsNearlyZero(forward)) {
        forward = { 0.0f, 0.0f, 1.0f };
    }

    return forward;
}

// 姿勢を返す。
StageRailPose StageRail::GetPose(float distance) const
{
    StageRailPose pose;
    pose.position = GetPositionByDistance(distance);
    pose.forward = CalculateForward(distance, pose.position);
    CalculateBasis(pose.forward, pose.right, pose.up);
    return pose;
}

// 分岐の下降・合流に合わせて、飛行可能な上下限を補間する。
RailHeightRange StageRail::GetHeightRange(float distance, float railHeight) const
{
    const bool isLowerRoute = IsLowerRouteActive(distance);
    const float branchHeightOffset = GetLowerRouteHeightOffset(distance);
    RailHeightRange range = CalculateRailHeightRange(
        heightRange_, lowerHeightRange_, heightZones_,
        isLowerRoute, distance, railHeight, floorHeight_, branchHeightOffset);
    if (isLowerRoute) {
        const RailHeightRange mainRange = CalculateRailHeightRange(
            heightRange_, lowerHeightRange_, heightZones_,
            false, distance, railHeight, floorHeight_, branchHeightOffset);
        const float lowerRouteBlend = std::clamp(branchHeightOffset / lowerRouteOffsetY_, 0.0f, 1.0f);
        range.minimumHeight = mainRange.minimumHeight + (range.minimumHeight - mainRange.minimumHeight) * lowerRouteBlend;
        range.maximumHeight = mainRange.maximumHeight + (range.maximumHeight - mainRange.maximumHeight) * lowerRouteBlend;
    }
    return range;
}

// 進行方向をもとに、レール上の左右・上下を表す直交方向を作る。
void StageRail::CalculateBasis(const Vector3& forward, Vector3& right, Vector3& up)
{
    Vector3 normalizedForward = Normalize(forward);
    if (IsNearlyZero(normalizedForward)) {
        normalizedForward = { 0.0f, 0.0f, 1.0f };
    }

    const Vector3 referenceUp = { 0.0f, 1.0f, 0.0f };
    right = Normalize(Cross(referenceUp, normalizedForward));

    if (IsNearlyZero(right)) {
        const Vector3 referenceForward = { 0.0f, 0.0f, 1.0f };
        right = Normalize(Cross(normalizedForward, referenceForward));
    }

    if (IsNearlyZero(right)) {
        right = { 1.0f, 0.0f, 0.0f };
    }

    up = Normalize(Cross(normalizedForward, right));

    if (IsNearlyZero(up)) {
        up = referenceUp;
    }
}
