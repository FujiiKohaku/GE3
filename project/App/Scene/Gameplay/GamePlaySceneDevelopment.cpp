#include "App/Scene/Gameplay/GamePlayScene.h"

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
#include "Engine/CollisionManager/BoxCollider.h"
#include "Engine/Debug/DebugRenderer.h"

#include <algorithm>
#include <cmath>
#endif

#if defined(ENABLE_DEVELOPMENT_TOOLS)
#include "App/Game/VisualPresetLibrary.h"
#include "Engine/Development/DevelopmentWebPanel.h"

#include <cstdlib>

namespace {
constexpr float kObjectPositionXLowerLimitMagnitude = 10000.0f;
constexpr float kObjectPositionXUpperLimit = 10000.0f;
constexpr float kObjectPositionYLowerLimitMagnitude = 10000.0f;
constexpr float kObjectPositionYUpperLimit = 10000.0f;
constexpr float kObjectPositionZLowerLimitMagnitude = 10000.0f;
constexpr float kObjectPositionZUpperLimit = 10000.0f;
constexpr float kObjectRotationXLowerLimitMagnitude = 6.28f;
constexpr float kObjectRotationXUpperLimit = 6.28f;
constexpr float kObjectRotationYLowerLimitMagnitude = 6.28f;
constexpr float kObjectRotationYUpperLimit = 6.28f;
constexpr float kObjectRotationZLowerLimitMagnitude = 6.28f;
constexpr float kObjectRotationZUpperLimit = 6.28f;
constexpr float kObjectScaleXMinimum = 0.01f;
constexpr float kObjectScaleXMaximum = 100.0f;
constexpr float kObjectScaleYMinimum = 0.01f;
constexpr float kObjectScaleYMaximum = 100.0f;
constexpr float kObjectScaleZMinimum = 0.01f;
constexpr float kObjectScaleZMaximum = 100.0f;
constexpr float kDirectionalIntensityMaximum = 5.0f;
constexpr float kPointPositionXLowerLimitMagnitude = 10.0f;
constexpr float kPointPositionXUpperLimit = 10.0f;
constexpr float kPointPositionYLowerLimitMagnitude = 10.0f;
constexpr float kPointPositionYUpperLimit = 10.0f;
constexpr float kPointPositionZLowerLimitMagnitude = 10.0f;
constexpr float kPointPositionZUpperLimit = 10.0f;
constexpr float kPointIntensityMaximum = 5.0f;
constexpr float kPointRadiusMinimumAction = 0.1f;
constexpr float kPointRadiusMaximumAction = 30.0f;
constexpr float kPointDecayMinimum = 0.1f;
constexpr float kPointDecayMaximum = 5.0f;
constexpr float kSpotIntensityMaximum = 10.0f;
constexpr float kSpotDistanceMinimumAction = 0.1f;
constexpr float kSpotDistanceMaximumAction = 30.0f;
constexpr float kSpotDecayMinimum = 0.1f;
constexpr float kSpotDecayMaximum = 5.0f;
constexpr float kSpotAngleMinimumDegrees = 2.0f;
constexpr float kSpotAngleMaximumDegrees = 90.0f;
constexpr float kCameraLookUpMaximum = 2.0f;
constexpr float kApplyDevelopmentActionNumberThreshold = 0.5f;
constexpr float kCameraScaleXMinimum = 0.01f;
constexpr float kCameraScaleXMaximum = 10.0f;
constexpr float kCameraScaleYMinimum = 0.01f;
constexpr float kCameraScaleYMaximum = 10.0f;
constexpr float kCameraScaleZMinimum = 0.01f;
constexpr float kCameraScaleZMaximum = 10.0f;
constexpr float kCollisionDebugMinimumDistance = 20.0f;
constexpr float kCollisionDebugMaximumDistance = 2000.0f;
constexpr float kApplyDevelopmentActionRailDistanceDefault = 1750.0f;
constexpr float kApplyDevelopmentActionBossOffset = 130.0f;
constexpr float kApplyDevelopmentActionRailDistanceOffset = 200.0f;
}

// 開発用パネルへこのシーンを登録し、内部状態の確認や設定変更を受け付ける。
void GamePlayScene::RegisterDevelopmentPanel()
{
    DevelopmentWebPanel::GetInstance().RegisterSource(this, "gameplay", "ゲームプレイ", true,
        &GamePlayScene::GetDevelopmentState, &GamePlayScene::GetDevelopmentControls,
        &GamePlayScene::SetDevelopmentBool, &GamePlayScene::SetDevelopmentNumber,
        &GamePlayScene::ExecuteDevelopmentCommand);
}

// 開発用パネルに表示する操作項目をJSONとして組み立てる。
nlohmann::json GamePlayScene::GetDevelopmentControls() const
{
    static const nlohmann::json kControls = nlohmann::json::array({
        {{"key", "controlMode"}, {"label", "操作モード"}, {"group", "操作・カメラ"}, {"type", "select"}, {"options", nlohmann::json::array({{{"value", 0.0}, {"label", "WASD＋マウス"}}, {{"value", 1.0}, {"label", "Controller"}}})}},
        {{"key", "mouseSensitivity"}, {"label", "マウス感度"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.5}, {"maximum", 2}, {"step", 0.1}},
        {{"key", "cameraHeightFollowFactor"}, {"label", "高さ追従率"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "cameraLookUpFactor"}, {"label", "見上げ率"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0}, {"maximum", 2}, {"step", 0.01}},
        {{"key", "cameraX"}, {"label", "カメラ位置 X"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}},
        {{"key", "cameraY"}, {"label", "カメラ位置 Y"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}},
        {{"key", "cameraZ"}, {"label", "カメラ位置 Z"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}},
        {{"key", "cameraRotX"}, {"label", "カメラ回転 X"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}},
        {{"key", "cameraRotY"}, {"label", "カメラ回転 Y"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}},
        {{"key", "cameraRotZ"}, {"label", "カメラ回転 Z"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}},
        {{"key", "cameraScaleX"}, {"label", "カメラ倍率 X"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 10}, {"step", 0.01}},
        {{"key", "cameraScaleY"}, {"label", "カメラ倍率 Y"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 10}, {"step", 0.01}},
        {{"key", "cameraScaleZ"}, {"label", "カメラ倍率 Z"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 10}, {"step", 0.01}},
        {{"key", "cameraFovY"}, {"label", "視野角（rad）"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 3.13}, {"step", 0.01}},
        {{"key", "cameraNearClip"}, {"label", "近クリップ"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.001}, {"maximum", 10000}, {"step", 0.01}},
        {{"key", "cameraFarClip"}, {"label", "遠クリップ"}, {"group", "操作・カメラ"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 10000}, {"step", 1}},
        {{"key", "lightEnabled"}, {"label", "平行光"}, {"group", "平行光・環境光"}, {"type", "bool"}},
        {{"key", "lightColorR"}, {"label", "光の色 R"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightColorG"}, {"label", "光の色 G"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightColorB"}, {"label", "光の色 B"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightIntensity"}, {"label", "光の強さ"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 5}, {"step", 0.05}},
        {{"key", "lightDirX"}, {"label", "光の向き X"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightDirY"}, {"label", "光の向き Y"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "lightDirZ"}, {"label", "光の向き Z"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "ambientColorR"}, {"label", "環境光 R"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "ambientColorG"}, {"label", "環境光 G"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "ambientColorB"}, {"label", "環境光 B"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "ambientIntensity"}, {"label", "環境光の強さ"}, {"group", "平行光・環境光"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "pointEnabled"}, {"label", "点光源"}, {"group", "点光源"}, {"type", "bool"}},
        {{"key", "pointColorR"}, {"label", "色 R"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "pointColorG"}, {"label", "色 G"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "pointColorB"}, {"label", "色 B"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "pointPosX"}, {"label", "位置 X"}, {"group", "点光源"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "pointPosY"}, {"label", "位置 Y"}, {"group", "点光源"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "pointPosZ"}, {"label", "位置 Z"}, {"group", "点光源"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "pointIntensity"}, {"label", "強さ"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0}, {"maximum", 5}, {"step", 0.05}},
        {{"key", "pointRadius"}, {"label", "半径"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0.1}, {"maximum", 30}, {"step", 0.1}},
        {{"key", "pointDecay"}, {"label", "減衰"}, {"group", "点光源"}, {"type", "number"}, {"minimum", 0.1}, {"maximum", 5}, {"step", 0.1}},
        {{"key", "spotEnabled"}, {"label", "スポットライト"}, {"group", "スポットライト"}, {"type", "bool"}},
        {{"key", "spotColorR"}, {"label", "色 R"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotColorG"}, {"label", "色 G"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotColorB"}, {"label", "色 B"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotPosX"}, {"label", "位置 X"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "spotPosY"}, {"label", "位置 Y"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "spotPosZ"}, {"label", "位置 Z"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -10}, {"maximum", 10}, {"step", 0.1}},
        {{"key", "spotDirX"}, {"label", "向き X"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotDirY"}, {"label", "向き Y"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotDirZ"}, {"label", "向き Z"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", -1}, {"maximum", 1}, {"step", 0.01}},
        {{"key", "spotIntensity"}, {"label", "強さ"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0}, {"maximum", 10}, {"step", 0.05}},
        {{"key", "spotDistance"}, {"label", "距離"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0.1}, {"maximum", 30}, {"step", 0.1}},
        {{"key", "spotDecay"}, {"label", "減衰"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 0.1}, {"maximum", 5}, {"step", 0.1}},
        {{"key", "spotAngleDeg"}, {"label", "角度（度）"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 2}, {"maximum", 90}, {"step", 1}},
        {{"key", "spotFalloffStartDeg"}, {"label", "減衰開始角（度）"}, {"group", "スポットライト"}, {"type", "number"}, {"minimum", 1}, {"maximum", 89}, {"step", 1}},
        {{"key", "invincibleMode"}, {"label", "無敵モード"}, {"type", "bool"}, {"group", "操作"}},
        {{"key", "freeCamera"}, {"label", "自由カメラ"}, {"type", "bool"}, {"group", "操作"}},
        {{"key", "paused"}, {"label", "一時停止"}, {"type", "bool"}, {"group", "操作"}},
        {{"key", "cameraSpeed"}, {"label", "自由カメラ速度"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 1000}, {"step", 0.1}, {"group", "操作"}},
        {{"key", "step"}, {"label", "1フレーム進める"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "returnCamera"}, {"label", "プレイヤーカメラに戻る"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "resetLight"}, {"label", "光をリセット"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "resetLightDirection"}, {"label", "光の向きをリセット"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "teleportBoss"}, {"label", "現在のボス付近へ"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "teleportJellyfish"}, {"label", "クラゲ付近へ"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "teleportBossArea"}, {"label", "ボス出現エリアへ"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "editorSave"}, {"label", "シーンを保存"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "editorLoad"}, {"label", "シーンを読み込む"}, {"type", "action"}, {"group", "操作"}},
        {{"key", "showRail"}, {"label", "レール"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showCollision"}, {"label", "当たり判定"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showPlayer"}, {"label", "プレイヤー"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showEnemy"}, {"label", "敵・ボス"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showStage"}, {"label", "地形"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showBullet"}, {"label", "弾"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "showIce"}, {"label", "クラゲの部位"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "collisionOverlay"}, {"label", "線を手前に表示"}, {"type", "bool"}, {"group", "デバッグ表示"}},
        {{"key", "drawDistance"}, {"label", "当たり判定の表示距離"}, {"type", "number"}, {"minimum", 20}, {"maximum", 2000}, {"step", 10}, {"group", "デバッグ表示"}},
        {{"key", "objectX"}, {"label", "位置 X"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}, {"group", "オブジェクト"}},
        {{"key", "objectRotX"}, {"label", "回転 X"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectScaleX"}, {"label", "倍率 X"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 100}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectY"}, {"label", "位置 Y"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}, {"group", "オブジェクト"}},
        {{"key", "objectRotY"}, {"label", "回転 Y"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectScaleY"}, {"label", "倍率 Y"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 100}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectZ"}, {"label", "位置 Z"}, {"type", "number"}, {"minimum", -10000}, {"maximum", 10000}, {"step", 0.1}, {"group", "オブジェクト"}},
        {{"key", "objectRotZ"}, {"label", "回転 Z"}, {"type", "number"}, {"minimum", -6.28}, {"maximum", 6.28}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "objectScaleZ"}, {"label", "倍率 Z"}, {"type", "number"}, {"minimum", 0.01}, {"maximum", 100}, {"step", 0.01}, {"group", "オブジェクト"}},
        {{"key", "gizmoMode"}, {"label", "ギズモ"}, {"group", "オブジェクト"}, {"type", "select"}, {"options", nlohmann::json::array({{{"value", 0}, {"label", "移動"}}, {{"value", 1}, {"label", "回転"}}, {{"value", 2}, {"label", "拡大縮小"}}})}},
    });
    nlohmann::json controls = kControls;
    nlohmann::json options = nlohmann::json::array({{{"value",-1},{"label","未選択"}}});
    const auto& objects = sceneObjectManager_->GetObjects();
    for (std::size_t index = 0; index < objects.size(); ++index) {
        options.push_back({{"value",index},{"label",objects[index]->GetName()}});
    }
    controls.push_back({{"key","objectSelect"},{"valueKey","selectedObject"},{"label","オブジェクト"},
        {"type","select"},{"group","オブジェクト"},{"options",std::move(options)}});
    int enemyIndex = 0;
    for (const auto& enemy : enemies_) {
        if (enemy->IsDead()) continue;
        auto view = enemy->CreateDebugView();
        if (!view || !view->HasMovementControls()) continue;
        view->AppendControls(controls, enemyIndex++);
    }    return controls;
}

// 開発パネルからの真偽値変更を、共通の設定反映処理へ渡す。
bool GamePlayScene::SetDevelopmentBool(const std::string& key, bool isEnabled)
{
    if (isEnabled) { return ApplyDevelopmentAction(key, "true"); }
    return ApplyDevelopmentAction(key, "false");
}

// 開発パネルからの数値変更を、共通の設定反映処理へ渡す。
bool GamePlayScene::SetDevelopmentNumber(const std::string& key, double value)
{
    if (!std::isfinite(value)) { return false; }
    return ApplyDevelopmentAction(key, nlohmann::json(value).dump());
}

// 開発パネルで指定されたコマンドを実行する。
bool GamePlayScene::ExecuteDevelopmentCommand(const std::string& key)
{
    return ApplyDevelopmentAction(key, "");
}

// シーンの現在状態を、開発パネル向けのJSONへまとめる。
nlohmann::json GamePlayScene::GetDevelopmentState() const
{
    BaseBoss* boss = GetActiveBoss();
    std::unique_ptr<BaseEnemyDebugView> bossDebug;
    float bossZ = 0.0f;
    if (boss != nullptr) {
        bossDebug = boss->CreateDebugView();
        bossZ = boss->GetPosition().z;
    }
    const bool hasBossInspector = bossDebug && bossDebug->HasBossInspector();
    nlohmann::json bossHp = nullptr;
    if (hasBossInspector) {
        bossHp = bossDebug->GetBossHp();
    }
    nlohmann::json state = {
        { "active", true },
        { "freeCamera", debugCameraController_->GetDebugMode() },
        { "cameraSpeed", debugCameraController_->GetMoveSpeed() },
        { "paused", developmentPaused_ },
        { "invincibleMode", player_->IsInvincibleMode() },
        { "playerHp", player_->GetCurrentHp() },
        { "playerMaxHp", player_->GetMaxHp() },
        { "showRail", showRailDebug_ },
        { "showCollision", showCollisionDebug_ },
        { "showPlayer", showPlayerCollision_ },
        { "showEnemy", showEnemyCollision_ },
        { "showStage", showStageCollision_ },
        { "showBullet", showBulletCollision_ },
        { "showIce", showIceJellyfishCollision_ },
        { "controlMode", static_cast<int>(controlMode_) },
        { "mouseSensitivity", mouseSensitivity_ },
        { "cameraHeightFollowFactor", gameplayCamera_.GetFollowSettings().heightFollowFactor },
        { "cameraLookUpFactor", gameplayCamera_.GetFollowSettings().lookUpFactor },
        { "cameraX", camera_->GetTranslate().x }, { "cameraY", camera_->GetTranslate().y },
        { "cameraZ", camera_->GetTranslate().z },
        { "cameraRotX", camera_->GetRotate().x }, { "cameraRotY", camera_->GetRotate().y },
        { "cameraRotZ", camera_->GetRotate().z },
        { "cameraScaleX", camera_->GetScale().x }, { "cameraScaleY", camera_->GetScale().y },
        { "cameraScaleZ", camera_->GetScale().z },
        { "cameraFovY", camera_->GetFovY() }, { "cameraNearClip", camera_->GetNearClip() },
        { "cameraFarClip", camera_->GetFarClip() },
        { "lightEnabled", lightEnabled_ },
        { "lightColorR", lightColor_.x }, { "lightColorG", lightColor_.y }, { "lightColorB", lightColor_.z },
        { "lightIntensity", lightIntensity_ },
        { "lightDirX", lightDir_.x }, { "lightDirY", lightDir_.y }, { "lightDirZ", lightDir_.z },
        { "ambientColorR", ambientColor_.x }, { "ambientColorG", ambientColor_.y },
        { "ambientColorB", ambientColor_.z }, { "ambientIntensity", ambientColor_.w },
        { "pointEnabled", pointEnabled_ },
        { "pointColorR", pointColor_.x }, { "pointColorG", pointColor_.y }, { "pointColorB", pointColor_.z },
        { "pointPosX", pointPos_.x }, { "pointPosY", pointPos_.y }, { "pointPosZ", pointPos_.z },
        { "pointIntensity", pointIntensity_ }, { "pointRadius", pointRadius_ }, { "pointDecay", pointDecay_ },
        { "spotEnabled", spotEnabled_ },
        { "spotColorR", spotColor_.x }, { "spotColorG", spotColor_.y }, { "spotColorB", spotColor_.z },
        { "spotPosX", spotPos_.x }, { "spotPosY", spotPos_.y }, { "spotPosZ", spotPos_.z },
        { "spotDirX", spotDir_.x }, { "spotDirY", spotDir_.y }, { "spotDirZ", spotDir_.z },
        { "spotIntensity", spotIntensity_ }, { "spotDistance", spotDistance_ },
        { "spotDecay", spotDecay_ }, { "spotAngleDeg", spotAngleDeg_ },
        { "spotFalloffStartDeg", spotFalloffStartDeg_ },
        { "collisionOverlay", collisionOverlay_ },
        { "drawDistance", collisionDrawDistance_ },
        { "railDistance", railDistance_ },
        { "bossAvailable", boss != nullptr && !boss->IsDead() },
        { "jellyfishAvailable", hasBossInspector && !boss->IsDead() },
        { "bossZ", bossZ },
        { "bossHp", bossHp }
    };
    state["moveEnemies"] = nlohmann::json::array();
    state["objects"] = nlohmann::json::array();
    state["selectedObject"] = nullptr;
    state["gizmoMode"] = static_cast<int>(editorManager_->GetGizmoMode());
    const auto& sceneObjects = sceneObjectManager_->GetObjects();
    for (std::size_t index = 0; index < sceneObjects.size(); ++index) {
        const Object3d* object = sceneObjects[index].get();
        state["objects"].push_back({{"index", index}, {"name", object->GetName()}});
        if (object == editorManager_->GetSelectedObject()) {
            state["selectedObject"] = index;
            state["objectX"] = object->GetTranslate().x;
            state["objectY"] = object->GetTranslate().y;
            state["objectZ"] = object->GetTranslate().z;
            state["objectRotX"] = object->GetRotate().x;
            state["objectRotY"] = object->GetRotate().y;
            state["objectRotZ"] = object->GetRotate().z;
            state["objectScaleX"] = object->GetScale().x;
            state["objectScaleY"] = object->GetScale().y;
            state["objectScaleZ"] = object->GetScale().z;
        }
    }
    int moveEnemyIndex = 0;
    for (const auto& enemy : enemies_) {
        if (enemy->IsDead()) continue;
        auto view = enemy->CreateDebugView();
        if (view && view->HasMovementControls()) {
            state["moveEnemies"].push_back(view->GetState(moveEnemyIndex++));
        }
    }    for (const auto& enemy : state["moveEnemies"]) {
        const std::string prefix = "enemy." + std::to_string(enemy["index"].get<int>()) + ".";
        for (const char* field : {"pattern", "speed", "amplitude", "frequency"}) { state[prefix+field] = enemy[field]; }
    }
    return state;
}

// シーンの開発用状態をJSON文字列に変換する。
std::string GamePlayScene::GetDevelopmentStateJson() const
{
    return GetDevelopmentState().dump();
}

// 指定されたキーと値を調べ、対応する検証用設定や操作へ反映する。
bool GamePlayScene::ApplyDevelopmentAction(const std::string& key, const std::string& value)
{
    if ((key == "invincibleMode" || key == "lightEnabled" || key == "pointEnabled" || key == "spotEnabled" || key == "freeCamera" || key == "paused" || key == "showRail" || key == "showCollision" || key == "showPlayer" || key == "showEnemy" || key == "showStage" || key == "showBullet" || key == "showIce" || key == "collisionOverlay") && value != "true" && value != "false") { return false; }
    const bool isEnabled = value == "true";
    if (key == "invincibleMode") {
        player_->SetInvincibleMode(isEnabled);
        return true;
    }
    if (key == "editorSave") { editorManager_->SaveJson("resources/Scenes/TestScene.json"); return true; }
    if (key == "editorLoad") { editorManager_->LoadJson("resources/Scenes/TestScene.json"); return true; }
    if (key == "objectSelect" || key == "gizmoMode") {
        char* end = nullptr;
        const long index = std::strtol(value.c_str(), &end, 10);
        if (end == value.c_str() || *end != '\0') return false;
        if (key == "gizmoMode") {
            if (index < 0 || index > 2) { return false; }
            editorManager_->SetGizmoMode(static_cast<GizmoMode>(index));
        } else if (index == -1) {
            editorManager_->SetSelectedObject(nullptr);
        } else if (index >= 0 && static_cast<std::size_t>(index) < sceneObjectManager_->GetObjects().size()) {
            editorManager_->SetSelectedObject(sceneObjectManager_->GetObjects()[index].get());
        } else { return false; }
        return true;
    }
    if (key.starts_with("object")) {
        Object3d* object = editorManager_->GetSelectedObject();
        if (!object) return false;
        char* end = nullptr;
        const float number = std::strtof(value.c_str(), &end);
        if (end == value.c_str() || *end != '\0' || !std::isfinite(number)) return false;
        if (key != "objectX" && key != "objectY" && key != "objectZ" &&
            key != "objectRotX" && key != "objectRotY" && key != "objectRotZ" &&
            key != "objectScaleX" && key != "objectScaleY" && key != "objectScaleZ") { return false; }
        Vector3 translate = object->GetTranslate();
        Vector3 rotate = object->GetRotate();
        Vector3 scale = object->GetScale();
#define OBJECT_FIELD(name, field, low, high) if (key == name) { field = std::clamp(number, low, high); }
        OBJECT_FIELD("objectX", translate.x, -kObjectPositionXLowerLimitMagnitude, kObjectPositionXUpperLimit)
        OBJECT_FIELD("objectY", translate.y, -kObjectPositionYLowerLimitMagnitude, kObjectPositionYUpperLimit)
        OBJECT_FIELD("objectZ", translate.z, -kObjectPositionZLowerLimitMagnitude, kObjectPositionZUpperLimit)
        OBJECT_FIELD("objectRotX", rotate.x, -kObjectRotationXLowerLimitMagnitude, kObjectRotationXUpperLimit)
        OBJECT_FIELD("objectRotY", rotate.y, -kObjectRotationYLowerLimitMagnitude, kObjectRotationYUpperLimit)
        OBJECT_FIELD("objectRotZ", rotate.z, -kObjectRotationZLowerLimitMagnitude, kObjectRotationZUpperLimit)
        OBJECT_FIELD("objectScaleX", scale.x, kObjectScaleXMinimum, kObjectScaleXMaximum)
        OBJECT_FIELD("objectScaleY", scale.y, kObjectScaleYMinimum, kObjectScaleYMaximum)
        OBJECT_FIELD("objectScaleZ", scale.z, kObjectScaleZMinimum, kObjectScaleZMaximum)
#undef OBJECT_FIELD
        object->SetTranslate(translate);
        object->SetRotate(rotate);
        object->SetScale(scale);
        return true;
    }
    if (key.starts_with("enemy.")) {
        const std::size_t separator = key.find('.', 6);
        if (separator == std::string::npos) return false;
        const std::string indexText = key.substr(6, separator - 6);
        char* indexEnd = nullptr;
        const long targetIndex = std::strtol(indexText.c_str(), &indexEnd, 10);
        if (indexEnd == indexText.c_str() || *indexEnd != '\0' || targetIndex < 0) return false;
        int currentIndex = 0;
        for (const auto& enemy : enemies_) {
            if (enemy->IsDead()) continue;
            auto view = enemy->CreateDebugView();
            if (!view || !view->HasMovementControls()) continue;
            if (currentIndex++ != targetIndex) continue;
            return view->Apply(key.substr(separator + 1), value);
        }
        return false;
    }
    if (key == "lightEnabled") { lightEnabled_ = isEnabled; ApplyDevelopmentLighting(); return true; }
    if (key == "pointEnabled") { pointEnabled_ = isEnabled; ApplyDevelopmentLighting(); return true; }
    if (key == "spotEnabled") { spotEnabled_ = isEnabled; ApplyDevelopmentLighting(); return true; }
    if (key == "resetLightDirection") {
        lightDir_ = VisualPresetLibrary::GetInstance().GetLighting(stageId_).direction;
        ApplyDevelopmentLighting();
        return true;
    }
    if (key == "resetLight") {
        lightEnabled_ = true;
        ApplyStageVisualPreset();
        ApplyDevelopmentLighting();
        return true;
    }
    char* settingEnd = nullptr;
    const float number = std::strtof(value.c_str(), &settingEnd);
    if (settingEnd != value.c_str() && *settingEnd == '\0' && std::isfinite(number)) {
#define SET_LIGHT(name, field, low, high) if (key == name) { field = std::clamp(number, low, high); ApplyDevelopmentLighting(); return true; }
#define SET_VALUE(name, field, low, high) if (key == name) { field = std::clamp(number, low, high); return true; }
        SET_LIGHT("lightColorR", lightColor_.x, 0.0f, 1.0f)
        SET_LIGHT("lightColorG", lightColor_.y, 0.0f, 1.0f)
        SET_LIGHT("lightColorB", lightColor_.z, 0.0f, 1.0f)
        SET_LIGHT("lightIntensity", lightIntensity_, 0.0f, kDirectionalIntensityMaximum)
        SET_LIGHT("lightDirX", lightDir_.x, -1.0f, 1.0f)
        SET_LIGHT("lightDirY", lightDir_.y, -1.0f, 1.0f)
        SET_LIGHT("lightDirZ", lightDir_.z, -1.0f, 1.0f)
        SET_LIGHT("ambientColorR", ambientColor_.x, 0.0f, 1.0f)
        SET_LIGHT("ambientColorG", ambientColor_.y, 0.0f, 1.0f)
        SET_LIGHT("ambientColorB", ambientColor_.z, 0.0f, 1.0f)
        SET_LIGHT("ambientIntensity", ambientColor_.w, 0.0f, 1.0f)
        SET_LIGHT("pointColorR", pointColor_.x, 0.0f, 1.0f)
        SET_LIGHT("pointColorG", pointColor_.y, 0.0f, 1.0f)
        SET_LIGHT("pointColorB", pointColor_.z, 0.0f, 1.0f)
        SET_LIGHT("pointPosX", pointPos_.x, -kPointPositionXLowerLimitMagnitude, kPointPositionXUpperLimit)
        SET_LIGHT("pointPosY", pointPos_.y, -kPointPositionYLowerLimitMagnitude, kPointPositionYUpperLimit)
        SET_LIGHT("pointPosZ", pointPos_.z, -kPointPositionZLowerLimitMagnitude, kPointPositionZUpperLimit)
        SET_LIGHT("pointIntensity", pointIntensity_, 0.0f, kPointIntensityMaximum)
        SET_LIGHT("pointRadius", pointRadius_, kPointRadiusMinimumAction, kPointRadiusMaximumAction)
        SET_LIGHT("pointDecay", pointDecay_, kPointDecayMinimum, kPointDecayMaximum)
        SET_LIGHT("spotColorR", spotColor_.x, 0.0f, 1.0f)
        SET_LIGHT("spotColorG", spotColor_.y, 0.0f, 1.0f)
        SET_LIGHT("spotColorB", spotColor_.z, 0.0f, 1.0f)
        SET_LIGHT("spotPosX", spotPos_.x, -kPointPositionXLowerLimitMagnitude, kPointPositionXUpperLimit)
        SET_LIGHT("spotPosY", spotPos_.y, -kPointPositionYLowerLimitMagnitude, kPointPositionYUpperLimit)
        SET_LIGHT("spotPosZ", spotPos_.z, -kPointPositionZLowerLimitMagnitude, kPointPositionZUpperLimit)
        SET_LIGHT("spotDirX", spotDir_.x, -1.0f, 1.0f)
        SET_LIGHT("spotDirY", spotDir_.y, -1.0f, 1.0f)
        SET_LIGHT("spotDirZ", spotDir_.z, -1.0f, 1.0f)
        SET_LIGHT("spotIntensity", spotIntensity_, 0.0f, kSpotIntensityMaximum)
        SET_LIGHT("spotDistance", spotDistance_, kSpotDistanceMinimumAction, kSpotDistanceMaximumAction)
        SET_LIGHT("spotDecay", spotDecay_, kSpotDecayMinimum, kSpotDecayMaximum)
        if (key == "spotAngleDeg") {
            spotAngleDeg_ = std::clamp(number, kSpotAngleMinimumDegrees, kSpotAngleMaximumDegrees);
            spotFalloffStartDeg_ = (std::min)(spotFalloffStartDeg_, spotAngleDeg_ - 1.0f);
            ApplyDevelopmentLighting();
            return true;
        }
        if (key == "spotFalloffStartDeg") {
            spotFalloffStartDeg_ = std::clamp(number, 1.0f, spotAngleDeg_ - 1.0f);
            ApplyDevelopmentLighting();
            return true;
        }
        SET_VALUE("cameraHeightFollowFactor", gameplayCamera_.GetFollowSettings().heightFollowFactor, 0.0f, 1.0f)
        SET_VALUE("cameraLookUpFactor", gameplayCamera_.GetFollowSettings().lookUpFactor, 0.0f, kCameraLookUpMaximum)
        if (key == "controlMode") {
            if (number >= kApplyDevelopmentActionNumberThreshold) {
                controlMode_ = Player::ControlMode::Controller;
            } else {
                controlMode_ = Player::ControlMode::KeyboardAndMouse;
            }
            player_->SetControlMode(controlMode_);
            return true;
        }
        if (key == "mouseSensitivity") {
            mouseSensitivity_ = std::clamp(number, 0.5f, 2.0f);
            player_->SetMouseSensitivity(mouseSensitivity_);
            return true;
        }
        if (key == "cameraFovY") {
            const float fovY = std::clamp(number, 0.01f, 3.13f);
            gameplayCamera_.SetFovY(fovY);
            camera_->SetFovY(fovY);
            return true;
        }
        if (key == "cameraNearClip") { camera_->SetNearClip(std::clamp(number, 0.001f, camera_->GetFarClip() - 0.001f)); return true; }
        if (key == "cameraFarClip") { camera_->SetFarClip(std::clamp(number, camera_->GetNearClip() + 0.001f, 10000.0f)); return true; }
        if (debugCameraController_->GetDebugMode()) {
            if (key == "cameraX" || key == "cameraY" || key == "cameraZ") {
                Vector3 cameraPosition = camera_->GetTranslate();
                const float positionValue = std::clamp(number, -10000.0f, 10000.0f);
                if (key == "cameraX") { cameraPosition.x = positionValue; }
                if (key == "cameraY") { cameraPosition.y = positionValue; }
                if (key == "cameraZ") { cameraPosition.z = positionValue; }
                camera_->SetTranslate(cameraPosition);
                return true;
            }
            if (key == "cameraRotX" || key == "cameraRotY" || key == "cameraRotZ") {
                Vector3 cameraRotation = camera_->GetRotate();
                const float rotationValue = std::clamp(number, -6.28f, 6.28f);
                if (key == "cameraRotX") { cameraRotation.x = rotationValue; }
                if (key == "cameraRotY") { cameraRotation.y = rotationValue; }
                if (key == "cameraRotZ") { cameraRotation.z = rotationValue; }
                camera_->SetRotate(cameraRotation);
                return true;
            }
        }
        if (key == "cameraScaleX" || key == "cameraScaleY" || key == "cameraScaleZ") {
            Vector3 scale = camera_->GetScale();
            if (key == "cameraScaleX") scale.x = std::clamp(number, kCameraScaleXMinimum, kCameraScaleXMaximum);
            if (key == "cameraScaleY") scale.y = std::clamp(number, kCameraScaleYMinimum, kCameraScaleYMaximum);
            if (key == "cameraScaleZ") scale.z = std::clamp(number, kCameraScaleZMinimum, kCameraScaleZMaximum);
            camera_->SetScale(scale);
            return true;
        }
#undef SET_LIGHT
#undef SET_VALUE
    }
    else if (key == "freeCamera") debugCameraController_->SetDebugMode(isEnabled);
    else if (key == "returnCamera") debugCameraController_->SetDebugMode(false);
    else if (key == "cameraSpeed") {
        char* end = nullptr;
        const float speed = std::strtof(value.c_str(), &end);
        if (end == value.c_str() || *end != '\0' || !std::isfinite(speed)) { return false; }
        debugCameraController_->SetMoveSpeed(speed);
    }
    else if (key == "paused") {
        developmentPaused_ = isEnabled;
        if (!isEnabled) stepDevelopmentFrame_ = false;
    } else if (key == "step") {
        if (!developmentPaused_) { return false; }
        stepDevelopmentFrame_ = true;
    } else if (key == "showRail") showRailDebug_ = isEnabled;
    else if (key == "showCollision") showCollisionDebug_ = isEnabled;
    else if (key == "showPlayer") showPlayerCollision_ = isEnabled;
    else if (key == "showEnemy") showEnemyCollision_ = isEnabled;
    else if (key == "showStage") showStageCollision_ = isEnabled;
    else if (key == "showBullet") showBulletCollision_ = isEnabled;
    else if (key == "showIce") showIceJellyfishCollision_ = isEnabled;
    else if (key == "collisionOverlay") collisionOverlay_ = isEnabled;
    else if (key == "drawDistance") {
        char* end = nullptr;
        const float distance = std::strtof(value.c_str(), &end);
        if (end != value.c_str() && *end == '\0' && std::isfinite(distance)) {
            collisionDrawDistance_ = std::clamp(distance, kCollisionDebugMinimumDistance, kCollisionDebugMaximumDistance);
        } else { return false; }
    } else if (key == "teleportBossArea") {
        railDistance_ = kApplyDevelopmentActionRailDistanceDefault;
    } else if (key == "teleportBoss") {
        if (const BaseBoss* boss = GetActiveBoss()) {
            railDistance_ = (std::max)(0.0f, boss->GetPosition().z - kApplyDevelopmentActionBossOffset);
        } else { return false; }
    } else if (key == "teleportJellyfish") {
        BaseBoss* boss = GetActiveBoss();
        if (boss == nullptr) { return false; }
        auto view = boss->CreateDebugView();
        if (!view || !view->HasBossInspector()) { return false; }
        railDistance_ = (std::max)(0.0f, stageSettings_.bossPosition.z - kApplyDevelopmentActionRailDistanceOffset);
    } else { return false; }
    return true;
}
#endif

#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
namespace {
constexpr float kBossCollisionDebugMargin = 100.0f;
constexpr float kDrawCollisionDebugDebugRendererAddWireSphereMultiplier = 0.5f;

bool IsNearCamera(const Vector3& cameraPosition, float drawDistance, const Vector3& position, float radius)
{
    const float dx = position.x - cameraPosition.x;
    const float dy = position.y - cameraPosition.y;
    const float dz = position.z - cameraPosition.z;
    const float range = drawDistance + (std::max)(0.0f, radius);
    return dx * dx + dy * dy + dz * dz <= range * range;
}
}

// 開発中に障害物・敵・トリガーの当たり判定を可視化する。
void GamePlayScene::DrawCollisionDebug()
{
    DebugRenderer* debugRenderer = DebugRenderer::GetInstance();
    const bool previousOverlay = debugRenderer->IsWireframeOverlay();
    debugRenderer->SetWireframeOverlay(collisionOverlay_);
    const Vector3 cameraPosition = camera_->GetTranslate();
    if (showEnemyCollision_ && showIceJellyfishCollision_) {
        if (BaseBoss* boss = GetActiveBoss(); boss && IsNearCamera(cameraPosition, collisionDrawDistance_, boss->GetPosition(), kBossCollisionDebugMargin)) {
            if (auto view = boss->CreateDebugView(); view && view->HasBossInspector()) {
                view->DrawCollisionDebug();
            }
        }
    }
    constexpr Vector4 kPlayerColor = { 0.0f, 1.0f, 0.0f, 1.0f };
    constexpr Vector4 kEnemyColor = { 1.0f, 0.15f, 0.15f, 1.0f };
    constexpr Vector4 kPlayerBulletColor = { 0.0f, 0.8f, 1.0f, 1.0f };
    constexpr Vector4 kEnemyBulletColor = { 1.0f, 0.85f, 0.0f, 1.0f };
    constexpr Vector4 kStageColliderColor = { 1.0f, 0.0f, 1.0f, 1.0f };
    constexpr float kLineThickness = 3.0f;

    if (showPlayerCollision_ && IsNearCamera(cameraPosition, collisionDrawDistance_, player_->GetTranslate(), kPlayerEnemyCollisionRadius)) {
        debugRenderer->AddWireSphere(
            player_->GetTranslate(), kPlayerEnemyCollisionRadius * kDrawCollisionDebugDebugRendererAddWireSphereMultiplier,
            kPlayerColor, kLineThickness);
    }

    if (showBulletCollision_) {
      for (const std::unique_ptr<PlayerBullet>& bullet : player_->GetBullets()) {
        if (bullet->IsAlive() && IsNearCamera(cameraPosition, collisionDrawDistance_, bullet->GetPosition(), bullet->GetCollisionRadius())) {
            debugRenderer->AddWireSphere(
                bullet->GetPosition(),
                bullet->GetCollisionRadius(),
                kPlayerBulletColor,
                kLineThickness);
        }
      }
    }

    if (showStageCollision_) {
      for (const std::unique_ptr<Object3d>& levelObject : levelObjects_) {
       for (size_t colliderIndex = 0; colliderIndex < levelObject->GetColliderCount(); ++colliderIndex) {
        const BoxCollider* collider = levelObject->GetCollider(colliderIndex);
        const Vector3 size = collider->GetSize();
        const float radius = 0.5f * std::sqrt(size.x * size.x + size.y * size.y + size.z * size.z);
        if (!IsNearCamera(cameraPosition, collisionDrawDistance_, collider->GetCenter(), radius)) continue;
        const OBB& box = collider->GetOBB();
        debugRenderer->AddWireOBB(
            box.center,
            box.size,
            box.orientation[0],
            box.orientation[1],
            box.orientation[2],
            kStageColliderColor,
            kLineThickness);
       }
      }
    }

    std::vector<EnemyCollisionPart> collisionParts;
    if (showEnemyCollision_) {
      for (const std::unique_ptr<BaseEnemy>& enemy : enemies_) {
        if (enemy->IsDead()) {
            continue;
        }

        collisionParts.clear();
        enemy->GetCollisionParts(collisionParts);
        for (const EnemyCollisionPart& part : collisionParts) {
            if (!IsNearCamera(cameraPosition, collisionDrawDistance_, part.position, part.radius)) continue;
            if (part.isBox) {
                debugRenderer->AddWireOBB(part.box.center, part.box.size,
                    part.box.orientation[0], part.box.orientation[1], part.box.orientation[2], kEnemyColor);
                continue;
            }
            debugRenderer->AddWireSphere(
                part.position,
                part.radius,
                kEnemyColor,
                kLineThickness);
        }
      }
    }

    if (showBulletCollision_) {
      for (const std::unique_ptr<EnemyBullet>& bullet : enemyBulletManager_.GetBullets()) {
        if (bullet->IsAlive() && IsNearCamera(cameraPosition, collisionDrawDistance_, bullet->GetPosition(), bullet->GetCollisionRadius())) {
            debugRenderer->AddWireSphere(
                bullet->GetPosition(),
                bullet->GetCollisionRadius() * kDrawCollisionDebugDebugRendererAddWireSphereMultiplier,
                kEnemyBulletColor,
                kLineThickness);
        }
      }
    }

    if (showEnemyCollision_ && GetActiveBoss() != nullptr && !GetActiveBoss()->IsDead()) {
        collisionParts.clear();
        GetActiveBoss()->GetCollisionParts(collisionParts);
        for (const EnemyCollisionPart& part : collisionParts) {
            if (!IsNearCamera(cameraPosition, collisionDrawDistance_, part.position, part.radius)) continue;
            debugRenderer->AddWireSphere(
                part.position,
                part.radius,
                kEnemyColor,
                kLineThickness);
        }
    }
    debugRenderer->SetWireframeOverlay(previousOverlay);
}
#endif
