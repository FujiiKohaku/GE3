#pragma once

#include "Engine/math/EngineStruct.h"
#include <vector>
#include <memory>

class Object3d;
class Sprite;
class Text;

struct SavePointSettings {
    Vector3 position = {};
    Vector3 scale = { 10.0f, 12.0f, 10.0f };
    float yawRadians = 0.0f;
};

// 通過式チェックポイントの表示と、一度だけの到達演出を管理する。
// 進行状況の永続保存は、このクラスでは行わない。
class SavePoint {
public:
    // セーブ地点のインスタンスを作る。
    SavePoint();
    // セーブ地点のインスタンスを破棄する。
    ~SavePoint();
    // セーブ地点を初期化する。
    void Initialize(const SavePointSettings& settings, const Vector3& playerPosition);
    // セーブ地点を更新する。
    bool Update(const Vector3& playerPosition, float deltaTimeSeconds);
    // シーン内の3D要素を描画する。
    void Draw3D();
    // 到着パネルを描画する。
    void DrawArrivalPanel();
    // TextRenderer::PreDraw後に呼ぶ。
    void Draw2D();
    // 有効化があるかを返す。
    bool HasActivated() const { return hasActivated_; }
    // 通路を通過したかを返す。
    static bool IsPassageCrossed(const SavePointSettings& settings,
        const Vector3& previousPosition, const Vector3& currentPosition);

private:
    SavePointSettings settings_;
    Vector3 previousPlayerPosition_ = {};
    std::unique_ptr<Object3d> body_;
    std::unique_ptr<Object3d> glow_;
    std::unique_ptr<Object3d> boundary_;
    std::unique_ptr<Text> arrivalText_;
    std::vector<std::unique_ptr<Sprite>> arrivalPanel_;
    float animationTimeSeconds_ = 0.0f;
    float arrivalRemainingSeconds_ = 0.0f;
    bool hasActivated_ = false;
};
