#pragma once

#include "App/Game/Enemy/NormalEnemy/NormalEnemy.h"
#include "App/Game/Enemy/TurretEnemy/TurretEnemyAim.h"
#include "App/Game/Enemy/TurretEnemy/TurretShotFeedback.h"
#include <array>

// 土台は固定し、旋回台と砲身を独立して動かす砲台。
class TurretEnemy : public BaseEnemy {
public:
    // 出現データでこの敵の種類を識別するIDを返す。
    std::string_view GetAppearanceId() const override { return "TurretEnemy"; }
    // 砲台敵を初期化する。
    void Initialize(Model* baseModel, Model* yawModel, Model* barrelModel, Model* bulletModel,
        Player* player, const NormalEnemySettings& settings);
    // 位置を設定する。
    void SetPosition(const Vector3& position) override;
    // 回転を設定する。
    void SetRotate(const Vector3& rotation) override;
    // 砲台敵を更新する。
    void Update() override;
    // 砲台敵を描画する。
    void Draw() override;
    // 影を生成するためにモデルを描画する。
    void DrawShadow(ShadowMapRenderer& renderer) override;
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer) override;
    // 当たり判定に使うパーツを出力先に追加する。
    void GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const override;

private:
    struct LocalBounds {
        Vector3 center {};
        Vector3 size {};
    };
    // 有効な現在のターゲットの座標を取得する。
    void Move() override;
    // 指定された座標に向けて砲台の旋回角と仰角を更新する。
    void Move(const Vector3& targetPosition);
    // 攻撃の発動条件を確認し、この敵の攻撃処理を進める。
    void Attack() override;
    // アニメーションを更新する。
    void UpdateAnimation() override;
    // 描画用の変換を更新する。
    void UpdateRenderTransform(float hitScale, float deltaSeconds) override;
    // 姿勢を更新する。
    void UpdatePose();
    // パーツに設定を反映する。
    void ConfigurePart(Object3d& object, Model* model);
    // ローカル境界を計算する。
    static LocalBounds CalculateLocalBounds(const Model& model);
    std::unique_ptr<Object3d> yawObject_;
    std::unique_ptr<Object3d> barrelObject_;
    std::unique_ptr<Object3d> muzzleFlashObject_;
    std::array<LocalBounds, 3> localBounds_ {};
    TurretEnemyPose pose_;
    Player* player_ = nullptr;
    Model* bulletModel_ = nullptr;
    float yawRadians_ = std::numbers::pi_v<float>;
    float pitchRadians_ = 0.0f;
    TurretShotCycle shotCycle_;
    float fireIntervalSeconds_ = 2.0f;
    float bulletSpeedPerFrame_ = 0.48f;
    float shotElapsedSeconds_ = TurretShotFeedback::kRecoilDurationSeconds;
    Vector3 shotMuzzlePosition_ {};
};
