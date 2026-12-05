#pragma once

#include "App/Game/Enemy/BaseEnemy.h"
#include <memory>

class Player;

// 訓練用の敵。機体の前方に留まり、反撃せず、撃破だけを記録する。
class TutorialTarget final : public BaseEnemy {
public:
    TutorialTarget(Player* player, std::shared_ptr<int> defeatedCount, int slotIndex,
        int targetCount, bool isMoving);

    void Initialize(Model* model) override;
    void Move() override;
    void Attack() override {}

protected:
    void OnDeath() override;

private:
    Player* player_;
    std::shared_ptr<int> defeatedCount_;
    int slotIndex_;
    int targetCount_;
    bool isMoving_;
    float elapsedSeconds_ = 0.0f;
};
