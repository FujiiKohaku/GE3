#pragma once

#include "Engine/math/object3Dstruct.h"
#include "App/Game/Gimmick/ElectricGateCycleSettings.h"
#include <array>
#include <memory>

class Model;
class Object3d;

// 周期的に上下2段の放電を切り替えるゲート。
class ElectricGate {
public:
    // 電撃ゲートのインスタンスを作る。
    ElectricGate();
    // 電撃ゲートのインスタンスを破棄する。
    ~ElectricGate();
    // 電撃ゲートを初期化する。
    void Initialize(const Vector3& position, float yawRadians, float scale,
        const ElectricGateCycleSettings& cycleSettings = {});
    // 電撃ゲートを更新する。
    void Update(const Vector3& playerPosition, float deltaTimeSeconds);
    // 電撃ゲートを描画する。
    void Draw();
    // 電撃ゲートが放電中かを返す。
    bool IsDischarging() const { return cycle_.GetState() == ElectricGateState::On; }
    static constexpr int kContactDamage = 1;
    // 当たり判定を確認する。
    bool CheckCollision(const Vector3& previousPlayerPosition, const Vector3& playerPosition,
        float playerRadius = 1.0f) const;
    // 放電当たり判定を確認する。
    static bool CheckDischargeCollision(const Vector3& gatePosition, float yawRadians, float scale,
        const Vector3& previousPlayerPosition, const Vector3& playerPosition, float playerRadius,
        const ElectricGateCycle* cycle = nullptr);

private:
    // GPU描画中のフレームとCPU書き込みが競合しないようにするリングバッファ数。
    static constexpr size_t kDischargeBufferCount = 3;

    // 放電モデルを解放する。
    void ReleaseDischargeModel();
    // 放電を更新する。
    void UpdateDischarge();
    // エミッターの色を更新する。
    void UpdateEmitterColor();
    // 区間を書き込む。
    void WriteSegment(VertexData* targetVertices, const Vector3& start, const Vector3& end, float width, size_t segmentIndex);
    Vector3 position_ = {};
    float yawRadians_ = 0.0f;
    float scale_ = 1.0f;
    float elapsedSeconds_ = 0.0f;
    bool isVisible_ = false;
    ElectricGateCycle cycle_;
    std::array<Model*, kDischargeBufferCount> dischargeModels_ {};
    std::array<VertexData*, kDischargeBufferCount> dischargeVertices_ {};
    size_t dischargeBufferIndex_ = 0;
    std::unique_ptr<Object3d> body_;
    std::unique_ptr<Object3d> emitters_;
    std::unique_ptr<Object3d> discharge_;
};
