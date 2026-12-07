// タイトル・ゲームプレイなどのシーンが共通して持つ、初期化・更新・描画・終了の窓口。
#pragma once
#include "Engine/Shadow/ShadowSettings.h"
class ShadowMapRenderer;
class DxrRenderer;


// シーン基底クラス
class BaseScene {
public:
    // 各シーンが必ず実装すべき基本処理
    virtual void Initialize() = 0;

    virtual void Finalize() = 0;

    virtual void Update() = 0;

    virtual void Draw2D() = 0;
    virtual void Draw3D() = 0;
    // Submit all RT participants independently of raster visibility. False retains Draw compatibility.
    virtual bool SubmitRaytracingScene(DxrRenderer&) { return false; }
    virtual void DrawShadow(ShadowMapRenderer&) {}
    virtual ShadowSettings GetShadowSettings() const { return {}; }
    virtual void DrawParticle() = 0;
    virtual void DrawImGui() = 0;
#if defined(ENABLE_DEVELOPMENT_TOOLS)
    virtual bool WantsDevelopmentCursor() const { return false; }
#endif

    // 仮想デストラクタ（必須）
    virtual ~BaseScene() = default;
};
