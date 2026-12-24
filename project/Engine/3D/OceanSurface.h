#pragma once

#include "Engine/Math/MathStruct.h"
#include <cstdint>
#include <array>
#include <d3d12.h>
#include <wrl.h>

class Camera;
class DirectXCommon;
class EffectLightPool;

class OceanSurface {
public:
    enum class WakeType { Directional, Radial };
    enum class WakeSource { Player, Boss };
    static constexpr float kMaxWakeLifeSeconds = 2.5f;
    void Initialize(Camera* camera, float width, float length, float height);
    void Update(float deltaTime);
    void SetCloudShadow(float strength, float scale, float softness, const Vector2& direction, float speedPerSecond);
    void Draw();
    void SetEffectLights(const EffectLightPool& pool);
    float GetHeightAt(float worldX, float worldZ) const;
    float GetNaturalHeightAt(float worldX, float worldZ) const;
    bool Contains(float worldX, float worldZ) const;
    bool AddWake(const Vector3& position, const Vector3& direction, float strength, float scale,
        WakeType wakeType, WakeSource wakeSource, float ageSeconds = 0.0f);
    void UpdatePlayerWake(const Vector3& position, const Vector3& flightForward,
        bool isPlayerAlive, float deltaTimeSeconds);
    void ResetPlayerWake();

    static float FollowWakeValue(float current, float target, float deltaTimeSeconds);
    static Vector3 FollowWakeDirection(const Vector3& current, const Vector3& velocity, float deltaTimeSeconds);
    static bool ShouldEmitSphereImpact(bool& isArmed, float previousOffset, float currentOffset, float radius);
    static float FindSphereContactFraction(float previousOffset, float currentOffset, float radius);
    static Vector3 CalculateWakeSourcePosition(const Vector3& position, const Vector3& forward, float speed);
    static float CalculateWakeStrength(float clearance, float speed);


    void SetWaveAmplitude(float amplitude) { waveAmplitude_ = amplitude; }
    void SetWaveFrequency(float frequency) { waveFrequency_ = frequency; }
    void SetFrustumCullingEnabled(bool isEnabled) { isFrustumCullingEnabled_ = isEnabled; }
    void SetFineWaveLodEnabled(bool isEnabled) { isFineWaveLodEnabled_ = isEnabled; }
    uint32_t GetSubmittedTriangleCount() const { return submittedTriangleCount_; }
    uint32_t GetDrawCallCount() const { return drawCallCount_; }
    void SetLength(float length) { length_ = length; }
    void SetStartZ(float startZ) { startZ_ = startZ; }
    float GetStartZ() const { return startZ_; }
    void SetColors(const Vector4& deepColor, const Vector4& crestColor)
    {
        deepColor_ = deepColor;
        crestColor_ = crestColor;
    }

private:
    struct Vertex {
        Vector4 position;
    };

    static constexpr uint32_t kMaxWakePoints = 48;
    static constexpr uint32_t kMeshColumns = 128;
    static constexpr uint32_t kMeshRows = 512;
    static constexpr uint32_t kTileCells = 16;
    static constexpr uint32_t kTileColumns = kMeshColumns / kTileCells;
    static constexpr uint32_t kTileRows = kMeshRows / kTileCells;
    static constexpr uint32_t kIndicesPerTile = kTileCells * kTileCells * 6;
    struct WakePoint { Vector4 positionTimeStrength; Vector4 directionSize; };
    struct OceanLight {
        Vector4 positionRadius;
        Vector4 radianceDecay;
    };
    struct OceanConstants {
        Matrix4x4 viewProjection;
        Matrix4x4 world;
        Vector4 cameraPositionAndTime;
        Vector4 waveParameters;
        Vector4 deepColor;
        Vector4 crestColor;
        Vector4 wakeMeta;
        Vector4 sunDirectionAndIntensity;
        Vector4 sunColor;
        std::array<WakePoint, kMaxWakePoints> wakes;
        Vector4 waveView;
        Vector4 cloudShadow;
        Vector4 cloudOffset;
        std::array<OceanLight, 8> effectLights;
    };

    static Vector3 HorizontalDirection(const Vector3& direction);
    float EmitPlayerWake(const Vector3& position, const Vector3& forward, float speed,
        bool isBoosting, float deltaTimeSeconds);
    void EndWakeEmission();

    void CreateMesh();
    void DrawVisibleTiles(ID3D12GraphicsCommandList* commandList);
    void DrawIndexRange(ID3D12GraphicsCommandList* commandList, uint32_t firstIndex, uint32_t indexCount);
    void CreateRootSignature();
    void CreatePipelineState();

    DirectXCommon* dxCommon_ = nullptr;
    Vector2 cloudVelocity_ {};
    Vector2 cloudOffset_ {};
    Camera* camera_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> constantResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ {};
    D3D12_INDEX_BUFFER_VIEW indexBufferView_ {};
    OceanConstants* constants_ = nullptr;
    uint32_t indexCount_ = 0;
    uint32_t submittedTriangleCount_ = 0;
    uint32_t drawCallCount_ = 0;
    bool isFrustumCullingEnabled_ = false;
    bool isFineWaveLodEnabled_ = false;
    float width_ = 0.0f;
    float length_ = 0.0f;
    float height_ = 0.0f;
    float startZ_ = 0.0f;
    float time_ = 0.0f;
    std::array<WakePoint, kMaxWakePoints> wakes_{};
    std::array<WakeSource, kMaxWakePoints> wakeSources_{};
    uint32_t wakeCount_ = 0;
    Vector3 lastWakePosition_{};
    Vector3 interactionFocus_{};
    Vector4 waveView_{};
    bool hasWakePosition_ = false;
    float lastPlayerWakeTime_ = 0.0f;
    float interactionStrength_ = 0.0f;
    Vector3 previousPlayerPosition_{};
    Vector3 playerWakeForward_{ 0.0f, 0.0f, 1.0f };
    bool hasPlayerPosition_ = false;
    bool hasPlayerWakeForward_ = false;
    float sprayCooldownSeconds_ = 0.0f;
    float waveAmplitude_ = 1.55f;
    float waveFrequency_ = 0.075f;
    Vector4 deepColor_ = { 0.006f, 0.055f, 0.19f, 1.0f };
    Vector4 crestColor_ = { 0.025f, 0.43f, 0.64f, 1.0f };
};
