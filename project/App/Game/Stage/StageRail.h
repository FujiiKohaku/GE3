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
    // ステージのレールを初期化する。
    void Initialize(const StageSettings& settings);
    // 分岐を初期状態に戻す。
    void ResetBranches(const RailBranchSettings& lowerSettings, const RuinsBranchSettings& ruinsSettings);
    // 分岐を更新する。
    void UpdateBranches(float previousDistance, float nextDistance,
        const Vector3& playerOffset, bool isSelectionEnabled);
    // 下限のルートを更新する。
    void UpdateLowerRoute(float previousDistance, float nextDistance, float playerOffsetY, bool isSelectionEnabled);

    // 位置別の距離を返す。
    Vector3 GetPositionByDistance(float distance) const;
    // 姿勢を返す。
    StageRailPose GetPose(float distance) const;
    // 分岐の下降・合流に合わせて、飛行可能な上下限を補間する。
    RailHeightRange GetHeightRange(float distance, float railHeight) const;
    // 進行方向をもとに、レール上の左右・上下を表す直交方向を作る。
    static void CalculateBasis(const Vector3& forward, Vector3& right, Vector3& up);
    // 現在地点の前後をサンプリングし、選択中のルートの進行方向を求める。
    static constexpr float kDefaultDirectionSampleDistance = 5.0f;
    // 前方を計算する。
    Vector3 CalculateForward(float distance, const Vector3& railPosition,
        float sampleDistance = kDefaultDirectionSampleDistance) const;
    // メインの位置別の距離を返す。
    Vector3 GetMainPositionByDistance(float distance) const { return mainRail_.GetPositionByDistance(distance); }
    // 合計長さを返す。
    float GetTotalLength() const { return mainRail_.GetTotalLength(); }

    // 下限のルート選択中の状態かを返す。
    bool IsLowerRouteSelected() const { return lowerRoute_.IsLowerRouteSelected(); }
    // 下限のルートが有効かを返す。
    bool IsLowerRouteActive(float distance) const { return lowerRoute_.IsLowerRouteActive(distance); }
    // 下限のルートプレビューが表示されているかを返す。
    bool IsLowerRoutePreviewVisible(float distance) const { return lowerRoute_.IsPreviewVisible(distance); }
    // 下限のルートの高さのオフセットを返す。
    float GetLowerRouteHeightOffset(float distance) const { return lowerRoute_.GetOffset(distance).y; }
    // 遺跡のルートが有効かを返す。
    bool IsRuinsRouteActive(float distance) const { return ruinsRoute_.IsActive(distance); }
    // 遺跡のルートプレビューが表示されているかを返す。
    bool IsRuinsRoutePreviewVisible(float distance) const { return ruinsRoute_.IsPreviewVisible(distance); }

    // メインレールデバッグを描画する。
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
