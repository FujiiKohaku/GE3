// 敵味方の弾に共通する位置・速度・寿命・描画設定を扱う。具体的な移動は派生クラスで変更できる。
#pragma once
#include "Engine/3D/Model.h"
#include "Engine/3D/Object3d.h"

#include "Engine/math/MathStruct.h"
#include <memory>
#include <cmath>
class BaseBullet {

public:
    // デストラクタ 　defaultは、コンパイラに普通のデストラクタを生成させるための指定です。勝手にやってくれるので、特に何もする必要はありません。
    virtual ~BaseBullet() = default;

    // 初期化関数
    virtual void Initialize(Model* model);

    // 更新関数
    virtual void Update();
    // 描画関数
    virtual void Draw();
    // レイトレーシングの描画対象に登録する。
    void SubmitRaytracing(DxrRenderer& renderer);
    // 生存しているかを返す。
    bool IsAlive() const
    {
        return isAlive_;
    }
    // 現在位置を返す。
    const Vector3& GetPosition() const
    {
        return transform_.translate;
    }
    // 前回位置を返す。
    const Vector3& GetPreviousPosition() const
    {
        return previousPosition_;
    }
    // 速度を設定する。
    void SetVelocity(const Vector3& velocity)
    {
        velocity_ = velocity;
    }
    // ダメージを返す。
    int GetDamage() const
    {
        return damage_;
    }
    // 当たり判定の半径を返す。
    float GetCollisionRadius() const
    {
        return collisionRadius_;
    }
    // 倍率を設定する。
    void SetScale(const Vector3& scale);
    // 色を設定する。
    void SetColor(const Vector4& color);
    // ダメージを設定する。
    void SetDamage(int damage)
    {
        if (damage >= 0) { damage_ = damage; }
    }
    // 当たり判定の半径を設定する。
    void SetCollisionRadius(float collisionRadius)
    {
        if (std::isfinite(collisionRadius) && collisionRadius >= 0.0f) { collisionRadius_ = collisionRadius; }
    }
    float GetAgeSeconds() const { return lifeTime_; }
    // 最大寿命の時間を設定する。
    void SetMaxLifeTime(float maxLifeTime)
    {
        if (std::isfinite(maxLifeTime) && maxLifeTime > 0.0f) { maxLifeTime_ = maxLifeTime; }
    }
    // カメラを設定する。
    void SetCamera(Camera* camera);
    // ライティングの有効・無効を設定する。
    void SetEnableLighting(bool enable);
    // 配置位置を変更し、初回の移動区間が不自然にならないよう前回位置も合わせる。
    virtual void SetTranslate(const Vector3& translate);
    // 弾を消滅扱いにする。実際の所有オブジェクトの削除は管理側が行う。
    virtual void SetDead();

    // 弾の見た目に使うピクセルシェーダーを切り替える。
    void SetPixelShaderPath(const std::string& pixelShaderPath);
    // 半透明を設定する。
    void SetTransparent(bool transparent);
    // 半透明の弾が深度を書き込むかを変更し、他の描画との重なり方を調整する。
    void SetTransparentDepthWrite(bool enable);
    // 弾を霧の影響に含めるかを設定し、描画オブジェクトへ反映する。
    void SetFogEnabled(bool enabled);
    // 霧が有効かを返す。
    bool IsFogEnabled() const { return fogEnabled_; }
    // 投射影を設定する。
    void SetCastShadow(bool enabled);
    // オブジェクト3Dを返す。
    Object3d* GetObject3d() { return object_.get(); }
    // オブジェクト3Dを返す。
    const Object3d* GetObject3d() const { return object_.get(); }

private:
    std::unique_ptr<Object3d> object_;

    Camera* camera_ = nullptr;

protected:
    // 破棄せず再利用する弾の共通状態を初期値に戻す。
    void ResetForReuse(Model* model);
    EulerTransform transform_ { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    Vector3 velocity_ { 0.0f, 0.0f, 0.0f };
    Vector3 previousPosition_ { 0.0f, 0.0f, 0.0f };
    // 移動処理
    virtual void Move();
    // 時間の倍率を返す。
    virtual float GetTimeScale() const { return 1.0f; }
private:
    static constexpr float kDefaultMaxLifeTimeSeconds = 5.0f;
    bool isAlive_ = true;
    bool fogEnabled_ = true;
    float lifeTime_ = 0.0f;
    float maxLifeTime_ = kDefaultMaxLifeTimeSeconds; // 最大寿命時間（秒）
    int damage_ = 1; // ダメージ
    float collisionRadius_ = 1.0f; // 衝突判定用の半径
};
