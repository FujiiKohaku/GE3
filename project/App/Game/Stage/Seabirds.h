#pragma once

#include "Engine/3D/Object3d.h"
#include <memory>
#include <vector>

class Seabirds {
public:
    // Seabirdsを初期化する。
    void Initialize();
    // 動きを更新する。
    void UpdateMotion(const Vector3& railPosition, const Vector3& forward,
        const Vector3& railRight, float seaHeight, float deltaTimeSeconds);
    // モデルを更新する。
    void UpdateModels();
    // Seabirdsを描画する。
    void Draw() const;
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer) const;

private:
    std::vector<std::unique_ptr<Object3d>> birds_;
    float elapsedSeconds_ = 0.0f;
};
