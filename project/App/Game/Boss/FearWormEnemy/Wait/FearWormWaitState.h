#pragma once

#include "../State/FearWormState.h"
#include "Engine/Math/MathStruct.h"

class FearWormWaitState final : public FearWormState {
public:
    // 開始の位置を設定する。
    void SetStartPosition(const Vector3& position) { startPosition_ = position; }
    // フィアワーム待機状態を更新する。
    void Update(FearWormEnemy& boss) override;

private:
    // プレイヤーの左上かつ前方に、待機中の目標位置を求める。
    static Vector3 CalculateWaitingPosition(const Vector3& playerPosition, float forwardOffset);
    // プレイヤー不在時は、配置位置を基準に緩やかに動く待機先を求める。
    static Vector3 CalculateFallbackTarget(const Vector3& startPosition, float elapsedSeconds);

    // 待機先の計算と登場開始距離の判定に使う配置基準。
    Vector3 startPosition_ {};
};
