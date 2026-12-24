#pragma once

#include "../Common/IceJellyfishAttackMotion.h"
#include <array>
#include <cstddef>
#include <cstdint>

class IceJellyfish;

class IceJellyfishIceSpearAttack final {
public:
    // アイスジェリーフィッシュ氷の槍攻撃を初期状態に戻す。
    void Reset();
    static constexpr int32_t kVolleyCount = 3;
    // 姿勢の重みを返す。
    float GetPoseWeight() const { return iceSpearPoseWeight_; }
    // 触手の方向を適用する。
    Vector3 ApplyTentacleDirection(const IceJellyfish& boss, const IceJellyfishAttackMotionContext& context,
        const Vector3& direction) const;
    // 触手の色の適用を試みる。
    bool TryApplyTentacleColor(const IceJellyfish& boss, const IceJellyfishAttackMotionContext& context,
        const Vector4& baseColor, Vector4& color) const;
    // エミッターの状態かを返す。
    bool IsEmitter(const IceJellyfish& boss, size_t tentacle, size_t segment) const;
    // 触手選択中の状態かを返す。
    bool IsTentacleSelected(size_t tentacle) const;
    // 照準の対象を返す。
    Vector3 GetAimTarget(size_t tentacle) const;
    // アイスジェリーフィッシュ氷の槍攻撃を開始する。
    void Start(IceJellyfish& boss);
    // アイスジェリーフィッシュ氷の槍攻撃を更新する。
    void Update(IceJellyfish& boss, float deltaTimeSeconds);
    // 保留中一斉射撃を発生させる。
    void EmitPendingVolleys(IceJellyfish& boss);

private:
    // Jellyfish攻撃テストを実行する。
    friend bool RunJellyfishAttackTests();
    // アイスジェリーフィッシュの状態テストを実行する。
    friend bool RunIceJellyfishStateTests();
    struct PendingVolley {
        int32_t volley;
        int32_t tentacle;
        Vector3 target;
    };
    // 一斉射撃を発射する。
    void FireVolley(IceJellyfish& boss, const PendingVolley& shot);
    std::array<PendingVolley, static_cast<size_t>(kVolleyCount)> pendingVolleys_ {};
    size_t pendingVolleyCount_ = 0;
    Vector3 lockedTarget_ {};
    std::array<int32_t, static_cast<size_t>(kVolleyCount)> iceSpearTentacles_ { -1, -1, -1 };
    int32_t iceSpearVolley_ = -1;
    float iceSpearTimer_ = 0.0f;
    float iceSpearPoseWeight_ = 0.0f;
};
