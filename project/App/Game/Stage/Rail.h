#pragma once

#include "Engine/Math/MathStruct.h"
#include <cstdint>
#include <vector>

class Rail {
public:
    // レールのインスタンスを破棄する。
    virtual ~Rail() = default;
    // レールを初期化する。
    void Initialize();
    // レールを更新する。
    void Update();
    // デバッグ表示を描画する。
    void DrawDebug();

    // 地点を追加する。
    void AddPoint(const Vector3& point);
    // ループを設定する。
    void SetLooping(bool looping);
    // 自動延長を開始する。
    void StartAutoExtension(float minimumRemainingDistance);
    // 自動延長を停止する。
    void StopAutoExtension();
    // 自動延長を更新する。
    bool UpdateAutoExtension(float currentDistance);
    // 自動延長が有効かを返す。
    bool IsAutoExtensionActive() const;
    // 進行割合に対応するレール上の位置を補間して返す。
    Vector3 GetPosition(float progress) const;
    // 位置別の距離を返す。
    Vector3 GetPositionByDistance(float distance) const;
    // 合計長さを返す。
    float GetTotalLength() const;
    // 操作の点を返す。
    const std::vector<Vector3>& GetControlPoints() const;

private:
    // 区間を評価する。
    Vector3 EvaluateSegment(uint32_t segmentIndex, float t) const;

    // 4つの制御点を使い、指定した割合の位置をCatmull–Rom補間で求める。
    Vector3 CatmullRom(
        const Vector3& p0,
        const Vector3& p1,
        const Vector3& p2,
        const Vector3& p3,
        float t) const;

    // 区間インデックスを返す。
    void GetSegmentIndices(
        uint32_t segmentIndex,
        uint32_t pointCount,
        uint32_t& p0Index,
        uint32_t& p1Index,
        uint32_t& p2Index,
        uint32_t& p3Index) const;

    // サンプルパラメーターを返す。
    void GetSampleParameter(
        uint32_t sampleIndex,
        uint32_t& segmentIndex,
        float& t) const;

    // 距離テーブルを作り直す。
    void RebuildDistanceTable();

private:
    // Points that define the rail shape.
    // DrawDebug() samples a Catmull-Rom curve from these points.
    std::vector<Vector3> controlPoints_;
    std::vector<float> cumulativeDistances_;
    float totalLength_ = 0.0f;
    float autoExtensionMinimumRemainingDistance_ = 0.0f;
    bool isAutoExtensionActive_ = false;
    bool isLooping_ = false;
};
