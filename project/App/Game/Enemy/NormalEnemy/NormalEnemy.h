// 通常敵の射撃と難易度設定を扱う。発射間隔・弾速・HPなどを設定から変更できる。
#pragma once

#include "App/Game/Enemy/BaseEnemy.h"
#include <cmath>
#include <cstdint>

// 設定ファイルとの互換性のため60FPS基準の値を受け取り、実行時の射撃間隔は秒へ変換する。
struct NormalEnemySettings {
    float hp = 4.0f;
    int32_t fireIntervalFrames = 120;
    float bulletSpeedPerFrame = 0.48f;
    bool isRadialShotEnabled = true;
};

// HP・弾速・発射間隔が有効な範囲かを確認し、不正な難易度設定の適用を防ぐ。
inline bool IsValidNormalEnemySettings(const NormalEnemySettings& settings)
{
    return std::isfinite(settings.hp) && settings.hp > 0.0f &&
        settings.fireIntervalFrames > 0 && std::isfinite(settings.bulletSpeedPerFrame) &&
        settings.bulletSpeedPerFrame > 0.0f;
}

class Player;
class Model;

class NormalEnemy : public BaseEnemy {
public:
    // 出現データでこの敵の種類を識別するIDを返す。
    std::string_view GetAppearanceId() const override { return "NormalEnemy"; }
    // 通常敵の初期HP・弾速・発射間隔と、射撃に使う参照を設定する。
    void Initialize(
        Model* model,
        Model* bulletModel,
        Player* player);

    // 基底クラスの移動・攻撃・外見更新を使って、通常敵を一フレーム進める。
    void Update() override;
    // 放射状射撃の有効・無効を設定する。
    void SetRadialShotEnabled(bool isEnabled);
    // 設定値を検証してからHP・弾速・発射間隔へ反映し、不正な設定は従来値へ戻す。
    void ApplySettings(const NormalEnemySettings& settings);

protected:
    // 弾の速度を設定する。
    void SetBulletSpeed(float bulletSpeed);
    // 射撃の間隔を設定する。
    void SetFireInterval(int32_t fireIntervalFrames);

    // アプリタイミングテストを実行する。
    friend bool RunAppTimingTests();
    // プレイヤーの前方かつ射程内にいる場合だけ発射タイマーを進める。
    void Attack() override;
private:
    // プレイヤーへ向かう弾と、設定に応じた放射状の追加弾を発射する。
    void FireBullet();
    // 指定方向へ飛ぶ敵弾を生成し、弾管理へ引き渡す。
    void SpawnBullet(const Vector3& direction, bool shouldPlayShotSound);

private:
    Player* player_ = nullptr;

    Model* bulletModel_ = nullptr;

    float fireElapsedSeconds_ = 0.0f;

    float fireIntervalSeconds_ = 2.0f;

    float bulletSpeed_ = 0.48f;
    bool isRadialShotEnabled_ = true;
};
