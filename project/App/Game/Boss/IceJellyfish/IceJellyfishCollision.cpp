#include "IceJellyfish.h"
#include "App/Game/Config/BossConfigLoader.h"
#include <algorithm>
#include <limits>
#include <cmath>
#include <numbers>

namespace {
// Deformation.hlsliのDeformBellと同じ位置変形。法線の処理は判定では不要。
Vector3 DeformBellPosition(Vector3 position, const Vector4& animation)
{
    const auto& col = BossConfigLoader::Get().iceJellyfish.collision;
    const float rimWeight = std::clamp((position.x * position.x + position.z * position.z) / (col.bellRadius * col.bellRadius), 0.0f, 1.0f);
    const float phase = animation.x * col.bellAnimationFrequency + animation.z;
    const float wave = std::sin(phase + position.x * col.primaryWaveXFrequency + position.z * col.primaryWaveZFrequency) * col.primaryWaveWeight +
        std::sin(phase - col.secondaryWavePhaseOffset - position.x * col.secondaryWaveXFrequency + position.z * col.secondaryWaveZFrequency) * col.secondaryWaveWeight;
    const float radialScale = 1.0f + animation.y * col.radialPulseAmplitudeScale * std::sin(animation.x * col.bellAnimationFrequency);
    position.y += animation.y * rimWeight * wave;
    position.x *= radialScale;
    position.z *= radialScale;
    return position;
}

// 曲面を薄いOBBで近似する。角・辺・中心の27点を変形し、直交軸へ収める。
OBB MakeDeformedBellBox(const Matrix4x4& local, const Vector3& size,
    const Matrix4x4& world, const Vector4& animation)
{
    const auto transformPoint = [&](const Vector3& point) {
        return MatrixMath::Transform(DeformBellPosition(MatrixMath::Transform(point, local), animation), world);
    };
    const Vector3 center = transformPoint({});
    const Vector3 axisX = NormalizeSafe(transformPoint({ 0.5f, 0.0f, 0.0f }) - transformPoint({ -0.5f, 0.0f, 0.0f }));
    const Vector3 yDirection = transformPoint({ 0.0f, 0.5f, 0.0f }) - transformPoint({ 0.0f, -0.5f, 0.0f });
    const Vector3 axisY = NormalizeSafe(yDirection - axisX * Dot(axisX, yDirection));
    const Vector3 axisZ = NormalizeSafe(Cross(axisX, axisY));
    Vector3 minimum { (std::numeric_limits<float>::max)(), (std::numeric_limits<float>::max)(), (std::numeric_limits<float>::max)() };
    Vector3 maximum = minimum * -1.0f;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            for (int z = -1; z <= 1; ++z) {
                const Vector3 offset = transformPoint({ size.x * x * 0.5f, size.y * y * 0.5f, size.z * z * 0.5f }) - center;
                const Vector3 projected { Dot(offset, axisX), Dot(offset, axisY), Dot(offset, axisZ) };
                minimum = { (std::min)(minimum.x, projected.x), (std::min)(minimum.y, projected.y), (std::min)(minimum.z, projected.z) };
                maximum = { (std::max)(maximum.x, projected.x), (std::max)(maximum.y, projected.y), (std::max)(maximum.z, projected.z) };
            }
        }
    }
    const Vector3 midpoint = (minimum + maximum) * 0.5f;
    OBB box {};
    box.center = center + axisX * midpoint.x + axisY * midpoint.y + axisZ * midpoint.z;
    box.size = maximum - minimum;
    box.orientation[0] = axisX;
    box.orientation[1] = axisY;
    box.orientation[2] = axisZ;
    return box;
}
}

// 当たり判定箱を生成する。
OBB IceJellyfish::MakeCollisionBox(const Matrix4x4& world, const Vector3& center, const Vector3& size)
{
    OBB box {};
    box.center = MatrixMath::Transform(center, world);
    const Vector3 x = { world.m[0][0], world.m[0][1], world.m[0][2] };
    const Vector3 y = { world.m[1][0], world.m[1][1], world.m[1][2] };
    const Vector3 z = { world.m[2][0], world.m[2][1], world.m[2][2] };
    box.size = { size.x * Vector3Length(x), size.y * Vector3Length(y), size.z * Vector3Length(z) };
    box.orientation[0] = NormalizeSafe(x);
    box.orientation[1] = NormalizeSafe(y);
    box.orientation[2] = NormalizeSafe(z);
    return box;
}

// 傘衝突形状を組み立てる。
void IceJellyfish::BuildBellColliders(const Matrix4x4& bellWorld, float pulse, std::vector<OBB>& boxes, const Vector4& animation)
{
    // Follow the dome's surface with thin panels, never a solid bounding box.
    const auto& col = BossConfigLoader::Get().iceJellyfish.collision;
    const auto& radii = col.domeRadii;
    const auto& heights = col.domeHeights;
    const int slices = col.domeSlices;
    const int rimToothCount = col.rimToothCount;
    const float radialScale = 1.0f + pulse * col.legacyPulseRadialScale;
    const float heightScale = 1.0f - pulse * col.legacyPulseHeightScale;
    const float halfAngle = std::numbers::pi_v<float> / static_cast<float>(slices);
    boxes.clear();
    boxes.reserve((radii.size() - 1) * static_cast<size_t>(slices) + static_cast<size_t>(rimToothCount));
    for (size_t ring = 0; ring + 1 < radii.size(); ++ring) {
        const float innerRadius = radii[ring] * radialScale;
        const float outerRadius = radii[ring + 1] * radialScale;
        const float upper = heights[ring] * heightScale;
        const float lower = heights[ring + 1] * heightScale;
        const float dr = outerRadius - innerRadius;
        const float dy = lower - upper;
        const float length = std::sqrt(dr * dr + dy * dy);
        for (int slice = 0; slice < slices; ++slice) {
            const float angle = 2.0f * halfAngle * static_cast<float>(slice);
            const float c = std::cos(angle);
            const float s = std::sin(angle);
            const Vector3 tangent = { -s, 0.0f, c };
            const Vector3 meridian = { c * dr / length, dy / length, s * dr / length };
            const Vector3 normal = Cross(tangent, meridian);
            const Vector3 center = {
                c * (innerRadius + outerRadius) * 0.5f,
                (upper + lower) * 0.5f - col.bellSurfaceHeightOffset * heightScale,
                s * (innerRadius + outerRadius) * 0.5f
            };
            Matrix4x4 local = MatrixMath::MakeIdentity4x4();
            local.m[0][0] = tangent.x;
            local.m[0][1] = tangent.y;
            local.m[0][2] = tangent.z;
            local.m[1][0] = meridian.x;
            local.m[1][1] = meridian.y;
            local.m[1][2] = meridian.z;
            local.m[2][0] = normal.x;
            local.m[2][1] = normal.y;
            local.m[2][2] = normal.z;
            local.m[3][0] = center.x;
            local.m[3][1] = center.y;
            local.m[3][2] = center.z;
            boxes.push_back(MakeDeformedBellBox(local,
                { 2.0f * outerRadius * std::tan(halfAngle) + col.panelWidthPadding, length + col.panelLengthPadding, col.panelThickness }, bellWorld, animation));
        }
    }
    for (int tooth = 0; tooth < rimToothCount; ++tooth) {
        const float angle = 2.0f * std::numbers::pi_v<float> * static_cast<float>(tooth) / static_cast<float>(rimToothCount);
        const Matrix4x4 local = MatrixMath::MakeAffineMatrix(
            { 1.0f, 1.0f, 1.0f }, Vector3 { 0.0f, -angle, 0.0f },
            { std::cos(angle) * col.rimToothRadius * radialScale, col.rimToothHeight * heightScale,
              std::sin(angle) * col.rimToothRadius * radialScale });
        boxes.push_back(MakeDeformedBellBox(local,
            { col.rimToothSize.x * radialScale, col.rimToothSize.y * heightScale, col.rimToothSize.z * radialScale }, bellWorld, animation));
    }
}
