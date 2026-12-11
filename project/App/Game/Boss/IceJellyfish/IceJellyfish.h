// 頭・触手・氷柱で構成するボス。攻撃パターン、部位ごとのHPと当たり判定を扱う。
#pragma once

#include "App/Game/Boss/Common/BaseBoss.h"
#include "App/Game/Boss/Common/BossPartHitScale.h"
#include "PoseController/IceJellyfishPoseController.h"
#include "Wait/IceJellyfishWaitState.h"
#include "Entry/IceJellyfishEntryState.h"
#include "Battle/IceJellyfishBattleState.h"
#include "Dead/IceJellyfishDeadState.h"
#include "Engine/CollisionManager/CollisionManager.h"
#include "Engine/Math/MatrixMath.h"
#include <array>
#include <memory>
#include <vector>

class Camera;
class Model;
class Player;

class IceJellyfish final : public BaseBoss {
public:
    enum class BossState { Wait, Entry, Battle, Dead };
    // アイスジェリーフィッシュのインスタンスを作る。
    IceJellyfish();
    // ボスの状態を返す。
    BossState GetBossState() const { return state_; }
    static constexpr float kMaxHp = 120.0f;
    static constexpr size_t kTentacleCount = IceJellyfishPoseController::kTentacleCount;
    static constexpr size_t kSegmentsPerTentacle = IceJellyfishPoseController::kSegmentsPerTentacle;
    static constexpr size_t kIcePillarModelCount = IceJellyfishBattleState::kIcePillarModelCount;

    using PresentationPositions = BossPresentationPositions;

    // 演出を返す。
    BossPresentation GetPresentation(bool didEnterMadMode) const override;
    // ボスの現在位置に合わせて、ライトと霧の位置を計算する。
    PresentationPositions GetPresentationPositions() const;

    // 頭・触手と氷柱を用意し、攻撃と部位HPを初期状態にする。
    void Initialize(Camera* camera, Model* bulletModel, Player* player);
    // 生存状態を確認し、攻撃の進行と部位の姿勢を更新する。
    void Update() override;
    // 現在表示するモデルや追加パーツを描画する。
    void Draw() override;
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer) override;
    // 影を生成するためにモデルを描画する。
    void DrawShadow(ShadowMapRenderer& renderer) override;
    // 配置の基準位置を変更し、部位の位置も更新する。
    void SetPosition(const Vector3& position) override;
    // 現在位置を返す。
    Vector3 GetPosition() const override { return basePosition_; }

    // 弾の移動区間と各部位を調べ、最も手前で当たった部位を返す。
    SweepHit SweepBullet(
        const Sphere& bullet, const Vector3& movement, int32_t& partIndex) const override;
    // 命中した部位へダメージを渡し、命中位置を使う演出につなげる。
    void OnBulletHit(int32_t partIndex, float damage, const Vector3& position) override;
    // 照準が頭や触手を狙えるように、各部位をレイ判定へ登録する。
    void RegisterRaycastTargets(CollisionObjectId& nextObjectId) const override;
    // 弾が障害物に遮られるかを確認する必要があるかを返す。
    bool RequiresBulletOcclusionCheck() const override { return true; }
    // 部位や特殊攻撃の当たり判定を、開発用の線で可視化する。
    void DrawCollisionDebug() const;
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    // デバッグ表示を作成する。
    std::unique_ptr<BaseEnemyDebugView> CreateDebugView() override;
#endif

    // 現在の部位配置を、接触判定に使う球の一覧へ変換する。
    void GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const override;
    // 指定部位が現在ダメージを受けられるかを確認する。
    bool IsCollisionPartDamageable(int32_t partIndex) const override;
    // 頭や触手など、命中先の部位に対応するHPを減らす。
    void ApplyDamageToPart(int32_t partIndex, float damage) override;
    // 防御中の部位に命中したことを、エフェクトで伝える。
    void OnCollisionPartGuarded(int32_t partIndex, const Vector3& position) override;

    // 撃破演出が終わったかを返す。
    bool IsDeathSequenceFinished() const override { return deadState_.IsDeathSequenceFinished(); }
    // 怒り状態が続いているかを返す。
    bool IsMadModeActive() const override { return GetHealth() <= kMaxHp * kMadModeHealthThreshold; }
    // ビームがプレイヤーに当たっているかを返す。
    bool IsBeamHittingPlayer() const override { return false; }
    // 頭の残りHPをHUD用の割合として返す。
    float GetHeadHpFraction() const override;
    // 触手などの残りHPをHUD用の割合として返す。
    float GetBodyHpFraction() const override;
    // 頭上HPゲージを表示すべき状態かを返す。
    bool ShouldShowHpGauge() const override { return !IsDead() && state_ == BossState::Battle; }
    // 頭上HPゲージの基準となるワールド位置を返す。
    Vector3 GetHpGaugeAnchorPosition() const override { return { bodyPosition_.x, bodyPosition_.y + 10.0f, bodyPosition_.z }; }
    // 頭部へのダメージが現在有効かを返す。
    bool IsHeadHpVulnerable() const override { return coreExposed_; }
    // HUD表示用のボス名を返す。
    const char* GetBossDisplayName() const override { return "ICE JELLYFISH"; }
    // HPを返す。
    float GetHp() const { return GetHealth(); }

    // 攻撃用の読み取りと操作。モデル配列やプレイヤー自体は公開しない。
    bool HasAttackTarget() const { return player_ != nullptr; }
    // 攻撃対象の位置を返す。
    Vector3 GetAttackTargetPosition() const;
    // 攻撃胴体の位置を返す。
    Vector3 GetAttackBodyPosition() const { return bodyPosition_; }
    // 攻撃ホバー中心を返す。
    Vector3 GetAttackHoverCenter() const { return { hoverCenterX_, hoverCenterY_, 0.0f }; }
    // 攻撃弾モデルを返す。
    Model* GetAttackBulletModel() const { return bulletModel_; }
    // 攻撃区間の位置を返す。
    Vector3 GetAttackSegmentPosition(size_t tentacle, size_t segment) const;
    // プレイヤーがいる場合に攻撃ダメージを与え、適用できたかを返す。
    bool ApplyAttackDamageToPlayer(int damage);
    // 攻撃弾を出現させる。
    void SpawnAttackBullet(std::unique_ptr<EnemyBullet> bullet);
    // 指定した触手の節が破壊されずに残っているかを調べる。
    bool IsSegmentAlive(size_t tentacle, size_t segment) const;

private:
    friend class IceJellyfishPoseController;
    friend class IceJellyfishWaitState;
    friend class IceJellyfishEntryState;
    friend class IceJellyfishBattleState;
    friend class IceJellyfishDeadState;
    // アイスジェリーフィッシュの状態テストを実行する。
    friend bool RunIceJellyfishStateTests();
    static constexpr int32_t kMaxStateUpdatesPerFrame = 3;
    // 状態を切り替える。
    void ChangeState(BossState state);
    // 状態を初期状態に戻す。
    void ResetStates();
    // 状態を更新する。
    void UpdateState();
    // 撃破が起きたときに状態や表示を反映する。
    void OnDeath() override;
    // Jellyfish攻撃テストを実行する。
    friend bool RunJellyfishAttackTests();
    // アイスジェリーフィッシュ当たり判定テストを実行する。
    friend int RunIceJellyfishCollisionTests();

    // 当たり判定箱を生成する。
    static OBB MakeCollisionBox(const Matrix4x4& world, const Vector3& center, const Vector3& size);
    // 傘衝突形状を組み立てる。
    static void BuildBellColliders(const Matrix4x4& bellWorld, float pulse, std::vector<OBB>& boxes, const Vector4& animation = {});
    static constexpr float kMadModeHealthThreshold = 0.35f;
    static constexpr float kHoverDistance = 125.0f;
    static constexpr float kSegmentHp = 9.0f;
    static constexpr float kTentacleMaxHp = kSegmentHp * static_cast<float>(kSegmentsPerTentacle);
    static constexpr int32_t kCorePart = 0;
    static constexpr int32_t kFirstSegmentPart = 1;
    static constexpr int32_t kBellPart = 100;

    // モデルと描画設定から、ボスの一部として使うオブジェクトを生成する。
    std::unique_ptr<Object3d> CreatePart(
        Camera* camera, const char* modelPath, const Vector4& color, bool ice);

    // 攻撃の姿勢と揺れを反映して、頭や触手の位置・回転・大きさを更新する。
    void UpdatePartTransforms(float deltaTimeSeconds = 0.0f);
    // 指定した触手の節が破壊されずに残っているかを調べる。
    // すべての触手の破壊状態を確認する。
    bool AreAllTentaclesDestroyed() const;
    // 触手番号と節番号を、当たり判定で共通に使う部位番号へ変換する。
    int32_t SegmentPartIndex(size_t tentacle, size_t segment) const;
    // 今回の命中が現在の候補より手前なら、命中結果と部位番号を置き換える。
    static void ConsiderNearestHit(SweepHit& nearest, int32_t& partIndex,
        const SweepHit& hit, int32_t candidatePart);

    std::unique_ptr<Object3d> bell_;
    std::unique_ptr<Object3d> core_;
    std::array<std::array<std::unique_ptr<Object3d>, kSegmentsPerTentacle>,
        kTentacleCount> tentacles_;
    std::array<std::unique_ptr<Object3d>, kIcePillarModelCount> icePillarModels_;
    std::array<float, kTentacleCount> tentacleHp_ {};
    std::array<BossPartHitScale, kFirstSegmentPart + kTentacleCount * kSegmentsPerTentacle> hitScales_ {};
    IceJellyfishPoseController poseController_;

    Camera* camera_ = nullptr;
    Model* bulletModel_ = nullptr;
    Player* player_ = nullptr;
    Vector3 basePosition_ {};
    Vector3 bodyPosition_ {};
    float hoverCenterX_ = 0.0f;
    float hoverCenterY_ = 0.0f;
    float animationTime_ = 0.0f;
    float hitFlashTime_ = 0.0f;
    bool coreExposed_ = false;

    std::vector<OBB> bellColliders_;
    std::vector<OBB> tentacleColliders_;
    std::vector<int32_t> tentacleColliderParts_;
    Sphere coreCollider_ {};

    IceJellyfishWaitState waitState_;
    IceJellyfishEntryState entryState_;
    IceJellyfishBattleState battleState_;
    IceJellyfishDeadState deadState_;
    BossState state_ = BossState::Wait;
    IceJellyfishState* currentState_ = nullptr;
};
