#include "App/Game/Gimmick/ElectricGate.h"

#include "App/Game/Config/GimmickConfigLoader.h"
#include "Engine/3D/Model.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/CollisionManager/CollisionManager.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace {
constexpr size_t kMainSegmentCount = 18;
constexpr size_t kBranchCount = 3;
constexpr size_t kSegmentsPerBranch = 2;
constexpr size_t kArcCount = 2;
constexpr size_t kSegmentsPerArc = kMainSegmentCount + kBranchCount * kSegmentsPerBranch;
constexpr size_t kTotalSegmentCount = kSegmentsPerArc * kArcCount;
constexpr size_t kVerticesPerSegment = 8;

constexpr float kJitterSeedPoint = 127.1f;
constexpr float kJitterSeedShape = 311.7f;
constexpr float kJitterSeedArc = 74.7f;
constexpr float kJitterHashMultiplier = 43758.5453f;

constexpr size_t kBranchStartPointIndex = 4;
constexpr size_t kBranchPointStride = 5;
constexpr float kBranchJitterArcOffset = 5.0f;

// ジッターを計算する。
float CalculateJitter(float pointIndex, float shapeIndex, float arcIndex)
{
    const float value = std::sin(
        pointIndex * kJitterSeedPoint + shapeIndex * kJitterSeedShape + arcIndex * kJitterSeedArc) *
        kJitterHashMultiplier;
    return (value - std::floor(value)) * 2.0f - 1.0f;
}
}

// 電撃ゲートのインスタンスを作る。
ElectricGate::ElectricGate() = default;
// 電撃ゲートのインスタンスを破棄する。
ElectricGate::~ElectricGate()
{
    ReleaseDischargeModel();
}

// 放電モデルを解放する。
void ElectricGate::ReleaseDischargeModel()
{
    discharge_.reset();
    for (size_t i = 0; i < kDischargeBufferCount; ++i) {
        if (dischargeVertices_[i] != nullptr && dischargeModels_[i] != nullptr) {
            auto& primitives = dischargeModels_[i]->GetModelData().primitives;
            if (!primitives.empty() && primitives[0].vertexResource != nullptr) {
                primitives[0].vertexResource->Unmap(0, nullptr);
            }
        }
        dischargeVertices_[i] = nullptr;
        ModelManager::ReleaseDynamicModel(dischargeModels_[i]);
        dischargeModels_[i] = nullptr;
    }
    dischargeBufferIndex_ = 0;
}

// 電撃ゲートを初期化する。
void ElectricGate::Initialize(const Vector3& position, float yawRadians, float scale,
    const ElectricGateCycleSettings& cycleSettings)
{
    ReleaseDischargeModel();
    cycle_ = ElectricGateCycle{};
    cycle_.Initialize(cycleSettings);
    position_ = position;
    yawRadians_ = yawRadians;
    scale_ = scale;
    elapsedSeconds_ = 0.0f;
    isVisible_ = false;
    body_ = std::make_unique<Object3d>();
    body_->Initialize(Object3dManager::GetInstance());
    body_->SetModel(ModelManager::GetInstance()->Load("Environment/ElectricGate/ElectricGateBody.obj"));
    body_->SetScale({ scale, scale, scale });
    body_->SetTranslate(position);
    body_->SetRotate({ 0.0f, yawRadians, 0.0f });
    const auto& cfg = GimmickConfigLoader::Get().electricGate;
    body_->SetSurfaceProperties(cfg.bodyRoughness, cfg.bodyMetallic, cfg.bodySpecularStrength);
    body_->Update();
    emitters_ = std::make_unique<Object3d>();
    emitters_->Initialize(Object3dManager::GetInstance());
    emitters_->SetModel(ModelManager::GetInstance()->Load("Environment/ElectricGate/ElectricGateEmitters.obj"));
    emitters_->SetScale({ scale, scale, scale });
    emitters_->SetTranslate(position);
    emitters_->SetRotate({ 0.0f, yawRadians, 0.0f });
    emitters_->SetEnableLighting(false);
    UpdateEmitterColor();
    emitters_->Update();

    // 放電2段と枝分かれを1つの固定サイズバッファへまとめる。
    ModelData modelData {};
    modelData.rootNode.localMatrix = MatrixMath::MakeIdentity4x4();
    modelData.rootNode.transform.scale = { 1.0f, 1.0f, 1.0f };
    modelData.rootNode.transform.rotate = { 0.0f, 0.0f, 0.0f, 1.0f };
    MeshPrimitive primitive {};
    primitive.mode = PrimitiveMode::Triangles;
    primitive.vertices.resize(kTotalSegmentCount * kVerticesPerSegment);
    for (size_t segmentIndex = 0; segmentIndex < kTotalSegmentCount; ++segmentIndex) {
        const uint32_t vertexOffset = static_cast<uint32_t>(segmentIndex * kVerticesPerSegment);
        const uint32_t indices[] = { 0, 1, 2, 0, 2, 3, 4, 6, 5, 4, 7, 6 };
        for (uint32_t index : indices) { primitive.indices.push_back(vertexOffset + index); }
    }
    modelData.primitives.push_back(std::move(primitive));
    modelData.materials.push_back({ "resources/Textures/white.png" });
    for (size_t i = 0; i < kDischargeBufferCount; ++i) {
        Model* dynamicModel = ModelManager::GetInstance()->CreateDynamicModel("ElectricGate/Discharge", modelData);
        if (dynamicModel == nullptr || dynamicModel->GetModelData().primitives.empty() ||
            dynamicModel->GetModelData().primitives[0].vertexResource == nullptr) {
            ModelManager::ReleaseDynamicModel(dynamicModel);
            ReleaseDischargeModel();
            throw std::runtime_error("Failed to create the electric gate discharge dynamic model");
        }
        dischargeModels_[i] = dynamicModel;
        void* mappedVertices = nullptr;
        if (FAILED(dynamicModel->GetModelData().primitives[0].vertexResource->Map(0, nullptr, &mappedVertices)) ||
            mappedVertices == nullptr) {
            ReleaseDischargeModel();
            throw std::runtime_error("Failed to map the electric gate discharge vertex buffer");
        }
        dischargeVertices_[i] = static_cast<VertexData*>(mappedVertices);
    }
    dischargeBufferIndex_ = 0;
    discharge_ = std::make_unique<Object3d>();
    discharge_->Initialize(Object3dManager::GetInstance());
    discharge_->SetModel(dischargeModels_[dischargeBufferIndex_]);
    discharge_->SetScale({ scale, scale, scale });
    discharge_->SetTranslate(position);
    discharge_->SetRotate({ 0.0f, yawRadians, 0.0f });
    discharge_->SetPixelShaderPath("resources/Shaders/3D/Object3D/ElectricGate/Render.PS.hlsl");
    discharge_->SetEnableLighting(false);
    discharge_->SetTransparent(true);
    discharge_->SetTransparentDepthWrite(false);
    discharge_->SetCastShadow(false);
    discharge_->SetReceiveShadow(false);
    discharge_->SetRaytracingEnabled(false);
    discharge_->SetFrustumCullingEnabled(false);
    discharge_->SetFogEnabled(false);
    UpdateDischarge();
    discharge_->Update();
}

// 区間を書き込む。
void ElectricGate::WriteSegment(VertexData* targetVertices, const Vector3& start, const Vector3& end, float width, size_t segmentIndex)
{
    if (targetVertices == nullptr) { return; }
    const Vector3 direction = Normalize(end - start);
    const Vector3 side = Normalize(Cross(direction, { 0.0f, 0.0f, 1.0f })) * width * 0.5f;
    const Vector3 positions[] = { start - side, start + side, end + side, end - side };
    const Vector2 texcoords[] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
    for (size_t sideIndex = 0; sideIndex < 2; ++sideIndex) {
        float normalZ = -1.0f;
        if (sideIndex == 1) { normalZ = 1.0f; }
        for (size_t cornerIndex = 0; cornerIndex < 4; ++cornerIndex) {
            VertexData& vertex = targetVertices[segmentIndex * kVerticesPerSegment + sideIndex * 4 + cornerIndex];
            const Vector3& position = positions[cornerIndex];
            vertex.position = { position.x, position.y, position.z, 1.0f };
            vertex.texcoord = texcoords[cornerIndex];
            vertex.normal = { 0.0f, 0.0f, normalZ };
        }
    }
}

// 放電を更新する。
void ElectricGate::UpdateDischarge()
{
    // GPU描画中のフレームバッファを上書きしないよう、フレームごとにリングバッファを進める。
    dischargeBufferIndex_ = (dischargeBufferIndex_ + 1) % kDischargeBufferCount;
    VertexData* targetVertices = dischargeVertices_[dischargeBufferIndex_];
    Model* targetModel = dischargeModels_[dischargeBufferIndex_];
    if (targetVertices == nullptr || targetModel == nullptr || discharge_ == nullptr) { return; }

    const auto& cfg = GimmickConfigLoader::Get().electricGate;
    const float shapeIntervalSeconds = (std::max)(0.001f, cfg.shapeIntervalSeconds);
    const float shapeIndex = std::floor(elapsedSeconds_ / shapeIntervalSeconds);
    for (size_t arcIndex = 0; arcIndex < kArcCount; ++arcIndex) {
        const float height = cfg.lowerArcHeight + static_cast<float>(arcIndex) * cfg.arcHeightInterval;
        std::array<Vector3, kMainSegmentCount + 1> points {};
        for (size_t pointIndex = 0; pointIndex <= kMainSegmentCount; ++pointIndex) {
            const float progress = static_cast<float>(pointIndex) / static_cast<float>(kMainSegmentCount);
            float jitter = 0.0f;
            if (pointIndex > 0 && pointIndex < kMainSegmentCount) {
                jitter = CalculateJitter(static_cast<float>(pointIndex), shapeIndex, static_cast<float>(arcIndex));
            }
            points[pointIndex] = { -cfg.arcHalfWidth + progress * cfg.arcHalfWidth * 2.0f,
                height + jitter * cfg.arcJitterHeight, 0.0f };
        }
        const size_t firstSegment = arcIndex * kSegmentsPerArc;
        for (size_t segmentIndex = 0; segmentIndex < kMainSegmentCount; ++segmentIndex) {
            WriteSegment(targetVertices, points[segmentIndex], points[segmentIndex + 1], cfg.arcVisualWidth, firstSegment + segmentIndex);
        }
        for (size_t branchIndex = 0; branchIndex < kBranchCount; ++branchIndex) {
            const Vector3 start = points[kBranchStartPointIndex + branchIndex * kBranchPointStride];
            const float jitter = CalculateJitter(
                static_cast<float>(branchIndex), shapeIndex, static_cast<float>(arcIndex) + kBranchJitterArcOffset);
            const Vector3 middle = start + Vector3 { cfg.branchMidOffsetX, jitter * cfg.branchMidJitterY, 0.0f };
            const Vector3 end = start + Vector3 { cfg.branchEndOffsetX, jitter * cfg.branchEndJitterY, 0.0f };
            WriteSegment(targetVertices, start, middle, cfg.branchMidSegmentWidth,
                firstSegment + kMainSegmentCount + branchIndex * kSegmentsPerBranch);
            WriteSegment(targetVertices, middle, end, cfg.branchEndSegmentWidth,
                firstSegment + kMainSegmentCount + branchIndex * kSegmentsPerBranch + 1);
        }
    }
    discharge_->SetModel(targetModel);
}

// 電撃ゲートを更新する。
void ElectricGate::Update(const Vector3& playerPosition, float deltaTimeSeconds)
{
    cycle_.Update(deltaTimeSeconds);
    if (std::isfinite(deltaTimeSeconds) && deltaTimeSeconds > 0.0f) {
        constexpr float kAnimationPeriodSeconds = 60.0f;
        elapsedSeconds_ = std::fmod(elapsedSeconds_ + std::fmod(deltaTimeSeconds,
            kAnimationPeriodSeconds), kAnimationPeriodSeconds);
    }
    const auto& cfg = GimmickConfigLoader::Get().electricGate;
    const float distance = Vector3Length(position_ - playerPosition);
    isVisible_ = distance < cfg.visibleDistance && playerPosition.z < position_.z + cfg.behindVisibleDistance;
    if (!isVisible_) { return; }
    UpdateEmitterColor();
    emitters_->Update();
    if (!IsDischarging()) { return; }
    UpdateDischarge();
    discharge_->SetColor({ cfg.dischargeColor.x, cfg.dischargeColor.y, cfg.dischargeColor.z,
        cfg.dischargeAlphaBase + cfg.dischargeAlphaFlickerAmplitude * std::sin(elapsedSeconds_ * cfg.dischargeAlphaFlickerSpeed) });
    discharge_->Update();
}

// エミッターの色を更新する。
void ElectricGate::UpdateEmitterColor()
{
    const auto& cfg = GimmickConfigLoader::Get().electricGate;
    float brightness = cfg.emitterIdleBrightness;
    if (cycle_.GetState() == ElectricGateState::Warning) {
        brightness = cfg.emitterWarningMinBrightness + cfg.emitterWarningBrightnessGain * cycle_.GetWarningProgress();
    } else if (IsDischarging()) {
        brightness = cfg.emitterDischargeBrightness;
    }
    emitters_->SetColor({
        brightness,
        brightness * cfg.emitterColorGreenRatio,
        brightness * cfg.emitterColorBlueRatio,
        1.0f });
}

// 電撃ゲートを描画する。
void ElectricGate::Draw()
{
    if (!isVisible_) { return; }
    body_->Draw();
    emitters_->Draw();
    if (IsDischarging()) { discharge_->Draw(); }
}

// 当たり判定を確認する。
bool ElectricGate::CheckCollision(const Vector3& previousPlayerPosition, const Vector3& playerPosition,
    float playerRadius) const
{
    return CheckDischargeCollision(position_, yawRadians_, scale_, previousPlayerPosition,
        playerPosition, playerRadius, &cycle_);
}

// 放電当たり判定を確認する。
bool ElectricGate::CheckDischargeCollision(const Vector3& gatePosition, float yawRadians, float scale,
    const Vector3& previousPlayerPosition, const Vector3& playerPosition, float playerRadius,
    const ElectricGateCycle* cycle)
{
    if (cycle != nullptr && !cycle->HasDischargeDuringFrameInterval(0.0, 1.0)) { return false; }
    if (!ValueValidation::IsFinite(gatePosition) || !ValueValidation::IsFinite(previousPlayerPosition) ||
        !ValueValidation::IsFinite(playerPosition) || !std::isfinite(yawRadians) ||
        !std::isfinite(scale) || scale <= 0.0f || !std::isfinite(playerRadius) || playerRadius < 0.0f) {
        return false;
    }
    const auto& cfg = GimmickConfigLoader::Get().electricGate;
    const Sphere playerSphere { previousPlayerPosition, playerRadius };
    const Vector3 movement = playerPosition - previousPlayerPosition;
    // 揺れる主放電が収まる2本の固定帯で判定する。枝分かれの火花は演出のみ。
    const Vector3 size { cfg.arcHalfWidth * 2.0f * scale,
        (cfg.arcJitterHeight * 2.0f + cfg.arcVisualWidth) * scale, cfg.arcVisualWidth * scale };
    for (size_t arcIndex = 0; arcIndex < kArcCount; ++arcIndex) {
        Vector3 center = gatePosition;
        center.y += (cfg.lowerArcHeight + static_cast<float>(arcIndex) * cfg.arcHeightInterval) * scale;
        const OBB dischargeBox = CollisionManager::MakeOBB(center, size, { 0.0f, yawRadians, 0.0f });
        const SweepHit entryHit = CollisionManager::SweepSphere(playerSphere, movement, dischargeBox);
        if (!entryHit.isHit) { continue; }
        if (cycle == nullptr) { return true; }
        // 凸な帯への進入・退出時刻を両方向のSweepから求める。
        // 周期数に関係なく、1本につき最大2回のSweepで放電時間との重なりを判定する。
        const SweepHit exitHit = CollisionManager::SweepSphere(
            Sphere{ playerPosition, playerRadius }, movement * -1.0f, dischargeBox);
        if (exitHit.isHit && cycle->HasDischargeDuringFrameInterval(
            entryHit.time, 1.0 - static_cast<double>(exitHit.time))) { return true; }
    }
    return false;
}
