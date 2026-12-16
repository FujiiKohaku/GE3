#include "HomingMissileBullet.h"
#include "App/Game/Common/CombatTarget.h"
#include "App/Game/Common/GameTiming.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "Engine/Time/TimeManager.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kMinTrailVelocityLength = 0.001f;
constexpr float kMinTargetDistanceSquared = 0.0001f;
constexpr float kMinStepDistanceSquared = 0.0001f;
}

// ミサイルの見た目と威力を設定し、追従する航跡エフェクトを開始する。
void HomingMissileBullet::Initialize(Model* model)
{
	const auto& homing = GetPlayerSettingsConfig().weapons.homing;
	PlayerBullet::Initialize(model);
	SetEnableLighting(false);
	SetColor(homing.tracerColor);
	SetPixelShaderPath("resources/Shaders/3D/Object3D/PlayerBullet/Render.PS.hlsl");
	SetFogEnabled(false);
	SetTransparent(true);
	SetTransparentDepthWrite(false);
	SetCastShadow(false);

	SetDamage(homing.damage);

	transform_.scale = {
		homing.scale,
		homing.scale,
		homing.scale
	};

	CreateTrailEffect();
}

// 移動と寿命を更新し、航跡を追従させる。消滅した場合は航跡を停止する。
void HomingMissileBullet::Update()
{
	PlayerBullet::Update();

	UpdateTrailPosition();

	if (!IsAlive()) {
		StopTrailEffect();
	}
}

// 本体の位置を設定し、航跡の追従先も同じ位置へ更新する。
void HomingMissileBullet::SetTranslate(const Vector3& translate)
{
	PlayerBullet::SetTranslate(translate);
	UpdateTrailPosition();
}

// 弾を消滅扱いにし、その場に航跡だけが残り続けないよう停止する。
void HomingMissileBullet::SetDead()
{
	PlayerBullet::SetDead();

	StopTrailEffect();
}

// ミサイルの位置を追いかけるループエフェクトを生成する。
void HomingMissileBullet::CreateTrailEffect()
{
	trailPosition_ = std::make_shared<Vector3>(transform_.translate);

	UpdateTrailPosition();

	std::shared_ptr<Vector3> trailPosition = trailPosition_;

	trailEffectHandle_ = EffectManager::GetInstance()->AttachEffect(
		"MissileTrail",
		[trailPosition]() {
			return *trailPosition;
		});
}

// 弾の位置に航跡の発生位置を追従させる。
void HomingMissileBullet::UpdateTrailPosition()
{
	if (!trailPosition_) {
		return;
	}

	Vector3 trailPosition = transform_.translate;

	float velocityLength = std::sqrt(
		velocity_.x * velocity_.x + velocity_.y * velocity_.y + velocity_.z * velocity_.z);

	if (velocityLength > kMinTrailVelocityLength) {
		const float trailOffset = GetPlayerSettingsConfig().weapons.homing.trailOffset;
		trailPosition.x -= velocity_.x / velocityLength * trailOffset;
		trailPosition.y -= velocity_.y / velocityLength * trailOffset;
		trailPosition.z -= velocity_.z / velocityLength * trailOffset;
	}

	*trailPosition_ = trailPosition;
}

// 再生中の航跡を停止し、エフェクトのハンドルを無効化する。
void HomingMissileBullet::StopTrailEffect()
{
	if (trailEffectHandle_ == kInvalidEffectHandle) {
		return;
	}

	EffectManager::GetInstance()->StopEffect(
		trailEffectHandle_);

	trailEffectHandle_ = kInvalidEffectHandle;
}

// ヒット敵を受けたときの処理を行う。
void HomingMissileBullet::OnHitEnemy(const Vector3& position)
{
	EffectManager::GetInstance()->PlayEffect("NormalBulletImpactFlash", position);
}

// ロック対象と候補一覧を記録する。候補一覧は弱参照で保持し、寿命を引き延ばさない。
void HomingMissileBullet::SetTarget(CombatTarget* target,
	const std::shared_ptr<const std::vector<CombatTarget*>>& activeTargets, int32_t partIndex)
{
	target_ = target;
	targetPartIndex_ = partIndex;
	activeTargets_ = activeTargets;
	targetPassCount_ = 0;
}

// 追尾対象に向けて誘導ミサイルの方向と位置を更新する。
void HomingMissileBullet::Move()
{
	const std::shared_ptr<const std::vector<CombatTarget*>> activeTargets = activeTargets_.lock();
	const bool isTargetActive = target_ != nullptr && activeTargets != nullptr &&
		std::find(activeTargets->begin(), activeTargets->end(), target_) != activeTargets->end();

	Vector3 targetPosition {};
	if (isTargetActive && target_->TryGetHomingPosition(targetPartIndex_, targetPosition)) {
		const Vector3 toTarget = targetPosition - transform_.translate;
		const float distanceSquared = Dot(toTarget, toTarget);
		if (distanceSquared > kMinTargetDistanceSquared) {
			const auto& homing = GetPlayerSettingsConfig().weapons.homing;
			const float speed = std::sqrt(Dot(velocity_, velocity_));
			const Vector3 desiredVelocity = Normalize(toTarget) * speed;
			const float frameScale = TimeManager::GetInstance()->GetDeltaTime() * GameTiming::kReferenceFramesPerSecond;
			const float distance = std::sqrt(distanceSquared);
			const float closeRatio = homing.closeHomingDistance > 0.0f
				? std::clamp(1.0f - distance / homing.closeHomingDistance, 0.0f, 1.0f)
				: 0.0f;
			const float steeringStrength =
				homing.homingStrength +
				(homing.closeHomingStrength - homing.homingStrength) * closeRatio;
			const float blend = GameTiming::CalculateFollowBlend(steeringStrength, TimeManager::GetInstance()->GetDeltaTime());
			velocity_ = Normalize(velocity_ * (1.0f - blend) + desiredVelocity * blend) * speed;

			const Vector3 frameMovement = velocity_ * frameScale;
			const Vector3 afterMoveToTarget = toTarget - frameMovement;
			const bool passesTargetThisFrame =
				Dot(toTarget, velocity_) > 0.0f &&
				Dot(afterMoveToTarget, velocity_) <= 0.0f;
			if (passesTargetThisFrame) {
				const float movementSquared = Dot(frameMovement, frameMovement);
				float closestDistanceSquared = distanceSquared;
				if (movementSquared > kMinStepDistanceSquared) {
					const float closestTime = std::clamp(
						Dot(toTarget, frameMovement) / movementSquared,
						0.0f,
						1.0f);
					const Vector3 closestOffset =
						toTarget - frameMovement * closestTime;
					closestDistanceSquared = Dot(closestOffset, closestOffset);
				}

				if (closestDistanceSquared <=
					homing.targetSnapDistance * homing.targetSnapDistance) {
					transform_.translate = targetPosition;
					return;
				}

				++targetPassCount_;
				if (targetPassCount_ >= homing.maxTargetPassCount) {
					SetDead();
					return;
				}
			}
		}
	}
	else {
		target_ = nullptr;
	}

	PlayerBullet::Move();
}
