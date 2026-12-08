#pragma once

#include "App/Game/Enemy/NormalEnemy/NormalEnemy.h"
#include "App/Game/Enemy/PaceEnemy/PaceEnemyPath.h"

class PaceEnemy : public NormalEnemy {
public:
    // 出現データでこの敵の種類を識別するIDを返す。
    std::string_view GetAppearanceId() const override { return "PaceEnemy"; }
    // 往復敵を初期化する。
    void Initialize(Model* model, Model* bulletModel, Player* player);
    // 位置を設定する。
    void SetPosition(const Vector3& position) override;
    // 飛行に設定を反映する。
    void ConfigureFlight(const LevelData::PaceEnemySpawnData& settings);
    // 往復敵を更新する。
    void Update() override;
    // 往復敵を描画する。
    void Draw() override;
    // 影を生成するためにモデルを描画する。
    void DrawShadow(ShadowMapRenderer& renderer) override;
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer) override;
    // 当たり判定に使うパーツを出力先に追加する。
    void GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const override;

private:
    friend struct PaceEnemyTestAccess;
    // レールの座標系を更新する。
    void UpdateRailFrame();
    // 移動処理を進めて位置を更新する。
    void Move() override;
    // 往復移動中に通常敵の射撃処理を行う。
    void Attack() override;
    Player* player_ = nullptr;
    LevelData::PaceEnemySpawnData settings_;
    Vector3 anchorPosition_ {};
    Vector3 flightOffset_ {};
    Vector3 railOrigin_ {};
    Vector3 railRight_ { 1.0f, 0.0f, 0.0f };
    Vector3 railUp_ { 0.0f, 1.0f, 0.0f };
    Vector3 railForward_ { 0.0f, 0.0f, 1.0f };
    float elapsedSeconds_ = 0.0f;
    bool hasStartedFlight_ = false;
    bool isPacing_ = false;
};
