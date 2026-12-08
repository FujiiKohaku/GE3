// 敵の種類に応じた開発用表示を、共通の呼び出し方で描画するための窓口。
#pragma once
#include "externals/json.hpp"
#include "Engine/math/MathStruct.h"
#include <string>

// 開発UIだけの機能。ゲーム中の敵の振る舞いから調整項目を分離する。
class BaseEnemyDebugView {
public:
    // 敵の共通処理デバッグ表示のインスタンスを破棄する。
    virtual ~BaseEnemyDebugView() = default;
    // インスペクターを描画する。
    virtual void DrawInspector() = 0;
    // 移動操作があるかを返す。
    virtual bool HasMovementControls() const { return false; }
    // この実装ではAppend操作を行わない。
    virtual void AppendControls(nlohmann::json&, int) const {}
    // 状態を返す。
    virtual nlohmann::json GetState(int) const { return {}; }
    // 敵の共通処理デバッグ表示を適用する。
    virtual bool Apply(const std::string&, const std::string&) { return false; }
    // ボスインスペクターがあるかを返す。
    virtual bool HasBossInspector() const { return false; }
    // ボスHPを返す。
    virtual float GetBossHp() const { return 0.0f; }
    // この実装では描画ボスインスペクターを行わない。
    virtual void DrawBossInspector(bool&, float&, const Vector3&) {}
    // この実装では描画当たり判定デバッグを行わない。
    virtual void DrawCollisionDebug() const {}
};
