#pragma once

#include <numbers>
#include "../State/FearWormEntryPhase.h"
#include "Engine/Math/MathStruct.h"
#include <memory>

class Object3d;

// 水面の予兆から飛び出し移動、水しぶきまでを担当する。
class FearWormJumpOutState final : public FearWormEntryPhase {
public:
    // フィアワーム飛び出し外の状態のインスタンスを作る。
    FearWormJumpOutState();
    // フィアワーム飛び出し外の状態のインスタンスを破棄する。
    ~FearWormJumpOutState() override;
    // フィアワーム飛び出し外の状態を初期化する。
    void Initialize();
    // フィアワーム飛び出し外の状態に入るときの処理を行う。
    void Enter(FearWormEntryState& entry, FearWormEnemy& boss) override;
    // フィアワーム飛び出し外の状態を更新する。
    void Update(FearWormEntryState& entry, FearWormEnemy& boss) override;
    // 次の段階への遷移や登場の中断時に、水面の予兆・波紋を描画対象から外す。
    void Exit(FearWormEntryState& entry, FearWormEnemy& boss) override;
    // フィアワーム飛び出し外の状態を描画する。
    void Draw();

private:
    // スプラッシュIf必要を再生する。
    void PlaySplashIfNeeded(FearWormEntryState& entry, FearWormEnemy& boss);
    // 水面を更新する。
    void UpdateSurface(FearWormEntryState& entry, FearWormEnemy& boss);

    static constexpr float kSplashHeightOffset = 1.0f;
    static constexpr float kSurfaceRotationRadians = std::numbers::pi_v<float> / 2.0f;
    static constexpr Vector3 kSurfaceScale = { 42.0f, 68.0f, 1.0f };
    static constexpr float kSurfaceHeightOffset = 2.5f;
    static constexpr float kSurfaceOffsetZ = -14.0f;

    std::unique_ptr<Object3d> surface_;
    bool isSurfaceVisible_ = false;
};
