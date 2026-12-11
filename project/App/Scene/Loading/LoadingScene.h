// 次のステージのリソースや文字を準備し、読み込みが完了したらプレイ画面へ切り替える。
#pragma once

#include "App/Scene/Common/BaseScene.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"

#include <array>
#include <cstddef>
#include <chrono>
#include <memory>

class GamePlayScene;

class LoadingScene : public BaseScene {
public:
    // ロードシーンのインスタンスを作る。
    LoadingScene(std::unique_ptr<BaseScene> nextScene, bool simulationBoot = false)
        : nextScene_(std::move(nextScene)), simulationBoot_(simulationBoot) {}

    // 読み込み画面を準備し、遷移先に必要なリソースの読み込みを開始する。
    void Initialize() override;
    // ロードシーンの終了処理を行う。
    void Finalize() override;
    // 読み込みの完了を確認し、必要な文字も準備してから遷移先へ進む。
    void Update() override;
    // 読み込み中の表示を画面へ描画する。
    void Draw2D() override;
    // シーン内の3D要素を描画する。
    void Draw3D() override;
    // このクラスではこの描画経路を使用しないため、処理を行わない。
    void DrawParticle() override;
    // ImGuiの編集・確認用UIを描画する。
    void DrawImGui() override;

private:
    enum class EntryStep { LoadResources, WarmUpDlaa, PrepareBulletTrails };

    static constexpr std::size_t kFeatherRingCount = 16;

    // シェーダーウォームアップ上を更新する。
    void UpdateShaderWarmUp();
    // 演出を更新する。
    void UpdatePresentation(float progress, std::chrono::steady_clock::time_point now);
    // 羽リングとパーセント表示を更新する。
    void UpdateFeatherRingVisual(float progress, float elapsedSeconds);
    // シーン登場を更新する。
    void UpdateSceneEntry(GamePlayScene& gamePlayScene);

    std::unique_ptr<BaseScene> nextScene_;
    std::unique_ptr<Sprite> loadingScreenSprite_;
    std::array<std::unique_ptr<Sprite>, kFeatherRingCount> featherRingSprites_;
    std::unique_ptr<Sprite> tipPanelSprite_;
    std::unique_ptr<Sprite> tipAccentSprite_;
    std::unique_ptr<Text> progressPercentText_;
    std::unique_ptr<Text> loadingText_;
    std::unique_ptr<Text> tipText_;
    int lastDisplayedPercent_ = -1;
    float elapsedPresentationSeconds_ = 0.0f;
    bool hasDrawnFirstFrame_ = false;
    bool gameResourcesInitialized_ = false;
    bool simulationBoot_ = false;
    bool hasPreparedSceneFont_ = false;
    EntryStep entryStep_ = EntryStep::LoadResources;
    std::size_t shaderWarmUpCount_ = 0;
    std::size_t nextShaderWarmUpIndex_ = 0;
    double shaderWarmUpCpuMs_ = 0.0;
    double maxLoadingUpdateMs_ = 0.0;
    std::chrono::steady_clock::time_point loadingStart_;
    std::chrono::steady_clock::time_point previousPresentationUpdate_;
    float displayedProgress_ = 0.0f;
};
