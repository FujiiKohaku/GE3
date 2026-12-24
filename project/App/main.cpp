#include "Engine/Debug/CrashDumpHandler.h"
#include "Engine/Debug/Profiler/StartupTiming.h"
#include "Engine/Debug/Profiler/FpsMonitor.h"
// アプリの入口。終了要求を受けるまでゲームの更新と描画を繰り返す。
#include "Engine/ImGuiManager/ImGuiManager.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Effect/EffectManager.h"
#include "App/Scene/Application/Game.h"
#include "App/Scene/Common/SceneManager.h"
#include "App/Scene/Gameplay/GamePlayScene.h"
#include "App/Scene/Loading/LoadingScene.h"
#include "Engine/D3DResourceLeakChecker/D3DResourceLeakChecker.h"
#include "Engine/DirectXCommon/DirectXCommon.h"
#include "Engine/Input/Input.h"
#include "Engine/PostEffect/PostEffectManager.h"
#include "Engine/PostEffect/Volumetric/VolumetricLightRenderer.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Screenshot/ScreenshotManager.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/math/Easing.h"
#include <Windows.h>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <format>
#include <gdiplus.h>
#include <latch>
#include <numbers>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>
#pragma comment(lib, "gdiplus.lib")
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
constexpr int kSplashWidth = 640;
constexpr int kSplashHeight = 360;
constexpr DWORD kSplashFrameIntervalMs = 33;
constexpr auto kSplashIntroDuration = std::chrono::milliseconds(1250);
constexpr auto kSplashSettleDuration = std::chrono::milliseconds(900);
constexpr auto kSplashLoadingStatusDelay = std::chrono::milliseconds(2200);
constexpr float kSplashFadeDurationSeconds = 0.22f;
constexpr BYTE kSplashOpaqueAlpha = 255;
constexpr float kSplashAlphaScale = 255.0f;
constexpr float kSplashRiseDurationSeconds = 0.56f;
constexpr float kSplashSettleStartSeconds = 0.42f;
constexpr float kSplashSettleDurationSeconds = 0.48f;
constexpr float kSplashRockAmplitudeDegrees = 11.0f;
constexpr float kSplashWordFadeStartSeconds = 0.22f;
constexpr float kSplashWordFadeDurationSeconds = 0.43f;
constexpr float kSplashMoonCenterX = 320.0f;
constexpr float kSplashMoonCenterY = 151.0f;
constexpr float kSplashMoonRiseOffsetY = 18.0f;
constexpr float kSplashMoonInitialTiltDegrees = -14.0f;
constexpr float kSplashMoonMinOpacity = 0.35f;
constexpr float kSplashMoonOpacityGain = 0.65f;
constexpr BYTE kSplashBackgroundRgb[3] = { 11, 19, 37 };
constexpr BYTE kSplashGoldRgb[3] = { 246, 185, 79 };
constexpr BYTE kSplashIvoryRgb[3] = { 255, 245, 219 };
constexpr BYTE kSplashStatusRgb[3] = { 155, 169, 194 };
constexpr float kSplashWordmarkFontSize = 32.0f;
constexpr float kSplashWordmarkY = 190.0f;
constexpr float kSplashWordmarkHeight = 48.0f;
constexpr float kSplashStatusFontSize = 13.0f;
constexpr float kSplashStatusY = 265.0f;
constexpr float kSplashStatusHeight = 28.0f;
constexpr float kSplashGoldOuterBezier[8] = { 10.0f, -33.0f, 54.0f, -4.0f, 25.0f, 56.0f, -29.0f, 20.0f };
constexpr float kSplashIvoryOuterBezier[8] = { 10.0f, -33.0f, 49.0f, -4.0f, 21.0f, 52.0f, -29.0f, 20.0f };
constexpr float kSplashCrescentInnerBezier[8] = { -29.0f, 20.0f, 4.0f, 36.0f, 34.0f, -5.0f, 10.0f, -33.0f };
using SplashClock = std::chrono::steady_clock;

struct StartupSplashFrame {
    Gdiplus::Bitmap bitmap;
    SplashClock::time_point startTime;
};

// 起動スプラッシュを描画する。
void DrawStartupSplash(StartupSplashFrame& frame, HDC deviceContext)
{
    using namespace Gdiplus;
    const auto elapsed = SplashClock::now() - frame.startTime;
    const float elapsedSeconds = std::chrono::duration<float>(elapsed).count();
    const float rise = Easing::SmoothStep(elapsedSeconds / kSplashRiseDurationSeconds);
    const float settle = std::clamp(
        (elapsedSeconds - kSplashSettleStartSeconds) / kSplashSettleDurationSeconds, 0.0f, 1.0f);
    const float rockDegrees = std::sin(settle * 2.0f * std::numbers::pi_v<float>) * (1.0f - settle) * kSplashRockAmplitudeDegrees;
    const float wordOpacity = Easing::SmoothStep(
        (elapsedSeconds - kSplashWordFadeStartSeconds) / kSplashWordFadeDurationSeconds);

    {
        Graphics graphics(&frame.bitmap);
        graphics.Clear(Color(kSplashOpaqueAlpha, kSplashBackgroundRgb[0], kSplashBackgroundRgb[1], kSplashBackgroundRgb[2]));
        graphics.SetSmoothingMode(SmoothingModeAntiAlias);
        graphics.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        graphics.ScaleTransform(static_cast<float>(frame.bitmap.GetWidth()) / kSplashWidth,
            static_cast<float>(frame.bitmap.GetHeight()) / kSplashHeight);

        const GraphicsState state = graphics.Save();
        graphics.TranslateTransform(kSplashMoonCenterX, kSplashMoonCenterY + (1.0f - rise) * kSplashMoonRiseOffsetY);
        graphics.RotateTransform((1.0f - rise) * kSplashMoonInitialTiltDegrees + rockDegrees);
        const BYTE moonAlpha = static_cast<BYTE>((kSplashMoonMinOpacity + kSplashMoonOpacityGain * rise) * kSplashAlphaScale);
        SolidBrush gold(Color(moonAlpha, kSplashGoldRgb[0], kSplashGoldRgb[1], kSplashGoldRgb[2]));
        GraphicsPath goldCrescent;
        goldCrescent.AddBezier(
            kSplashGoldOuterBezier[0], kSplashGoldOuterBezier[1], kSplashGoldOuterBezier[2], kSplashGoldOuterBezier[3],
            kSplashGoldOuterBezier[4], kSplashGoldOuterBezier[5], kSplashGoldOuterBezier[6], kSplashGoldOuterBezier[7]);
        goldCrescent.AddBezier(
            kSplashCrescentInnerBezier[0], kSplashCrescentInnerBezier[1], kSplashCrescentInnerBezier[2], kSplashCrescentInnerBezier[3],
            kSplashCrescentInnerBezier[4], kSplashCrescentInnerBezier[5], kSplashCrescentInnerBezier[6], kSplashCrescentInnerBezier[7]);
        goldCrescent.CloseFigure();
        graphics.FillPath(&gold, &goldCrescent);

        SolidBrush ivory(Color(moonAlpha, kSplashIvoryRgb[0], kSplashIvoryRgb[1], kSplashIvoryRgb[2]));
        GraphicsPath ivoryCrescent;
        ivoryCrescent.AddBezier(
            kSplashIvoryOuterBezier[0], kSplashIvoryOuterBezier[1], kSplashIvoryOuterBezier[2], kSplashIvoryOuterBezier[3],
            kSplashIvoryOuterBezier[4], kSplashIvoryOuterBezier[5], kSplashIvoryOuterBezier[6], kSplashIvoryOuterBezier[7]);
        ivoryCrescent.AddBezier(
            kSplashCrescentInnerBezier[0], kSplashCrescentInnerBezier[1], kSplashCrescentInnerBezier[2], kSplashCrescentInnerBezier[3],
            kSplashCrescentInnerBezier[4], kSplashCrescentInnerBezier[5], kSplashCrescentInnerBezier[6], kSplashCrescentInnerBezier[7]);
        ivoryCrescent.CloseFigure();
        graphics.FillPath(&ivory, &ivoryCrescent);
        graphics.Restore(state);

        SolidBrush lettering(Color(static_cast<BYTE>(wordOpacity * kSplashAlphaScale),
            kSplashIvoryRgb[0], kSplashIvoryRgb[1], kSplashIvoryRgb[2]));
        Font wordmarkFont(L"Segoe UI Semibold", kSplashWordmarkFontSize, FontStyleRegular, UnitPixel);
        StringFormat centered;
        centered.SetAlignment(StringAlignmentCenter);
        centered.SetLineAlignment(StringAlignmentCenter);
        graphics.DrawString(L"KOHAKUSTUDIO", -1, &wordmarkFont,
            RectF(0.0f, kSplashWordmarkY, static_cast<float>(kSplashWidth), kSplashWordmarkHeight),
            &centered, &lettering);

        if (elapsed >= kSplashLoadingStatusDelay) {
            const Font statusFont(L"Yu Gothic UI", kSplashStatusFontSize, FontStyleRegular, UnitPixel);
            SolidBrush statusColor(Color(kSplashOpaqueAlpha, kSplashStatusRgb[0], kSplashStatusRgb[1], kSplashStatusRgb[2]));
            graphics.DrawString(L"\u8aad\u307f\u8fbc\u307f\u4e2d\u2026", -1, &statusFont,
                RectF(0.0f, kSplashStatusY, static_cast<float>(kSplashWidth), kSplashStatusHeight),
                &centered, &statusColor);
        }
    }

    Graphics output(deviceContext);
    output.DrawImage(&frame.bitmap, 0, 0, static_cast<INT>(frame.bitmap.GetWidth()),
        static_cast<INT>(frame.bitmap.GetHeight()));
}

// 起動スプラッシュウィンドウのメッセージと描画を処理する。
LRESULT CALLBACK StartupSplashWindowProc(HWND window, UINT message, WPARAM wordParam, LPARAM longParam)
{
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(longParam);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    if (message != WM_PAINT) {
        return DefWindowProcW(window, message, wordParam, longParam);
    }
    PAINTSTRUCT paint{};
    HDC deviceContext = BeginPaint(window, &paint);
    auto* frame = reinterpret_cast<StartupSplashFrame*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (frame != nullptr) { DrawStartupSplash(*frame, deviceContext); }
    EndPaint(window, &paint);
    return 0;
}

class StartupSplash {
public:
    // 起動スプラッシュのインスタンスを作る。
    explicit StartupSplash(HINSTANCE instance) : instance_(instance)
    {
        try {
            worker_ = std::thread(&StartupSplash::Run, this);
        } catch (const std::system_error&) {
            windowReady_.count_down();
        }
    }

    // 起動スプラッシュのインスタンスを破棄する。
    ~StartupSplash()
    {
        shouldStop_ = true;
        if (worker_.joinable()) { worker_.join(); }
    }

    // スプラッシュウィンドウの準備を待ち、表示できた場合は導入演出の時間を確保する。
    void WaitForIntro()
    {
        windowReady_.wait();
        if (hasWindow_) { std::this_thread::sleep_until(startTime_ + kSplashIntroDuration); }
    }

    // 起動スプラッシュを完了する。
    void Finish()
    {
        shouldFade_ = true;
        if (worker_.joinable()) { worker_.join(); }
    }

private:
    // 起動スプラッシュを実行する。
    void Run()
    {
        ULONG_PTR token = 0;
        const Gdiplus::GdiplusStartupInput input;
        if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok) {
            windowReady_.count_down();
            return;
        }
        RunWindow();
        Gdiplus::GdiplusShutdown(token);
    }

    // 起動スプラッシュのウィンドウを作成し、メッセージを処理する。
    void RunWindow()
    {
        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = StartupSplashWindowProc;
        windowClass.hInstance = instance_;
        windowClass.lpszClassName = kStartupSplashClass;
        if (!RegisterClassW(&windowClass)) {
            windowReady_.count_down();
            return;
        }

        POINT cursor{};
        GetCursorPos(&cursor);
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        if (!GetMonitorInfoW(MonitorFromPoint(cursor, MONITOR_DEFAULTTOPRIMARY), &monitor)) {
            SystemParametersInfoW(SPI_GETWORKAREA, 0, &monitor.rcWork, 0);
        }
        const RECT& work = monitor.rcWork;
        const int availableWidth = static_cast<int>(work.right - work.left);
        const int availableHeight = static_cast<int>(work.bottom - work.top);
        const int width = (std::max)(1, (std::min)({ kSplashWidth, availableWidth,
            availableHeight * kSplashWidth / kSplashHeight }));
        const int height = (std::max)(1, width * kSplashHeight / kSplashWidth);
        StartupSplashFrame frame { Gdiplus::Bitmap(width, height, PixelFormat32bppPARGB), SplashClock::now() };
        HWND window = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_LAYERED,
            kStartupSplashClass, L"KOHAKUSTUDIO", WS_POPUP,
            work.left + (work.right - work.left - width) / 2,
            work.top + (work.bottom - work.top - height) / 2, width, height,
            nullptr, nullptr, instance_, &frame);
        if (window != nullptr) {
            SetLayeredWindowAttributes(window, 0, kSplashOpaqueAlpha, LWA_ALPHA);
            frame.startTime = SplashClock::now();
            startTime_ = frame.startTime;
            ShowWindow(window, SW_SHOWNOACTIVATE);
            UpdateWindow(window);
            hasWindow_ = true;
        }
        windowReady_.count_down();
        if (window != nullptr) {
            AnimateWindowUntilDone(window, frame.startTime);
            DestroyWindow(window);
        }
        UnregisterClassW(kStartupSplashClass, instance_);
    }

    // ウィンドウまでの完了のアニメーションを進める。
    void AnimateWindowUntilDone(HWND window, SplashClock::time_point startTime)
    {
        SplashClock::time_point fadeStart{};
        auto nextFrameTime = startTime;
        bool hasSettled = false;
        bool hasDrawnLoadingStatus = false;
        while (!shouldStop_) {
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
                if (message.message == WM_QUIT) { return; }
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
            if (!IsWindow(window)) { return; }

            const auto now = SplashClock::now();
            if (now >= nextFrameTime) {
                nextFrameTime = now + std::chrono::milliseconds(kSplashFrameIntervalMs);
                if (!hasSettled) {
                    InvalidateRect(window, nullptr, FALSE);
                    UpdateWindow(window);
                    hasSettled = now - startTime >= kSplashSettleDuration;
                } else if (!shouldFade_ && !hasDrawnLoadingStatus && now - startTime >= kSplashLoadingStatusDelay) {
                    InvalidateRect(window, nullptr, FALSE);
                    UpdateWindow(window);
                    hasDrawnLoadingStatus = true;
                }
                if (shouldFade_) {
                    if (fadeStart == SplashClock::time_point{}) { fadeStart = now; }
                    const float fade = std::chrono::duration<float>(now - fadeStart).count() / kSplashFadeDurationSeconds;
                    if (fade >= 1.0f) { return; }
                    const BYTE alpha = static_cast<BYTE>((1.0f - Easing::SmoothStep(fade)) * kSplashAlphaScale);
                    SetLayeredWindowAttributes(window, 0, alpha, LWA_ALPHA);
                }
            }
            MsgWaitForMultipleObjects(0, nullptr, FALSE, kSplashFrameIntervalMs, QS_ALLINPUT);
        }
    }

    HINSTANCE instance_;
    std::latch windowReady_{1};
    std::atomic<bool> shouldStop_{false};
    std::atomic<bool> shouldFade_{false};
    SplashClock::time_point startTime_{};
    bool hasWindow_ = false;
    std::thread worker_;
};

class StageRenderBenchmark {
public:
    // ステージ描画ベンチマークのインスタンスを作る。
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
        int lightRequests;
        int activeLights;
    };

    // CPU区間ミリ秒を返す。
    static double GetCpuSectionMs(std::string_view name)
    {
        if (const auto* section = FpsMonitor::GetInstance().FindSection(name)) {
            return section->frameInclusive;
        }
        return 0.0;
    }

    // 詳細フレームを記録する。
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
            postEffects->GetFinalPassGpuTimeMs(),
            EffectManager::GetInstance()->GetLightPool().GetSubmittedCount(),
            EffectManager::GetInstance()->GetLightPool().GetActiveCount()
        });
    }

    // 詳細フレームをログに記録する。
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
                "shadowGpuMs={:.3f} volumetricGpuMs={:.3f} finalPassGpuMs={:.3f} lightRequests={} activeLights={}",
                frame.frameNumber, frame.stageTimeSeconds, frame.railDistance, frame.enemyBulletCount, frame.frameMs,
                frame.sceneCpuMs, frame.enemyUpdateCpuMs, frame.collisionCpuMs, frame.enemyBulletObstacleCpuMs,
                frame.shaderLoadCpuMs, frame.effectAllocationCpuMs, frame.fenceWaitMs, frame.presentWaitMs,
                frame.gpuMs, frame.dlaaGpuMs, frame.backgroundGpuMs, frame.enemyOpaqueGpuMs,
                frame.transparentGpuMs, frame.particleGpuMs, frame.oceanGpuMs,
                frame.motionVectorGpuMs, frame.distanceFogGpuMs, frame.outlineGpuMs, frame.particleDepthResolveGpuMs,
                frame.shadowGpuMs, frame.volumetricGpuMs, frame.finalPassGpuMs,
                frame.lightRequests, frame.activeLights));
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
    CrashDumpHandler::Install();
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
        game.Initialize(/*showWindow=*/false, /*shouldStartFullscreen=*/true);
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
    const bool isVerifyingDash =
        std::wstring(GetCommandLineW()).find(L"--verify-dash-enemy") != std::wstring::npos;
    const bool isVerifyingFullscreen =
        std::wstring(GetCommandLineW()).find(L"--verify-fullscreen") != std::wstring::npos;
    const bool isVerifyingLoopEnemy =
        std::wstring(GetCommandLineW()).find(L"--verify-loop-enemy") != std::wstring::npos;
    const bool isVerifyingCoilPerformance =
        std::wstring(GetCommandLineW()).find(L"--verify-coil-performance") != std::wstring::npos;
    const bool isVerifyingRuinsEntry =
        launchArguments.find("--verify-ruins-entry") != std::string_view::npos;
    int verificationFrameLimit = 300;
    if (isVerifyingLoopEnemy) { verificationFrameLimit = 900; }
    if (isVerifyingDash) { verificationFrameLimit = 480; }
    if (isVerifyingCoilPerformance) { verificationFrameLimit = 1200; }
    if (isVerifyingRuinsEntry) { verificationFrameLimit = 550; }
    const bool verifyOceanTransition = isVerifyingOpenOcean || isVerifyingCoilPerformance || isVerifyingDash || isVerifyingUnderwaterAtmosphere || isVerifyingFullscreen || isVerifyingLoopEnemy ||
        isVerifyingRuinsEntry ||
        std::wstring(GetCommandLineW()).find(L"--verify-ocean-transition") != std::wstring::npos;
    int oceanVerificationFrame = 0;

    // ウィンドウの終了・ゲームからの終了要求のどちらでもループを抜ける。
    int exitCode = 0;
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
                splash.WaitForIntro();
                game.ShowMainWindow();
                splash.Finish();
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
            WinApp::GetInstance()->SetCursorVisible(true);
            Logger::Error(std::string("Frame failed: ") + error.what());
            Logger::Flush();
            exitCode = 1;
            break;
        }
        if (shouldRunStageBenchmark) {
            ++oceanVerificationFrame;
            auto* sceneManager = SceneManager::GetInstance();
            if (oceanVerificationFrame == kStageAaLaunchFrame) {
                auto stage = std::make_unique<GamePlayScene>("stage01");
                stage->SetStageOpeningEnabled(false);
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

    splash.Finish();

    Logger::Log("Game Finalize");
    game.Finalize();

    Logger::Log("Application End");
    Logger::Finalize();

    return exitCode;
}
