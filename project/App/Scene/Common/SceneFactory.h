// Abstract Factory 実装: 各具象シーンの生成を一箇所へ集約し、シーン間の循環依存をゼロにする。
#pragma once

#include "App/Scene/Common/SceneManager.h"

class SceneFactory final : public ISceneFactory {
public:
    std::unique_ptr<BaseScene> CreateTitleScene(bool afterClear = false) override;
    std::unique_ptr<BaseScene> CreateGameOverScene(
        const std::string& stageId,
        uint32_t score,
        float progressPercent,
        bool shouldRetryOpening) override;
    std::unique_ptr<BaseScene> CreateGamePlayScene(
        const std::string& stageId,
        bool shouldStartInTraining = false,
        bool shouldStartInOpening = false) override;
    std::unique_ptr<BaseScene> CreateStage01TrainingScene() override;
    std::unique_ptr<BaseScene> CreateLoadingScene(
        std::unique_ptr<BaseScene> targetScene,
        bool simulationBoot = false) override;
    void ClearGameplayCheckpoint() override;
};
