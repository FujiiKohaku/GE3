#pragma once

#include "App/Game/Enemy/BaseEnemy.h"
#include <memory>

class Player;

// 訓練用の敵。機体の前方に留まり、反撃せず、撃破だけを記録する。
class TutorialTarget final : public BaseEnemy {
public:
    // チュートリアルの対象のインスタンスを作る。
    TutorialTarget(Player* player, std::shared_ptr<int> defeatedCount, int slotIndex,
        int targetCount, bool isMoving);

    // チュートリアルの対象を初期化する。
    void Initialize(Model* model) override;
    // 移動処理を進めて位置を更新する。
    void Move() override;
    // 攻撃の発動条件を確認し、この敵の攻撃処理を進める。
    void Attack() override {}

protected:
    // 撃破が起きたときに状態や表示を反映する。
    void OnDeath() override;

private:
    Player* player_;
    std::shared_ptr<int> defeatedCount_;
    int slotIndex_;
    int targetCount_;
    bool isMoving_;
    float elapsedSeconds_ = 0.0f;
};
