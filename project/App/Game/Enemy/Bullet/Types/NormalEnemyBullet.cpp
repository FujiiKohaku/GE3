// 特殊な追尾を行わず、与えられた速度で進む通常の敵弾を定義する。
#include "App/Game/Enemy/Bullet/Types/NormalEnemyBullet.h"
#include "App/Game/Config/EnemyConfigLoader.h"

// 通常の敵弾として使う色・大きさ・描画設定を適用する。
void NormalEnemyBullet::Initialize(Model* model)
{
    const auto& cfg = EnemyConfigLoader::Get().normalBullet;
    transform_.scale = cfg.scale;
    // 画面内で時間切れにならないよう長めに確保する。
    // 通常はEnemyBulletManager側でプレイヤー後方へ抜けた時点で破棄される。
    SetMaxLifeTime(cfg.maxLifeTimeSeconds);
    SetCollisionRadius(cfg.collisionRadius);

    EnemyBullet::Initialize(model);

    // 弾幕シェーダーの設定
    SetEnableLighting(false);
    SetPixelShaderPath("resources/Shaders/3D/Object3D/NormalEnemyBullet/Render.PS.hlsl");
    SetTransparent(true);
    SetTransparentDepthWrite(true);
    SetCastShadow(false);
    SetColor(cfg.color);
}

// 用の再利用を初期状態に戻す。
void NormalEnemyBullet::ResetForReuse(Model* model)
{
    const auto& cfg = EnemyConfigLoader::Get().normalBullet;
    BaseBullet::ResetForReuse(model);
    transform_.scale = cfg.scale;
    SetMaxLifeTime(cfg.maxLifeTimeSeconds);
    SetCollisionRadius(cfg.collisionRadius);
    SetEnableLighting(false);
    SetPixelShaderPath("resources/Shaders/3D/Object3D/NormalEnemyBullet/Render.PS.hlsl");
    SetTransparent(true);
    SetTransparentDepthWrite(true);
    SetCastShadow(false);
    SetColor(cfg.color);
    SetTranslate({});
}
