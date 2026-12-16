#include "NormalBullet.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/Effect/EffectManager.h"
#include <cmath>

// 両翼から交互に撃つアサルトの威力を設定倍率で調整する。
float NormalBullet::GetHitDamage() const
{
	return PlayerBullet::GetHitDamage() * GetPlayerSettingsConfig().weapons.assault.hitDamageMultiplier;
}

// NormalBullet
// プレイヤーの通常弾の描画設定と、敵への命中時のエフェクトを扱う。
// 通常弾の色・シェーダー・霧や影の設定を適用し、機体から見やすい弾にする。
void NormalBullet::Initialize(Model* model)
{
	const auto& assault = GetPlayerSettingsConfig().weapons.assault;
	// ここでは、BaseBulletのInitialize関数を呼び出して、モデルの設定やオブジェクトの初期化を行います。
	BaseBullet::Initialize(model);
	SetEnableLighting(false);
	SetColor(assault.tracerColor);
	SetPixelShaderPath("resources/Shaders/3D/Object3D/AssaultBullet/Render.PS.hlsl");
	SetFogEnabled(false);
	SetTransparent(true);
	SetTransparentDepthWrite(false);
	SetCastShadow(false);
	transform_.scale = assault.tracerScale;
	transform_.rotate = { 0.0f, 0.0f, 0.0f };
	transform_.translate = { 0.0f, 0.0f, 0.0f };
}

// への飛行を揃える。
void NormalBullet::AlignToFlight(const Vector3& velocity)
{
	const float horizontalSpeed = std::hypot(velocity.x, velocity.z);
	transform_.rotate = {
		-std::atan2(velocity.y, horizontalSpeed),
		-std::atan2(velocity.x, velocity.z),
		0.0f
	};
}

// 共通の移動と寿命処理を使い、通常弾を進める。
void NormalBullet::Update()
{
	BaseBullet::Update();
}

// 通常弾の命中位置へヒットエフェクトを出す。
void NormalBullet::OnHitEnemy(const Vector3& position)
{
	EffectManager::GetInstance()->PlayEffect("NormalBulletHit",position);

	EffectManager::GetInstance()->PlayEffect("NormalBulletImpactFlash",position);
}
