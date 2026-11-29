#include "Engine/Debug/Profiler/StartupTiming.h"
#include "Engine/Debug/Profiler/FpsMonitor.h"
// アプリの入口。終了要求を受けるまでゲームの更新と描画を繰り返す。
#include "Engine/ImGuiManager/ImGuiManager.h"
#include "Engine/Logger/Logger.h"
#include "App/Scene/Application/Game.h"
#include "App/Scene/Gameplay/GamePlayScene.h"
#include "App/Scene/Loading/LoadingScene.h"
#include "Engine/PostEffect/PostEffectManager.h"
#include "Engine/Screenshot/ScreenshotManager.h"

#include <algorithm>
#include <chrono>
#include <format>
#include <string_view>
#include <vector>
#ifdef _DEBUG
#include "Tests/CameraInitializationTests.h"
#include "Tests/PlayerWeaponPolymorphismTests.h"
#include "Tests/TitleStateTests.h"
#include "Tests/BeamStateTests.h"
#include "Tests/JellyfishAttackTests.h"
#include "Tests/EnemyDebugViewTests.h"
#include "Tests/BossSpawnTests.h"
#include "Tests/BossPresentationTests.h"
#include "Tests/EnemyAppearanceTests.h"
#include "Tests/EnemyMovementTests.h"
#include "Tests/SwarmFormationTests.h"
#include "Tests/FearWormMovementTests.h"
#include "Tests/FearWormEntryTests.h"
#include "Tests/FearWormStateTests.h"
#include "Tests/PlayerControlTests.h"
#include <cstring>
#endif

namespace {
constexpr wchar_t kStartupSplashClass[] = L"KohakuEngineStartupSplash";
constexpr int kStageAaLaunchFrame = 60;

LRESULT CALLBACK StartupSplashWindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message != WM_PAINT) {
        return DefWindowProcW(window, message, wparam, lparam);
    }

    PAINTSTRUCT paint{};
    HDC dc = BeginPaint(window, &paint);
    RECT client{};
    GetClientRect(window, &client);
    SetDCBrushColor(dc, RGB(18, 16, 14));
    FillRect(dc, &client, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    RECT accent{client.left, client.bottom - 3, client.right, client.bottom};
    SetDCBrushColor(dc, RGB(201, 120, 42));
    FillRect(dc, &accent, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(249, 183, 99));
    HFONT titleFont = CreateFontW(-38, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ previousFont = SelectObject(dc, titleFont ? titleFont : GetStockObject(DEFAULT_GUI_FONT));
    RECT title{client.left, 0, client.right, client.bottom - 24};
    DrawTextW(dc, L"KohakuEngine", -1, &title, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    SetTextColor(dc, RGB(209, 197, 184));
    RECT status{client.left, client.bottom / 2 + 24, client.right, client.bottom - 3};
    DrawTextW(dc, L"\u8d77\u52d5\u4e2d\u2026", -1, &status, DT_CENTER | DT_SINGLELINE);
    SelectObject(dc, previousFont);
    if (titleFont) {
        DeleteObject(titleFont);
    }
    EndPaint(window, &paint);
    return 0;
}

class StartupSplash {
public:
    explicit StartupSplash(HINSTANCE instance) : instance_(instance)
    {
        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = StartupSplashWindowProc;
        windowClass.hInstance = instance_;
        windowClass.lpszClassName = kStartupSplashClass;
        if (!RegisterClassW(&windowClass)) {
            return;
        }
        registered_ = true;

        POINT cursor{};
        GetCursorPos(&cursor);
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        GetMonitorInfoW(MonitorFromPoint(cursor, MONITOR_DEFAULTTOPRIMARY), &monitor);
        const RECT& work = monitor.rcWork;
        constexpr int width = 480;
        constexpr int height = 240;
        window_ = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
            kStartupSplashClass, L"KohakuEngine", WS_POPUP,
            work.left + (work.right - work.left - width) / 2,
            work.top + (work.bottom - work.top - height) / 2, width, height,
            nullptr, nullptr, instance_, nullptr);
        if (window_) {
            ShowWindow(window_, SW_SHOWNOACTIVATE);
            UpdateWindow(window_);
        }
    }

    ~StartupSplash()
    {
        Close();
        if (registered_) {
            UnregisterClassW(kStartupSplashClass, instance_);
        }
    }

    void Close()
    {
        if (window_) {
            DestroyWindow(window_);
            window_ = nullptr;
        }
    }

private:
    HINSTANCE instance_;
    HWND window_ = nullptr;
    bool registered_ = false;
};

class StageRenderBenchmark {
public:
    explicit StageRenderBenchmark(bool shouldRecordDetails) : shouldRecordDetails_(shouldRecordDetails)
    {
        if (shouldRecordDetails_) { detailedFrames_.reserve(kDetailedFrameReserve); }
    }

    // ロード直後を除き、同じゲーム内時間の区間を計測する。
    bool RecordFrame(Renderer& renderer, bool shouldUseFxaa, bool isLevelMeshCullingEnabled,
        bool isLevelMeshTransformCachingEnabled)
    {
        using Clock = std::chrono::steady_clock;
        const auto now = Clock::now();
        const double gameTimeSeconds = TimeManager::GetInstance()->GetTotalTime();
        if (previousFrameEnd_ == Clock::time_point{}) {
            renderer.SetAntiAliasing(!shouldUseFxaa, shouldUseFxaa);
            renderer.EnableStageGpuBenchmark();
            if (shouldRecordDetails_) { renderer.EnableDetailedStageGpuBenchmark(); }
            startGameTimeSeconds_ = gameTimeSeconds;
            previousFrameEnd_ = now;
            return false;
        }

        const double frameMs = std::chrono::duration<double, std::milli>(now - previousFrameEnd_).count();
        previousFrameEnd_ = now;
        const double stageTimeSeconds = gameTimeSeconds - startGameTimeSeconds_;
        if (stageTimeSeconds < kWarmUpSeconds) { return false; }

        frameTimesMs_.push_back(frameMs);
        totalFrameMs_ += frameMs;
        totalSubmittedLevelMeshes_ += renderer.GetStageSubmittedLevelMeshCount();
        totalOceanSubmittedTriangles_ += renderer.GetStageOceanSubmittedTriangleCount();
        totalOceanDrawCalls_ += renderer.GetStageOceanDrawCallCount();
        const auto& fpsMonitor = FpsMonitor::GetInstance();
        if (const auto* section = fpsMonitor.FindSection("Render.OceanTileSubmission")) {
            totalOceanTileSubmissionCpuMs_ += section->frameInclusive;
        }
        if (const auto* section = fpsMonitor.FindSection("Scene.LevelObjects")) {
            totalLevelMeshUpdateMs_ += section->frameInclusive;
        }
        if (const auto* section = fpsMonitor.FindSection("Scene.Update")) {
            totalSceneUpdateMs_ += section->frameInclusive;
        }
        auto* postEffects = renderer.GetPostEffectManager();
        if (renderer.HasGpuTimingSample()) {
            const auto* volume = postEffects->GetVolumetricLightRenderer();
            ++gpuSampleCount_;
            totalGpuMs_ += renderer.GetFrameGpuTimeMs();
            totalShadowMs_ += renderer.GetStageShadowGpuTimeMs();
            totalOceanMs_ += renderer.GetStageOceanGpuTimeMs();
            totalLevelMeshGpuMs_ += renderer.GetStageLevelMeshGpuTimeMs();
            totalFinalPassMs_ += postEffects->GetFinalPassGpuTimeMs();
            totalVolumeMs_ += volume->GetRaymarchGpuTimeMs() + volume->GetTemporalGpuTimeMs() +
                volume->GetCompositeGpuTimeMs();
        }
        double sampleDurationSeconds = kSampleDurationSeconds;
        if (shouldRecordDetails_) {
            RecordDetailedFrame(renderer, stageTimeSeconds, frameMs);
            sampleDurationSeconds = kDetailedSampleDurationSeconds;
        }
        if (stageTimeSeconds < kWarmUpSeconds + sampleDurationSeconds) { return false; }

        std::sort(frameTimesMs_.begin(), frameTimesMs_.end());
        const size_t frameCount = frameTimesMs_.size();
        std::string_view mode = "DLAA";
        if (shouldUseFxaa) { mode = "FXAA"; }
        Logger::Log(std::format(
            "[StageAaBenchmark] mode={} modeId={} dlaaActive={} cullingEnabled={} transformCacheEnabled={} "
            "frames={} fps={:.2f} averageFrameMs={:.3f} p95FrameMs={:.3f} averageSubmittedLevelMeshes={:.2f}",
            mode, renderer.GetAntiAliasingMode(), renderer.IsDlaaActive(), isLevelMeshCullingEnabled,
            isLevelMeshTransformCachingEnabled, frameCount,
            1000.0 * frameCount / totalFrameMs_, totalFrameMs_ / frameCount,
            frameTimesMs_[(frameCount - 1) * 95 / 100],
            static_cast<double>(totalSubmittedLevelMeshes_) / frameCount));
        Logger::Log(std::format(
            "[StageAaBenchmark] sceneUpdateCpuMs={:.3f} levelMeshUpdateCpuMs={:.3f}",
            totalSceneUpdateMs_ / frameCount, totalLevelMeshUpdateMs_ / frameCount));
        Logger::Log(std::format(
            "[StageAaBenchmark] averageOceanSubmittedTriangles={:.2f} averageOceanDrawCalls={:.2f} oceanTileSubmissionCpuMs={:.3f}",
            static_cast<double>(totalOceanSubmittedTriangles_) / frameCount,
            static_cast<double>(totalOceanDrawCalls_) / frameCount,
            totalOceanTileSubmissionCpuMs_ / frameCount));
        if (gpuSampleCount_ > 0) {
            Logger::Log(std::format(
                "[StageAaBenchmark] gpuSamples={} averageGpuMs={:.3f} shadowMs={:.3f} oceanMs={:.3f} "
                "levelMeshGpuMs={:.3f} finalPassMs={:.3f} volumetricMs={:.3f}",
                gpuSampleCount_, totalGpuMs_ / gpuSampleCount_, totalShadowMs_ / gpuSampleCount_,
                totalOceanMs_ / gpuSampleCount_, totalLevelMeshGpuMs_ / gpuSampleCount_,
                totalFinalPassMs_ / gpuSampleCount_, totalVolumeMs_ / gpuSampleCount_));
        }
        if (shouldRecordDetails_) { LogDetailedFrames(); }
        return true;
    }

private:
    struct DetailedFrame {
        uint64_t frameNumber;
        double stageTimeSeconds;
        double railDistance;
        size_t enemyBulletCount;
        double frameMs;
        double sceneCpuMs;
        double enemyUpdateCpuMs;
        double collisionCpuMs;
        double enemyBulletObstacleCpuMs;
        double shaderLoadCpuMs;
        double effectAllocationCpuMs;
        double fenceWaitMs;
        double presentWaitMs;
        double gpuMs;
        double dlaaGpuMs;
        double backgroundGpuMs;
        double enemyOpaqueGpuMs;
        double transparentGpuMs;
        double particleGpuMs;
        double oceanGpuMs;
        double motionVectorGpuMs;
        double distanceFogGpuMs;
        double outlineGpuMs;
        double particleDepthResolveGpuMs;
        double shadowGpuMs;
        double volumetricGpuMs;
        double finalPassGpuMs;
    };

    static double GetCpuSectionMs(std::string_view name)
    {
        if (const auto* section = FpsMonitor::GetInstance().FindSection(name)) {
            return section->frameInclusive;
        }
        return 0.0;
    }

    void RecordDetailedFrame(const Renderer& renderer, double stageTimeSeconds, double frameMs)
    {
        const auto* postEffects = renderer.GetPostEffectManager();
        const auto* volumetricLight = postEffects->GetVolumetricLightRenderer();
        detailedFrames_.push_back({
            TimeManager::GetInstance()->GetFrameCount(), stageTimeSeconds,
            renderer.GetDetailedStageRailDistance(), renderer.GetDetailedStageEnemyBulletCount(), frameMs,
            GetCpuSectionMs("Scene.Update"), GetCpuSectionMs("Gameplay.Enemies"),
            GetCpuSectionMs("Collision.Combat"), GetCpuSectionMs("Collision.EnemyBulletObstacle"),
            GetCpuSectionMs("Resource.ShaderLoad"), GetCpuSectionMs("Resource.EffectCreate"),
            GetCpuSectionMs("Wait.GpuFence"), GetCpuSectionMs("Wait.Present"),
            renderer.GetFrameGpuTimeMs(), renderer.GetDlaaGpuTimeMs(), renderer.GetStageLevelMeshGpuTimeMs(),
            renderer.GetStageEnemyGpuTimeMs(), renderer.GetStageTransparentGpuTimeMs(),
            renderer.GetStageParticleGpuTimeMs(), renderer.GetStageOceanGpuTimeMs(),
            renderer.GetStageMotionVectorGpuTimeMs(), postEffects->GetDistanceFogGpuTimeMs(),
            postEffects->GetOutlineGpuTimeMs(), postEffects->GetParticleDepthResolveGpuTimeMs(),
            renderer.GetStageShadowGpuTimeMs(),
            volumetricLight->GetRaymarchGpuTimeMs() + volumetricLight->GetTemporalGpuTimeMs() +
                volumetricLight->GetCompositeGpuTimeMs(),
            postEffects->GetFinalPassGpuTimeMs()
        });
    }

    void LogDetailedFrames() const
    {
        for (const auto& frame : detailedFrames_) {
            Logger::Log(std::format(
                "[StageFrame] frame={} stageSeconds={:.3f} railDistance={:.2f} enemyBullets={} frameMs={:.3f} "
                "sceneCpuMs={:.3f} enemyUpdateCpuMs={:.3f} collisionCpuMs={:.3f} enemyBulletObstacleCpuMs={:.3f} "
                "shaderLoadCpuMs={:.3f} effectAllocationCpuMs={:.3f} fenceWaitMs={:.3f} presentWaitMs={:.3f} "
                "gpuMs={:.3f} dlaaGpuMs={:.3f} backgroundGpuMs={:.3f} enemyOpaqueGpuMs={:.3f} "
                "transparentGpuMs={:.3f} particleGpuMs={:.3f} oceanGpuMs={:.3f} "
                "motionVectorGpuMs={:.3f} distanceFogGpuMs={:.3f} outlineGpuMs={:.3f} particleDepthResolveGpuMs={:.3f} "
                "shadowGpuMs={:.3f} volumetricGpuMs={:.3f} finalPassGpuMs={:.3f}",
                frame.frameNumber, frame.stageTimeSeconds, frame.railDistance, frame.enemyBulletCount, frame.frameMs,
                frame.sceneCpuMs, frame.enemyUpdateCpuMs, frame.collisionCpuMs, frame.enemyBulletObstacleCpuMs,
                frame.shaderLoadCpuMs, frame.effectAllocationCpuMs, frame.fenceWaitMs, frame.presentWaitMs,
                frame.gpuMs, frame.dlaaGpuMs, frame.backgroundGpuMs, frame.enemyOpaqueGpuMs,
                frame.transparentGpuMs, frame.particleGpuMs, frame.oceanGpuMs,
                frame.motionVectorGpuMs, frame.distanceFogGpuMs, frame.outlineGpuMs, frame.particleDepthResolveGpuMs,
                frame.shadowGpuMs, frame.volumetricGpuMs, frame.finalPassGpuMs));
        }
    }

    static constexpr double kWarmUpSeconds = 2.0;
    static constexpr double kSampleDurationSeconds = 12.0;
    static constexpr double kDetailedSampleDurationSeconds = 16.0;
    static constexpr size_t kDetailedFrameReserve = 1200;
    bool shouldRecordDetails_ = false;
    std::vector<DetailedFrame> detailedFrames_;
    std::chrono::steady_clock::time_point previousFrameEnd_ {};
    double startGameTimeSeconds_ = 0.0;
    std::vector<double> frameTimesMs_;
    double totalFrameMs_ = 0.0;
    size_t totalSubmittedLevelMeshes_ = 0;
    uint64_t totalOceanSubmittedTriangles_ = 0;
    uint64_t totalOceanDrawCalls_ = 0;
    double totalOceanTileSubmissionCpuMs_ = 0.0;
    double totalLevelMeshUpdateMs_ = 0.0;
    double totalSceneUpdateMs_ = 0.0;
    size_t gpuSampleCount_ = 0;
    double totalGpuMs_ = 0.0;
    double totalShadowMs_ = 0.0;
    double totalOceanMs_ = 0.0;
    double totalLevelMeshGpuMs_ = 0.0;
    double totalFinalPassMs_ = 0.0;
    double totalVolumeMs_ = 0.0;
};
}

// 起動時の準備を行い、入力・更新・描画を繰り返した後にゲームを終了する。
int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR commandLine, int)
{
// デバッグ用の検証指定がある場合は、通常のゲーム起動より先に実行する。
#ifdef _DEBUG
    if (std::strstr(commandLine, "--verify-camera-initialization")) {
        return RunCameraInitializationTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-fear-worm-states")) {
        if (RunFearWormStateTests()) { return 0; }
        return 1;
    }
    if (std::strstr(commandLine, "--verify-fear-worm-entry")) {
        if (RunFearWormEntryTests()) { return 0; }
        return 1;
    }
    if (std::strstr(commandLine, "--verify-player-controls")) {
        return RunPlayerControlTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-fear-worm-movements")) {
        return RunFearWormMovementTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-swarm-formations")) {
        return RunSwarmFormationTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-enemy-movements")) {
        return RunEnemyMovementTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-enemy-appearances")) {
        return RunEnemyAppearanceTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-boss-presentations")) {
        return RunBossPresentationTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-boss-spawn") || std::strstr(commandLine, "--verify-boss-factories")) {
        if (RunBossSpawnTests()) { return 0; }
        return 1;
    }
    if (std::strstr(commandLine, "--verify-enemy-debug-views")) {
        return RunEnemyDebugViewTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-jellyfish-attacks")) {
        return RunJellyfishAttackTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-beam-states")) {
        return RunBeamStateTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-title-states")) {
        return RunTitleStateTests() ? 0 : 1;
    }
    if (std::strstr(commandLine, "--verify-player-weapons")) {
        return RunPlayerWeaponPolymorphismTests() ? 0 : 1;
    }
#endif
    // 起動時の時間を計測するため、最初に現在時刻を取得する。
    const std::chrono::steady_clock::time_point startupBeginTime =std::chrono::steady_clock::now();

    StartupTiming::Begin(startupBeginTime);
    StartupSplash splash(instance);
    // ログ出力の初期化を行い、アプリケーション開始をログに残す。
    Logger::Initialize();
    // ログ出力の初期化を行い、アプリケーション開始をログに残す。
    Logger::Log("Application Start");

    D3DResourceLeakChecker leakChecker;

    Game game;

    Logger::Log("Game Initialize");
    {
        StartupTimingScope startupScope("Main.GameInitialize");
        game.Initialize(/*showWindow=*/false);
    }

    bool hasLoggedStartupTime = false;
    const std::string_view launchArguments(commandLine);
    const bool shouldBenchmarkFxaa = launchArguments.find("--benchmark-stage01-fxaa") != std::string_view::npos;
    const bool shouldBenchmarkWithoutCulling =
        launchArguments.find("--benchmark-stage01-culling-off") != std::string_view::npos;
    const bool shouldBenchmarkWithoutTransformCache =
        launchArguments.find("--benchmark-stage01-transform-cache-off") != std::string_view::npos;
    const bool shouldBenchmarkWithoutEnemyBulletBroadPhase =
        launchArguments.find("--benchmark-stage01-enemy-bullet-broadphase-off") != std::string_view::npos;
    const bool shouldBenchmarkWithoutOceanCulling =
        launchArguments.find("--benchmark-stage01-ocean-culling-off") != std::string_view::npos;
    const bool shouldBenchmarkWithoutOceanFineWaveLod =
        launchArguments.find("--benchmark-stage01-ocean-fine-wave-lod-off") != std::string_view::npos;
    const bool shouldBenchmarkWithoutResourcePreload =
        launchArguments.find("--benchmark-stage01-resource-preload-off") != std::string_view::npos;
    const bool shouldRecordStageDetails = shouldBenchmarkWithoutEnemyBulletBroadPhase ||
        shouldBenchmarkWithoutOceanCulling || shouldBenchmarkWithoutResourcePreload || shouldBenchmarkWithoutOceanFineWaveLod ||
        launchArguments.find("--benchmark-stage01-detail") != std::string_view::npos;
    const bool shouldRunStageBenchmark = shouldBenchmarkFxaa || shouldBenchmarkWithoutCulling ||
        shouldBenchmarkWithoutTransformCache || shouldRecordStageDetails ||
        launchArguments.find("--benchmark-stage01-transform-cache-on") != std::string_view::npos ||
        launchArguments.find("--benchmark-stage01-dlaa") != std::string_view::npos ||
        launchArguments.find("--benchmark-stage01-culling-on") != std::string_view::npos;
    StageRenderBenchmark stageBenchmark(shouldRecordStageDetails);
    const bool isVerifyingOpenOcean =
        std::wstring(GetCommandLineW()).find(L"--verify-open-ocean") != std::wstring::npos;
    const bool isVerifyingUnderwaterAtmosphere =
        std::wstring(GetCommandLineW()).find(L"--verify-underwater-atmosphere") != std::wstring::npos;
    const bool isVerifyingAnemone =
        std::wstring(GetCommandLineW()).find(L"--verify-anemone") != std::wstring::npos;
    const bool isVerifyingDash =
        std::wstring(GetCommandLineW()).find(L"--verify-dash-enemy") != std::wstring::npos;
    const bool isVerifyingFullscreen =
        std::wstring(GetCommandLineW()).find(L"--verify-fullscreen") != std::wstring::npos;
    const bool isVerifyingLoopEnemy =
        std::wstring(GetCommandLineW()).find(L"--verify-loop-enemy") != std::wstring::npos;
    const bool isVerifyingCoilPerformance =
        std::wstring(GetCommandLineW()).find(L"--verify-coil-performance") != std::wstring::npos;
    int verificationFrameLimit = 300;
    if (isVerifyingLoopEnemy) { verificationFrameLimit = 900; }
    if (isVerifyingAnemone) { verificationFrameLimit = 360; }
    if (isVerifyingDash) { verificationFrameLimit = 480; }
    if (isVerifyingCoilPerformance) { verificationFrameLimit = 1200; }
    const bool verifyOceanTransition = isVerifyingOpenOcean || isVerifyingCoilPerformance || isVerifyingDash || isVerifyingAnemone || isVerifyingUnderwaterAtmosphere || isVerifyingFullscreen || isVerifyingLoopEnemy ||
        std::wstring(GetCommandLineW()).find(L"--verify-ocean-transition") != std::wstring::npos;
    int oceanVerificationFrame = 0;

    // ウィンドウの終了・ゲームからの終了要求のどちらでもループを抜ける。
    MSG msg {};
    while (msg.message != WM_QUIT) {

        if (WinApp::GetInstance()->ProcessMessage()) {
            Logger::Log("Window Close");
            break;
        }

        if (game.IsEndRequest()) {
            Logger::Log("Game End Request");
            break;
        }

        // 状態を更新してから描画することで、そのフレームの操作結果を画面へ反映する。
        try {
            if (!hasLoggedStartupTime) {
                {
                    StartupTimingScope startupScope("Main.FirstUpdate");
                    game.Update();
                }
                {
                    StartupTimingScope startupScope("Main.FirstDraw");
                    game.Draw();
                }
                splash.Close();
                game.ShowMainWindow();
            } else {
                game.Update();
                game.Draw();
            }
            if (isVerifyingFullscreen && (oceanVerificationFrame == 220 || oceanVerificationFrame == 245)) {
                const uint32_t descriptorCount = SrvManager::GetInstance()->GetAllocatedCount();
                Logger::Log("[FullscreenSmoke] Toggle display size");
                Logger::Flush();
                if (!SceneManager::GetInstance()->GetRenderer()->ToggleFullscreen()) {
                    throw std::runtime_error("Fullscreen verification display switch failed");
                }
                if (SrvManager::GetInstance()->GetAllocatedCount() != descriptorCount) {
                    throw std::runtime_error("Fullscreen verification changed descriptor allocation count");
                }
                Logger::Log("[FullscreenSmoke] PASS: descriptor count unchanged at " + std::to_string(descriptorCount));
            }
        } catch (const std::exception& error) {
            Logger::Error(std::string("Frame failed: ") + error.what());
            Logger::Flush();
            return 1;
        }
        if (shouldRunStageBenchmark) {
            ++oceanVerificationFrame;
            auto* sceneManager = SceneManager::GetInstance();
            if (oceanVerificationFrame == kStageAaLaunchFrame) {
                auto stage = std::make_unique<GamePlayScene>("stage01");
                stage->SetLevelMeshCullingEnabled(!shouldBenchmarkWithoutCulling);
                stage->SetLevelMeshTransformCachingEnabled(!shouldBenchmarkWithoutTransformCache);
                stage->SetEnemyBulletObstacleBroadPhaseEnabled(!shouldBenchmarkWithoutEnemyBulletBroadPhase);
                stage->SetOceanFrustumCullingEnabled(!shouldBenchmarkWithoutOceanCulling);
                stage->SetOceanFineWaveLodEnabled(!shouldBenchmarkWithoutOceanFineWaveLod);
                stage->SetResourcePreloadEnabled(!shouldBenchmarkWithoutResourcePreload);
                Logger::Log(std::format("[StageAaBenchmark] resourcePreloadEnabled={}",
                    !shouldBenchmarkWithoutResourcePreload));
                Logger::Log(std::format("[StageAaBenchmark] enemyBulletObstacleBroadPhaseEnabled={}",
                    !shouldBenchmarkWithoutEnemyBulletBroadPhase));
                Logger::Log(std::format("[StageAaBenchmark] oceanFrustumCullingEnabled={}",
                    !shouldBenchmarkWithoutOceanCulling));
                Logger::Log(std::format("[StageAaBenchmark] oceanFineWaveLodEnabled={}",
                    !shouldBenchmarkWithoutOceanFineWaveLod));
                sceneManager->SetNextScene(std::make_unique<LoadingScene>(std::move(stage)));
            }
            if (FpsMonitor::GetInstance().GetContext() == "stage01" &&
                stageBenchmark.RecordFrame(*sceneManager->GetRenderer(), shouldBenchmarkFxaa,
                    !shouldBenchmarkWithoutCulling, !shouldBenchmarkWithoutTransformCache)) {
                break;
            }
        } else if (verifyOceanTransition) {
            Logger::Flush();
            ++oceanVerificationFrame;
            if (oceanVerificationFrame == 60) {
                const std::string stageId = isVerifyingOpenOcean ? "stage04" : "stage01";
                Logger::Log("[OceanSmoke] Request title -> " + stageId + " transition");
                SceneManager::GetInstance()->SetNextScene(std::make_unique<LoadingScene>(std::make_unique<GamePlayScene>(stageId)));
            }
            if (oceanVerificationFrame == 180) {
                ScreenshotManager::GetInstance()->RequestCapture(true, false);
            }
            if (isVerifyingUnderwaterAtmosphere && oceanVerificationFrame == 270) {
                ScreenshotManager::GetInstance()->RequestCapture(true, false);
                Logger::Log("[UnderwaterSmoke] Capture underwater lighting");
            }
            if (isVerifyingLoopEnemy && (oceanVerificationFrame == 320 || oceanVerificationFrame == 440 || oceanVerificationFrame == 560)) {
                ScreenshotManager::GetInstance()->RequestCapture(true, false);
            }
            if (isVerifyingAnemone && (oceanVerificationFrame == 180 || oceanVerificationFrame == 240 || oceanVerificationFrame == 300)) {
                ScreenshotManager::GetInstance()->RequestCapture(true, false);
                Logger::Log("[AnemoneSmoke] Capture enemy and fan bullets");
            }
            if (isVerifyingCoilPerformance && (oceanVerificationFrame == 620 || oceanVerificationFrame == 750)) {
                ScreenshotManager::GetInstance()->RequestCapture(true, false);
                Logger::Log("[CoilPerformance] Capture boss appearance");
            }
            if (oceanVerificationFrame == verificationFrameLimit) {
                Logger::Log(std::string("[OceanSmoke] Completed: title -> ") +
                    (isVerifyingOpenOcean ? "stage04" : "stage01") + " transition check");
                break;
            }
        }

        if (!hasLoggedStartupTime) {
            const long long startupMilliseconds =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - startupBeginTime)
                    .count();

            Logger::Log(
                "[StartupTime] Application start to first frame presented: " +
                std::to_string(startupMilliseconds) + " ms");
            hasLoggedStartupTime = true;
            StartupTiming::Finish();
            if (StartupTiming::ShouldExitAfterStartup()) {
                break;
            }
        }
    }

    Logger::Log("Game Finalize");
    game.Finalize();

    Logger::Log("Application End");
    Logger::Finalize();

    return 0;
}
