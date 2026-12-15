// エンジン機能とシーンを起動し、毎フレームの入力・更新・描画と終了時の解放を統括する。
#pragma once
#include "Engine/3D/ModelCommon.h"
#include <chrono>
#include <cstdint>
#include <memory>

class ImGuiManager;
class Renderer;
class SceneManager;
class TitleScene;
class WinApp;

// Game クラス
class Game {
public:
    Game();
    ~Game();

    // 基本処理
    void Initialize(bool showWindow = true, bool shouldStartFullscreen = false);
    // メインウィンドウを表示する。
    void ShowMainWindow();
    // 入力と各管理機能を更新し、現在のシーンを一フレーム進める。
    void Update();
    // 描画処理を実行し、更新済みのゲーム画面を表示する。
    void Draw();
    // シーンやエンジン機能を終了し、確保したリソースを解放する。
    void Finalize();

    // ウィンドウアプリを返す。
    WinApp* GetWinApp() const;

    // 終了要求の状態かを返す。
    bool IsEndRequest() const { return isEndRequested_; }

private:
#if defined(KOHAKU_RENDER_TESTS)
    friend class FxaaRenderTest;
#endif

#if defined(_DEBUG) || defined(ENABLE_PERFORMANCE_LOG)
    // 性能計測ログを記録するための出力先と開始状態を準備する。
    void InitializePerformanceLog();
    // フレームの計測値を集計し、一定の間隔で性能ログへ書き出す。
    void UpdatePerformanceLog();
#endif

    // Scene
    SceneManager* sceneManager_ = nullptr;

    // App

    ImGuiManager* imguiManager_ = nullptr;

    // Core システム

    // グラフィック / モデル
    ModelCommon modelCommon_;

    // game
    TitleScene* scene_;
    // ゲーム状態
    bool isEnd_ = false;

    bool isEndRequested_ = false;
    std::unique_ptr<Renderer> renderer_;

    bool isMouseCursorVisible_ = false;
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    bool showDebugUI_ = false;
#else
    bool showDebugUI_ = true;
#endif

#if defined(_DEBUG) || defined(ENABLE_PERFORMANCE_LOG)
    std::chrono::steady_clock::time_point performanceLogStartTime_;
    std::chrono::steady_clock::time_point performanceFrameStartTime_;
    uint64_t performanceLogProcessTime_ = 0;
    uint32_t performanceLogFrameCount_ = 0;
    uint32_t performanceLogProcessorCount_ = 1;
#endif
};
