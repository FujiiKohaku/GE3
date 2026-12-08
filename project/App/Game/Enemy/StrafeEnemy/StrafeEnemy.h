#pragma once

#include "App/Game/Enemy/NormalEnemy/NormalEnemy.h"
#include "App/Game/Enemy/StrafeEnemy/StrafeEnemyPath.h"

class StrafeEnemy : public BaseEnemy {
public:
    // 出現データでこの敵の種類を識別するIDを返す。
    std::string_view GetAppearanceId() const override { return "StrafeEnemy"; }
    // 横移動敵を初期化する。
    void Initialize(Model* model, Model* bulletModel, Player* player, const NormalEnemySettings& settings);
    // 飛行に設定を反映する。
    void ConfigureFlight(const LevelData::StrafeEnemySpawnData& settings);
    // 位置を設定する。
    void SetPosition(const Vector3& position) override;
    // 横移動敵を更新する。
    void Update() override;
    // 横移動敵を描画する。
    void Draw() override;
    // 影を生成するためにモデルを描画する。
    void DrawShadow(ShadowMapRenderer& renderer) override;
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer) override;
    // 当たり判定に使うパーツを出力先に追加する。
    void GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const override;

private:
    friend struct StrafeEnemyTestAccess;
    // レールの座標系を更新する。
    void UpdateRailFrame();
    // 移動処理を進めて位置を更新する。
    void Move() override;
    // 横移動中の射撃スケジュールに従って弾を撃つ。
    void Attack() override;
    Player* player_ = nullptr;
    Model* bulletModel_ = nullptr;
    LevelData::StrafeEnemySpawnData settings_;
    Vector3 anchorPosition_ {};
    Vector3 railOrigin_ {};
    Vector3 railRight_ { 1.0f, 0.0f, 0.0f };
    Vector3 railUp_ { 0.0f, 1.0f, 0.0f };
    Vector3 railForward_ { 0.0f, 0.0f, 1.0f };
    float elapsedSeconds_ = 0.0f;
    float bulletSpeedPerFrame_ = 0.48f;
    int scheduledShotsConsumed_ = 0;
    bool hasStartedFlight_ = false;
};
