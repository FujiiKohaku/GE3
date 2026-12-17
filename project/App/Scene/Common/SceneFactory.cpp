// Abstract Factory 実装: 各具象シーンの生成を一箇所へ集約する。
#include "App/Scene/Common/SceneFactory.h"

#include "App/Scene/Gameplay/GamePlayScene.h"
#include "App/Scene/Loading/LoadingScene.h"
#include "App/Scene/Result/GameOverScene.h"
#include "App/Scene/Title/TitleScene/TitleScene.h"

std::unique_ptr<BaseScene> SceneFactory::CreateTitleScene(bool afterClear)
{
    return std::make_unique<TitleScene>(
        afterClear ? TitleScene::Entry::AfterClear : TitleScene::Entry::Normal);
}

std::unique_ptr<BaseScene> SceneFactory::CreateGameOverScene(
    const std::string& stageId,
    uint32_t score,
    float progressPercent,
    bool shouldRetryOpening)
{
    return std::make_unique<GameOverScene>(stageId, score, progressPercent, shouldRetryOpening);
}

std::unique_ptr<BaseScene> SceneFactory::CreateGamePlayScene(
    const std::string& stageId,
    bool shouldStartInTraining,
    bool shouldStartInOpening)
{
    return std::make_unique<GamePlayScene>(stageId, shouldStartInTraining, shouldStartInOpening);
}

std::unique_ptr<BaseScene> SceneFactory::CreateStage01TrainingScene()
{
    return GamePlayScene::CreateStage01Training();
}

std::unique_ptr<BaseScene> SceneFactory::CreateLoadingScene(
    std::unique_ptr<BaseScene> targetScene,
    bool simulationBoot)
{
    return std::make_unique<LoadingScene>(std::move(targetScene), simulationBoot);
}

void SceneFactory::ClearGameplayCheckpoint()
{
    GamePlayScene::ClearCheckpoint();
}
