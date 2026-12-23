#include "Engine/Debug/Profiler/StartupTiming.h"
// エンジン機能とシーンを起動し、毎フレームの入力・更新・描画と終了時の解放を統括する。
#include "App/Scene/Application/Game.h"
#include "App/Game/Config/SettingsHotReloader.h"
#include "App/Game/Stage/StageCatalog.h"
#include "Engine/Debug/Profiler/Profiler.h"
#include "Engine/Debug/Profiler/BootProfiler.h"
#include "Engine/Debug/Profiler/ProfilerScope.h"
#include "Engine/Debug/Profiler/FpsMonitor.h"
#include "Engine/CollisionManager/CollisionManager.h"
#include "Engine/Development/DevelopmentToolWindow.h"
#include "Engine/Development/DevelopmentWebPanel.h"
#include "Engine/3D/Object3d.h"
#include "Engine/PostEffect/PostEffectManager.h"
#include "App/Scene/Common/SceneFactory.h"
#include "App/Scene/Common/SceneManager.h"
#include "App/Scene/Title/TitleScene/TitleScene.h"
#if defined(_DEBUG)
#include "Tests/ObjectFogVerificationScene.h"
#endif
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/FontManager.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/SkinningObject3dManager.h"
#include "Engine/3D/SkyBox/SkyBoxManager.h"
#include "Engine/Debug/DebugRenderer.h"
#include "Engine/DirectXCommon/DirectXCommon.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/ImGuiManager/ImGuiManager.h"
#include "Engine/Light/LightManager.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/SrvManager/SrvManager.h"
#include "Engine/TextureManager/TextureManager.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/Winapp/Utility.h"
#include "Engine/Winapp/WinApp.h"
#include "Engine/audio/SoundManager.h"
#include "Engine/input/Input.h"
#include "Engine/Screenshot/ScreenshotManager.h"
#include "Engine/Capture/GifRecordingManager.h"

#include <Windows.h>
#include <shellapi.h>
#include <filesystem>
#include <format>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "dxcompiler.lib")

namespace {
#if defined(ENABLE_DEVELOPMENT_TOOLS)
bool gIsWebPanelStarted = false;
#endif
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
constexpr float kDebugStepFrameSeconds = 1.0f / 60.0f;
constexpr DWORD kArchitectureMapProcessTimeoutMs = 3000;
#endif
#if defined(_DEBUG) || defined(ENABLE_PERFORMANCE_LOG)
constexpr double kPerformanceLogIntervalSeconds = 1.0;
constexpr double kFileTimeTicksPerSecond = 10000000.0;
constexpr double kPercentScale = 100.0;
constexpr double kMillisecondsPerSecond = 1000.0;
#endif
// 前回のフレームからの経過時間を計測し、初期化処理の所要時間をログに出力する。
void CheckInitializeTime(const char* name, std::chrono::steady_clock::time_point& prevTime)
{
    auto nowTime = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(nowTime - prevTime).count();

    Logger::Log(std::string(name) + " : " + std::to_string(ms) + "ms");

    prevTime = nowTime;
}


// BootProfilerの取得。Profilerが未初期化の場合はダミーを返す。
    BootProfiler* GetBootProfilerForGame()
{
    BootProfiler* bootProfiler =
        Profiler::GetInstance()->GetBootProfiler();
    if (bootProfiler != nullptr) {
        return bootProfiler;
    }

    static BootProfiler dummyBootProfiler;
    return &dummyBootProfiler;
}

#if defined(_DEBUG) || defined(ENABLE_PERFORMANCE_LOG)
// Windowsのファイル時刻の上位・下位ビットを64ビット値にまとめる。
uint64_t FileTimeToUint64(const FILETIME& fileTime)
{
    return
        (static_cast<uint64_t>(fileTime.dwHighDateTime) << 32) |
        static_cast<uint64_t>(fileTime.dwLowDateTime);
}

// 現在処理CPUの時間を返す。
uint64_t GetCurrentProcessCpuTime()
{
    FILETIME creationTime {};
    FILETIME exitTime {};
    FILETIME kernelTime {};
    FILETIME userTime {};
    if (!GetProcessTimes(
            GetCurrentProcess(),
            &creationTime,
            &exitTime,
            &kernelTime,
            &userTime)) {
        return 0;
    }

    return FileTimeToUint64(kernelTime) + FileTimeToUint64(userTime);
}
#endif
}

Game::Game() = default;
Game::~Game() = default;

WinApp* Game::GetWinApp() const
{
    return WinApp::GetInstance();
}

// ウィンドウ・描画・入力・音声・シーンなど、アプリ全体で使う機能を準備する。
void Game::Initialize(bool showWindow, bool shouldStartFullscreen)
{
    auto prevTime = std::chrono::steady_clock::now();
    Logger::Log("Game Initialize Start");
    auto& fpsMonitor = FpsMonitor::GetInstance();
    fpsMonitor.Initialize(FpsMonitor::Config {});
    fpsMonitor.LoadConfig("resources/SettingsJson/Debug/FpsMonitor.json");
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    SettingsHotReloader::GetInstance().Initialize();
#endif
    Logger::Log(std::format("[FpsMonitor] enabled={} threshold={:.1f}fps lowDuration={:.1f}s cooldown={:.1f}s",
        fpsMonitor.IsEnabled(), fpsMonitor.GetConfig().thresholdFps,
        fpsMonitor.GetConfig().lowFpsSeconds, fpsMonitor.GetConfig().cooldownSeconds));
    SetUnhandledExceptionFilter(Utility::ExportDump);

    // Profilerの初期化とBoot計測開始
    {
        StartupTimingScope startupScope("Game.Profiler");
        Profiler::GetInstance()->Initialize();
    }
    GetBootProfilerForGame()->Begin("Engine Initialize");

    // 音声の準備を先に開始し、ウィンドウや描画機能の初期化と並行させる。
    GetBootProfilerForGame()->Begin("Audio");
    {
        StartupTimingScope startupScope("Game.Audio");
        SoundManager::GetInstance()->Initialize();
    }
    GetBootProfilerForGame()->End("Audio");

    GetBootProfilerForGame()->Begin("Window");
    {
        StartupTimingScope startupScope("Game.Window");
        WinApp* window = WinApp::GetInstance();
        window->initialize();
        window->SetCursorVisible(false);
        if (shouldStartFullscreen && !window->SetBorderlessFullscreen(true)) {
            Logger::Warning("Could not start in borderless fullscreen");
        }
    }
    GetBootProfilerForGame()->End("Window");

    if (showWindow) {
        ShowMainWindow();
    }

    CheckInitializeTime("WinApp", prevTime);

    GetBootProfilerForGame()->Begin("DirectX");
    {
        StartupTimingScope startupScope("Game.DirectX");
        DirectXCommon::GetInstance()->Initialize(WinApp::GetInstance());
    }
    GetBootProfilerForGame()->End("DirectX");
    CheckInitializeTime("DirectXCommon", prevTime);

    {
        StartupTimingScope startupScope("Game.SrvManager");
        SrvManager::GetInstance()->Initialize(DirectXCommon::GetInstance());
    }
    CheckInitializeTime("SrvManager", prevTime);

    GetBootProfilerForGame()->Begin("Texture");
    {
        StartupTimingScope startupScope("Game.TextureManager");
        TextureManager::GetInstance()->Initialize(DirectXCommon::GetInstance(), SrvManager::GetInstance());
    }
    GetBootProfilerForGame()->End("Texture");
    CheckInitializeTime("TextureManager", prevTime);

#ifdef USE_IMGUI
    GetBootProfilerForGame()->Begin("ImGui");
    ImGuiManager::GetInstance()->Initialize(
        WinApp::GetInstance(),
        DirectXCommon::GetInstance(),
        SrvManager::GetInstance());
    WinApp::GetInstance()->SetCursorVisible(false);
    GetBootProfilerForGame()->End("ImGui");
    CheckInitializeTime("ImGuiManager", prevTime);
#endif

    {
        StartupTimingScope startupScope("Game.SpriteManager");
        SpriteManager::GetInstance()->Initialize(DirectXCommon::GetInstance());
    }
    CheckInitializeTime("SpriteManager", prevTime);

    {
        StartupTimingScope startupScope("Game.TextRenderer");
        TextRenderer::GetInstance()->Initialize(DirectXCommon::GetInstance());
    }
    CheckInitializeTime("TextRenderer", prevTime);

    GetBootProfilerForGame()->Begin("Model");
    {
        StartupTimingScope startupScope("Game.ModelManager");
        ModelManager::GetInstance()->Initialize(DirectXCommon::GetInstance());
    }
    GetBootProfilerForGame()->End("Model");
    CheckInitializeTime("ModelManager", prevTime);

    // Shader初期化ダミー計測 (DirectXCommon等に含まれるが要件定義のため)
    GetBootProfilerForGame()->Begin("Shader");
    {
        StartupTimingScope startupScope("Game.ModelCommon");
        modelCommon_.Initialize(DirectXCommon::GetInstance());
    }
    GetBootProfilerForGame()->End("Shader");

    {
        StartupTimingScope startupScope("Game.Input");
        Input::GetInstance()->Initialize(WinApp::GetInstance());
    }

    Logger::Log("Load Default Textures");
    {
        StartupTimingScope startupScope("Game.DefaultTexture");
        TextureManager::GetInstance()->LoadTexture("resources/Textures/white.png");
    }

    // エフェクトのシェーダーとパイプラインはゲーム起動時に一度だけ作成する。
    // 使用するカメラは各シーンのInitializeで設定する。
    GetBootProfilerForGame()->Begin("Scene");
    {
        StartupTimingScope startupScope("Game.ScheduleTitle");
        SceneManager::GetInstance()->SetNextScene(std::make_unique<TitleScene>());
    }
    GetBootProfilerForGame()->End("Scene");

    renderer_ = std::make_unique<Renderer>();
    {
        StartupTimingScope startupScope("Game.Renderer");
        renderer_->Initialize();
    }
    SceneManager::GetInstance()->SetSceneFactory(std::make_unique<SceneFactory>());
    SceneManager::GetInstance()->SetRenderer(renderer_.get());
#if defined(_DEBUG)
    if (std::wstring(GetCommandLineW()).find(L"--verify-object-fog") != std::wstring::npos) {
        SceneManager::GetInstance()->SetNextScene(std::make_unique<ObjectFogVerificationScene>(renderer_.get()));
        showDebugUI_ = false;
    }
#endif
    {
        StartupTimingScope startupScope("Game.Screenshot");
        ScreenshotManager::GetInstance()->Initialize(
            DirectXCommon::GetInstance(),
            WinApp::GetInstance());
    }
    {
        StartupTimingScope startupScope("Game.GifRecorder");
        GifRecordingManager::GetInstance()->Initialize(
            DirectXCommon::GetInstance(),WinApp::GetInstance());
    }
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    renderer_->GetPostEffectManager()->RegisterDevelopmentPanel();
#endif

    // Boot計測完了
    GetBootProfilerForGame()->End("Engine Initialize");
    GetBootProfilerForGame()->FinalizeBootMeasure();

#if defined(_DEBUG) || defined(ENABLE_PERFORMANCE_LOG)
    InitializePerformanceLog();
#endif

    {
        StartupTimingScope startupScope("Game.TimeManager");
        TimeManager::GetInstance()->Initialize();
    }

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    // Web開発パネルは起動時に自動起動せず、F2 のツールウィンドウ内ボタンからオンデマンド起動する。
    DevelopmentToolCallbacks devCallbacks {};
    devCallbacks.setDebugTimeScale = [](float scale) {
        TimeManager::GetInstance()->SetDebugTimeScale(scale);
        Logger::Log(std::format("[DevTool] DebugTimeScale = {:.2f}x", scale));
    };
    devCallbacks.cycleDebugTimeScale = []() {
        const float scale = TimeManager::GetInstance()->CycleDebugTimeScale();
        Logger::Log(std::format("[DevTool] DebugTimeScale = {:.2f}x", scale));
    };
    devCallbacks.toggleDebugPause = []() {
        const bool paused = TimeManager::GetInstance()->ToggleDebugPaused();
        Logger::Log(paused ? "[DevTool] Paused" : "[DevTool] Resumed");
    };
    devCallbacks.stepOneFrame = []() {
        TimeManager::GetInstance()->RequestDebugStepFrame(kDebugStepFrameSeconds);
        Logger::Log("[DevTool] Step 1 frame");
    };
    devCallbacks.reloadAllSettings = []() {
        SettingsHotReloader::GetInstance().ReloadAll();
    };
    devCallbacks.toggleDebugUi = [this]() {
        showDebugUI_ = !showDebugUI_;
        DebugRenderer::GetInstance()->SetVisible(showDebugUI_);
#if defined(ENABLE_DEVELOPMENT_TOOLS)
        DevelopmentWebPanel::GetInstance().SetLegacyUiVisible(showDebugUI_);
#endif
        Logger::Log(showDebugUI_ ? "[DevTool] DebugUI = ON" : "[DevTool] DebugUI = OFF");
    };
    devCallbacks.changeGifDuration = [](int delta) {
        GifRecordingManager::GetInstance()->ChangeRecordingDuration(delta);
    };
    devCallbacks.toggleGifRecording = []() {
        GifRecordingManager::GetInstance()->ToggleRecording();
    };
    devCallbacks.captureScreenshot = [](bool savePng) {
        ScreenshotManager::GetInstance()->RequestCapture(savePng);
    };
    devCallbacks.openWebPanel = []() -> bool {
#if defined(ENABLE_DEVELOPMENT_TOOLS)
        if (!gIsWebPanelStarted) {
            gIsWebPanelStarted = DevelopmentWebPanel::GetInstance().Start();
            if (!gIsWebPanelStarted) {
                Logger::Log("[DevTool] Development browser panel failed to start");
                return false;
            }
        }
        return DevelopmentWebPanel::GetInstance().OpenInBrowser();
#else
        Logger::Log("[DevTool] Web panel is available in Development build (ENABLE_DEVELOPMENT_TOOLS)");
        return false;
#endif
    };
    devCallbacks.openArchitectureMap = []() {
        std::error_code ec;
        std::filesystem::path scriptPath = std::filesystem::absolute("../tools/GenerateArchitectureMap.py", ec);
        std::filesystem::path htmlPath = std::filesystem::absolute("../docs/ArchitectureMap.html", ec);
        if (!std::filesystem::exists(scriptPath, ec)) {
            scriptPath = std::filesystem::absolute("tools/GenerateArchitectureMap.py", ec);
            htmlPath = std::filesystem::absolute("docs/ArchitectureMap.html", ec);
        }
        if (std::filesystem::exists(scriptPath, ec)) {
            std::wstring cmdLine = L"python \"" + scriptPath.wstring() + L"\"";
            STARTUPINFOW si { sizeof(STARTUPINFOW) };
            PROCESS_INFORMATION pi {};
            if (CreateProcessW(nullptr, cmdLine.data(), nullptr, nullptr, FALSE,
                CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
                WaitForSingleObject(pi.hProcess, kArchitectureMapProcessTimeoutMs);
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
            }
        }
        if (std::filesystem::exists(htmlPath, ec)) {
            ShellExecuteW(nullptr, L"open", htmlPath.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            Logger::Log("[DevTool] Opened ArchitectureMap.html");
        } else {
            Logger::Log("[DevTool] ArchitectureMap.html not found");
        }
    };
    devCallbacks.onClose = [this]() {
        // 別ウィンドウを閉じたらデバッグ状態をすべて強制終了し、通常プレイへ戻す。
        TimeManager::GetInstance()->SetDebugTimeScale(1.0f);
        TimeManager::GetInstance()->SetDebugPaused(false);
        showDebugUI_ = false;
        isMouseCursorVisible_ = false;
        DebugRenderer::GetInstance()->SetVisible(false);
#if defined(ENABLE_DEVELOPMENT_TOOLS)
        if (gIsWebPanelStarted) {
            DevelopmentWebPanel::GetInstance().StopServer();
            gIsWebPanelStarted = false;
        }
#endif
        Logger::Log("[DevTool] Closed -> Debug mode forcibly ended");
    };
    devCallbacks.buildStatusText = [this]() -> std::wstring {
        const auto* tm = TimeManager::GetInstance();
        const wchar_t* pauseState = tm->IsDebugPaused() ? L"PAUSED" : L"RUN";
        const uint32_t recalc = Object3d::GetWorldUpdateRecalculatedCount();
        const uint32_t skipped = Object3d::GetWorldUpdateSkippedCount();
#if defined(ENABLE_DEVELOPMENT_TOOLS)
        const wchar_t* webState = gIsWebPanelStarted ? L"ON" : L"OFF";
#else
        const wchar_t* webState = L"N/A";
#endif
        const wchar_t* autoState = DevelopmentToolWindow::GetInstance().IsAutopilotEnabled() ? L"ON" : L"OFF";
        const wchar_t* debugUiState = showDebugUI_ ? L"ON" : L"OFF";
        const int gifSeconds = GifRecordingManager::GetInstance()->GetRecordingSeconds();
        return std::format(
            L"Time: {:.2f}x ({}) | Auto: {} | GIF: {}s\r\nDirtyFlag: skip={} / calc={}\r\nDebugUI: {} | Web: {} | Reloads: {}",
            tm->GetDebugTimeScale(), pauseState, autoState, gifSeconds, skipped, recalc,
            debugUiState, webState, SettingsHotReloader::GetInstance().GetReloadCount());
    };
    devCallbacks.getStageOptions = []() -> std::vector<DevelopmentStageOption> {
        auto* catalog = StageCatalog::GetInstance();
        if (catalog->GetStages().empty()) {
            catalog->Load();
        }
        std::vector<DevelopmentStageOption> options;
        for (const auto& st : catalog->GetStages()) {
            const std::string display = st.name.empty() ? st.id : (st.id + " (" + st.name + ")");
            std::wstring wide;
            const int len = MultiByteToWideChar(CP_UTF8, 0, display.c_str(), static_cast<int>(display.size()), nullptr, 0);
            if (len > 0) {
                wide.resize(static_cast<size_t>(len));
                MultiByteToWideChar(CP_UTF8, 0, display.c_str(), static_cast<int>(display.size()), wide.data(), len);
            }
            options.push_back({ st.id, std::move(wide) });
        }
        return options;
    };
    devCallbacks.jumpToStage = [](const std::string& stageId) {
        auto* sm = SceneManager::GetInstance();
        sm->ClearGameplayCheckpoint();
        if (stageId == "tutorial") {
            sm->RequestStage01TrainingWithLoading(true);
        } else {
            sm->RequestGamePlaySceneWithLoading(stageId);
        }
        Logger::Log("[DevTool] Jump to stage: " + stageId);
    };
    devCallbacks.returnToTitle = []() {
        auto* sm = SceneManager::GetInstance();
        sm->ClearGameplayCheckpoint();
        sm->RequestTitleScene();
        Logger::Log("[DevTool] Return to TitleScene");
    };
    DevelopmentToolWindow::GetInstance().Initialize(WinApp::GetInstance()->GetHwnd(), std::move(devCallbacks));
#endif

    Logger::Log("Game Initialize End");
}

// 入力と各管理機能を更新し、現在のシーンを一フレーム進める。
void Game::Update()
{
    FpsMonitor::GetInstance().BeginFrame();
    FpsScope frameScope("Game.Update");
    if (IsIconic(WinApp::GetInstance()->GetHwnd())) { FpsMonitor::GetInstance().SkipFrame(); }
    TimeManager::GetInstance()->Update();
    { FpsScope scope("Audio.Update"); SoundManager::GetInstance()->Update(); }

    // フレーム全体の開始
    Profiler::GetInstance()->BeginFrame();
    Profiler::GetInstance()->Update();

#if defined(_DEBUG) || defined(ENABLE_PERFORMANCE_LOG)
    UpdatePerformanceLog();
#endif

    { FpsScope scope("Input.Update"); Input::GetInstance()->Update(); }

    if (Input::GetInstance()->IsKeyTrigger(DIK_F11)) {
        if (!renderer_->ToggleFullscreen()) {
            Logger::Log("F11 display switch failed");
        }
        WinApp* window = WinApp::GetInstance();
        window->SetCursorVisible(window->IsCursorVisible());
    }

    ScreenshotManager::GetInstance()->Update();
    GifRecordingManager::GetInstance()->Update();
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    const bool gifShiftHeld = Input::GetInstance()->IsKeyPressed(DIK_LSHIFT) ||
        Input::GetInstance()->IsKeyPressed(DIK_RSHIFT);
    if (!gifShiftHeld && Input::GetInstance()->IsKeyTrigger(DIK_F7)) {
        GifRecordingManager::GetInstance()->ChangeRecordingDuration(-1);
    }
    if (Input::GetInstance()->IsKeyTrigger(DIK_F8)) {
        GifRecordingManager::GetInstance()->ChangeRecordingDuration(1);
    }
    if (Input::GetInstance()->IsKeyTrigger(DIK_F9)) {
        GifRecordingManager::GetInstance()->ToggleRecording();
    }
    if (Input::GetInstance()->IsKeyTrigger(DIK_F12)) {
        bool savePng = false;
        if (Input::GetInstance()->IsKeyPressed(DIK_LSHIFT) ||
            Input::GetInstance()->IsKeyPressed(DIK_RSHIFT)) {
            savePng = true;
        }
        ScreenshotManager::GetInstance()->RequestCapture(savePng);
    }
#endif

#if defined(ENABLE_DEVELOPMENT_TOOLS)
    if (gIsWebPanelStarted) {
        DevelopmentWebPanel::GetInstance().Poll();
    }
#endif
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    if (Input::GetInstance()->IsKeyTrigger(DIK_F2)) {
        auto& toolWindow = DevelopmentToolWindow::GetInstance();
        if (!toolWindow.IsVisible()) {
            // フルスクリーン中なら 1280x720 ウィンドウモードへ戻してから横に表示する。
            WinApp* window = WinApp::GetInstance();
            if (window->IsBorderlessFullscreen() && renderer_) {
                renderer_->ToggleFullscreen();
            }
            toolWindow.Show();
        } else {
            toolWindow.Hide();
        }
    }
    DevelopmentToolWindow::GetInstance().Update(
        TimeManager::GetInstance()->GetUnscaledDeltaTime(),
        Object3d::GetWorldUpdateRecalculatedCount(),
        Object3d::GetWorldUpdateSkippedCount());
    Object3d::ResetWorldUpdateStats();
    if (Input::GetInstance()->IsKeyTrigger(DIK_F5)) {
        SettingsHotReloader::GetInstance().ReloadAll();
    }
    if (Input::GetInstance()->IsKeyTrigger(DIK_F3)) {
        const float scale = TimeManager::GetInstance()->CycleDebugTimeScale();
        Logger::Log(std::format("[DevTime] DebugTimeScale = {:.2f}x", scale));
    }
    if (Input::GetInstance()->IsKeyTrigger(DIK_F10)) {
        showDebugUI_ = !showDebugUI_;
        DebugRenderer::GetInstance()->SetVisible(showDebugUI_);
#if defined(ENABLE_DEVELOPMENT_TOOLS)
        DevelopmentWebPanel::GetInstance().SetLegacyUiVisible(showDebugUI_);
#endif
    }
#endif

#ifdef USE_IMGUI
    ImGuiManager::GetInstance()->Begin();
#endif

    {
        ProfilerScope scope("SceneUpdate");
        FpsScope fpsScope("Scene.Update");
        SceneManager::GetInstance()->Update();
    }
    
    DebugRenderer::GetInstance()->Update();
    
#ifdef USE_IMGUI
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    // Pause controls use the game's own UI in every configuration.
    SceneManager::GetInstance()->DrawImGui();
#else
    if (showDebugUI_) {
        SceneManager::GetInstance()->DrawImGui();
    }
#endif
#endif

    const auto* sceneManager = SceneManager::GetInstance();
    bool shouldShowCursor = isMouseCursorVisible_ || sceneManager->IsPauseMenuOpen() ||
        sceneManager->WantsMouseCursor();
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    shouldShowCursor = shouldShowCursor || sceneManager->WantsDevelopmentCursor();
#endif
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    shouldShowCursor = shouldShowCursor || DevelopmentToolWindow::GetInstance().IsVisible();
#endif
    WinApp* window = WinApp::GetInstance();
    if (shouldShowCursor != window->IsCursorVisible()) { window->SetCursorVisible(shouldShowCursor); }
    
    {
        ProfilerScope scope("Renderer");
        FpsScope fpsScope("Render.Update");
        renderer_->Update();
    }
    
#ifdef USE_IMGUI
    if (showDebugUI_) {
#if !defined(ENABLE_DEVELOPMENT_TOOLS)
        renderer_->DrawImGui();
#endif
        Profiler::GetInstance()->DrawImGui();
    }

    ImGuiManager::GetInstance()->End();
#endif
    
    // フレームの終了
    Profiler::GetInstance()->EndFrame();
}

// 描画処理を実行し、更新済みのゲーム画面を表示する。
void Game::Draw()
{
    auto& monitor = FpsMonitor::GetInstance();
    {
        FpsScope scope("Game.Draw");
        renderer_->Draw(SceneManager::GetInstance());
    }
    monitor.SetGpuFrame(renderer_->GetFrameGpuTimeMs(), renderer_->HasGpuTimingSample());
    monitor.SetGpuDetail("DLAA", renderer_->GetDlaaGpuTimeMs(), renderer_->HasDlaaTimingSample());
    monitor.SetCounter("ActiveEffects", EffectManager::GetInstance()->GetActiveEffects().size());
    monitor.EndFrame();
}

// シーンやエンジン機能を終了し、確保したリソースを解放する。
void Game::Finalize()
{
    WinApp::GetInstance()->SetCursorVisible(true);
    Logger::Log("Game Finalize Start");
    auto* dxCommon = DirectXCommon::GetInstance();
    dxCommon->LogShutdownGpuStatus("before_scene_finalize");
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    DevelopmentToolWindow::GetInstance().Finalize();
#endif
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    if (gIsWebPanelStarted) {
        DevelopmentWebPanel::GetInstance().Stop();
        gIsWebPanelStarted = false;
    }
#endif
   
    SceneManager::GetInstance()->Finalize();
    dxCommon->LogShutdownGpuStatus("after_scene_finalize");
    CollisionManager::Finalize();
    // EffectManagerの共通リソースはゲーム終了時にだけ破棄する。
    EffectManager::Finalize();
    dxCommon->LogShutdownGpuStatus("after_effect_finalize");
#ifdef USE_IMGUI
    ImGuiManager::Finalize();
#endif
    SceneManager::GetInstance()->SetRenderer(nullptr);
    dxCommon->LogShutdownGpuStatus("before_renderer_finalize");
    renderer_.reset();
    dxCommon->LogShutdownGpuStatus("after_renderer_finalize");

    GifRecordingManager::Finalize();
    ScreenshotManager::Finalize();

    SkinningObject3dManager::GetInstance()->Finalize();
    DebugRenderer::GetInstance()->Finalize();
    Object3dManager::GetInstance()->Finalize();
    TextRenderer::Finalize();
    FontManager::Finalize();
    SpriteManager::GetInstance()->Finalize();
    dxCommon->LogShutdownGpuStatus("before_model_finalize");
    ModelManager::GetInstance()->Finalize();
    dxCommon->LogShutdownGpuStatus("after_model_finalize");
    SkyBoxManager::GetInstance()->Finalize();
    LightManager::GetInstance()->Finalize();
    TextureManager::GetInstance()->Finalize();
    SrvManager::GetInstance()->Finalize();

    SoundManager::GetInstance()->Finalize();

    dxCommon->Finalize();

    WinApp::FinalizeInstance();

    // Profilerの解放
    Profiler::FinalizeInstance();

    Logger::Log("Game Finalize End");
}

#if defined(_DEBUG) || defined(ENABLE_PERFORMANCE_LOG)
// 性能計測ログを記録するための出力先と開始状態を準備する。
void Game::InitializePerformanceLog()
{
    SYSTEM_INFO systemInfo {};
    GetSystemInfo(&systemInfo);
    if (systemInfo.dwNumberOfProcessors > 0) {
        performanceLogProcessorCount_ = systemInfo.dwNumberOfProcessors;
    }

    performanceLogStartTime_ = std::chrono::steady_clock::now();
    performanceFrameStartTime_ = performanceLogStartTime_;
    performanceLogProcessTime_ = GetCurrentProcessCpuTime();
    performanceLogFrameCount_ = 0;
}

// フレームの計測値を集計し、一定の間隔で性能ログへ書き出す。
void Game::UpdatePerformanceLog()
{
    performanceLogFrameCount_++;

    const std::chrono::steady_clock::time_point now =
        std::chrono::steady_clock::now();
    performanceFrameStartTime_ = now;

    EffectManager* effectManager = EffectManager::GetInstance();
    // Counters still reset each frame; incident output is rate-limited by FpsMonitor.
    effectManager->ReportAndResetFramePerformance(0.0);

    const double elapsedSeconds =
        std::chrono::duration<double>(now - performanceLogStartTime_).count();
    if (elapsedSeconds < kPerformanceLogIntervalSeconds) {
        return;
    }

    const uint64_t currentProcessTime = GetCurrentProcessCpuTime();
    uint64_t processTimeDelta = 0;
    if (currentProcessTime >= performanceLogProcessTime_) {
        processTimeDelta =
            currentProcessTime - performanceLogProcessTime_;
    }
    const double availableProcessTime =
        elapsedSeconds *
        kFileTimeTicksPerSecond *
        static_cast<double>(performanceLogProcessorCount_);

    double processCpuUsage = 0.0;
    if (availableProcessTime > 0.0) {
        processCpuUsage =
            static_cast<double>(processTimeDelta) /
            availableProcessTime *
            kPercentScale;
    }

    const double fps =
        static_cast<double>(performanceLogFrameCount_) /
        elapsedSeconds;
    const double averageFrameTimeMs =
        elapsedSeconds *
        kMillisecondsPerSecond /
        static_cast<double>(performanceLogFrameCount_);

    Logger::Log(std::format(
        "[Performance] FPS={:.2f} FrameTime={:.2f}ms ProcessCPU={:.2f}% "
        "ParticleUpdateGPU={:.3f}ms ParticleDrawGPU={:.3f}ms",
        fps,
        averageFrameTimeMs,
        processCpuUsage,
        effectManager->GetParticleUpdateGpuTimeMs(),
        effectManager->GetParticleDrawGpuTimeMs()));
    Logger::Flush();

    performanceLogStartTime_ = now;
    performanceLogProcessTime_ = currentProcessTime;
    performanceLogFrameCount_ = 0;
}
#endif

// メインウィンドウを表示する。
void Game::ShowMainWindow()
{
    StartupTimingScope startupScope("Game.ShowWindow");
    WinApp* window = WinApp::GetInstance();
    window->Show();
    window->SetCursorVisible(window->IsCursorVisible());
}
