#include "PlayerBulletMesh.h"

#include "Engine/Math/MatrixMath.h"
#include "Engine/Math/Object3DStruct.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
constexpr uint32_t kTrianglesPerLeaf = 8;

// 軸を範囲内に切り詰める。
bool ClipAxis(float origin, float movement, float minimum, float maximum, float& entryTime, float& exitTime)
{
    if (movement == 0.0f) { return origin >= minimum && origin <= maximum; }
    float firstTime = (minimum - origin) / movement;
    float secondTime = (maximum - origin) / movement;
    if (firstTime > secondTime) { std::swap(firstTime, secondTime); }
    entryTime = (std::max)(entryTime, firstTime);
    exitTime = (std::min)(exitTime, secondTime);
    return entryTime <= exitTime;
}

// 接触を記録する。
void RecordContact(SweepHit& nearest, float time, const Vector3& position, const Vector3& normal)
{
    if (time < 0.0f || time > nearest.time || (nearest.isHit && time == nearest.time)) { return; }
    nearest.isHit = true;
    nearest.time = time;
    nearest.position = position;
    nearest.normal = normal;
}

// 面の移動経路に沿って当たり判定を行う。
void SweepFace(const Sphere& sphere, const Vector3& movement, const std::array<Vector3, 3>& points, SweepHit& nearest)
{
    const Vector3 windingNormal = Cross(points[1] - points[0], points[2] - points[0]);
    Vector3 normal = NormalizeSafe(windingNormal);
    float distance = Dot(sphere.center - points[0], normal);
    if (distance < 0.0f) {
        distance = -distance;
        normal = normal * -1.0f;
    }
    float time = 0.0f;
    if (distance > sphere.radius) {
        const float speedTowardFace = -Dot(movement, normal);
        if (speedTowardFace <= 0.0f) { return; }
        time = (distance - sphere.radius) / speedTowardFace;
        if (time > nearest.time) { return; }
        distance = sphere.radius;
    }

    const Vector3 position = sphere.center + movement * time - normal * distance;
    // 判定の表裏を切り替えても、三角形の頂点順は変わらない。
    for (size_t index = 0; index < points.size(); ++index) {
        const Vector3& start = points[index];
        const Vector3& end = points[(index + 1) % points.size()];
        if (Dot(Cross(end - start, position - start), windingNormal) < 0.0f) { return; }
    }
    RecordContact(nearest, time, position, normal);
}

// 端の移動経路に沿って当たり判定を行う。
void SweepEdge(const Sphere& sphere, const Vector3& movement, const Vector3& start, const Vector3& end, SweepHit& nearest)
{
    const Vector3 edge = end - start;
    const float inverseLengthSquared = 1.0f / Dot(edge, edge);
    const Vector3 offset = sphere.center - start;
    const float startAlongEdge = Dot(offset, edge) * inverseLengthSquared;
    const float movementAlongEdge = Dot(movement, edge) * inverseLengthSquared;
    const Sphere perpendicularSphere { offset - edge * startAlongEdge, sphere.radius };
    const Vector3 perpendicularMovement = movement - edge * movementAlongEdge;
    const SweepHit hit = CollisionManager::SweepSphere(perpendicularSphere, perpendicularMovement, Sphere {});
    if (!hit.isHit || hit.time > nearest.time) { return; }

    const float alongEdge = startAlongEdge + movementAlongEdge * hit.time;
    if (alongEdge < 0.0f || alongEdge > 1.0f) { return; }
    RecordContact(nearest, hit.time, start + edge * alongEdge, hit.normal);
}

// 三角形の移動経路に沿って当たり判定を行う。
void SweepTriangle(const Sphere& sphere, const Vector3& movement, const std::array<Vector3, 3>& points, SweepHit& nearest)
{
    SweepFace(sphere, movement, points, nearest);
    for (size_t index = 0; index < points.size(); ++index) {
        if (nearest.isHit && nearest.time == 0.0f) { return; }
        SweepEdge(sphere, movement, points[index], points[(index + 1) % points.size()], nearest);
        const SweepHit hit = CollisionManager::SweepSphere(sphere, movement, Sphere { points[index], 0.0f });
        if (hit.isHit) { RecordContact(nearest, hit.time, points[index], hit.normal); }
    }
}
}

// 自機弾メッシュのインスタンスを作る。
PlayerBulletMesh::PlayerBulletMesh(const ModelData& model, const Matrix4x4& world)
{
    size_t triangleCount = 0;
    for (const MeshPrimitive& primitive : model.primitives) {
        if (primitive.mode != PrimitiveMode::Triangles) { continue; }
        size_t cornerCount = primitive.indices.size();
        if (primitive.indices.empty()) { cornerCount = primitive.vertices.size(); }
        triangleCount += cornerCount / 3;
    }
    triangles_.reserve(triangleCount);
    for (const MeshPrimitive& primitive : model.primitives) {
        if (primitive.mode != PrimitiveMode::Triangles) { continue; }
        const bool isIndexed = !primitive.indices.empty();
        size_t cornerCount = primitive.vertices.size();
        if (isIndexed) { cornerCount = primitive.indices.size(); }
        for (size_t cornerIndex = 0; cornerIndex + 2 < cornerCount; cornerIndex += 3) {
            Triangle triangle {};
            for (size_t index = 0; index < triangle.points.size(); ++index) {
                size_t vertexIndex = cornerIndex + index;
                if (isIndexed) { vertexIndex = primitive.indices[vertexIndex]; }
                const Vector4& position = primitive.vertices[vertexIndex].position;
                triangle.points[index] = MatrixMath::Transform(Vector3 { position.x, position.y, position.z }, world);
            }
            if (IsNearlyZero(Cross(triangle.points[1] - triangle.points[0], triangle.points[2] - triangle.points[0]))) {
                continue;
            }
            const Vector3& first = triangle.points[0];
            const Vector3& second = triangle.points[1];
            const Vector3& third = triangle.points[2];
            triangle.bounds = {
                { (std::min)({ first.x, second.x, third.x }), (std::min)({ first.y, second.y, third.y }),
                    (std::min)({ first.z, second.z, third.z }) },
                { (std::max)({ first.x, second.x, third.x }), (std::max)({ first.y, second.y, third.y }),
                    (std::max)({ first.z, second.z, third.z }) }
            };
            const Vector3 center = (triangle.points[0] + triangle.points[1] + triangle.points[2]) * (1.0f / 3.0f);
            triangle.center = { center.x, center.y, center.z };
            triangles_.push_back(triangle);
        }
    }
    if (!triangles_.empty()) { BuildNode(0, static_cast<uint32_t>(triangles_.size())); }
}

// ノードを組み立てる。
void PlayerBulletMesh::BuildNode(uint32_t first, uint32_t count)
{
    const float limit = (std::numeric_limits<float>::max)();
    Bounds bounds { { limit, limit, limit }, { -limit, -limit, -limit } };
    const uint32_t end = first + count;
    for (uint32_t index = first; index < end; ++index) {
        const Bounds& triangleBounds = triangles_[index].bounds;
        bounds.minimum.x = (std::min)(bounds.minimum.x, triangleBounds.minimum.x);
        bounds.minimum.y = (std::min)(bounds.minimum.y, triangleBounds.minimum.y);
        bounds.minimum.z = (std::min)(bounds.minimum.z, triangleBounds.minimum.z);
        bounds.maximum.x = (std::max)(bounds.maximum.x, triangleBounds.maximum.x);
        bounds.maximum.y = (std::max)(bounds.maximum.y, triangleBounds.maximum.y);
        bounds.maximum.z = (std::max)(bounds.maximum.z, triangleBounds.maximum.z);
    }
    const size_t nodeIndex = nodes_.size();
    nodes_.push_back({ bounds, first, count, 0 });
    if (count <= kTrianglesPerLeaf) { return; }

    const Vector3 size = bounds.maximum - bounds.minimum;
    auto compare = &IsBefore<0>;
    if (size.y > size.x && size.y >= size.z) { compare = &IsBefore<1>; }
    if (size.z > size.x && size.z > size.y) { compare = &IsBefore<2>; }
    const uint32_t leftCount = count / 2;
    std::nth_element(triangles_.begin() + first, triangles_.begin() + first + leftCount, triangles_.begin() + end, compare);

    // 深さ優先で格納し、左の子は常に親の次に置く。
    BuildNode(first, leftCount);
    nodes_[nodeIndex].rightChild = static_cast<uint32_t>(nodes_.size());
    BuildNode(first + leftCount, count - leftCount);
}

// 自機弾メッシュの移動経路に沿って当たり判定を行う。
SweepHit PlayerBulletMesh::Sweep(const Sphere& sphere, const Vector3& movement, float maximumTime) const
{
    SweepHit nearest {};
    nearest.time = maximumTime;
    if (!nodes_.empty()) {
        SweepNode(0, Sphere { sphere.center, std::abs(sphere.radius) }, movement, nearest);
    }
    return nearest;
}

// スイープと重なるかを返す。
bool PlayerBulletMesh::OverlapsSweep(const Bounds& bounds, const Sphere& sphere, const Vector3& movement, float maximumTime)
{
    const float radius = sphere.radius;
    float entryTime = 0.0f;
    float exitTime = maximumTime;
    return ClipAxis(sphere.center.z, movement.z, bounds.minimum.z - radius, bounds.maximum.z + radius, entryTime, exitTime) &&
        ClipAxis(sphere.center.x, movement.x, bounds.minimum.x - radius, bounds.maximum.x + radius, entryTime, exitTime) &&
        ClipAxis(sphere.center.y, movement.y, bounds.minimum.y - radius, bounds.maximum.y + radius, entryTime, exitTime);
}

// ノードの移動経路に沿って当たり判定を行う。
void PlayerBulletMesh::SweepNode(uint32_t nodeIndex, const Sphere& sphere, const Vector3& movement, SweepHit& nearest) const
{
    const Node& node = nodes_[nodeIndex];
    if (!OverlapsSweep(node.bounds, sphere, movement, nearest.time)) { return; }

    if (node.rightChild != 0) {
        SweepNode(nodeIndex + 1, sphere, movement, nearest);
        if (!nearest.isHit || nearest.time > 0.0f) { SweepNode(node.rightChild, sphere, movement, nearest); }
        return;
    }

    const uint32_t end = node.first + node.count;
    for (uint32_t index = node.first; index < end; ++index) {
        const Triangle& triangle = triangles_[index];
        if (!OverlapsSweep(triangle.bounds, sphere, movement, nearest.time)) { continue; }
        SweepTriangle(sphere, movement, triangle.points, nearest);
        if (nearest.isHit && nearest.time == 0.0f) { break; }
    }
}
