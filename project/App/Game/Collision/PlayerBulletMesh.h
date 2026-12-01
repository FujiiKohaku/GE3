#pragma once

#include "Engine/CollisionManager/CollisionManager.h"

#include <array>
#include <cstddef>
#include <vector>

struct ModelData;

// 静的なステージモデルの表面とプレイヤー弾だけを判定する。
class PlayerBulletMesh {
public:
    PlayerBulletMesh(const ModelData& model, const Matrix4x4& world);

    SweepHit Sweep(const Sphere& sphere, const Vector3& movement, float maximumTime) const;

private:
    struct Bounds {
        Vector3 minimum;
        Vector3 maximum;
    };

    struct Triangle {
        std::array<Vector3, 3> points;
        Bounds bounds;
        std::array<float, 3> center;
    };

    struct Node {
        Bounds bounds;
        uint32_t first;
        uint32_t count;
        uint32_t rightChild;
    };

    template<std::size_t Axis>
    static bool IsBefore(const Triangle& first, const Triangle& second)
    {
        return first.center[Axis] < second.center[Axis];
    }

    void BuildNode(uint32_t first, uint32_t count);
    static bool OverlapsSweep(const Bounds& bounds, const Sphere& sphere, const Vector3& movement, float maximumTime);
    void SweepNode(uint32_t nodeIndex, const Sphere& sphere, const Vector3& movement, SweepHit& nearest) const;

    std::vector<Triangle> triangles_;
    std::vector<Node> nodes_;
};
