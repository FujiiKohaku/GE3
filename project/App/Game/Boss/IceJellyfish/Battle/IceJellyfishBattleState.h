#pragma once

#include "../State/IceJellyfishState.h"
#include "PulseBarrage/IceJellyfishPulseBarrageAttack.h"
#include "IceSpear/IceJellyfishIceSpearAttack.h"
#include "IcePillar/IceJellyfishIcePillarAttack.h"
#include "Engine/Math/MathStruct.h"
#include <array>
#include <cstddef>
#include <cstdint>

// 浮遊移動、並行する3攻撃と、その進行状態を所有する。
class IceJellyfishBattleState final : public IceJellyfishState {
public:
    static constexpr size_t kTentacleCount = 6;
    static constexpr size_t kIcePillarModelCount = IceJellyfishIcePillarAttack::kModelCount;
    // アイスジェリーフィッシュ戦闘の状態を初期状態に戻す。
    void Reset();
    // アイスジェリーフィッシュ戦闘の状態を更新する。
    void Update(IceJellyfish& boss) override;
    // アイスジェリーフィッシュ戦闘の状態を抜けるときの処理を行う。
    void Exit(IceJellyfish& boss) override;
    // 保留中攻撃を発生させる。
    void EmitPendingAttacks(IceJellyfish& boss) { iceSpearAttack_.EmitPendingVolleys(boss); }
    // 氷の槍姿勢の重みを返す。
    float GetIceSpearPoseWeight() const { return iceSpearAttack_.GetPoseWeight(); }
    // 氷柱モデルがあるかを返す。
    bool HasIcePillarModels() const { return icePillarAttack_.HasModels(); }
    // 氷柱位置一覧を返す。
    const std::array<Vector3, 2>& GetIcePillarPositions() const { return icePillarAttack_.GetPositions(); }
    // 氷柱モデル位置一覧を返す。
    const std::array<Vector3, kIcePillarModelCount>& GetIcePillarModelPositions() const { return icePillarAttack_.GetModelPositions(); }
    // 氷柱触手の状態かを返す。
    bool IsIcePillarTentacle(size_t tentacle) const;
    // 氷柱チャージを返す。
    float GetIcePillarCharge() const;
    // 氷柱モデルの倍率の重みを返す。
    float GetIcePillarModelScaleWeight() const;
    // 氷の槍エミッターの状態かを返す。
    bool IsIceSpearEmitter(const IceJellyfish& boss, size_t tentacle, size_t segment) const;
    // 氷の槍触手選択中の状態かを返す。
    bool IsIceSpearTentacleSelected(size_t tentacle) const;
    // 氷の槍照準の対象を返す。
    Vector3 GetIceSpearAimTarget(size_t tentacle) const;

    // 攻撃触手の方向を適用する。
    Vector3 ApplyAttackTentacleDirection(const IceJellyfish& boss,
        const IceJellyfishAttackMotionContext& context, const Vector3& direction) const;
    // 攻撃触手の色を適用する。
    Vector4 ApplyAttackTentacleColor(const IceJellyfish& boss,
        const IceJellyfishAttackMotionContext& context, const Vector4& baseColor) const;

private:
    // Jellyfish攻撃テストを実行する。
    friend bool RunJellyfishAttackTests();
    // アイスジェリーフィッシュの状態テストを実行する。
    friend bool RunIceJellyfishStateTests();
    // 攻撃シーケンスを更新する。
    void UpdateAttackSequence(IceJellyfish& boss, float floatPhase, float deltaTimeSeconds);
    IceJellyfishPulseBarrageAttack pulseBarrageAttack_;
    IceJellyfishIceSpearAttack iceSpearAttack_;
    IceJellyfishIcePillarAttack icePillarAttack_;
    int32_t nextAttackIndex_ = 0;
    bool isPulseAttackArmed_ = false;
    float attackIntervalRemainingSeconds_ = 0.0f;
};
