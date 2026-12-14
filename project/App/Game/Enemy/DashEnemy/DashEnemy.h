#pragma once
#include "App/Game/Enemy/BaseEnemy.h"
#include "DashEnemyMotion.h"

class Player;

class DashEnemy : public BaseEnemy {
public:
    static constexpr float kBodySize = 4.0f;
    static constexpr float kAttackRadius = 2.0f;
    // 出現データでこの敵の種類を識別するIDを返す。
    std::string_view GetAppearanceId() const override { return "DASHENEMY"; }
    // 耐久値と突進の設定を読み込み、本体・警告線・軌跡の描画を準備する。
    void Initialize(Model* bodyModel, Model* warningModel, Player* player, const LevelData::DashEnemySpawnData& settings);
    // 配置位置を設定し、突進の進行状態とプレイヤーへの接触記録を初期化する。
    void SetPosition(const Vector3& position) override;
    // 突進の移動状態が保持する現在位置を返す。
    Vector3 GetPosition() const override { return motion_.position; }
    // プレイヤーの位置と速度から突進の各段階を進め、本体と警告表示を更新する。
    void Update() override;
    // 見えている場合に本体と、突進の段階に応じた警告線や軌跡を描画する。
    void Draw() override;
    // 本体が表示されている間だけ影用の描画を行う。
    void DrawShadow(ShadowMapRenderer& renderer) override;
    // 本体が表示されている間だけレイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer) override;
    // 有効な場合に本体の箱型当たり判定を出力先に追加する。
    void GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const override;
    // 突進中の敵と弾の相対移動を使い、最初の命中位置を調べる。
    SweepHit SweepBullet(const Sphere& bullet, const Vector3& movement, int32_t& partIndex) const override;
    // 現在の突進の移動状態を返す。
    const DashEnemyMotion& GetMotion() const { return motion_; }
    // 障害物に当たった位置で突進を止める。
    void StopAtObstacle(size_t segment, float fraction);
    // 警告線の長さを突進距離の範囲内に収め、表示を更新する。
    void SetWarningLength(float length);
    // 突進の警告線の長さを返す。
    float GetWarningLength() const { return warningLength_; }
    // 突進中の敵とプレイヤーの相対移動から、最初の接触位置とフレーム内時刻を求める。
    SweepHit FindPlayerContact(const Vector3& previous, const Vector3& current) const;
    // プレイヤーに接触済みと記録し、同じ突進での再判定を防ぐ。
    void ConsumePlayerContact() { hasContactedPlayer_ = true; }

private:
    friend struct DashEnemyTestAccess;
    // 突進の段階に合わせて本体の位置・色・向きを更新し、警告線と軌跡を表示する。
    void UpdateVisuals();
    DashEnemyMotion motion_;
    Player* player_ = nullptr;
    std::array<std::unique_ptr<Object3d>, 3> warningObjects_;
    std::unique_ptr<Object3d> trail_;
    float warningLength_ = 160.0f;
    bool hasContactedPlayer_ = false;
    bool hasPreviousOrigin_ = false;
    Vector3 previousOrigin_ {};
};
