#pragma once

#include "Engine/Math/MathStruct.h"
#include <cstddef>
#include <cstdint>
#include <d3d12.h>
#include <memory>
#include <vector>
#include <wrl.h>

class Camera;
class EnemyBullet;
class NormalEnemyBullet;

class EnemyBulletTrailRenderer {
public:
    // 敵弾軌跡レンダラーを初期化する。
    void Initialize();
    // 敵弾軌跡レンダラーを描画する。
    void Draw(const Camera& camera, const std::vector<std::unique_ptr<EnemyBullet>>& bullets);

private:
    struct Vertex {
        Vector3 position;
        float side;
        Vector4 color;
    };

    // 軌跡を追加する。
    void AppendTrail(const EnemyBullet& bullet, const Vector3& cameraPosition, const Vector3& cameraRight);
    void AppendAura(const NormalEnemyBullet& bullet, const Vector3& cameraRight, const Vector3& cameraUp);
    // アップロードバッファーの容量を確保する。
    void ReserveUploadBuffer(size_t requiredBytes);

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> auraPipelineState_;
    D3D12_GPU_DESCRIPTOR_HANDLE noiseHandle_ {};
    Microsoft::WRL::ComPtr<ID3D12Resource> uploadBuffer_;
    std::byte* uploadData_ = nullptr;
    size_t uploadCapacityBytes_ = 0;
    std::vector<Vertex> vertices_;
    std::vector<uint32_t> indices_;
};
