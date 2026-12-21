#include "Engine/Raytracing/DxrRenderer.h"
#include "Engine/Raytracing/DxrShadowRenderer.h"
#include "Engine/Raytracing/DxrGlobalIlluminationRenderer.h"
#include "Engine/Raytracing/DxrLocalShadowRenderer.h"
#include "Engine/Reflection/ScreenSpaceReflection.h"
#include "Engine/Lighting/ScreenSpaceGlobalIllumination.h"
#include "Engine/Shadow/ShadowMapRenderer.h"
#include "Engine/Shadow/LocalShadowRenderer.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Light/LightManager.h"
#include "Engine/PostEffect/OffscreenRenderer.h"
#include "Engine/PostEffect/CopyImageRenderer.h"
#include "Engine/PostEffect/PostEffectManager.h"
#include "Engine/PostEffect/Bloom/BloomRenderer.h"
#include "Engine/SuperResolution/TemporalSuperResolution.h"
#include "Engine/PostEffect/Volumetric/VolumetricLightRenderer.h"
#include <limits>
#include "Engine/TextureManager/TextureManager.h"
#include "Engine/SrvManager/SrvManager.h"
#include "App/Game/Stage/StageCatalog.h"
#include "App/Game/Boss/Encounter/BossEncounterController.h"
#include "App/Scene/Title/TitleScene/TitleScene.h"
#include "App/Game/Config/VisualPresetLibrary.h"
#include "App/Scene/Application/Game.h"
#include "App/Scene/Gameplay/GamePlayScene.h"
#include "App/Scene/Common/SceneManager.h"
#include "App/Scene/Loading/LoadingScene.h"
#include "Engine/Logger/Logger.h"
#include "DirectXTex/DirectXTex.h"
#include <d3d12sdklayers.h>
#include <wincodec.h>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <stdexcept>
#include <vector>
#include <cmath>
#include <chrono>
#include <DirectXPackedVector.h>
#include "Engine/MotionVector/MotionVectorRenderer.h"
#include "Engine/3D/SkinningObject3d.h"
#include "Engine/3D/SkinningObject3dManager.h"
#include "Engine/SuperResolution/DlssSuperResolution.h"
#include "Engine/Development/DevelopmentWebPanel.h"

namespace {
void Require(bool value, const char* message)
{
    if (!value) { throw std::runtime_error(message); }
}
std::vector<uint8_t> ReadFrame(DirectXCommon* dx, const std::filesystem::path& file)
{
    auto* source = dx->GetCurrentBackBuffer();
    auto desc = source->GetDesc();
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT layout {};
    UINT64 size = 0;
    dx->GetDevice()->GetCopyableFootprints(&desc, 0, 1, 0, &layout, nullptr, nullptr, &size);
    D3D12_HEAP_PROPERTIES heap {};
    heap.Type = D3D12_HEAP_TYPE_READBACK;
    auto bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
    Microsoft::WRL::ComPtr<ID3D12Resource> readback;
    Require(SUCCEEDED(dx->GetDevice()->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
        &bufferDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback))), "Readback allocation failed");
    auto before = CD3DX12_RESOURCE_BARRIER::Transition(source, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    dx->GetCommandList()->ResourceBarrier(1, &before);
    D3D12_TEXTURE_COPY_LOCATION destination {};
    destination.pResource = readback.Get(); destination.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    destination.PlacedFootprint = layout;
    D3D12_TEXTURE_COPY_LOCATION origin {};
    origin.pResource = source; origin.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dx->GetCommandList()->CopyTextureRegion(&destination, 0, 0, 0, &origin, nullptr);
    auto after = CD3DX12_RESOURCE_BARRIER::Transition(source, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    dx->GetCommandList()->ResourceBarrier(1, &after);
    dx->PostDraw();
    void* data = nullptr;
    D3D12_RANGE range { 0, static_cast<SIZE_T>(size) };
    Require(SUCCEEDED(readback->Map(0, &range, &data)), "Readback map failed");
    DirectX::ScratchImage image;
    Require(SUCCEEDED(image.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, desc.Width, desc.Height, 1, 1)), "Image allocation failed");
    const auto* result = image.GetImage(0, 0, 0);
    const auto* bytes = static_cast<const uint8_t*>(data) + layout.Offset;
    for (size_t row = 0; row < desc.Height; ++row) {
        memcpy(result->pixels + result->rowPitch * row, bytes + layout.Footprint.RowPitch * row, desc.Width * 4);
    }
    D3D12_RANGE written { 0, 0 };
    readback->Unmap(0, &written);
    Require(SUCCEEDED(DirectX::SaveToWICFile(*result, DirectX::WIC_FLAGS_NONE, GUID_ContainerFormatPng, file.c_str())), "PNG save failed");
    return { result->pixels, result->pixels + result->slicePitch };
}
size_t ChangedPixels(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b)
{
    Require(a.size() == b.size(), "Capture dimensions differ");
    size_t changed = 0;
    for (size_t i = 0; i < a.size(); i += 4) {
        int difference = 0;
        for (int c = 0; c < 3; ++c) { difference += std::abs(static_cast<int>(a[i+c]) - b[i+c]); }
        if (difference > 6) { ++changed; }
    }
    return changed;
}

Vector2 ReadMotionCenter(DirectXCommon* dx, MotionVectorRenderer& renderer)
{
    auto* source = renderer.GetTexture();
    auto description = source->GetDesc();
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT layout = {};
    UINT64 size = 0;
    dx->GetDevice()->GetCopyableFootprints(&description, 0, 1, 0, &layout, nullptr, nullptr, &size);
    D3D12_HEAP_PROPERTIES heap = {};
    heap.Type = D3D12_HEAP_TYPE_READBACK;
    auto bufferDescription = CD3DX12_RESOURCE_DESC::Buffer(size);
    Microsoft::WRL::ComPtr<ID3D12Resource> readback;
    Require(SUCCEEDED(dx->GetDevice()->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
        &bufferDescription, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback))), "Motion readback allocation failed");
    auto before = CD3DX12_RESOURCE_BARRIER::Transition(source, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    dx->GetCommandList()->ResourceBarrier(1, &before);
    D3D12_TEXTURE_COPY_LOCATION destination = {};
    destination.pResource = readback.Get();
    destination.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    destination.PlacedFootprint = layout;
    D3D12_TEXTURE_COPY_LOCATION origin = {};
    origin.pResource = source;
    origin.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dx->GetCommandList()->CopyTextureRegion(&destination, 0, 0, 0, &origin, nullptr);
    auto after = CD3DX12_RESOURCE_BARRIER::Transition(source, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    dx->GetCommandList()->ResourceBarrier(1, &after);
    dx->PostDraw();
    unsigned char* bytes = nullptr;
    D3D12_RANGE range = {0, static_cast<SIZE_T>(size)};
    Require(SUCCEEDED(readback->Map(0, &range, reinterpret_cast<void**>(&bytes))), "Motion readback map failed");
    auto* pixel = reinterpret_cast<const DirectX::PackedVector::HALF*>(bytes + layout.Offset
        + layout.Footprint.RowPitch * (description.Height / 2) + 4 * (description.Width / 2));
    Vector2 result = {DirectX::PackedVector::XMConvertHalfToFloat(pixel[0]), DirectX::PackedVector::XMConvertHalfToFloat(pixel[1])};
    D3D12_RANGE written = {0, 0};
    readback->Unmap(0, &written);
    return result;
}

void CheckMotionVectors(DirectXCommon* dx, PostEffectManager& post, OffscreenRenderer& offscreen)
{
    Logger::Log("Motion vectors: starting GPU checks");
    Logger::Flush();
    Microsoft::WRL::ComPtr<ID3D12InfoQueue> info;
    dx->GetDevice()->QueryInterface(IID_PPV_ARGS(&info));
    if (info) {
        info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, false);
        info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, false);
        info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, false);
    }
    Camera camera;
    camera.Initialize();
    camera.LookAt({0, 0, -10}, {0, 0, 0});
    camera.Update();
    MotionVectorRenderer renderer;
    renderer.Initialize();
    MotionVectorHistory history;
    VertexData vertices[] = {{{-2, -2, 0, 1}, {0, 1}, {0, 0, -1}},
        {{0, 2, 0, 1}, {0.5f, 0}, {0, 0, -1}}, {{2, -2, 0, 1}, {1, 1}, {0, 0, -1}}};
    auto currentBuffer = dx->CreateBufferResource(sizeof(vertices));
    auto previousBuffer = dx->CreateBufferResource(sizeof(vertices));
    void* mapped = nullptr;
    currentBuffer->Map(0, nullptr, &mapped);
    memcpy(mapped, vertices, sizeof(vertices));
    currentBuffer->Unmap(0, nullptr);
    previousBuffer->Map(0, nullptr, &mapped);
    memcpy(mapped, vertices, sizeof(vertices));
    previousBuffer->Unmap(0, nullptr);
    D3D12_VERTEX_BUFFER_VIEW currentVertices = {currentBuffer->GetGPUVirtualAddress(), sizeof(vertices), sizeof(VertexData)};
    D3D12_VERTEX_BUFFER_VIEW previousVertices = {previousBuffer->GetGPUVirtualAddress(), sizeof(vertices), sizeof(VertexData)};
    Matrix4x4 world = MatrixMath::MakeIdentity4x4();
    for (int mode = 0; mode < 8; ++mode) {
        Logger::Log("Motion vectors: displacement mode " + std::to_string(mode));
        Logger::Flush();
        if (mode == 2) { world.m[3][0] = 0.5f; }
        if (mode == 4) { camera.LookAt({0.5f, 0, -10}, {0.5f, 0, 0}); camera.Update(); }
        if (mode == 5) { camera.LookAt({1, 0, -10}, {1, 0, 0}); camera.Update(); camera.ResetMotionHistory(); }
        if (mode == 6) {
            // A pose changes with no world or camera movement: previous-position stream must capture it.
            for (auto& vertex : vertices) { vertex.position.x += 0.5f; }
            currentBuffer->Map(0, nullptr, &mapped);
            memcpy(mapped, vertices, sizeof(vertices));
            currentBuffer->Unmap(0, nullptr);
        }
        if (mode == 7) { renderer.ResetHistory(); }
        SrvManager::GetInstance()->PreDraw();
        post.PreDrawDepth();
        offscreen.PreDraw(post.GetDepthDSVHandle());
        renderer.BeginFrame();
        if (mode == 6) {
            renderer.Queue(currentVertices, previousVertices, {}, 3, 0, world, camera, history, L"", {}, true);
        } else { renderer.Queue(currentVertices, currentVertices, {}, 3, 0, world, camera, history, L"", {}, true); }
        renderer.EndFrame(post.GetDepthDSVHandle());
        renderer.CommitHistory(history, world, camera, {});
        offscreen.PostDraw();
        post.PostDrawDepth();
        dx->PreDraw();
        Vector2 velocity = ReadMotionCenter(dx, renderer);
        float expected = 0;
        if (mode == 2) { expected = 0.5f * camera.GetProjectionMatrix().m[0][0] / 10.0f * 0.5f; }
        if (mode == 4) { expected = -0.5f * camera.GetProjectionMatrix().m[0][0] / 10.0f * 0.5f; }
        if (mode == 6) { expected = 0.5f * camera.GetProjectionMatrix().m[0][0] / 10.0f * 0.5f; }
        Require(std::abs(velocity.x - expected) < 0.0002f && std::abs(velocity.y) < 0.0002f,
            "Motion vector displacement, sign, stationary or history reset failed");
        if (mode == 2 || mode == 6) {
            renderer.SetSettings({true, true});
            dx->PreDraw();
            renderer.DrawDebug();
            std::filesystem::path file = "generated/Captures/ShadowMapTests/motion-object.png";
            if (mode == 6) { file = "generated/Captures/ShadowMapTests/motion-pose.png"; }
            ReadFrame(dx, file);
            renderer.SetSettings({true, false});
        }
    }
    Logger::Log("Motion vectors PASS: GPU readback, object motion, camera motion, previous skinned positions, stationary and history reset");
    camera.LookAt({0, 0, -10}, {0, 0, 0});
    camera.Update();
    SkinningObject3dManager::GetInstance()->Initialize(dx);
    SkinningObject3dManager::GetInstance()->SetDefaultCamera(&camera);
    SkinningObject3dManager::GetInstance()->SetEnvironmentTexture(Object3dManager::GetInstance()->GetEnvironmentTexture());
    Model* model = ModelManager::GetInstance()->CreatePlane("resources/Textures/white.png");
    Skeleton skeleton = Skeleton::CreateSkeleton(model->GetModelData().rootNode);
    skeleton.UpdateSkeleton();
    PlayAnimation animation;
    animation.SetSkeleton(&skeleton);
    {
        SkinningObject3d object;
        object.SetModel(model);
        object.SetAnimation(&animation);
        object.Initialize(SkinningObject3dManager::GetInstance());
        for (size_t vertex = 0; vertex < object.GetSkinVertexCount(); ++vertex) {
            SkinCluster::VertexInfluence influence {};
            influence.weights[0] = 1;
            influence.jointIndices[0] = skeleton.GetRoot();
            Require(object.SetVertexInfluence(vertex, influence), "Invalid skin influence");
        }
        for (int mode = 0; mode < 4; ++mode) {
            Logger::Log("Motion vectors: skinning mode " + std::to_string(mode));
            Logger::Flush();
            if (mode == 1) { skeleton.OffsetJointTranslation(skeleton.GetRoot(), { 0.5f, 0, 0 }); skeleton.UpdateSkeleton(); }
            if (mode == 3) { skeleton.OffsetJointTranslation(skeleton.GetRoot(), { 0.5f, 0, 0 }); skeleton.UpdateSkeleton(); object.ResetMotionHistory(); }
            object.Update();
            SrvManager::GetInstance()->PreDraw();
            post.PreDrawDepth();
            offscreen.PreDraw(post.GetDepthDSVHandle());
            renderer.BeginFrame();
            SkinningObject3dManager::GetInstance()->PreDraw();
            object.Draw();
            renderer.EndFrame(post.GetDepthDSVHandle());
            offscreen.PostDraw();
            post.PostDrawDepth();
            dx->PreDraw();
            Vector2 velocity = ReadMotionCenter(dx, renderer);
            float expected = 0;
            if (mode == 1) { expected = 0.5f * camera.GetProjectionMatrix().m[0][0] / 10.0f * 0.5f; }
            Require(std::abs(velocity.x - expected) < 0.0002f && std::abs(velocity.y) < 0.0002f,
                "Actual GPU skinning motion or pose history copy/reset failed");
        }
    }
    SkinningObject3dManager::GetInstance()->SetDefaultCamera(nullptr);
    Logger::Log("Motion vectors PASS: actual GPU skinning, previous vertex buffer copy, stationary pose and reset");
    {
        Object3d object;
        object.Initialize(Object3dManager::GetInstance());
        object.SetCamera(&camera);
        object.SetModel(model);
        for (int mode = 0; mode < 4; ++mode) {
            if (mode == 1) { object.SetTranslate({0.5f, 0, 0}); }
            if (mode == 3) { object.SetTranslate({1, 0, 0}); object.ResetMotionHistory(); }
            object.Update();
            SrvManager::GetInstance()->PreDraw();
            post.PreDrawDepth();
            offscreen.PreDraw(post.GetDepthDSVHandle());
            renderer.BeginFrame();
            Object3dManager::GetInstance()->PreDraw();
            object.Draw();
            renderer.EndFrame(post.GetDepthDSVHandle());
            offscreen.PostDraw(); post.PostDrawDepth();
            dx->PreDraw();
            Vector2 velocity = ReadMotionCenter(dx, renderer);
            float expected = 0;
            if (mode == 1) { expected = 0.5f * camera.GetProjectionMatrix().m[0][0] / 10.0f * 0.5f; }
            Require(std::abs(velocity.x - expected) < 0.0002f && std::abs(velocity.y) < 0.0002f,
                "Actual Object3d motion capture or history reset failed");
        }
    }
    Logger::Log("Motion vectors PASS: actual Object3d draw capture, stationary and reset");
    Logger::Flush();
    if (info) {
        for (UINT64 index = 0; index < info->GetNumStoredMessages(); ++index) {
            SIZE_T size = 0;
            info->GetMessage(index, nullptr, &size);
            std::vector<uint8_t> storage(size);
            auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
            info->GetMessage(index, message, &size);
            if (message->Severity <= D3D12_MESSAGE_SEVERITY_WARNING) { Logger::Log(message->pDescription); }
        }
        Logger::Flush();
    }
}
}

// Exercise the actual game Renderer and Stage03 scene without modifying preview.
class ShadowTestStage : public GamePlayScene {
public:
    explicit ShadowTestStage(const std::string& stageId) : GamePlayScene(stageId)
    {
        SetStageOpeningEnabled(false);
    }
    void Update() override
    {
        GamePlayScene::Update();
        hasUpdated_ = true;
    }
    bool HasUpdated() const { return hasUpdated_; }
    void SetPausedForTest(bool isPaused) { SetPaused(isPaused); }
    bool HasAlignedAimHud() const
    {
        const Vector2 expectedPosition = WinApp::GetInstance()->ClientToUi(player_->GetAimScreenPosition());
        const auto actualPosition = playerHud_.GetReticleUiPosition();
        return actualPosition && std::abs(expectedPosition.x - actualPosition->x) < 0.01f &&
            std::abs(expectedPosition.y - actualPosition->y) < 0.01f;
    }
    void SetShadowEnabled(bool enabled) { enabled_ = enabled; }
    void PrepareBossCapture()
    {
        const Vector3 bossPosition = stageSettings_.bossPosition;
        player_->SetTranslate(bossPosition + Vector3 { 0.0f, 0.0f, -120.0f });
        player_->Update();
        TimeManager::GetInstance()->SetTimeScale(1.0f);
        for (int frame = 0; frame < 180; ++frame) {
            Sleep(16);
            TimeManager::GetInstance()->Update();
            bossController_->Update(stageSettings_.bossSpawnDistance);
        }
        TimeManager::GetInstance()->SetTimeScale(0.0f);
        camera_->LookAt(bossPosition + Vector3 { 70.0f, 65.0f, -180.0f }, bossPosition);
        camera_->Update();
    }
    void PrepareReflectionCapture()
    {
        Vector3 target = stageSettings_.bossPosition;
        target.y = stageSettings_.floorHeight + 10.0f;
        camera_->SetFovY(0.7f);
        camera_->LookAt(target + Vector3 { 35.0f, 20.0f, -220.0f }, target);
        camera_->Update();
    }
    void AdvanceBossCapture()
    {
        TimeManager::GetInstance()->SetTimeScale(1.0f);
        for (int frame = 0; frame < 45; ++frame) {
            Sleep(16);
            TimeManager::GetInstance()->Update();
            bossController_->Update(stageSettings_.bossSpawnDistance);
        }
        TimeManager::GetInstance()->SetTimeScale(0.0f);
    }
    ShadowSettings GetShadowSettings() const override {
        ShadowSettings settings = GamePlayScene::GetShadowSettings();
        settings.enabled = enabled_;
        return settings;
    }
private:
    bool enabled_ = true;
    bool hasUpdated_ = false;
};

class TitleSceneRenderTest {
public:
    static void EnterSelection(TitleScene& title)
    {
        title.StartStageSelectTransition();
        for (int frame = 0; frame < 220; ++frame) {
            title.currentState_->Update(title, 1.0f / 60.0f);
            if (title.viewState_ == TitleScene::ViewState::StageSelect) { break; }
        }
        Require(title.viewState_ == TitleScene::ViewState::StageSelect, "Title camera did not enter the hangar");
        Refresh(title);
    }
    static void StartRoomSwitch(TitleScene& title)
    {
        // Follow the catalog order; Stage02 can sit between the two populated rooms.
        for (size_t attempt = 0; attempt < title.stages_.size(); ++attempt) {
            const size_t next = (title.currentStageIndex_ + 1) % title.stages_.size();
            if (title.stages_[next].id == "stage03") { break; }
            title.StartStageRoomTransition(1);
            title.UpdateStageRoomTransition(0.80f);
        }
        title.StartStageRoomTransition(1);
        title.UpdateStageRoomTransition(0.30f);
        title.UpdateSceneLighting();
        title.UpdateInterface(0.0f);
    }
    static void FinishRoomSwitch(TitleScene& title)
    {
        title.UpdateStageRoomTransition(0.50f);
        Require(title.stages_[title.currentStageIndex_].id == "stage03", "Frozen hangar was not selected");
        Refresh(title);
    }
    static void ReturnToOverview(TitleScene& title)
    {
        title.StartTitleReturn();
        for (int frame = 0; frame < 150; ++frame) {
            title.currentState_->Update(title, 1.0f / 60.0f);
            if (title.viewState_ == TitleScene::ViewState::Title) { break; }
        }
        Require(title.viewState_ == TitleScene::ViewState::Title, "Title camera did not return to overview");
        Refresh(title);
    }
    static void SetWindowScattering(TitleScene& title, bool isEnabled)
    {
        Require(LightManager::GetInstance()->SetSpotLightVolumetricEnabled(
            title.windowLightHandle_, isEnabled), "Title window light handle is invalid");
    }
private:
    static void Refresh(TitleScene& title)
    {
        title.UpdateStageRoomTransition(0.0f);
        title.UpdateSceneLighting();
        title.UpdateInterface(0.0f);
    }
};

class ShadowTestTitle : public TitleScene {
public:
    void SetShadowEnabled(bool enabled) { enabled_ = enabled; }
    ShadowSettings GetShadowSettings() const override
    {
        ShadowSettings settings = TitleScene::GetShadowSettings();
        settings.enabled = enabled_;
        return settings;
    }
private:
    bool enabled_ = true;
};

int RunTitleShadowTest()
{
    Logger::Initialize();
    const std::filesystem::path directory = "generated/Captures/ShadowMapTests";
    std::filesystem::create_directories(directory);
    Microsoft::WRL::ComPtr<ID3D12Debug> debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) { debug->EnableDebugLayer(); }
    Game game;
    bool initialized = false;
    try {
        game.Initialize();
        initialized = true;
        ShowWindow(WinApp::GetInstance()->GetHwnd(), SW_HIDE);
        auto scene = std::make_unique<ShadowTestTitle>();
        ShadowTestTitle* title = scene.get();
        // Replace the pending title before its first update, preserving normal startup.
        SceneManager::GetInstance()->SetNextScene(std::move(scene));
        TimeManager::GetInstance()->SetTimeScale(0.0f);
        game.Update();
        game.Draw();
        auto* dx = DirectXCommon::GetInstance();
        Microsoft::WRL::ComPtr<ID3D12InfoQueue> info;
        dx->GetDevice()->QueryInterface(IID_PPV_ARGS(&info));
        if (info) { info->ClearStoredMessages(); }
        const char* views[] = { "overview", "hangar", "room-transition", "frozen-hangar", "return-overview" };
        for (int view = 0; view < 5; ++view) {
            if (view == 1) { TitleSceneRenderTest::EnterSelection(*title); }
            if (view == 2) { TitleSceneRenderTest::StartRoomSwitch(*title); }
            if (view == 3) { TitleSceneRenderTest::FinishRoomSwitch(*title); }
            if (view == 4) { TitleSceneRenderTest::ReturnToOverview(*title); }
            std::vector<uint8_t> captures[3];
            for (int mode = 0; mode < 3; ++mode) {
                title->SetShadowEnabled(mode != 1);
                TitleSceneRenderTest::SetWindowScattering(*title, mode != 2);
                // Present rotates the back buffer. Fill both buffers before reading
                // the current one so ON/OFF captures cannot reuse the previous mode.
                for (int frame = 0; frame < 3; ++frame) { game.Draw(); }
                auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(),
                    D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
                dx->GetCommandList()->ResourceBarrier(1, &barrier);
                std::string name = "title-" + std::string(views[view]) + "-enabled.png";
                if (mode == 1) { name = "title-" + std::string(views[view]) + "-disabled.png"; }
                if (mode == 2) { name = "title-" + std::string(views[view]) + "-spot-fog-disabled.png"; }
                captures[mode] = ReadFrame(dx, directory / name);
            }
            const size_t changed = ChangedPixels(captures[0], captures[1]);
            Logger::Log("Title shadow " + std::string(views[view]) + ": affected pixels=" + std::to_string(changed));
            Require(changed > 500, "Title shadow did not affect enough pixels");
            if (view == 1 || view == 3) {
                Require(ChangedPixels(captures[0], captures[2]) > 100,
                    "Title spotlight did not scatter through the fog");
            }
        }
        if (info) {
            for (UINT64 index = 0; index < info->GetNumStoredMessages(); ++index) {
                SIZE_T size = 0;
                info->GetMessage(index, nullptr, &size);
                std::vector<uint8_t> storage(size);
                auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
                info->GetMessage(index, message, &size);
                if (message->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) {
                    Logger::Log(message->pDescription);
                    throw std::runtime_error("Title D3D12 validation failed");
                }
            }
        }
        TimeManager::GetInstance()->SetTimeScale(1.0f);
        game.Finalize();
        std::ofstream(directory / "title-result.txt") << "PASS: title overview, hangar, room transition, frozen hangar, return; shadow ON/OFF; no D3D12 errors\n";
        Logger::Finalize();
        return 0;
    } catch (const std::exception& error) {
        std::ofstream(directory / "title-result.txt") << "FAIL: " << error.what();
        Logger::Log(error.what());
        if (initialized) { game.Finalize(); }
        Logger::Finalize();
        return 1;
    }
}

int RunGameStageShadowTest(const std::string& stageId)
{
    Logger::Initialize();
    std::filesystem::create_directories("generated/Captures/ShadowMapTests");
    Microsoft::WRL::ComPtr<ID3D12Debug> debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) { debug->EnableDebugLayer(); }
    Game game;
    bool initialized = false;
    try {
        game.Initialize();
        initialized = true;
        ShowWindow(WinApp::GetInstance()->GetHwnd(), SW_HIDE);
        // Follow normal startup: the title initializes the shared 3D/light managers.
        game.Update();
        game.Draw();
        auto scene = std::make_unique<ShadowTestStage>(stageId);
        ShadowTestStage* stage = scene.get();
        SceneManager::GetInstance()->SetNextScene(std::make_unique<LoadingScene>(std::move(scene)));
        bool stageReady = false;
        for (int frame = 0; frame < 400; ++frame) {
            game.Update();
            game.Draw();
            if (SceneManager::GetInstance()->GetShadowSettings().enabled) { stageReady = true; break; }
        }
        Require(stageReady, "Stage did not finish the normal loading sequence");
        TimeManager::GetInstance()->SetTimeScale(0.0f);
        auto* dx = DirectXCommon::GetInstance();
        Microsoft::WRL::ComPtr<ID3D12InfoQueue> info;
        dx->GetDevice()->QueryInterface(IID_PPV_ARGS(&info));
        if (info) { info->ClearStoredMessages(); }
        std::vector<uint8_t> enabledFrame;
        std::vector<uint8_t> disabledFrame;
        int viewCount = 2;
        if (stageId == "stage03") { viewCount = 3; }
        if (stageId == "stage04") { viewCount = 1; }
        for (int view = 0; view < viewCount; ++view) {
            if (view == 1) { stage->PrepareBossCapture(); }
            if (view == 2) { stage->AdvanceBossCapture(); }
            for (int mode = 0; mode < 2; ++mode) {
                stage->SetShadowEnabled(mode == 0);
                for (int frame = 0; frame < 4; ++frame) { game.Update(); game.Draw(); }
                auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(),
                    D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
                dx->GetCommandList()->ResourceBarrier(1, &barrier);
                std::filesystem::path file = "generated/Captures/ShadowMapTests/" + stageId + "-enabled.png";
                if (mode == 1) { file = "generated/Captures/ShadowMapTests/" + stageId + "-disabled.png"; }
                if (view == 1) {
                    file = "generated/Captures/ShadowMapTests/" + stageId + "-boss-enabled.png";
                    if (mode == 1) { file = "generated/Captures/ShadowMapTests/" + stageId + "-boss-disabled.png"; }
                }
                if (view == 2) {
                    file = "generated/Captures/ShadowMapTests/" + stageId + "-boss-motion-enabled.png";
                    if (mode == 1) { file = "generated/Captures/ShadowMapTests/" + stageId + "-boss-motion-disabled.png"; }
                }
                if (mode == 0) { enabledFrame = ReadFrame(dx, file); }
                else { disabledFrame = ReadFrame(dx, file); }
            }
            Require(ChangedPixels(enabledFrame, disabledFrame) > 100,
                "Stage shadow ON/OFF did not change enough pixels");
        }
        if (info) {
            for (UINT64 index = 0; index < info->GetNumStoredMessages(); ++index) {
                SIZE_T size = 0;
                info->GetMessage(index, nullptr, &size);
                std::vector<uint8_t> storage(size);
                auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
                info->GetMessage(index, message, &size);
                if (message->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) {
                    Logger::Log(message->pDescription);
                    throw std::runtime_error("Game stage D3D12 validation failed");
                }
            }
        }
        game.Finalize();
        std::ofstream("generated/Captures/ShadowMapTests/stage-result.txt") << "PASS: actual " << stageId << " game render, shadow ON/OFF, no D3D12 errors\n";
        Logger::Finalize();
        return 0;
    } catch (const std::exception& error) {
        std::ofstream("generated/Captures/ShadowMapTests/stage-result.txt") << "FAIL: " << error.what();
        Logger::Log(error.what());
        if (initialized) { game.Finalize(); }
        Logger::Finalize();
        return 1;
    }
}

#if defined(ENABLE_DEVELOPMENT_TOOLS)
class DevelopmentWebPanelTests {
public:
    static bool ApplyAction(const std::string& key, const std::string& value) {
        return DevelopmentWebPanel::GetInstance().ApplyAction(key, value);
    }
};
#endif

class FxaaRenderTest {
public:
    static Renderer* GetRenderer(Game& game) { return game.renderer_.get(); }
    static void HideDebugUi(Game& game) { game.showDebugUI_ = false; }
    static PostEffectManager* GetManager(Game& game)
    {
        return game.renderer_->GetPostEffectManager();
    }
};

int RunFxaaTest()
{
    const std::filesystem::path directory = "generated/Captures/ShadowMapTests";
    std::filesystem::create_directories(directory);
    Microsoft::WRL::ComPtr<ID3D12Debug> debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) { debug->EnableDebugLayer(); }
    Game game;
    bool initialized = false;
    try {
        game.Initialize();
        initialized = true;
        ShowWindow(WinApp::GetInstance()->GetHwnd(), SW_HIDE);
        game.Update();
        game.Draw();
        auto* dx = DirectXCommon::GetInstance();
        auto* manager = FxaaRenderTest::GetManager(game);
        Microsoft::WRL::ComPtr<ID3D12InfoQueue> info;
        dx->GetDevice()->QueryInterface(IID_PPV_ARGS(&info));
        if (info) { info->ClearStoredMessages(); }
        ShadowTestStage* stage = nullptr;
        for (int view = 0; view < 3; ++view) {
            if (view == 1) {
                TimeManager::GetInstance()->SetTimeScale(1.0f);
                auto scene = std::make_unique<ShadowTestStage>("stage03");
                stage = scene.get();
                SceneManager::GetInstance()->SetNextScene(std::make_unique<LoadingScene>(std::move(scene)));
                bool ready = false;
                for (int frame = 0; frame < 400; ++frame) {
                    game.Update(); game.Draw();
                    if (SceneManager::GetInstance()->GetShadowSettings().enabled) { ready = true; break; }
                }
                Require(ready, "FXAA stage loading failed");
            }
            if (view == 2) { stage->PrepareBossCapture(); }
            TimeManager::GetInstance()->SetTimeScale(0.0f);
            SpriteManager::GetInstance()->GetRenderManager()->FreezeFrameTimeForTests(true);
            std::vector<uint8_t> captures[3];
            const char* modes[] = { "off", "on", "zero" };
            const char* views[] = { "title", "stage03", "jellyfish" };
            for (int mode = 0; mode < 3; ++mode) {
                manager->SetFxaaEnabled(mode != 0);
                auto parameterEdit = manager->GetCopyImageRenderer()->BeginParameterEdit();
                auto& parameter = parameterEdit.Get();
                parameter.fxaaStrength = 1.0f;
                if (mode == 2) { parameter.fxaaStrength = 0.0f; }
                parameterEdit.Commit();
                for (int frame = 0; frame < 3; ++frame) { game.Draw(); }
                auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(),
                    D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
                dx->GetCommandList()->ResourceBarrier(1, &barrier);
                captures[mode] = ReadFrame(dx, directory / ("fxaa-" + std::string(views[view]) + "-" + modes[mode] + ".png"));
            }
            Require(ChangedPixels(captures[0], captures[1]) > 100, "FXAA did not affect scene edges");
            Require(captures[0] == captures[2], "FXAA strength zero must exactly match OFF");
            if (view != 0) {
                const size_t width = dx->GetCurrentBackBuffer()->GetDesc().Width;
                for (size_t y = 44; y < 56; ++y) {
                    for (size_t x = 1050; x < 1230; ++x) {
                        const size_t offset = (y * width + x) * 4;
                        for (size_t channel = 0; channel < 4; ++channel) {
                            Require(captures[0][offset + channel] == captures[1][offset + channel], "FXAA modified opaque HUD pixels");
                        }
                    }
                }
            }
        }
        D3D12_QUERY_HEAP_DESC queryDesc {};
        queryDesc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
        queryDesc.Count = 2;
        Microsoft::WRL::ComPtr<ID3D12QueryHeap> query;
        Require(SUCCEEDED(dx->GetDevice()->CreateQueryHeap(&queryDesc, IID_PPV_ARGS(&query))), "GPU timer creation failed");
        D3D12_HEAP_PROPERTIES heap {};
        heap.Type = D3D12_HEAP_TYPE_READBACK;
        auto bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(sizeof(UINT64) * 2);
        Microsoft::WRL::ComPtr<ID3D12Resource> timerReadback;
        Require(SUCCEEDED(dx->GetDevice()->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
            &bufferDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&timerReadback))), "GPU timer readback failed");
        UINT64 frequency = 0;
        Require(SUCCEEDED(dx->GetCommandQueue()->GetTimestampFrequency(&frequency)), "GPU timer frequency failed");
        double averages[3] {};
        manager->GetCopyImageRenderer()->BeginParameterEdit().Get().fxaaStrength = 1.0f;
        for (int mode = 0; mode < 3; ++mode) {
            manager->SetFxaaEnabled(mode != 0);
            manager->GetBloomRenderer()->BeginParameterEdit().Get().isEnabled = 0;
            if (mode == 2) { manager->GetBloomRenderer()->BeginParameterEdit().Get().isEnabled = 1; }
            for (int sample = 0; sample < 24; ++sample) {
                dx->PreDraw();
                SrvManager::GetInstance()->PreDraw();
                dx->GetCommandList()->EndQuery(query.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0);
                manager->ApplyAfterParticleDraw(nullptr);
                dx->GetCommandList()->EndQuery(query.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 1);
                dx->GetCommandList()->ResolveQueryData(query.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, 2, timerReadback.Get(), 0);
                dx->PostDraw();
                UINT64* ticks = nullptr;
                D3D12_RANGE range { 0, sizeof(UINT64) * 2 };
                Require(SUCCEEDED(timerReadback->Map(0, &range, reinterpret_cast<void**>(&ticks))), "GPU timer map failed");
                if (sample >= 4) { averages[mode] += double(ticks[1] - ticks[0]) * 1000.0 / double(frequency) / 20.0; }
                D3D12_RANGE written { 0, 0 };
                timerReadback->Unmap(0, &written);
            }
        }
        std::ofstream(directory / "fxaa-timing.txt") << "1280x720, isolated HDR finishing, debug layer enabled, 20 samples\nToneMap ms: "
            << averages[0] << "\nToneMap + FXAA ms: " << averages[1] << "\nBloom + ToneMap + FXAA ms: " << averages[2]
            << "\nBloom difference ms: " << averages[2] - averages[1] << "\n";
        if (info) {
            for (UINT64 index = 0; index < info->GetNumStoredMessages(); ++index) {
                SIZE_T size = 0;
                info->GetMessage(index, nullptr, &size);
                std::vector<uint8_t> storage(size);
                auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
                info->GetMessage(index, message, &size);
                if (message->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) {
                    Logger::Log(message->pDescription);
                    throw std::runtime_error("FXAA D3D12 validation failed");
                }
            }
        }
        game.Finalize();
        std::ofstream(directory / "fxaa-result.txt") << "PASS: title, stage03, jellyfish; FXAA ON/OFF, exact strength zero, opaque HUD unchanged, no D3D12 errors\n";
        Logger::Finalize();
        return 0;
    } catch (const std::exception& error) {
        std::ofstream(directory / "fxaa-result.txt") << "FAIL: " << error.what();
        if (initialized) { game.Finalize(); }
        Logger::Finalize();
        return 1;
    }
}

int RunTemporalIntegrationTest(bool shouldValidateQuality = false, bool shouldValidateFinalQuality = false)
{
    Logger::Initialize();
    const std::filesystem::path directory = "generated/Captures/ShadowMapTests";
    std::filesystem::create_directories(directory);
    Microsoft::WRL::ComPtr<ID3D12Debug> debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) { debug->EnableDebugLayer(); }
    Game game; bool isInitialized = false;
    try {
        game.Initialize(); isInitialized = true; ShowWindow(WinApp::GetInstance()->GetHwnd(), SW_HIDE);
        auto* renderer = FxaaRenderTest::GetRenderer(game); auto* dx = DirectXCommon::GetInstance();
        auto* temporal = renderer->GetTemporalSuperResolution();
        Microsoft::WRL::ComPtr<ID3D12InfoQueue> info; dx->GetDevice()->QueryInterface(IID_PPV_ARGS(&info));
        if (info) {
            info->ClearStoredMessages(); info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, false);
            info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, false); info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, false);
        }
        TimeManager::GetInstance()->SetTimeScale(0);
#if defined(ENABLE_DEVELOPMENT_TOOLS)
        Require(DevelopmentWebPanelTests::ApplyAction("antialiasing/aaTaa", ""), "TAA development panel command failed");
#else
        renderer->SetTemporalAntiAliasing(true, false);
#endif
        for (uint32_t frame = 0; frame < 40; ++frame) { game.Update(); game.Draw(); }
        Require(temporal->IsActive() && temporal->HasUsedHistory() && temporal->GetOutputTexture() != nullptr,
            "Native temporal AA did not execute/reuse history in the real renderer");
        Require(!renderer->GetDlssSuperResolution()->IsActive(), "DLAA and TAA executed together");
        Require(temporal->GetOutputTexture()->GetDesc().Width == WinApp::kClientWidth, "Native TAA output changed display size");
        auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier); ReadFrame(dx, directory / "taa-title.png");
        auto* camera = Object3dManager::GetInstance()->GetDefaultCamera(); Require(camera != nullptr, "TAA title camera missing");
        camera->ResetMotionHistory(); game.Update(); game.Draw();
        Require(!temporal->HasUsedHistory(), "Real renderer camera cut retained TAA history");
        renderer->SetTemporalAntiAliasing(true, true);
        for (uint32_t frame = 0; frame < 8; ++frame) { game.Update(); game.Draw(); }
        Require(temporal->IsActive() && renderer->GetPostEffectManager()->IsFxaaEnabled(), "TAA + FXAA mode failed");
        TimeManager::GetInstance()->SetTimeScale(1);
        auto scene = std::make_unique<ShadowTestStage>("stage03");
        SceneManager::GetInstance()->SetNextScene(std::make_unique<LoadingScene>(std::move(scene)));
        bool isStageReady = false;
        for (uint32_t frame = 0; frame < 400; ++frame) {
            game.Update(); game.Draw();
            if (SceneManager::GetInstance()->GetShadowSettings().enabled) { isStageReady = true; break; }
        }
        Require(isStageReady, "TAA stage03 loading failed");
        for (uint32_t frame = 0; frame < 12; ++frame) { game.Update(); game.Draw(); }
        Require(temporal->IsActive() && temporal->GetOutputTexture() != nullptr, "Stage geometry/sky failed temporal resolve");
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier); ReadFrame(dx, directory / "taa-stage03.png");
        if (shouldValidateFinalQuality) {
            FxaaRenderTest::HideDebugUi(game);
            std::ofstream finalReport(directory / "final-quality-result.txt");
            TimeManager::GetInstance()->SetTimeScale(0);
            renderer->SetRenderQualityPreset(RenderQualityPreset::Balanced); renderer->SetTemporalAntiAliasing(true, false);
            auto* rayScene = renderer->GetDxrRenderer();
            if (rayScene->IsSupported()) {
                auto settings = rayScene->GetSettings(); settings.isEnabled = true; rayScene->SetSettings(settings);
                auto shadow = renderer->GetDxrShadowRenderer()->GetSettings(); shadow.isEnabled = true; renderer->GetDxrShadowRenderer()->SetSettings(shadow);
                auto reflection = renderer->GetDxrReflectionRenderer()->GetSettings(); reflection.isEnabled = true; renderer->GetDxrReflectionRenderer()->SetSettings(reflection);
                auto indirect = renderer->GetDxrGlobalIlluminationRenderer()->GetSettings(); indirect.isEnabled = true; renderer->GetDxrGlobalIlluminationRenderer()->SetSettings(indirect);
            }
            auto* lights = LightManager::GetInstance();
            const auto kOriginalSun = lights->GetDirectionalLight();
            auto* finalCamera = Object3dManager::GetInstance()->GetDefaultCamera();
            const Vector3 kCameraPosition = finalCamera->GetTranslate(); const Vector3 kCameraRotation = finalCamera->GetRotate();
            for (uint32_t sizeIndex = 0; sizeIndex < 2; ++sizeIndex) {
                renderer->SetLowResolutionRendering(sizeIndex == 1, 960, 540);
                for (uint32_t frame = 0; frame < 36; ++frame) { game.Update(); game.Draw(); }
                for (uint32_t frame = 0; frame < 24; ++frame) {
                    game.Update();
                    Vector3 position = kCameraPosition; position.x += 0.25f * float(frame);
                    Vector3 rotation = kCameraRotation; rotation.y += 0.0005f * float(frame);
                    finalCamera->SetTranslate(position); finalCamera->SetRotate(rotation); finalCamera->Update(); game.Draw();
                    Require(temporal->IsActive() && temporal->HasUsedHistory(), "Smooth camera movement discarded all TAA history");
                }
                finalCamera->ResetMotionHistory(); game.Update(); game.Draw();
                Require(!temporal->HasUsedHistory(), "Camera cut retained TAA history");
                for (uint32_t frame = 0; frame < 8; ++frame) { game.Update(); game.Draw(); }
                for (uint32_t frame = 0; frame < 12; ++frame) {
                    game.Update();
                    float intensity = kOriginalSun.intensity * (1.0f + 0.005f * float(frame + 1));
                    lights->SetDirectional(kOriginalSun.color, kOriginalSun.direction, intensity); game.Draw();
                    Require(temporal->HasUsedHistory(), "Gradual lighting change discarded TAA history every frame");
                }
                for (uint32_t frame = 0; frame < 12; ++frame) {
                    game.Update(); Vector3 direction = kOriginalSun.direction; direction.x += 0.001f * float(frame + 1);
                    lights->SetDirectional(kOriginalSun.color, direction, kOriginalSun.intensity); game.Draw();
                    Require(temporal->HasUsedHistory(), "Gradual sun rotation discarded TAA history");
                }
                game.Update(); Vector3 oppositeDirection = {-kOriginalSun.direction.x, -kOriginalSun.direction.y, -kOriginalSun.direction.z};
                lights->SetDirectional(kOriginalSun.color, oppositeDirection, kOriginalSun.intensity); game.Draw();
                Require(!temporal->HasUsedHistory(), "Abrupt sun rotation retained TAA history");
                lights->SetDirectional(kOriginalSun.color, kOriginalSun.direction, kOriginalSun.intensity);
                for (uint32_t frame = 0; frame < 8; ++frame) { game.Update(); game.Draw(); }
                game.Update(); lights->SetDirectional(kOriginalSun.color, kOriginalSun.direction, kOriginalSun.intensity * 4 + 1); game.Draw();
                Require(!temporal->HasUsedHistory(), "Abrupt sunlight change retained TAA history");
                lights->SetDirectional(kOriginalSun.color, kOriginalSun.direction, kOriginalSun.intensity);
                renderer->SetRenderQualityPreset(RenderQualityPreset::Quality); game.Update(); game.Draw();
                Require(!temporal->HasUsedHistory(), "Quality change retained TAA history");
                renderer->SetRenderQualityPreset(RenderQualityPreset::Balanced);
                for (uint32_t frame = 0; frame < 36; ++frame) { game.Update(); game.Draw(); }
                Require(temporal->HasUsedHistory(), "History did not converge after quality switch");
                barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
                dx->GetCommandList()->ResourceBarrier(1, &barrier);
                std::string captureName = "final-native.png"; if (sizeIndex == 1) { captureName = "final-low.png"; }
                ReadFrame(dx, directory / captureName);
                finalReport << "PASS: size " << renderer->GetSceneRenderWidth() << " camera movement/cut, gradual/abrupt light, quality recovery\n";
            }
            const float kOriginalExposure = SceneManager::GetInstance()->GetSceneExposure();
            SceneManager::GetInstance()->SetSceneExposure(0.5f);
            // Game::Draw presents; populate every swap buffer before reading the current one.
            for (uint32_t frame = 0; frame < dx->GetSwapChainResourcesNum(); ++frame) { game.Update(); game.Draw(); }
            Require(renderer->GetPostEffectManager()->GetCopyImageRenderer()->BeginParameterEdit().Get().toneExposure == 0.5f, "Dark exposure did not reach final parameters");
            Require(temporal->HasUsedHistory(), "Post-TAA exposure change discarded HDR history");
            barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
            dx->GetCommandList()->ResourceBarrier(1, &barrier); auto darkExposure = ReadFrame(dx, directory / "final-exposure-dark.png");
            SceneManager::GetInstance()->SetSceneExposure(2.0f);
            for (uint32_t frame = 0; frame < dx->GetSwapChainResourcesNum(); ++frame) { game.Update(); game.Draw(); }
            Require(renderer->GetPostEffectManager()->GetCopyImageRenderer()->BeginParameterEdit().Get().toneExposure == 2.0f, "Bright exposure did not reach final parameters");
            barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
            dx->GetCommandList()->ResourceBarrier(1, &barrier); auto brightExposure = ReadFrame(dx, directory / "final-exposure-bright.png");
            Require(ChangedPixels(darkExposure, brightExposure) > 1000, "Manual exposure did not change final display");
            SceneManager::GetInstance()->SetSceneExposure(kOriginalExposure);
            auto* autoExposure = renderer->GetPostEffectManager()->GetAutoExposureRenderer(); auto exposureSettings = autoExposure->GetSettings();
            exposureSettings.isEnabled = true; Require(autoExposure->SetSettings(exposureSettings), "Auto exposure activation failed");
            for (uint32_t frame = 0; frame < 8; ++frame) { game.Update(); game.Draw(); }
            Require(autoExposure->GetExposureTexture() != nullptr && autoExposure->GetGpuTimeMs() > 0 && temporal->HasUsedHistory(), "Auto exposure lost HDR temporal integration");
            finalReport << "PASS: manual exposure display change, preserved HDR history, auto exposure GPU integration\n";
            TimeManager::GetInstance()->SetTimeScale(1);
            for (uint32_t frame = 0; frame < 24; ++frame) { game.Update(); game.Draw(); }
            Require(temporal->IsActive() && temporal->GetOutputTexture() != nullptr, "Moving scene lost temporal output");
            Require(renderer->GetPostEffectManager()->GetSceneColorTexture()->GetDesc().Width == 1280
                && renderer->GetPostEffectManager()->GetDepthTexture()->GetDesc().Width == 1280, "Particle composition lost display resolution");
            if (info) {
                for (UINT64 index = 0; index < info->GetNumStoredMessages(); ++index) {
                    SIZE_T size = 0; info->GetMessage(index, nullptr, &size); std::vector<uint8_t> storage(size);
                    auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data()); info->GetMessage(index, message, &size);
                    Require(message->Severity > D3D12_MESSAGE_SEVERITY_ERROR, message->pDescription);
                }
            }
            finalReport << "PASS: moving game, native particle composition, D3D12 validation\n";
            game.Finalize(); Logger::Finalize(); return 0;
        }
        if (shouldValidateQuality) {
            std::ofstream qualityReport(directory / "quality-result.txt");
            std::ofstream measurements(directory / "quality-gpu-times.csv");
            measurements << "preset,width,height,samples,frame_mean_ms,rt_mean_ms,fog_mean_ms\n";
            TimeManager::GetInstance()->SetTimeScale(0);
            auto* rayScene = renderer->GetDxrRenderer();
            bool wasRayEnabled = rayScene->GetSettings().isEnabled;
            bool wasTaaEnabled = temporal->GetSettings().isEnabled;
            Require(!renderer->SetRenderQualityPreset(RenderQualityPreset::Custom), "Custom accepted as preset");
            Require(!renderer->SetRenderQualityPreset(static_cast<RenderQualityPreset>(99)), "Invalid preset accepted");
            renderer->SetLowResolutionRendering(true, 640, 360);
            Require(renderer->SetRenderQualityPreset(RenderQualityPreset::Balanced), "Balanced rejected");
            Require(renderer->IsLowResolutionRenderingEnabled() && temporal->GetSettings().isEnabled == wasTaaEnabled
                && rayScene->GetSettings().isEnabled == wasRayEnabled, "Quality changed feature/resolution switches");
            auto customSettings = renderer->GetDxrReflectionRenderer()->GetSettings(); customSettings.sampleCount = 3;
            renderer->GetDxrReflectionRenderer()->SetSettings(customSettings);
            Require(renderer->GetRenderQualityPreset() == RenderQualityPreset::Custom, "Manual setting still reports preset");
            Require(!renderer->ApplyRecommendedRenderResolution(), "Custom has an invented recommended resolution");
            if (rayScene->IsSupported()) {
                auto raySettings = rayScene->GetSettings(); raySettings.isEnabled = true; rayScene->SetSettings(raySettings);
                auto shadowSettings = renderer->GetDxrShadowRenderer()->GetSettings(); shadowSettings.isEnabled = true;
                renderer->GetDxrShadowRenderer()->SetSettings(shadowSettings);
                auto reflectionSettings = renderer->GetDxrReflectionRenderer()->GetSettings(); reflectionSettings.isEnabled = true;
                renderer->GetDxrReflectionRenderer()->SetSettings(reflectionSettings);
                auto indirectSettings = renderer->GetDxrGlobalIlluminationRenderer()->GetSettings(); indirectSettings.isEnabled = true;
                renderer->GetDxrGlobalIlluminationRenderer()->SetSettings(indirectSettings);
                auto localSettings = renderer->GetDxrLocalShadowRenderer()->GetSettings(); localSettings.isEnabled = true;
                renderer->GetDxrLocalShadowRenderer()->SetSettings(localSettings);
            }
            auto* qualityVolume = renderer->GetPostEffectManager()->GetVolumetricLightRenderer();
            FogVolumeManager* qualityFog = renderer->GetPostEffectManager()->GetFogVolumeManager();
            qualityVolume->SetEnabled(true); qualityFog->SetEnabled(true);
            Require(qualityFog->SetHeightFog(0, 0.003f, 0.02f), "Quality test fog rejected");
            renderer->SetTemporalAntiAliasing(true, false);
            const char* kPresetNames[] = {"quality", "balanced", "performance"};
            const uint32_t kSunSamples[] = {16, 8, 2}; const uint32_t kLightingSamples[] = {8, 4, 1};
            const int32_t kFogSteps[] = {64, 32, 16};
            for (uint32_t profileIndex = 0; profileIndex < 3; ++profileIndex) {
                auto preset = static_cast<RenderQualityPreset>(profileIndex);
                Require(renderer->SetRenderQualityPreset(preset) && renderer->GetRenderQualityPreset() == preset, "Preset roundtrip failed");
                Require(renderer->GetDxrShadowRenderer()->GetSettings().sampleCount == kSunSamples[profileIndex], "Sun sample profile mismatch");
                Require(renderer->GetDxrReflectionRenderer()->GetSettings().sampleCount == kLightingSamples[profileIndex]
                    && renderer->GetDxrGlobalIlluminationRenderer()->GetSettings().sampleCount == kLightingSamples[profileIndex]
                    && renderer->GetDxrLocalShadowRenderer()->GetSettings().sampleCount == kLightingSamples[profileIndex], "Lighting profile mismatch");
                Require(renderer->GetPostEffectManager()->GetVolumetricLightRenderer()->GetParameters().sampleCount == kFogSteps[profileIndex], "Fog quality profile mismatch");
                Require(renderer->GetDxrReflectionRenderer()->GetSettings().shouldTraceMultipleReflections == (profileIndex == 0), "Reflection bounce profile mismatch");
                Require(renderer->ApplyRecommendedRenderResolution(), "Recommended resolution rejected");
                game.Update(); game.Draw();
                Require(!temporal->HasUsedHistory(), "Quality switch retained TAA history");
                if (rayScene->IsSupported()) {
                    Require(renderer->GetDxrShadowRenderer()->HasValidFrame() && renderer->GetDxrReflectionRenderer()->HasValidFrame()
                        && renderer->GetDxrGlobalIlluminationRenderer()->HasValidFrame(), "Preset lost RT output");
                    Require(!renderer->GetDxrReflectionRenderer()->HasUsedHistory(), "Quality switch retained RT history");
                }
                double frameTotalMs = 0, rayTotalMs = 0, fogTotalMs = 0;
                constexpr uint32_t kWarmupFrames = 64; constexpr uint32_t kMeasurementFrames = 16;
                for (uint32_t frame = 0; frame < kWarmupFrames + kMeasurementFrames; ++frame) {
                    game.Update(); game.Draw();
                    if (frame < kWarmupFrames) { continue; }
                    frameTotalMs += renderer->GetFrameGpuTimeMs();
                    auto* shadow = renderer->GetDxrShadowRenderer(); auto* reflection = renderer->GetDxrReflectionRenderer();
                    auto* indirect = renderer->GetDxrGlobalIlluminationRenderer(); auto* local = renderer->GetDxrLocalShadowRenderer();
                    rayTotalMs += shadow->GetTraceGpuTimeMs() + shadow->GetDenoiseGpuTimeMs() + shadow->GetCompositeGpuTimeMs()
                        + reflection->GetTraceGpuTimeMs() + reflection->GetFilterGpuTimeMs() + reflection->GetCompositeGpuTimeMs()
                        + indirect->GetTraceGpuTimeMs() + indirect->GetFilterGpuTimeMs() + indirect->GetCompositeGpuTimeMs()
                        + local->GetTraceGpuTimeMs() + local->GetFilterGpuTimeMs() + local->GetCompositeGpuTimeMs();
                    auto* volume = renderer->GetPostEffectManager()->GetVolumetricLightRenderer();
                    fogTotalMs += volume->GetRaymarchGpuTimeMs() + volume->GetTemporalGpuTimeMs() + volume->GetCompositeGpuTimeMs();
                }
                Require(std::isfinite(frameTotalMs) && frameTotalMs > 0, "Preset GPU timing missing");
                Require(std::isfinite(fogTotalMs) && fogTotalMs > 0 && qualityVolume->HasUsedHistory(), "Fog did not execute during quality comparison");
                Require(renderer->GetSceneRenderWidth() == 1280 || profileIndex == 2, "Quality/balanced not native after recommendation");
                if (profileIndex == 2) { Require(renderer->GetSceneRenderWidth() == 960 && temporal->IsActive(), "Performance recommendation failed"); }
                measurements << kPresetNames[profileIndex] << ',' << renderer->GetSceneRenderWidth() << ',' << renderer->GetSceneRenderHeight()
                    << ',' << kMeasurementFrames << ',' << frameTotalMs / kMeasurementFrames << ',' << rayTotalMs / kMeasurementFrames << ',' << fogTotalMs / kMeasurementFrames << '\n';
                barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
                dx->GetCommandList()->ResourceBarrier(1, &barrier);
                ReadFrame(dx, directory / (std::string("quality-") + kPresetNames[profileIndex] + ".png"));
            }
            if (info) {
                for (UINT64 index = 0; index < info->GetNumStoredMessages(); ++index) {
                    SIZE_T size = 0; info->GetMessage(index, nullptr, &size); std::vector<uint8_t> storage(size);
                    auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data()); info->GetMessage(index, message, &size);
                    Require(message->Severity > D3D12_MESSAGE_SEVERITY_ERROR, message->pDescription);
                }
            }
            qualityReport << "PASS: three presets, manual Custom detection, independent resolution/features, recommended resolution, history reset, actual RT/fog rendering, GPU averages, D3D12 validation\n";
            game.Finalize(); Logger::Finalize(); return 0;
        }
        std::ofstream report(directory / "taa-integration-result.txt");
        report << "native GPU ms=" << temporal->GetGpuTimeMs() << " images bytes=" << temporal->GetAllocationBytes() << '\n';
        TimeManager::GetInstance()->SetTimeScale(0);
        Require(!renderer->SetLowResolutionRendering(true, 959, 540), "Odd input dimensions accepted");
        Require(!renderer->SetLowResolutionRendering(true, 960, 500), "Mismatched aspect accepted");
        Require(renderer->SetLowResolutionRendering(true, 960, 540), "Low resolution settings rejected");
        game.Update(); game.Draw();
        Require(!temporal->HasUsedHistory(), "Render size change retained history");
        for (uint32_t frame = 0; frame < 36; ++frame) { game.Update(); game.Draw(); }
        Require(renderer->GetSceneRenderWidth() == 960 && renderer->GetSceneRenderHeight() == 540, "Low resolution not applied");
        Require(renderer->GetMotionVectorRenderer()->GetTexture()->GetDesc().Width == 960, "Motion is still native resolution");
        Require(renderer->GetMotionVectorRenderer()->GetReprojectionTexture()->GetDesc().Height == 540, "Reprojection is still native resolution");
        Require(temporal->GetSettings().inputWidth == 960 && temporal->HasUsedHistory(), "Low input TAA history failed");
        Require(temporal->GetOutputTexture()->GetDesc().Width == 1280, "Temporal output is not native");
        Require(renderer->GetPostEffectManager()->GetSceneColorTexture()->GetDesc().Width == 1280, "Particle composition is not native");
        Require(renderer->GetPostEffectManager()->GetDepthTexture()->GetDesc().Width == 1280, "Particle depth is not native");
        report << "960x540 + TAA frame GPU ms=" << renderer->GetFrameGpuTimeMs() << " resolve ms=" << temporal->GetGpuTimeMs() << '\n';
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier); ReadFrame(dx, directory / "resolution-75-taa.png");
        renderer->SetAntiAliasing(false, false);
        for (uint32_t frame = 0; frame < 8; ++frame) { game.Update(); game.Draw(); }
        Require(renderer->IsLowResolutionRenderingEnabled() && !temporal->IsActive(), "Low resolution and TAA switches are coupled");
        Require(Object3dManager::GetInstance()->GetDefaultCamera()->GetProjectionJitter().x == 0, "Spatial scaling retained jitter");
        Require(renderer->GetPostEffectManager()->GetSceneColorTexture()->GetDesc().Width == 1280, "Spatial scaling did not return native composition");
        renderer->SetTemporalAntiAliasing(true, false);
        Require(renderer->SetLowResolutionRendering(true, 640, 360), "50 percent settings rejected");
        for (uint32_t frame = 0; frame < 36; ++frame) { game.Update(); game.Draw(); }
        Require(renderer->GetMotionVectorRenderer()->GetTexture()->GetDesc().Width == 640 && temporal->HasUsedHistory(), "50 percent rendering failed");
        report << "640x360 + TAA frame GPU ms=" << renderer->GetFrameGpuTimeMs() << " resolve ms=" << temporal->GetGpuTimeMs() << '\n';
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier); ReadFrame(dx, directory / "resolution-50-taa.png");
        Require(renderer->SetLowResolutionRendering(false), "Native settings rejected");
        game.Update(); game.Draw();
        Require(!temporal->HasUsedHistory() && temporal->IsActive(), "OFF coupled TAA or retained low history");
        Require(renderer->GetMotionVectorRenderer()->GetTexture()->GetDesc().Width == 1280, "OFF did not restore native inputs");
        for (uint32_t frame = 0; frame < 36; ++frame) { game.Update(); game.Draw(); }
        report << "native + TAA frame GPU ms=" << renderer->GetFrameGpuTimeMs() << " resolve ms=" << temporal->GetGpuTimeMs() << '\n';
        auto* rayScene = renderer->GetDxrRenderer();
        if (rayScene->IsSupported()) {
            auto sceneSettings = rayScene->GetSettings(); sceneSettings.isEnabled = true; rayScene->SetSettings(sceneSettings);
            auto shadowSettings = renderer->GetDxrShadowRenderer()->GetSettings(); shadowSettings.isEnabled = true;
            renderer->GetDxrShadowRenderer()->SetSettings(shadowSettings);
            auto reflectionSettings = renderer->GetDxrReflectionRenderer()->GetSettings(); reflectionSettings.isEnabled = true;
            renderer->GetDxrReflectionRenderer()->SetSettings(reflectionSettings);
            auto indirectSettings = renderer->GetDxrGlobalIlluminationRenderer()->GetSettings(); indirectSettings.isEnabled = true;
            renderer->GetDxrGlobalIlluminationRenderer()->SetSettings(indirectSettings);
            const uint32_t kRenderWidths[] = {960, 640, 1280};
            const uint32_t kRenderHeights[] = {540, 360, 720};
            for (uint32_t sizeIndex = 0; sizeIndex < 3; ++sizeIndex) {
                renderer->SetLowResolutionRendering(sizeIndex < 2, kRenderWidths[sizeIndex], kRenderHeights[sizeIndex]);
                for (uint32_t frame = 0; frame < 8; ++frame) { game.Update(); game.Draw(); }
                Require(rayScene->HasValidScene(), "Low resolution lost RT scene");
                Require(renderer->GetDxrShadowRenderer()->HasValidFrame(), "Low resolution lost RT sun shadows");
                Require(renderer->GetDxrShadowRenderer()->GetMaskTexture()->GetDesc().Width == kRenderWidths[sizeIndex], "RT shadow mask did not resize");
                Require(renderer->GetDxrShadowRenderer()->GetDenoisedMaskTexture()->GetDesc().Width == kRenderWidths[sizeIndex], "Shadow denoiser did not resize");
                Require(renderer->GetDxrReflectionRenderer()->HasValidFrame(), "Low resolution lost RT reflections");
                Require(renderer->GetDxrGlobalIlluminationRenderer()->HasValidFrame(), "Low resolution lost RT GI");
                Require(renderer->GetDxrReflectionRenderer()->GetRawTexture()->GetDesc().Width == kRenderWidths[sizeIndex] / 2, "RT reflection trace did not resize");
                Require(renderer->GetDxrGlobalIlluminationRenderer()->GetColorTexture()->GetDesc().Width == kRenderWidths[sizeIndex], "RT GI composition did not resize");
                auto* volume = renderer->GetPostEffectManager()->GetVolumetricLightRenderer();
                Require(volume->GetRawTransmittanceTexture()->GetDesc().Width == kRenderWidths[sizeIndex] / 2, "Fog did not resize");
            }
            report << "PASS: RT scene/sun/denoiser/reflections/GI and fog resize at 75/50/native\n";
        } else { report << "SKIP: DXR unsupported\n"; }
        uint32_t descriptorCount = SrvManager::GetInstance()->GetAllocatedCount();
        for (uint32_t cycle = 0; cycle < 3; ++cycle) {
            renderer->SetLowResolutionRendering(true); game.Update(); game.Draw();
            renderer->SetLowResolutionRendering(false); game.Update(); game.Draw();
        }
        Require(SrvManager::GetInstance()->GetAllocatedCount() == descriptorCount, "Repeated switching leaked descriptors");
        report << "PASS: true low inputs, native particle color/depth, independent low/TAA ON/OFF, size history reset, repeated switching\n";
        renderer->SetAntiAliasing(false, true); game.Update(); game.Draw();
        Require(!temporal->IsActive() && temporal->GetProjectionJitterNdc().x == 0, "FXAA mode retained temporal jitter");
        if (info) {
            for (UINT64 index = 0; index < info->GetNumStoredMessages(); ++index) {
                SIZE_T size = 0; info->GetMessage(index, nullptr, &size); std::vector<uint8_t> storage(size);
                auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data()); info->GetMessage(index, message, &size);
                if (message->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) { throw std::runtime_error(message->pDescription); }
            }
        }
        report << "PASS: title/stage03 renderer integration, native HDR TAA, camera cut, TAA+FXAA, exclusive DLAA, OFF, D3D12 validation\n";
        game.Finalize(); Logger::Finalize(); return 0;
    } catch (const std::exception& error) {
        std::string resultName = "taa-integration-result.txt";
        if (shouldValidateQuality) { resultName = "quality-result.txt"; }
        if (shouldValidateFinalQuality) { resultName = "final-quality-result.txt"; }
        std::ofstream(directory / resultName) << "FAIL: " << error.what();
        if (isInitialized) { game.Finalize(); } Logger::Finalize(); return 1;
    }
}

int RunDlssTest()
{
    Logger::Initialize();
    const std::filesystem::path directory = "generated/Captures/ShadowMapTests";
    std::filesystem::create_directories(directory);
    Microsoft::WRL::ComPtr<ID3D12Debug> debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) { debug->EnableDebugLayer(); }
    Game game;
    bool isInitialized = false;
    try {
        game.Initialize(); isInitialized = true;
        ShowWindow(WinApp::GetInstance()->GetHwnd(), SW_HIDE);
        game.Update(); game.Draw();
        auto* renderer = FxaaRenderTest::GetRenderer(game);
        auto* dlss = renderer->GetDlssSuperResolution();
        auto* dx = DirectXCommon::GetInstance();
        Microsoft::WRL::ComPtr<ID3D12InfoQueue> info;
        dx->GetDevice()->QueryInterface(IID_PPV_ARGS(&info));
        if (info) {
            info->ClearStoredMessages();
            info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, false);
            info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, false);
            info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, false);
        }
        Require(dlss->IsAvailable(), dlss->GetStatus().c_str());
        TimeManager::GetInstance()->SetTimeScale(0);
        dlss->SetEnabled(true);
        for (int frame = 0; frame < 32; ++frame) { game.Update(); game.Draw(); }
        Require(dlss->IsActive() && dlss->GetEvaluationCount() >= 32, "DLSS was enabled but did not execute");
        Require(dlss->GetRenderWidth() == WinApp::kClientWidth && dlss->GetRenderHeight() == WinApp::kClientHeight, "DLAA must preserve native resolution");
        auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier);
        auto enabledFrame = ReadFrame(dx, directory / "dlss-title-enabled.png");
        dlss->SetEnabled(false);
        for (int frame = 0; frame < 3; ++frame) { game.Update(); game.Draw(); }
        Require(!dlss->IsActive(), "DLSS OFF remained active");
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier);
        auto disabledFrame = ReadFrame(dx, directory / "dlss-title-disabled.png");
        Require(ChangedPixels(enabledFrame, disabledFrame) > 100, "DLSS image is indistinguishable from bypass");
        dlss->SetEnabled(true);
        for (int frame = 0; frame < 8; ++frame) { game.Update(); game.Draw(); }
        Require(dlss->IsActive(), "DLSS re-enable failed");
        TimeManager::GetInstance()->SetTimeScale(1.0f);
        auto scene = std::make_unique<ShadowTestStage>("stage03");
        auto* stage = scene.get();
        SceneManager::GetInstance()->SetNextScene(std::make_unique<LoadingScene>(std::move(scene)));
        bool isReady = false;
        for (int frame = 0; frame < 400; ++frame) {
            game.Update(); game.Draw();
            if (SceneManager::GetInstance()->GetShadowSettings().enabled) { isReady = true; break; }
        }
        Require(isReady, "DLSS stage loading failed");
        TimeManager::GetInstance()->SetTimeScale(0.0f);
        for (int view = 0; view < 2; ++view) {
            if (view == 1) { stage->PrepareBossCapture(); dlss->ResetHistory(); }
            for (int frame = 0; frame < 32; ++frame) { game.Update(); game.Draw(); }
            Require(dlss->IsActive(), "DLSS scene transition failed");
            barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
            dx->GetCommandList()->ResourceBarrier(1, &barrier);
            std::string name = "dlss-stage03.png";
            if (view == 1) { name = "dlss-jellyfish.png"; }
            ReadFrame(dx, directory / name);
        }
        stage->PrepareReflectionCapture();
        // Compare SSR at a frozen camera with temporal AA disabled to isolate reflection.
        renderer->SetAntiAliasing(false, false);
        auto* illumination = renderer->GetScreenSpaceGlobalIllumination();
        Require(illumination->IsEnabled(), "SSGI must be enabled in the renderer by default");
#if defined(ENABLE_DEVELOPMENT_TOOLS)
        Require(DevelopmentWebPanelTests::ApplyAction("ssgi/strength", "0.65"), "SSGI web panel strength failed");
        Require(!DevelopmentWebPanelTests::ApplyAction("ssgi/rayCount", "4.5"), "SSGI panel accepted fractional rays");
#endif
        for (int frame = 0; frame < 16; ++frame) { game.Update(); game.Draw(); }
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier);
        auto indirectStageFrame = ReadFrame(dx, directory / "ssgi-stage03-on.png");
        double indirectGpuMs = illumination->GetGpuTimeMs();
        Require(indirectGpuMs > 0 && illumination->HasHistory(), "SSGI renderer timing or history unavailable");
        illumination->SetEnabled(false);
        for (int frame = 0; frame < 4; ++frame) { game.Update(); game.Draw(); }
        Require(!illumination->HasHistory(), "Disabled SSGI retained history");
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier);
        auto noIndirectStageFrame = ReadFrame(dx, directory / "ssgi-stage03-off.png");
        Require(ChangedPixels(indirectStageFrame, noIndirectStageFrame) > 100, "Stage SSGI had no visible effect");
        auto indirectSettings = illumination->GetSettings();
        indirectSettings.isEnabled = true;
        indirectSettings.debugMode = ScreenSpaceGlobalIlluminationDebugMode::IndirectLight;
        Require(illumination->SetSettings(indirectSettings), "SSGI stage debug settings rejected");
        for (int frame = 0; frame < 16; ++frame) { game.Update(); game.Draw(); }
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier);
        auto indirectOnlyStageFrame = ReadFrame(dx, directory / "ssgi-stage03-indirect.png");
        size_t indirectGroundPixels = 0;
        for (size_t pixelY = 390; pixelY < 600; ++pixelY) {
            for (size_t pixelX = 200; pixelX < 1100; ++pixelX) {
                size_t offset = (pixelY * WinApp::kClientWidth + pixelX) * 4;
                if (indirectOnlyStageFrame[offset] > 5 || indirectOnlyStageFrame[offset + 1] > 5 || indirectOnlyStageFrame[offset + 2] > 5) { ++indirectGroundPixels; }
            }
        }
        Require(indirectGroundPixels > 100, "SSGI did not illuminate the actual stage floor");
        std::ofstream(directory / "ssgi-result.txt") << "PASS: stage colored indirect light, default ON, controls, OFF/re-enable, debug view; groundPixels="
            << indirectGroundPixels << "; gpuMs=" << indirectGpuMs << '\n';
        indirectSettings.debugMode = ScreenSpaceGlobalIlluminationDebugMode::None;
        illumination->SetSettings(indirectSettings);
        auto* reflection = renderer->GetScreenSpaceReflection();
        reflection->SetEnabled(true);
        for (int frame = 0; frame < 4; ++frame) { game.Update(); game.Draw(); }
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier);
        auto reflectionFrame = ReadFrame(dx, directory / "ssr-enabled.png");
        double reflectionGpuMs = reflection->GetGpuTimeMs();
        reflection->SetDebugVisible(true);
        for (int frame = 0; frame < 2; ++frame) { game.Update(); game.Draw(); }
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier);
        auto reflectionOnlyFrame = ReadFrame(dx, directory / "ssr-reflection.png");
        size_t reflectionHitPixels = 0;
        // Ground region excludes the animated HUD, reticle and particles.
        for (size_t pixelY = 390; pixelY < 600; ++pixelY) {
            for (size_t pixelX = 200; pixelX < 1100; ++pixelX) {
                size_t pixelOffset = (pixelY * WinApp::kClientWidth + pixelX) * 4;
                if (reflectionOnlyFrame[pixelOffset] > 20 || reflectionOnlyFrame[pixelOffset + 1] > 20 || reflectionOnlyFrame[pixelOffset + 2] > 20) { ++reflectionHitPixels; }
            }
        }
        Require(reflectionHitPixels > 100, "SSR trace found no objects in the floor region");
        reflection->SetDebugVisible(false);
        reflection->SetEnabled(false);
        for (int frame = 0; frame < 4; ++frame) { game.Update(); game.Draw(); }
        barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
        dx->GetCommandList()->ResourceBarrier(1, &barrier);
        auto unreflectedFrame = ReadFrame(dx, directory / "ssr-disabled.png");
        size_t reflectionChangedPixels = ChangedPixels(reflectionFrame, unreflectedFrame);
        Require(reflectionChangedPixels > 100, "SSR produced no visible floor reflection");
        std::ofstream(directory / "ssr-result.txt") << "PASS: changedPixels=" << reflectionChangedPixels << "; reflectionHitPixels=" << reflectionHitPixels << "; traceAndCompositeGpuMs=" << reflectionGpuMs << '\n';
        reflection->SetEnabled(true);
        std::ofstream timingReport(directory / "aa-gpu-times.csv");
        for (uint32_t lightingView = 1; lightingView <= 2; ++lightingView) {
            Require(LightManager::GetInstance()->SetLightingComponents(1, 1, 1, lightingView), "Stage lighting view failed");
            for (int frame = 0; frame < 2; ++frame) { game.Update(); game.Draw(); }
            Require(!reflection->HasHistory(), "Component view retained SSR history");
            Require(!illumination->HasHistory(), "Component view retained SSGI history");
            barrier = CD3DX12_RESOURCE_BARRIER::Transition(dx->GetCurrentBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
            dx->GetCommandList()->ResourceBarrier(1, &barrier);
            std::string name = "lighting-stage03-direct.png";
            if (lightingView == 2) { name = "lighting-stage03-ambient.png"; }
            ReadFrame(dx, directory / name);
        }
        LightManager::GetInstance()->SetLightingComponents(1, 1, 1, 0);
        timingReport << "mode,drawGpuMs,dlaaAndCopyMs,toneMapAndFxaaMs\n";
        for (uint32_t mode = 0; mode < 4; ++mode) {
            bool isDlaaEnabled = (mode & 1) != 0;
            bool isFxaaEnabled = (mode & 2) != 0;
#if defined(ENABLE_DEVELOPMENT_TOOLS)
            const char* kCommands[] = {"aaOff", "aaDlaa", "aaFxaa", "aaBoth"};
            Require(DevelopmentWebPanelTests::ApplyAction(std::string("antialiasing/") + kCommands[mode], ""), "AA development panel command failed");
            Require(!DevelopmentWebPanelTests::ApplyAction("antialiasing/frameGpuMs", "0"), "GPU metric accepted an edit");
#else
            renderer->SetAntiAliasing(isDlaaEnabled, isFxaaEnabled);
#endif
            for (int frame = 0; frame < 64; ++frame) { game.Update(); game.Draw(); }
            Require(dlss->IsEnabled() == isDlaaEnabled && renderer->GetPostEffectManager()->IsFxaaEnabled() == isFxaaEnabled, "AA preset state mismatch");
            Require(renderer->HasGpuTimingSample() && std::isfinite(renderer->GetFrameGpuTimeMs()) && renderer->GetFrameGpuTimeMs() > 0, "Draw GPU timing unavailable");
            if (isDlaaEnabled) { Require(renderer->GetDlaaGpuTimeMs() > 0, "DLAA GPU timing unavailable"); }
            else { Require(renderer->GetDlaaGpuTimeMs() == 0, "Disabled DLAA retained stale timing"); }
            Require(renderer->GetPostEffectManager()->GetFinalPassGpuTimeMs() > 0, "Final pass GPU timing unavailable");
            timingReport << mode << ',' << renderer->GetFrameGpuTimeMs() << ',' << renderer->GetDlaaGpuTimeMs() << ','
                << renderer->GetPostEffectManager()->GetFinalPassGpuTimeMs() << '\n';
#if defined(ENABLE_DEVELOPMENT_TOOLS)
            auto state = renderer->GetDevelopmentState();
            Require(state["warmupFrames"] == 0 && state["averages"][mode]["samples"].get<uint32_t>() >= 32, "AA averages did not warm up");
#endif
        }
        if (info) {
            for (UINT64 index = 0; index < info->GetNumStoredMessages(); ++index) {
                SIZE_T size = 0; info->GetMessage(index, nullptr, &size);
                std::vector<uint8_t> storage(size);
                auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
                info->GetMessage(index, message, &size);
                if (message->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) { Logger::Log(message->pDescription); throw std::runtime_error("DLSS D3D12 validation failed"); }
            }
        }
        std::ofstream(directory / "dlss-result.txt") << "PASS: actual NGX DLAA, " << dlss->GetRenderWidth() << "x" << dlss->GetRenderHeight()
            << " -> " << WinApp::kClientWidth << "x" << WinApp::kClientHeight << "; evaluations=" << dlss->GetEvaluationCount()
            << "; title/stage03/jellyfish, ON/OFF/re-enable, no D3D12 errors\n";
        game.Finalize(); Logger::Finalize(); return 0;
    } catch (const std::exception& error) {
        std::ofstream(directory / "dlss-result.txt") << "FAIL: " << error.what();
        Logger::Log(error.what()); Logger::Flush();
        if (isInitialized) { game.Finalize(); }
        Logger::Finalize(); return 1;
    }
}

int RunSsrValidation();

#include "FullscreenValidationTests.h"

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR commandLine, int)
{
    if (std::string(commandLine).find("--fullscreen") != std::string::npos) { return RunFullscreenIntegrationTest(); }
    if (std::string(commandLine).find("--ssr") != std::string::npos) { return RunSsrValidation(); }
    if (std::string(commandLine).find("--final-quality") != std::string::npos) { return RunTemporalIntegrationTest(false, true); }
    if (std::string(commandLine).find("--quality") != std::string::npos) { return RunTemporalIntegrationTest(true); }
    if (std::string(commandLine).find("--taa") != std::string::npos) { return RunTemporalIntegrationTest(); }
    if (std::string(commandLine).find("--dlss") != std::string::npos) { return RunDlssTest(); }
    if (std::string(commandLine).find("--fxaa") != std::string::npos) { return RunFxaaTest(); }
    if (std::string(commandLine).find("--title") != std::string::npos) { return RunTitleShadowTest(); }
    if (std::string(commandLine).find("--stage01") != std::string::npos) { return RunGameStageShadowTest("stage01"); }
    if (std::string(commandLine).find("--stage02") != std::string::npos) { return RunGameStageShadowTest("stage02"); }
    if (std::string(commandLine).find("--stage04") != std::string::npos) { return RunGameStageShadowTest("stage04"); }
    if (std::string(commandLine).find("--stage") != std::string::npos) { return RunGameStageShadowTest("stage03"); }
    int exitCode = 0;
    bool isVolumetricOnly = std::string(commandLine).find("--volumetric") != std::string::npos;
    try {
        std::filesystem::path directory = "generated/Captures/ShadowMapTests";
        std::filesystem::create_directories(directory);
        Logger::Initialize();
        Microsoft::WRL::ComPtr<ID3D12Debug> debug;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) { debug->EnableDebugLayer(); }
        WinApp::GetInstance()->initialize();
        auto* dx = DirectXCommon::GetInstance();
        dx->Initialize(WinApp::GetInstance());
        SrvManager::GetInstance()->Initialize(dx);
        TextureManager::GetInstance()->Initialize(dx, SrvManager::GetInstance());
        TextureManager::GetInstance()->LoadTexture("resources/Textures/white.png");
        Object3dManager::GetInstance()->Initialize(dx);
        ModelManager::GetInstance()->Initialize(dx);
        Microsoft::WRL::ComPtr<ID3D12InfoQueue> info;
        dx->GetDevice()->QueryInterface(IID_PPV_ARGS(&info));
        if (info) {
            info->ClearStoredMessages();
            info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, false);
            info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, false);
            info->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, false);
        }
        {
            Camera camera;
            camera.Initialize();
            camera.SetFovY(0.7f);
            camera.LookAt({ 0.0f, 40.0f, -95.0f }, { 0.0f, 0.0f, 35.0f });
            camera.Update();
            Object3dManager::GetInstance()->SetDefaultCamera(&camera);
            LightManager::GetInstance()->ApplyLightingPreset(VisualPresetLibrary::GetInstance().GetLighting("stage03"));
            Require(StageCatalog::GetInstance()->Load(), "Stage catalog failed");
            const StageSettings* stage = StageCatalog::GetInstance()->Find("stage03");
            Require(stage != nullptr && stage->shadows.enabled, "Stage03 must enable shadows");
            Require(StageCatalog::GetInstance()->Find("stage01")->shadows.enabled, "Stage01 shadow support regressed");
            ShadowSettings settings = stage->shadows;
            settings.distance = 180.0f;
            ShadowMapRenderer shadows;
            shadows.Initialize(dx, settings.resolution);
            OffscreenRenderer offscreen;
            offscreen.Initialize();
            CopyImageRenderer copy;
            copy.Initialize(dx);
            Object3d floor;
            floor.Initialize(Object3dManager::GetInstance());
            Require(!floor.GetCastShadow() && !floor.GetReceiveShadow(), "Shadow setters must default off");
            floor.SetModel(ModelManager::GetInstance()->CreatePlane("resources/Textures/white.png"));
            floor.SetScale({ 100.0f, 100.0f, 1.0f });
            floor.SetRotate({ std::numbers::pi_v<float> / 2.0f, 0.0f, 0.0f });
            floor.SetMaterial("resources/Shaders/3D/Object3D/StageIceFloor");
            floor.SetColor({ 0.54f, 0.73f, 0.86f, 1.0f });
            floor.SetReceiveShadow(true);
            floor.Update();
            Object3d ice;
            ice.Initialize(Object3dManager::GetInstance());
            ice.SetModel(ModelManager::GetInstance()->Load("Environment/Ice/IceSpike.obj"));
            ice.SetScale({ 10.0f, 18.0f, 10.0f });
            ice.SetTranslate({ -10.0f, 0.0f, 25.0f });
            ice.SetMaterial("resources/Shaders/3D/Object3D/StageIceSpire");
            ice.SetColor({ 0.82f, 0.94f, 1.0f, 1.0f });
            ice.SetShininess(96.0f);
            ice.SetCastShadow(true);
            ice.SetReceiveShadow(true);
            ice.Update();
            if (!isVolumetricOnly) {
            std::vector<uint8_t> images[4];
            const char* names[] = { "enabled.png", "disabled.png", "cast-off.png", "receive-off.png" };
            for (int frame = 0; frame < 4; ++frame) {
                settings.enabled = frame != 1;
                ice.SetCastShadow(frame != 2);
                floor.SetReceiveShadow(frame != 3);
                ice.SetReceiveShadow(frame != 3);
                shadows.Update(camera, LightManager::GetInstance()->GetDirectionalDirection(), settings);
                shadows.BeginShadowPass();
                ice.DrawShadow(shadows);
                shadows.EndShadowPass();
                Object3dManager::GetInstance()->SetShadowRenderer(&shadows);
                TextureManager::GetInstance()->FlushUploads();
                SrvManager::GetInstance()->PreDraw();
                offscreen.PreDraw(dx->GetDSVHandle());
                dx->GetCommandList()->ClearDepthStencilView(dx->GetDSVHandle(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
                Object3dManager::GetInstance()->PreDraw();
                floor.Draw();
                ice.Draw();
                offscreen.PostDraw();
                dx->PreDraw();
                copy.Draw(offscreen.GetSrvHandleGPU(), shadows.GetSrv(), offscreen.GetNormalSrvHandleGPU());
                images[frame] = ReadFrame(dx, directory / names[frame]);
            }
            size_t affected = ChangedPixels(images[0], images[1]);
            Require(affected > 500, "Shadow did not affect enough pixels");
            Require(ChangedPixels(images[1], images[2]) == 0, "CastShadow OFF must remove shadows");
            Require(ChangedPixels(images[1], images[3]) == 0, "ReceiveShadow OFF must remove shadows");
            Logger::Log("Shadow tests: affected pixels=" + std::to_string(affected));
            Object3dManager::GetInstance()->SetShadowRenderer(nullptr);
            // Isolate each receiver to prove both materials respond to real light controls.
            for (int objectIndex = 0; objectIndex < 2; ++objectIndex) {
                std::vector<uint8_t> lightImages[5];
                std::string prefix = "floor-lighting-";
                if (objectIndex == 1) { prefix = "ice-lighting-"; }
                for (int mode = 0; mode < 5; ++mode) {
                    LightManager::GetInstance()->ApplyLightingPreset(VisualPresetLibrary::GetInstance().GetLighting("stage03"));
                    LightManager* lights = LightManager::GetInstance();
                    if (mode >= 1) { lights->SetIntensity(0.0f); }
                    if (mode == 2) { lights->SetAmbientIntensity(0.0f); }
                    if (mode == 3) { lights->SetAmbientColor({ 0.9f, 0.1f, 0.1f }); }
                    if (mode == 4) { lights->SetAmbientColor({ 0.1f, 0.1f, 0.9f }); }
                    SrvManager::GetInstance()->PreDraw();
                    offscreen.PreDraw(dx->GetDSVHandle());
                    dx->GetCommandList()->ClearDepthStencilView(dx->GetDSVHandle(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
                    Object3dManager::GetInstance()->PreDraw();
                    if (objectIndex == 0) { floor.Draw(); }
                    if (objectIndex == 1) { ice.Draw(); }
                    offscreen.PostDraw();
                    dx->PreDraw();
                    copy.Draw(offscreen.GetSrvHandleGPU(), shadows.GetSrv(), offscreen.GetNormalSrvHandleGPU());
                    lightImages[mode] = ReadFrame(dx, directory / (prefix + std::to_string(mode) + ".png"));
                }
                Require(ChangedPixels(lightImages[0], lightImages[1]) > 500, "Directional intensity did not affect material");
                Require(ChangedPixels(lightImages[1], lightImages[2]) > 500, "Ambient intensity did not affect material");
                Require(ChangedPixels(lightImages[3], lightImages[4]) > 500, "Ambient color did not affect material");
                Logger::Log(prefix + "PASS: directional intensity, ambient intensity and ambient color");
            }
            // Verify the actual HDR image path retains distinct radiance above one.
            copy.SetPostEffectType(PostEffectType::ToneMap);
            int highlightValues[3] {};
            const float radiances[] = { 1.0f, 2.0f, 4.0f };
            for (int sample = 0; sample < 3; ++sample) {
                float radiance = radiances[sample];
                offscreen.SetClearColor({ radiance, radiance, radiance, 1.0f });
                SrvManager::GetInstance()->PreDraw();
                offscreen.PreDraw(dx->GetDSVHandle());
                offscreen.PostDraw();
                dx->PreDraw();
                copy.Draw(offscreen.GetSrvHandleGPU(), shadows.GetSrv(), offscreen.GetNormalSrvHandleGPU());
                auto pixels = ReadFrame(dx, directory / ("hdr-radiance-" + std::to_string(sample) + ".png"));
                highlightValues[sample] = pixels[(360 * 1280 + 640) * 4];
            }
            Require(highlightValues[0] < highlightValues[1] && highlightValues[1] < highlightValues[2],
                "HDR highlights above one were clipped before tone mapping");
            Require(highlightValues[2] < 255, "HDR highlight shoulder failed");

            // Compare material roughness/metallic and sky/ground lighting on geometry.
            offscreen.SetClearColor({ 0.04f, 0.04f, 0.04f, 1.0f });
            ice.SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
            ice.SetColor({ 0.50f, 0.60f, 0.70f, 1.0f });
            std::vector<uint8_t> surfaceImages[4];
            for (int mode = 0; mode < 4; ++mode) {
                LightManager::GetInstance()->ApplyLightingPreset(VisualPresetLibrary::GetInstance().GetLighting("stage03"));
                ice.SetSurfaceProperties(0.18f, 0.75f, 1.0f);
                if (mode == 1) { ice.SetSurfaceProperties(0.90f, 0.0f, 0.10f); }
                if (mode >= 2) {
                    // IBL replaces hemisphere diffuse; isolate the fallback being compared.
                    Require(LightManager::GetInstance()->SetEnvironmentLighting(0.0f, 0.0f), "Hemisphere fixture environment setting failed");
                    LightManager::GetInstance()->SetIntensity(0.0f);
                    LightManager::GetInstance()->SetAmbientIntensity(0.65f);
                    LightManager::GetInstance()->SetHemisphereColors({ 1.0f, 0.1f, 0.1f }, { 0.1f, 0.1f, 1.0f });
                    if (mode == 3) {
                        LightManager::GetInstance()->SetHemisphereColors({ 0.1f, 0.1f, 1.0f }, { 1.0f, 0.1f, 0.1f });
                    }
                }
                SrvManager::GetInstance()->PreDraw();
                offscreen.PreDraw(dx->GetDSVHandle());
                dx->GetCommandList()->ClearDepthStencilView(dx->GetDSVHandle(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
                Object3dManager::GetInstance()->PreDraw();
                ice.Draw();
                offscreen.PostDraw();
                dx->PreDraw();
                copy.Draw(offscreen.GetSrvHandleGPU(), shadows.GetSrv(), offscreen.GetNormalSrvHandleGPU());
                surfaceImages[mode] = ReadFrame(dx, directory / ("surface-response-" + std::to_string(mode) + ".png"));
            }
            Require(ChangedPixels(surfaceImages[0], surfaceImages[1]) > 100, "Material response did not change highlights");
            Require(ChangedPixels(surfaceImages[2], surfaceImages[3]) > 500, "Hemisphere colors did not affect surface normals");

            // Verify linear decoding, a visible lighting response and zero-strength equivalence.
            LightManager::GetInstance()->ApplyLightingPreset(VisualPresetLibrary::GetInstance().GetLighting("stage03"));
            std::vector<uint8_t> normalImages[3];
            std::vector<uint8_t> outlineNormalImages[3];
            for (int mode = 0; mode < 3; ++mode) {
                ice.SetNormalMap("");
                if (mode > 0) {
                    ice.SetNormalMap("resources/Textures/Normals/ice_detail.png", 1.0f);
                    const std::string key = "resources/Textures/Normals/ice_detail.png#linear";
                    Require(!DirectX::IsSRGB(TextureManager::GetInstance()->GetMetaData(key).format),
                        "Normal texture was decoded as sRGB");
                    Require(TextureManager::GetInstance()->GetMetaData(key).mipLevels > 1,
                        "Normal texture has no mipmaps");
                }
                if (mode == 2) { ice.SetNormalMapStrength(0.0f); }
                SrvManager::GetInstance()->PreDraw();
                offscreen.PreDraw(dx->GetDSVHandle());
                dx->GetCommandList()->ClearDepthStencilView(dx->GetDSVHandle(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
                Object3dManager::GetInstance()->PreDraw();
                ice.Draw();
                offscreen.PostDraw();
                dx->PreDraw();
                copy.Draw(offscreen.GetSrvHandleGPU(), shadows.GetSrv(), offscreen.GetNormalSrvHandleGPU());
                normalImages[mode] = ReadFrame(dx, directory / ("normal-mapping-" + std::to_string(mode) + ".png"));
                SrvManager::GetInstance()->PreDraw();
                dx->PreDraw();
                copy.Draw(offscreen.GetNormalSrvHandleGPU(), shadows.GetSrv(), offscreen.GetNormalSrvHandleGPU());
                outlineNormalImages[mode] = ReadFrame(dx, directory / ("normal-outline-" + std::to_string(mode) + ".png"));
            }
            Require(ChangedPixels(normalImages[0], normalImages[1]) > 100,
                "Normal mapping did not change surface lighting");
            Require(normalImages[0] == normalImages[2], "Zero-strength normal map changed the image");
            Require(outlineNormalImages[0] == outlineNormalImages[1], "Normal map changed outline normals or depth");
            ice.SetNormalMap("");
            Logger::Log("Normal mapping PASS: linear mipmapped texture, surface lighting and zero-strength equivalence");

            }
            // Restore the common dielectric fixture after material/normal-map comparisons.
            // SSAO must not inherit the previous highly metallic response.
            ice.SetMaterial("resources/Shaders/3D/Object3D/ShadowStandard");
            ice.SetColor({0.82f, 0.94f, 1.0f, 1.0f}); ice.SetSurfaceProperties(0.25f, 0.0f, 0.85f);
            TextureManager::GetInstance()->FlushUploads();
            PostEffectManager post;
            post.Initialize(dx);
            post.SetNormalTextureHandle(offscreen.GetNormalSrvHandleGPU());
            post.SetIndirectTextureHandle(offscreen.GetIndirectSrvHandleGPU());
            post.PostDrawDepth();
            post.SetFxaaEnabled(false);
            if (!isVolumetricOnly) {
            CheckMotionVectors(dx, post, offscreen);
            Logger::Log("HDR bloom test initialized");
            Logger::Flush();
            std::vector<uint8_t> bloomImages[2];
            for (int mode = 0; mode < 2; ++mode) {
                post.GetBloomRenderer()->BeginParameterEdit().Get().isEnabled = mode;
                SrvManager::GetInstance()->PreDraw();
                offscreen.SetClearColor({ 0.0f, 0.0f, 0.0f, 1.0f });
                offscreen.PreDraw(dx->GetDSVHandle());
                D3D12_RECT brightRectangle { 600, 300, 680, 420 };
                const float brightColor[] = { 4.0f, 2.0f, 0.5f, 1.0f };
                dx->GetCommandList()->ClearRenderTargetView(dx->GetRTVHandle(2), brightColor, 1, &brightRectangle);
                offscreen.PostDraw();
                dx->PreDraw();
                post.Apply(nullptr, offscreen.GetSrvHandleGPU());
                bloomImages[mode] = ReadFrame(dx, directory / ("bloom-halo-" + std::to_string(mode) + ".png"));
            }
            const size_t haloPixel = (360 * 1280 + 596) * 4;
            Require(bloomImages[1][haloPixel] > bloomImages[0][haloPixel] + 5,
                "HDR bloom did not spread outside the emissive surface");
            const size_t verticalHaloPixel = (296 * 1280 + 640) * 4;
            Require(bloomImages[1][verticalHaloPixel] > bloomImages[0][verticalHaloPixel] + 5,
                "HDR bloom did not spread vertically");
            }
            auto* volume = post.GetVolumetricLightRenderer();
            FogVolumeManager* fogVolumeManager = post.GetFogVolumeManager();
            volume->SetTemporalEnabled(false);
            Require(volume->IsReady(), "Volumetric light initialization failed");
            VolumetricLightRenderer uninitializedVolume;
            Require(!uninitializedVolume.Generate({}, true), "Uninitialized volume renderer should skip safely");
            ShadowMapRenderer uninitializedShadow;
            volume->SetFrameInputs(&camera, &uninitializedShadow);
            Require(!volume->HasValidFrameInputs(), "Uninitialized shadow was accepted");
            // Moving-camera regression: translated matrix precision must never toggle the effect.
            Camera movingCamera;
            movingCamera.Initialize(); movingCamera.SetFovY(0.45f);
            const float cameraDistances[] = { 100.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
            ShadowSettings movingSettings = settings; movingSettings.enabled = true;
            shadows.Update(camera, LightManager::GetInstance()->GetDirectionalDirection(), movingSettings);
            shadows.BeginShadowPass(); shadows.EndShadowPass();
            for (float distance : cameraDistances) {
                for (int frame = 0; frame < 240; ++frame) {
                    movingCamera.SetTranslate({ 0.0f, 40.0f, distance + frame * 0.25f });
                    movingCamera.SetRotate({ 0.2f, 0.0f, 0.0f }); movingCamera.Update();
                    volume->SetFrameInputs(&movingCamera, &shadows);
                    Require(volume->HasValidFrameInputs(), "Moving camera falsely disabled volumetric light");
                }
            }
            Logger::Log("Volumetric camera regression PASS: 1440 frames, positions 100 through 10000, no false safety toggles");
            volume->SetFogDensity(std::numeric_limits<float>::quiet_NaN());
            volume->SetLightIntensity(std::numeric_limits<float>::infinity());
            volume->SetSampleCount(100000);
            Require(volume->GetParameters().fogDensity == 0.0f && volume->GetParameters().lightIntensity == 0.0f &&
                volume->GetParameters().sampleCount == 64, "Unsafe volume parameters were accepted");
            LightManager::GetInstance()->ApplyLightingPreset(VisualPresetLibrary::GetInstance().GetLighting("stage03"));
            ice.SetCastShadow(true);
            floor.SetReceiveShadow(false);
            ice.SetReceiveShadow(false);
            settings.enabled = true;
            Camera outsideCamera;
            outsideCamera.Initialize(); outsideCamera.SetFovY(0.7f);
            outsideCamera.LookAt({ 1000.0f, 40.0f, -95.0f }, { 1000.0f, 0.0f, 35.0f });
            outsideCamera.Update();
            Camera singularCamera;
            singularCamera.Initialize(); singularCamera.SetScale({ 0.0f, 0.0f, 0.0f }); singularCamera.Update();
            std::vector<uint8_t> volumeImages[13];
            for (int mode = 0; mode < 13; ++mode) {
                volume->SetEnabled(mode != 0);
                volume->SetFogDensity(0.006f);
                volume->SetLightIntensity(0.8f);
                volume->SetSampleCount(32);
                if (mode == 6) { volume->SetFogDensity(0.0f); }
                if (mode == 7) { volume->SetLightIntensity(0.0f); }
                if (mode == 9) { volume->SetLightIntensity(std::numeric_limits<float>::quiet_NaN()); }
                settings.enabled = mode != 2;
                shadows.Update(camera, LightManager::GetInstance()->GetDirectionalDirection(), settings);
                Require(!shadows.IsReadyForSampling(), "Shadow update did not invalidate the old frame");
                shadows.BeginShadowPass();
                if (mode != 10) { ice.DrawShadow(shadows); }
                shadows.EndShadowPass();
                if (mode == 3) { volume->SetFrameInputs(nullptr, &shadows); }
                else if (mode == 4) { volume->SetFrameInputs(&camera, &uninitializedShadow); }
                else if (mode == 8) { volume->SetFrameInputs(&camera, nullptr); }
                else if (mode == 11) {
                    volume->SetFrameInputs(&outsideCamera, &shadows);
                    Require(volume->HasValidFrameInputs(), "Outside-volume camera should pass CPU validation");
                }
                else if (mode == 12) {
                    volume->SetFrameInputs(&singularCamera, &shadows);
                    Require(!volume->HasValidFrameInputs(), "Singular camera was accepted");
                }
                else { volume->SetFrameInputs(&camera, &shadows); }
                SrvManager::GetInstance()->PreDraw();
                offscreen.SetClearColor({ 0.04f, 0.04f, 0.04f, 1.0f });
                post.PreDrawDepth();
                offscreen.PreDraw(post.GetDepthDSVHandle());
                Object3dManager::GetInstance()->PreDraw();
                floor.Draw(); ice.Draw();
                offscreen.PostDraw(); post.PostDrawDepth();
                if (mode == 5) {
                    Require(!volume->Generate(shadows.GetSrv(), false), "Missing depth readiness was ignored");
                }
                dx->PreDraw();
                post.GetBloomRenderer()->BeginParameterEdit().Get().isEnabled = 0;
                post.Apply(nullptr, offscreen.GetSrvHandleGPU());
                volumeImages[mode] = ReadFrame(dx, directory / ("volumetric-safety-" + std::to_string(mode) + ".png"));
            }
            Require(ChangedPixels(volumeImages[0], volumeImages[1]) > 1000, "Volumetric lighting did not affect the image");
            for (int mode = 2; mode < 10; ++mode) {
                Require(volumeImages[0] == volumeImages[mode], "Volumetric safety fallback changed the base image");
            }
            Require(ChangedPixels(volumeImages[1], volumeImages[10]) > 20, "Shadow casters did not block volumetric light");
            Require(volumeImages[0] == volumeImages[11], "Light leaked outside the shadow camera volume");
            Require(volumeImages[0] == volumeImages[12], "Singular camera fallback changed the image");
            Require(!volume->Generate(shadows.GetSrv(), true), "Consumed frame inputs were reused");

            FogVolumeSettings testFog;
            testFog.isEnabled = true;
            testFog.center = { 0.0f, 0.0f, 35.0f };
            testFog.radius = 40.0f;
            testFog.halfExtents = { 40.0f, 20.0f, 40.0f };
            testFog.density = 0.025f;
            testFog.edgeSoftness = 10.0f;
            Require(fogVolumeManager->SetVolume(0, testFog), "Valid fog volume was rejected");
            FogVolumeSettings invalidFog = testFog;
            invalidFog.density = std::numeric_limits<float>::quiet_NaN();
            Require(!fogVolumeManager->SetVolume(0, invalidFog), "NaN fog density was accepted");
            invalidFog = testFog; invalidFog.radius = 0.0f;
            Require(!fogVolumeManager->SetVolume(0, invalidFog), "Zero fog radius was accepted");
            Require(!fogVolumeManager->SetVolume(8, testFog), "Fog volume limit was ignored");
            Require(!fogVolumeManager->SetNoiseParameters(0.0f, 0.5f, {}), "Zero noise scale was accepted");
            Require(!fogVolumeManager->SetHeightFog(0.0f, -1.0f, 0.1f), "Negative height fog was accepted");
            Require(!fogVolumeManager->SetColor({ std::numeric_limits<float>::infinity(), 0.0f, 0.0f }), "Infinite fog color was accepted");
            std::vector<uint8_t> localFogImages[11];
            for (int mode = 0; mode < 11; ++mode) {
                fogVolumeManager->Reset();
                volume->SetEnabled(true);
                volume->SetFogDensity(0.0f);
                volume->SetLightIntensity(0.0f);
                fogVolumeManager->SetEnabled(mode != 0 && mode != 8);
                FogVolumeSettings settingsFog = testFog;
                if (mode == 2) { settingsFog.shape = FogVolumeShape::Box; }
                if (mode == 3) { settingsFog.center.x = 1000.0f; }
                if (mode == 9) { settingsFog.center = camera.GetTranslate(); settingsFog.radius = 60.0f; }
                Require(fogVolumeManager->SetVolume(0, settingsFog), "Fog volume setup failed");
                if (mode == 5 || mode == 6) { Require(fogVolumeManager->SetNoiseParameters(0.1f, 0.8f, {}), "Noise setup failed"); }
                if (mode == 7) { volume->SetLightIntensity(0.35f); }
                if (mode == 10) {
                    fogVolumeManager->ClearVolumes();
                    Require(fogVolumeManager->SetHeightFog(0.0f, 0.025f, 0.1f), "Height fog setup failed");
                }
                if (mode == 4) { volume->SetFrameInputs(&camera, nullptr); }
                else { volume->SetFrameInputs(&camera, &shadows); }
                if (mode == 4) { Require(volume->HasValidFrameInputs(), "Local fog required shadow resources"); }
                SrvManager::GetInstance()->PreDraw();
                post.PreDrawDepth();
                offscreen.PreDraw(post.GetDepthDSVHandle());
                Object3dManager::GetInstance()->PreDraw(); floor.Draw(); ice.Draw();
                offscreen.PostDraw(); post.PostDrawDepth();
                dx->PreDraw();
                post.Apply(nullptr, offscreen.GetSrvHandleGPU());
                localFogImages[mode] = ReadFrame(dx, directory / ("local-fog-" + std::to_string(mode) + ".png"));
            }
            Require(ChangedPixels(localFogImages[0], localFogImages[1]) > 500, "Sphere fog did not affect the image");
            Require(ChangedPixels(localFogImages[1], localFogImages[2]) > 100, "Sphere and box fog produced identical images");
            Require(localFogImages[0] == localFogImages[3], "Distant local fog affected the image");
            Require(localFogImages[1] == localFogImages[4], "Missing shadow changed ambient fog");
            Require(ChangedPixels(localFogImages[1], localFogImages[5]) > 100, "Noise did not modulate fog");
            Require(localFogImages[5] == localFogImages[6], "Static fog noise flickered");
            Require(ChangedPixels(localFogImages[1], localFogImages[7]) > 100, "Fog did not scatter sunlight");
            Require(localFogImages[0] == localFogImages[8], "Reset fog changed the base image");
            Require(ChangedPixels(localFogImages[0], localFogImages[9]) > 500, "Camera inside fog failed");
            Require(ChangedPixels(localFogImages[0], localFogImages[10]) > 500, "Height fog did not affect the image");
            fogVolumeManager->Reset();
            Require(!fogVolumeManager->GetParameters().isEnabled && !fogVolumeManager->GetVolumes()[0].isEnabled, "Local fog reset retained settings");
            Logger::Log("Local fog PASS: sphere, box, height, noise, stable frames, camera inside, shadow fallback, invalid settings and reset");
            // 霧の内側では、後処理の輪郭線も背景と一緒に減衰することを画像で確認する。
            SceneManager* outlineSceneManager = SceneManager::GetInstance();
            const std::vector<PostEffectInfo> previousPostEffects = outlineSceneManager->GetPostEffects();
            outlineSceneManager->ClearPostEffects();
            outlineSceneManager->AddPostEffect(PostEffectType::DepthOutline);
            post.UpdateCameraInputs(&camera);
            FogVolumeSettings outlineFog;
            outlineFog.isEnabled = true;
            outlineFog.center = camera.GetTranslate();
            outlineFog.radius = 1000.0f;
            outlineFog.density = 0.05f;
            outlineFog.edgeSoftness = 1.0f;
            std::vector<uint8_t> fogOutlineImages[4];
            for (int mode = 0; mode < 4; ++mode) {
                fogVolumeManager->Reset();
                fogVolumeManager->SetEnabled(mode >= 2);
                Require(fogVolumeManager->SetVolume(0, outlineFog), "Outline fog fixture was rejected");
                outlineSceneManager->SetPostEffectEnabled(PostEffectType::DepthOutline, mode % 2 == 1);
                volume->SetFrameInputs(&camera, &shadows);
                SrvManager::GetInstance()->PreDraw();
                post.PreDrawDepth();
                offscreen.PreDraw(post.GetDepthDSVHandle());
                Object3dManager::GetInstance()->PreDraw(); floor.Draw(); ice.Draw();
                offscreen.PostDraw(); post.PostDrawDepth();
                dx->PreDraw();
                post.Apply(outlineSceneManager, offscreen.GetSrvHandleGPU());
                fogOutlineImages[mode] = ReadFrame(dx, directory / ("fog-outline-" + std::to_string(mode) + ".png"));
            }
            const size_t clearOutlinePixels = ChangedPixels(fogOutlineImages[0], fogOutlineImages[1]);
            const size_t fogOutlinePixels = ChangedPixels(fogOutlineImages[2], fogOutlineImages[3]);
            Require(clearOutlinePixels > 100, "Outline fixture did not produce visible edges without fog");
            Require(fogOutlinePixels < clearOutlinePixels / 2, "Dense fog did not attenuate post-process outlines");
            outlineSceneManager->ApplyPostEffectChain(previousPostEffects);
            fogVolumeManager->Reset();
            Logger::Log("Fog outline PASS: post-process edges fade inside dense volumetric fog");
            FogPreset fogPreset;
            fogPreset.parameters.isEnabled = true;
            fogPreset.parameters.color = { 0.4f, 0.5f, 0.6f };
            fogPreset.volumes[0] = testFog;
            Require(fogVolumeManager->ApplyPreset(fogPreset), "Valid generic fog preset was rejected");
            fogPreset.parameters.color = { 0.8f, 0.7f, 0.6f };
            fogPreset.volumes[7].edgeSoftness = -1.0f;
            Require(!fogVolumeManager->ApplyPreset(fogPreset), "Invalid generic fog preset was accepted");
            Require(fogVolumeManager->GetParameters().color.x == 0.4f &&
                fogVolumeManager->GetVolumes()[0].density == testFog.density,
                "Invalid preset partially changed active fog settings");
            Require(fogVolumeManager->ApplyPreset(FogPreset {}), "Empty fog preset was rejected");
            Require(!fogVolumeManager->GetParameters().isEnabled && !fogVolumeManager->GetVolumes()[0].isEnabled,
                "Empty preset retained previous fog volumes");
            volume->SetFrameInputs(&camera, &shadows);
            Require(volume->HasValidFrameInputs(), "Separated fog renderer did not accept frame inputs");
            fogVolumeManager->Reset();
            Require(!volume->HasValidFrameInputs(), "Fog reset retained renderer frame inputs");
            Require(!volume->HasObjectFogData(), "Fog reset retained transparent object fog data");
            Require(!volume->Generate({}, true), "Fog reset generated stale frame constants");
            SceneManager* sceneManager = SceneManager::GetInstance();
            RadialBlurSettings invalidBlur;
            invalidBlur.width = std::numeric_limits<float>::quiet_NaN();
            Require(!sceneManager->SetRadialBlurSettings(invalidBlur), "Invalid generic radial blur was accepted");
            ShadowMaterialSettings invalidShadowMaterial;
            invalidShadowMaterial.boundsPadding = -1.0f;
            Require(!ice.SetShadowMaterial(invalidShadowMaterial), "Invalid shadow bounds padding was accepted");
            Require(VisualPresetLibrary::GetInstance().GetLighting("unknown-preset").intensity ==
                VisualPresetLibrary::GetInstance().GetLighting("default").intensity,
                "Unknown lighting preset did not use the data fallback");
            std::vector<uint8_t> customEffectImages[2];
            sceneManager->SetPostEffectType(PostEffectType::ArchiveAtmosphere);
            for (int mode = 0; mode < 2; ++mode) {
                sceneManager->SetPostEffectParameters(PostEffectType::ArchiveAtmosphere,
                    { 16.5f, 2.3f, static_cast<float>(mode) });
                volume->SetEnabled(false);
                SrvManager::GetInstance()->PreDraw();
                post.PreDrawDepth(); offscreen.PreDraw(post.GetDepthDSVHandle());
                Object3dManager::GetInstance()->PreDraw(); floor.Draw(); ice.Draw();
                offscreen.PostDraw(); post.PostDrawDepth();
                dx->PreDraw(); post.Apply(sceneManager, offscreen.GetSrvHandleGPU());
                customEffectImages[mode] = ReadFrame(dx, directory / ("custom-effect-" + std::to_string(mode) + ".png"));
            }
            Require(ChangedPixels(customEffectImages[0], customEffectImages[1]) > 100,
                "Generic effect parameters did not reach the shader");
            sceneManager->ClearPostEffects();
            sceneManager->SetPostEffectParameters(PostEffectType::ArchiveAtmosphere, { 16.5f, 2.3f, 0.0f });

            auto* lights = LightManager::GetInstance();
            lights->ClearDynamicPointLights(); lights->ClearDynamicSpotLights();
            const PointLightHandle stalePoint = lights->AddPointLight({1,1,1,1}, {0,40,0}, 1.0f, 220.0f, 2.0f);
            Require(stalePoint != kInvalidPointLightHandle, "Point light registration failed");
            Require(lights->RemovePointLight(stalePoint), "Point removal failed");
            const PointLightHandle pointHandle = lights->AddPointLight({0.65f,0.85f,1,1}, {35,40,-10}, 2.0f, 220.0f, 2.0f);
            Require(!lights->SetPointLightIntensity(stalePoint, 10.0f), "Stale point handle modified reused slot");
            const SpotLightHandle spotHandle = lights->AddSpotLight({1,0.8f,0.6f,1}, {-20,65,-20}, {0.2f,-0.8f,0.6f}, 2.0f, 220.0f, 2.0f, 0.65f);
            Require(spotHandle != kInvalidSpotLightHandle, "Spot light registration failed");
            Require(!lights->SetSpotLightDirection(spotHandle, {}), "Zero spot direction was accepted");
            Require(!lights->SetPointLightRadius(pointHandle, std::numeric_limits<float>::quiet_NaN()), "NaN point radius was accepted");
            Require(lights->AddSpotLight({1,1,1,1}, {}, {}, 1.0f, 100.0f, 1.0f, 0.7f) == kInvalidSpotLightHandle, "Invalid spotlight was registered");
            LocalShadowRenderer localShadows;
            Require(localShadows.Initialize(dx), "Local shadow initialization failed");
            D3D12_QUERY_HEAP_DESC localQueryDesc {};
            localQueryDesc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP; localQueryDesc.Count = 2;
            Microsoft::WRL::ComPtr<ID3D12QueryHeap> localQuery;
            Require(SUCCEEDED(dx->GetDevice()->CreateQueryHeap(&localQueryDesc, IID_PPV_ARGS(&localQuery))), "Local light GPU timer failed");
            D3D12_HEAP_PROPERTIES localTimerHeap {}; localTimerHeap.Type = D3D12_HEAP_TYPE_READBACK;
            auto localTimerDesc = CD3DX12_RESOURCE_DESC::Buffer(sizeof(UINT64) * 2);
            Microsoft::WRL::ComPtr<ID3D12Resource> localTimer;
            Require(SUCCEEDED(dx->GetDevice()->CreateCommittedResource(&localTimerHeap, D3D12_HEAP_FLAG_NONE, &localTimerDesc,
                D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&localTimer))), "Local timer allocation failed");
            UINT64 localFrequency = 0;
            Require(SUCCEEDED(dx->GetCommandQueue()->GetTimestampFrequency(&localFrequency)), "Local timer frequency failed");
            double localAverages[6] {};
            std::vector<uint8_t> localLightImages[6];
            floor.SetReceiveShadow(true); ice.SetReceiveShadow(true);
            for (int mode = 0; mode < 6; ++mode) {
                lights->SetPointLightIntensity(pointHandle, 0.0f);
                lights->SetSpotLightIntensity(spotHandle, 0.0f);
                lights->SetPointLightShadowEnabled(pointHandle, false);
                lights->SetSpotLightShadowEnabled(spotHandle, false);
                if (mode == 1 || mode == 2 || mode == 5) { lights->SetPointLightIntensity(pointHandle, 2.0f); }
                if (mode == 3 || mode == 4 || mode == 5) { lights->SetSpotLightIntensity(spotHandle, 2.0f); }
                if (mode == 2 || mode == 5) { lights->SetPointLightShadowEnabled(pointHandle, true); }
                if (mode == 4 || mode == 5) { lights->SetSpotLightShadowEnabled(spotHandle, true); }
                for (int sampleIndex = 0; sampleIndex < 24; ++sampleIndex) {
                dx->GetCommandList()->EndQuery(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0);
                localShadows.Prepare(*lights);
                Require(!localShadows.HasValidFrame(), "Local shadow prepare retained old frame");
                uint32_t expectedPasses = 0;
                if (mode == 2) { expectedPasses = 6; }
                if (mode == 4) { expectedPasses = 1; }
                if (mode == 5) { expectedPasses = 7; }
                Require(localShadows.GetPassCount() == expectedPasses, "Local shadow pass count is incorrect");
                for (uint32_t passIndex = 0; passIndex < localShadows.GetPassCount(); ++passIndex) {
                    auto& pass = localShadows.GetPass(passIndex);
                    pass.BeginShadowPass(); floor.DrawShadow(pass); ice.DrawShadow(pass); pass.EndShadowPass();
                }
                localShadows.Finish();
                Object3dManager::GetInstance()->SetLocalShadowRenderer(&localShadows);
                volume->SetEnabled(false);
                SrvManager::GetInstance()->PreDraw();
                post.PreDrawDepth(); offscreen.PreDraw(post.GetDepthDSVHandle());
                Object3dManager::GetInstance()->PreDraw(); floor.Draw(); ice.Draw();
                offscreen.PostDraw(); post.PostDrawDepth(); dx->PreDraw();
                post.Apply(nullptr, offscreen.GetSrvHandleGPU());
                dx->GetCommandList()->EndQuery(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 1);
                dx->GetCommandList()->ResolveQueryData(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, 2, localTimer.Get(), 0);
                if (sampleIndex == 23) { localLightImages[mode] = ReadFrame(dx, directory / ("local-light-" + std::to_string(mode) + ".png")); }
                else { dx->PostDraw(); }
                UINT64* localTicks = nullptr;
                D3D12_RANGE timerReadRange { 0, sizeof(UINT64) * 2 };
                Require(SUCCEEDED(localTimer->Map(0, &timerReadRange, reinterpret_cast<void**>(&localTicks))), "Local timer map failed");
                if (sampleIndex >= 4) { localAverages[mode] += double(localTicks[1] - localTicks[0]) * 1000.0 / double(localFrequency) / 20.0; }
                D3D12_RANGE noTimerWrites { 0, 0 }; localTimer->Unmap(0, &noTimerWrites);
                }

            }
            std::ofstream(directory / "local-light-differences.txt") << "Point shadow pixels: " << ChangedPixels(localLightImages[1], localLightImages[2])
                << "\nSpot shadow pixels: " << ChangedPixels(localLightImages[3], localLightImages[4]) << "\n";
            Require(ChangedPixels(localLightImages[0], localLightImages[1]) > 100, "Point light did not illuminate materials");
            Require(ChangedPixels(localLightImages[1], localLightImages[2]) > 20, "Point light shadow did not occlude light");
            Require(ChangedPixels(localLightImages[0], localLightImages[3]) > 100, "Spot light did not illuminate materials");
            Require(ChangedPixels(localLightImages[3], localLightImages[4]) > 20, "Spot light shadow did not occlude light");
            Require(ChangedPixels(localLightImages[4], localLightImages[5]) > 100, "Multiple local lights did not combine");
            Object3dManager::GetInstance()->SetLocalShadowRenderer(nullptr);
            lights->ClearDynamicPointLights(); lights->ClearDynamicSpotLights();
            Require(!lights->SetPointLightIntensity(pointHandle, 2.0f), "Cleared light handle remained valid");
            Require(!lights->SetSpotLightVolumetricEnabled(spotHandle, true), "Stale spot handle enabled fog scattering");
            const SpotLightHandle fogSpotHandle = lights->AddSpotLight(
                { 1.0f, 0.8f, 0.6f, 1.0f }, { -20.0f, 65.0f, -20.0f },
                { 0.2f, -0.8f, 0.6f }, 4.0f, 220.0f, 2.0f, 0.65f);
            Require(fogSpotHandle != kInvalidSpotLightHandle, "Fog spot registration failed");
            volume->SetEnabled(true);
            fogVolumeManager->Reset();
            fogVolumeManager->SetEnabled(true);
            volume->SetLightIntensity(0.35f);
            volume->SetSampleCount(32);
            FogVolumeSettings spotFog = testFog;
            spotFog.radius = 65.0f;
            spotFog.center = { 0.0f, 20.0f, 25.0f };
            spotFog.density = 0.006f;
            fogVolumeManager->SetVolume(0, spotFog);
            std::vector<uint8_t> spotFogImages[5];
            double spotFogAveragesMs[5] {};
            for (int mode = 0; mode < 5; ++mode) {
                for (int sampleIndex = 0; sampleIndex < 24; ++sampleIndex) {
                    lights->SetSpotLightShadowEnabled(fogSpotHandle, true);
                    localShadows.Prepare(*lights);
                    for (uint32_t passIndex = 0; passIndex < localShadows.GetPassCount(); ++passIndex) {
                        ShadowMapRenderer& pass = localShadows.GetPass(passIndex);
                        pass.BeginShadowPass(); ice.DrawShadow(pass); pass.EndShadowPass();
                    }
                    localShadows.Finish();
                    SrvManager::GetInstance()->PreDraw();
                    post.PreDrawDepth(); offscreen.PreDraw(post.GetDepthDSVHandle());
                    Object3dManager::GetInstance()->PreDraw(); floor.Draw(); ice.Draw();
                    offscreen.PostDraw(); post.PostDrawDepth();
                    lights->SetSpotLightVolumetricEnabled(fogSpotHandle, mode != 0);
                    if (mode == 1) { lights->SetSpotLightShadowEnabled(fogSpotHandle, false); }
                    const LocalShadowRenderer* fogShadows = &localShadows;
                    if (mode == 3) { fogShadows = nullptr; }
                    if (mode == 4) { localShadows.Prepare(*lights); }
                    volume->SetFrameInputs(&camera, nullptr, fogShadows);
                    dx->PreDraw();
                    dx->GetCommandList()->EndQuery(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0);
                    post.Apply(nullptr, offscreen.GetSrvHandleGPU());
                    dx->GetCommandList()->EndQuery(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 1);
                    dx->GetCommandList()->ResolveQueryData(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, 2, localTimer.Get(), 0);
                    if (sampleIndex == 23) {
                        spotFogImages[mode] = ReadFrame(dx, directory / ("spot-fog-" + std::to_string(mode) + ".png"));
                    } else { dx->PostDraw(); }
                    UINT64* ticks = nullptr;
                    D3D12_RANGE readRange { 0, sizeof(UINT64) * 2 };
                    Require(SUCCEEDED(localTimer->Map(0, &readRange, reinterpret_cast<void**>(&ticks))), "Spot fog timer map failed");
                    if (sampleIndex >= 4) {
                        spotFogAveragesMs[mode] += double(ticks[1] - ticks[0]) * 1000.0 / double(localFrequency) / 20.0;
                    }
                    D3D12_RANGE noWrites { 0, 0 }; localTimer->Unmap(0, &noWrites);
                }
            }
            Require(ChangedPixels(spotFogImages[0], spotFogImages[1]) > 100, "Spotlight fog produced no light");
            Require(ChangedPixels(spotFogImages[1], spotFogImages[2]) > 20, "Spotlight fog ignored occluders");
            Require(spotFogImages[0] == spotFogImages[3], "Missing local shadow leaked fog light");
            Require(spotFogImages[0] == spotFogImages[4], "Incomplete local shadow reused a previous frame");
            std::ofstream spotFogTimingFile(directory / "spot-fog-timing.txt");
            spotFogTimingFile << "1280x720, half-resolution, 32 samples, 20 measured frames; post processing only\n";
            for (int mode = 0; mode < 5; ++mode) {
                spotFogTimingFile << "Mode " << mode << " ms: " << spotFogAveragesMs[mode] << "\n";
            }
            spotFogTimingFile << "Added shadowed spot ms: " << spotFogAveragesMs[2] - spotFogAveragesMs[0] << "\n";
            lights->ClearDynamicSpotLights();
            fogVolumeManager->Reset();
            Logger::Log("Spot fog PASS: scattering ON/OFF, shadow occlusion, missing/incomplete shadows, stale handles");
            std::ofstream localTimingFile(directory / "local-light-timing.txt");
            localTimingFile << "1280x720, 512 shadow faces, debug layer enabled, 20 samples; shadow passes + geometry + post processing\n";
            for (int mode = 0; mode < 6; ++mode) { localTimingFile << "Mode " << mode << " ms: " << localAverages[mode] << "\n"; }
            Logger::Log("Local lights PASS: point/spot lighting, six point shadow faces, spotlight shadow, combined lights, generation handles and validation");

            // ④〜⑥：画像比較で接触影、散乱、環境光とライトの欠落を確認する。
            const Vector4 originalEnvironment = lights->GetEnvironmentLighting();
            const Vector4 originalAtmosphere = lights->GetAtmosphereSettings();
            Require(!post.SetSsao(true, std::numeric_limits<float>::quiet_NaN(), 6.0f, 0.08f), "NaN SSAO accepted");
            Require(!lights->SetEnvironmentLighting(-1.0f, 0.2f), "Negative environment strength accepted");
            Require(!lights->SetAtmosphere(true, 0.0003f, 1.0f, 1.0f), "Invalid scattering anisotropy accepted");
            std::vector<uint8_t> screenImages[8];
            double screenAverages[8] {};
            for (int mode = 0; mode < 8; ++mode) {
                post.SetSsao(false, 0.35f, 8.0f, 0.08f);
                lights->SetAtmosphere(false, 0.002f, 0.7f, 0.65f);
                lights->SetEnvironmentLighting(0.0f, 0.0f);
                post.SetNormalTextureHandle(offscreen.GetNormalSrvHandleGPU());
            post.SetIndirectTextureHandle(offscreen.GetIndirectSrvHandleGPU());
                if (mode == 1 || mode == 2 || mode == 5) { post.SetSsao(true, 0.35f, 8.0f, 0.08f); }
                if (mode == 3 || mode == 5) { lights->SetAtmosphere(true, 0.002f, 0.7f, 0.65f); }
                if (mode == 4 || mode == 5) { lights->SetEnvironmentLighting(0.25f, 0.4f); }
                if (mode == 6) { post.SetSsao(true, 0.0f, 8.0f, 0.08f); }
                if (mode == 7) { post.SetSsao(true, 0.35f, 8.0f, 0.08f); post.SetNormalTextureHandle({}); }
                for (int sampleIndex = 0; sampleIndex < 24; ++sampleIndex) {
                    post.Update(&camera);
                    lights->UpdateClusters(&camera);
                    dx->GetCommandList()->EndQuery(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0);
                    SrvManager::GetInstance()->PreDraw();
                    post.PreDrawDepth(); offscreen.PreDraw(post.GetDepthDSVHandle());
                    Object3dManager::GetInstance()->PreDraw(); floor.Draw(); ice.Draw();
                    offscreen.PostDraw(); post.PostDrawDepth(); dx->PreDraw();
                    post.Apply(nullptr, offscreen.GetSrvHandleGPU());
                    dx->GetCommandList()->EndQuery(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 1);
                    dx->GetCommandList()->ResolveQueryData(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, 2, localTimer.Get(), 0);
                    if (sampleIndex == 23) { screenImages[mode] = ReadFrame(dx, directory / ("screen-lighting-" + std::to_string(mode) + ".png")); }
                    else { dx->PostDraw(); }
                    UINT64* ticks = nullptr;
                    D3D12_RANGE readRange { 0, sizeof(UINT64) * 2 };
                    Require(SUCCEEDED(localTimer->Map(0, &readRange, reinterpret_cast<void**>(&ticks))), "Screen timer map failed");
                    if (sampleIndex >= 4) { screenAverages[mode] += double(ticks[1] - ticks[0]) * 1000.0 / double(localFrequency) / 20.0; }
                    D3D12_RANGE noWrites { 0, 0 }; localTimer->Unmap(0, &noWrites);
                }
            }
            std::ofstream screenReport(directory / "screen-lighting-report.txt");
            screenReport << "SSAO changed pixels: " << ChangedPixels(screenImages[0], screenImages[1])
                << "\nAtmosphere changed pixels: " << ChangedPixels(screenImages[0], screenImages[3])
                << "\nEnvironment changed pixels: " << ChangedPixels(screenImages[0], screenImages[4]) << "\n";
            for (int mode = 0; mode < 8; ++mode) { screenReport << "Mode " << mode << " GPU ms: " << screenAverages[mode] << "\n"; }
            Require(ChangedPixels(screenImages[0], screenImages[1]) > 20, "SSAO did not add contact occlusion");
            Require(screenImages[1] == screenImages[2], "Static SSAO flickered");
            Require(ChangedPixels(screenImages[0], screenImages[3]) > 500, "Atmospheric perspective did not change distance colors");
            Require(ChangedPixels(screenImages[0], screenImages[4]) > 100, "Environment map lighting did not change materials");
            Require(screenImages[0] == screenImages[6], "Zero-strength SSAO changed the image");
            Require(screenImages[0] == screenImages[7], "Missing-normal SSAO fallback changed the image");
            post.SetNormalTextureHandle(offscreen.GetNormalSrvHandleGPU());
            post.SetIndirectTextureHandle(offscreen.GetIndirectSrvHandleGPU());
            post.SetSsao(false, 0.25f, 6.0f, 0.08f);
            lights->SetAtmosphere(false, 0.00035f, 0.45f, 0.65f);
            lights->SetEnvironmentLighting(0.0f, 0.0f);
            for (uint32_t index = 0; index < 31; ++index) {
                const float x = float(index % 7) * 24.0f - 72.0f;
                const float z = float(index / 7) * 38.0f - 36.0f;
                Require(lights->AddPointLight({0.7f,0.8f,1,1}, {x,12,z}, 0.18f, 34.0f, 2.0f) != kInvalidPointLightHandle, "Many-light registration failed");
            }
            for (uint32_t index = 0; index < 7; ++index) {
                Require(lights->AddSpotLight({1,0.7f,0.4f,1}, {float(index)*24.0f-72.0f,40,50}, {0,-1,0.2f},
                    0.3f, 55.0f, 2.0f, 0.6f) != kInvalidSpotLightHandle, "Many-spot registration failed");
            }
            std::ofstream clusterReport(directory / "clustered-lighting-report.txt");
            for (int viewIndex = 0; viewIndex < 3; ++viewIndex) {
                Vector3 eye = {0,40,-95};
                if (viewIndex == 1) { eye = {75,25,-30}; }
                if (viewIndex == 2) { eye = {-40,10,20}; }
                camera.LookAt(eye, {0,0,35}); camera.Update(); floor.Update(); ice.Update();
                std::vector<uint8_t> clusterImages[3];
                for (int mode = 0; mode < 3; ++mode) {
                    lights->SetClusteredLightingEnabled(mode != 0);
                    double gpuMs = 0.0;
                    double cpuMs = 0.0;
                    for (int sampleIndex = 0; sampleIndex < 24; ++sampleIndex) {
                        const auto begin = std::chrono::steady_clock::now();
                        if (mode == 2) { lights->UpdateClusters(nullptr); }
                        else { lights->UpdateClusters(&camera); }
                        const auto end = std::chrono::steady_clock::now();
                        if (sampleIndex >= 4) { cpuMs += std::chrono::duration<double, std::milli>(end - begin).count() / 20.0; }
                        post.Update(&camera);
                        dx->GetCommandList()->EndQuery(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0);
                        SrvManager::GetInstance()->PreDraw();
                        post.PreDrawDepth(); offscreen.PreDraw(post.GetDepthDSVHandle());
                        Object3dManager::GetInstance()->PreDraw(); floor.Draw(); ice.Draw();
                        offscreen.PostDraw(); post.PostDrawDepth(); dx->PreDraw();
                        post.Apply(nullptr, offscreen.GetSrvHandleGPU());
                        dx->GetCommandList()->EndQuery(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 1);
                        dx->GetCommandList()->ResolveQueryData(localQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, 2, localTimer.Get(), 0);
                        if (sampleIndex == 23) { clusterImages[mode] = ReadFrame(dx, directory / ("cluster-" + std::to_string(viewIndex) + "-" + std::to_string(mode) + ".png")); }
                        else { dx->PostDraw(); }
                        UINT64* ticks = nullptr;
                        D3D12_RANGE readRange { 0, sizeof(UINT64) * 2 };
                        Require(SUCCEEDED(localTimer->Map(0, &readRange, reinterpret_cast<void**>(&ticks))), "Cluster timer map failed");
                        if (sampleIndex >= 4) { gpuMs += double(ticks[1] - ticks[0]) * 1000.0 / double(localFrequency) / 20.0; }
                        D3D12_RANGE noWrites { 0, 0 }; localTimer->Unmap(0, &noWrites);
                    }
                    clusterReport << "View " << viewIndex << " mode " << mode << " GPU ms: " << gpuMs << "; CPU classify ms: " << cpuMs << "\n";
                }
                clusterReport << "Changed pixels: " << ChangedPixels(clusterImages[0], clusterImages[1]) << "\n";
                Require(clusterImages[0] == clusterImages[1], "Clustered culling lost or changed light contributions");
                Require(clusterImages[0] == clusterImages[2], "Missing-camera cluster fallback changed lighting");
            }
            lights->ClearDynamicPointLights(); lights->ClearDynamicSpotLights();
            lights->SetClusteredLightingEnabled(true); lights->UpdateClusters(nullptr);
            lights->SetEnvironmentLighting(originalEnvironment.x, originalEnvironment.y);
            lights->SetAtmosphere(originalAtmosphere.x > 0.5f, originalAtmosphere.y, originalAtmosphere.z, originalAtmosphere.w);
            camera.LookAt({0,40,-95}, {0,0,35}); camera.Update(); floor.Update(); ice.Update();
            post.GetCopyImageRenderer()->BeginParameterEdit().Get().screenCameraSettings.z = 0.0f;
            Logger::Log("Lighting 4-6 PASS: SSAO stable/off/normal fallback, atmosphere, environment maps, 38 lights clustered image parity across three cameras");

            D3D12_QUERY_HEAP_DESC volumeQueryDesc {};
            volumeQueryDesc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP; volumeQueryDesc.Count = 2;
            Microsoft::WRL::ComPtr<ID3D12QueryHeap> volumeQuery;
            Require(SUCCEEDED(dx->GetDevice()->CreateQueryHeap(&volumeQueryDesc, IID_PPV_ARGS(&volumeQuery))), "Volume GPU timer creation failed");
            D3D12_HEAP_PROPERTIES timerHeap {}; timerHeap.Type = D3D12_HEAP_TYPE_READBACK;
            auto timerDesc = CD3DX12_RESOURCE_DESC::Buffer(sizeof(UINT64) * 2);
            Microsoft::WRL::ComPtr<ID3D12Resource> volumeTimer;
            Require(SUCCEEDED(dx->GetDevice()->CreateCommittedResource(&timerHeap, D3D12_HEAP_FLAG_NONE, &timerDesc,
                D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&volumeTimer))), "Volume GPU timer allocation failed");
            UINT64 volumeFrequency = 0;
            Require(SUCCEEDED(dx->GetCommandQueue()->GetTimestampFrequency(&volumeFrequency)), "Volume GPU timer frequency failed");
            double volumeAverages[4] {};
            volume->SetFogDensity(0.003f); volume->SetLightIntensity(0.35f);
            for (int mode = 0; mode < 4; ++mode) {
                volume->SetEnabled(mode != 0);
                fogVolumeManager->Reset();
                if (mode >= 2) {
                    fogVolumeManager->SetEnabled(true);
                    uint32_t fogCount = 2;
                    if (mode == 3) { fogCount = 8; fogVolumeManager->SetNoiseParameters(0.05f, 0.5f, {}); }
                    for (uint32_t volumeIndex = 0; volumeIndex < fogCount; ++volumeIndex) {
                        FogVolumeSettings timingFog = testFog;
                        timingFog.center.x += static_cast<float>(volumeIndex) * 2.0f;
                        timingFog.density = 0.003f;
                        fogVolumeManager->SetVolume(volumeIndex, timingFog);
                    }
                }
                for (int sample = 0; sample < 24; ++sample) {
                    volume->SetFrameInputs(&camera, &shadows);
                    SrvManager::GetInstance()->PreDraw(); dx->PreDraw();
                    dx->GetCommandList()->EndQuery(volumeQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0);
                    post.Apply(nullptr, offscreen.GetSrvHandleGPU());
                    dx->GetCommandList()->EndQuery(volumeQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 1);
                    dx->GetCommandList()->ResolveQueryData(volumeQuery.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, 2, volumeTimer.Get(), 0);
                    dx->PostDraw();
                    UINT64* ticks = nullptr;
                    D3D12_RANGE readRange { 0, sizeof(UINT64) * 2 };
                    Require(SUCCEEDED(volumeTimer->Map(0, &readRange, reinterpret_cast<void**>(&ticks))), "Volume GPU timer map failed");
                    if (sample >= 4) { volumeAverages[mode] += double(ticks[1] - ticks[0]) * 1000.0 / double(volumeFrequency) / 20.0; }
                    D3D12_RANGE noWrites { 0, 0 }; volumeTimer->Unmap(0, &noWrites);
                }
            }
            std::ofstream(directory / "volumetric-timing.txt") << "1280x720, half-resolution 32 samples, debug layer enabled, 20 samples\nOFF ms: "
                << volumeAverages[0] << "\nLight only ms: " << volumeAverages[1] << "\nLocal 2 volumes ms: " << volumeAverages[2] << "\nLocal 8 + noise ms: " << volumeAverages[3] << "\nAdded light ms: " << volumeAverages[1] - volumeAverages[0] << "\n";
            fogVolumeManager->Reset();
            Logger::Log("Volumetric PASS: lighting, missing/disabled shadows, missing camera/depth, zero/NaN intensity, zero density, consumed frame inputs");

            Logger::Log("Graphics tests PASS: HDR highlight separation, material reflection, hemisphere lighting, emissive bloom halo");
            SceneManager::GetInstance()->ApplyAtmospherePreset(VisualPresetLibrary::GetInstance().GetAtmosphere("stage03"));
            Require(SceneManager::GetInstance()->GetSceneDistanceFog().start ==
                VisualPresetLibrary::GetInstance().GetAtmosphere("stage03").distanceFog.start,
                "Ice atmosphere preset was not applied");
            SceneManager::GetInstance()->ApplyAtmospherePreset(VisualPresetLibrary::GetInstance().GetAtmosphere("stage01"));
            Require(SceneManager::GetInstance()->GetSceneDistanceFog().start ==
                VisualPresetLibrary::GetInstance().GetAtmosphere("stage01").distanceFog.start,
                "Ice fog preset leaked into another stage");
            dx->WaitForGPU();
        }
        if (info) {
            for (UINT64 index = 0; index < info->GetNumStoredMessages(); ++index) {
                SIZE_T size = 0;
                info->GetMessage(index, nullptr, &size);
                std::vector<uint8_t> storage(size);
                auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
                info->GetMessage(index, message, &size);
                // Synthetic HDR clears deliberately differ from the optimized creation color.
                if (message->ID == D3D12_MESSAGE_ID_CLEARRENDERTARGETVIEW_MISMATCHINGCLEARVALUE) { continue; }
                if (message->Severity <= D3D12_MESSAGE_SEVERITY_WARNING) {
                    Logger::Log(message->pDescription);
                    throw std::runtime_error("D3D12 debug validation failed");
                }
            }
        }
        if (isVolumetricOnly) {
            std::ofstream(directory / "result.txt") << "PASS: volumetric lighting, sphere/box/height fog, static noise, camera precision, sun/spot shadows, missing inputs, fog presets, post-processing regression, D3D12 validation\n";
        } else {
        std::ofstream(directory / "result.txt") << "PASS: shadows, lighting, HDR highlights, material reflection, hemisphere colors, bloom halo, stage fog presets, normal mapping, stable outline normals, volumetric lighting, local sphere/box/height fog, stable noise, shadow fallbacks, point/spot lights and shadows, generation handles, SSAO, atmospheric perspective, environment illumination, clustered image parity, D3D12 validation\n";
        }
        ModelManager::Finalize();
        Object3dManager::Finalize();
        LightManager::Finalize();
        TextureManager::GetInstance()->Finalize();
        SrvManager::GetInstance()->Finalize();
        DirectXCommon::Finalize();
        WinApp::FinalizeInstance();
        Logger::Finalize();
    } catch (const std::exception& error) {
        std::ofstream("generated/Captures/ShadowMapTests/result.txt") << "FAIL: " << error.what();
        Logger::Log(error.what());
        Logger::Flush();
        ModelManager::Finalize();
        Object3dManager::Finalize();
        LightManager::Finalize();
        TextureManager::GetInstance()->Finalize();
        SrvManager::GetInstance()->Finalize();
        DirectXCommon::Finalize();
        WinApp::FinalizeInstance();
        Logger::Finalize();
        exitCode = 1;
    }
    return exitCode;
}
