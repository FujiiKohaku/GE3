#pragma once

#include "App/Game/Enemy/NormalEnemy/NormalEnemy.h"
#include "App/Game/Enemy/LoopEnemy/LoopEnemyPath.h"

// 通常弾を撃ちながら、進入・一周・離脱の順に飛ぶ敵。
class LoopEnemy : public NormalEnemy {
public:
    // 出現データでこの敵の種類を識別するIDを返す。
    std::string_view GetAppearanceId() const override { return "LoopEnemy"; }
    // 周回敵を初期化する。
    void Initialize(Model* model, Model* bulletModel, Player* player);
    // 位置を設定する。
    void SetPosition(const Vector3& position) override;
    // 飛行に設定を反映する。
    void ConfigureFlight(bool isEnteringFromLeft, float spawnDelaySeconds, float activationDistance,
        const LevelData::LoopEnemySpawnData& path = {});
    // 周回敵を更新する。
    void Update() override;
    // 周回敵を描画する。
    void Draw() override;
    // 影を生成するためにモデルを描画する。
    void DrawShadow(ShadowMapRenderer& renderer) override;
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer) override;
    // 当たり判定に使うパーツを出力先に追加する。
    void GetCollisionParts(std::vector<EnemyCollisionPart>& parts) const override;

private:
    // レールの座標系を更新する。
    void UpdateRailFrame();
    // 移動処理を進めて位置を更新する。
    void Move() override;

    Player* player_ = nullptr;
    Vector3 anchorPosition_ {};
    Vector3 railOrigin_ {};
    Vector3 railRight_ { 1.0f, 0.0f, 0.0f };
    Vector3 railUp_ { 0.0f, 1.0f, 0.0f };
    Vector3 railForward_ { 0.0f, 0.0f, 1.0f };
    Vector3 centerOffset_ {};
    float elapsedSeconds_ = 0.0f;
    float spawnDelaySeconds_ = 0.0f;
    float activationDistance_ = 120.0f;
    LevelData::LoopEnemySpawnData path_;
    bool isEnteringFromLeft_ = false;
    bool hasTriggeredFlight_ = false;
    bool hasStartedFlight_ = false;
    bool hasEscaped_ = false;
};
