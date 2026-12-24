#pragma once

#include "../Common/IceJellyfishAttackMotion.h"
#include <array>
#include <cstddef>
#include <cstdint>

class IceJellyfish;

class IceJellyfishIcePillarAttack final {
public:
    // アイスジェリーフィッシュ氷柱攻撃を初期状態に戻す。
    void Reset();
    static constexpr size_t kModelCount = 6;
    static constexpr int32_t kWaveCount = 3;
    static constexpr int32_t kLaneCount = 3;
    // モデルがあるかを返す。
    bool HasModels() const { return icePillarModelSpawnedForWave_; }
    // 位置一覧を返す。
    const std::array<Vector3, 2>& GetPositions() const { return icePillarPositions_; }
    // モデル位置一覧を返す。
    const std::array<Vector3, kModelCount>& GetModelPositions() const { return icePillarModelPositions_; }
    // 触手の方向を適用する。
    Vector3 ApplyTentacleDirection(const IceJellyfish& boss, const IceJellyfishAttackMotionContext& context,
        const Vector3& direction) const;
    // 触手の色を適用する。
    Vector4 ApplyTentacleColor(const IceJellyfishAttackMotionContext& context, const Vector4& baseColor) const;
    // アイスジェリーフィッシュ氷柱攻撃を開始する。
    void Start(IceJellyfish& boss);
    // アイスジェリーフィッシュ氷柱攻撃を更新する。
    void Update(IceJellyfish& boss, float deltaTimeSeconds);
    // 触手選択中の状態かを返す。
    bool IsTentacleSelected(size_t tentacle) const;
    // チャージを返す。
    float GetCharge() const;
    // モデルの倍率の重みを返す。
    float GetModelScaleWeight() const;

private:
    // Jellyfish攻撃テストを実行する。
    friend bool RunJellyfishAttackTests();
    // アイスジェリーフィッシュの状態テストを実行する。
    friend bool RunIceJellyfishStateTests();
    // 警告を準備する。
    void PrepareWarning(IceJellyfish& boss);
    // プレイヤー一度だけにダメージを与える。
    void DamagePlayerOnce(IceJellyfish& boss, int32_t waveIndex, int damage);
    int32_t icePillarWave_ = -1;
    int32_t icePillarSafeLane_ = 1;
    float icePillarTimer_ = 0.0f;
    std::array<Vector3, 2> icePillarPositions_ {};
    std::array<Vector3, kModelCount> icePillarModelPositions_ {};
    float icePillarModelTimer_ = 0.0f;
    bool icePillarModelSpawnedForWave_ = false;
    std::array<bool, static_cast<size_t>(kWaveCount)> hasHitPlayerByWave_ {};
};
