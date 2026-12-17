// タイトル・ゲームプレイなどのシーンが共通して持つ、初期化・更新・描画・終了の窓口。
#pragma once
#include "Engine/Shadow/ShadowSettings.h"
#include <string>
class ShadowMapRenderer;
class DxrRenderer;


// シーン基底クラス
class BaseScene {
public:
    // 各シーンが必ず実装すべき基本処理
    virtual void Initialize() = 0;

    // シーンの基底クラスの終了処理を行う。
    virtual void Finalize() = 0;

    // シーンの基底クラスを更新する。
    virtual void Update() = 0;

    // 画面に重ねる2D要素を描画する。
    virtual void Draw2D() = 0;
    // シーン内の3D要素を描画する。
    virtual void Draw3D() = 0;
    // Submit all RT participants independently of raster visibility. False retains Draw compatibility.
    virtual bool SubmitRaytracingScene(DxrRenderer&) { return false; }
    // この実装では描画影を行わない。
    virtual void DrawShadow(ShadowMapRenderer&) {}
    // 影の設定を返す。
    virtual ShadowSettings GetShadowSettings() const { return {}; }
    // パーティクルを描画する。
    virtual void DrawParticle() = 0;
    // ImGuiの編集・確認用UIを描画する。
    virtual void DrawImGui() = 0;
    virtual bool WantsMouseCursor() const { return false; }
    // 段階的リソース読み込みに対応するシーン向けインターフェース。
    virtual bool SupportsProgressiveLoading() const { return false; }
    virtual void PrepareLoadingFont() const {}
    virtual void BeginLoadingResources() {}
    virtual void PrepareEnemyBulletTrails() {}
    virtual void UpdateLoadingResources() {}
    virtual float GetLoadingResourceProgress() const { return 1.0f; }
    virtual bool AreLoadingResourcesReady() const { return true; }
    virtual bool HasLoadingAssets() const { return false; }
    virtual std::string GetLoadingStageLabel() const { return "none"; }
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    // 開発カーソルが必要かを返す。
    virtual bool WantsDevelopmentCursor() const { return false; }
#endif

    // 仮想デストラクタ（必須）
    virtual ~BaseScene() = default;
};
