#include "App/Game/Player/PlayerWeaponController.h"
#include "Engine/Effect/EffectManager.h"
#include "App/Game/Config/PlayerConfigLoader.h"
#include "Engine/Development/DevelopmentToolWindow.h"
#include "App/Game/Player/PlayerBullet/HomingMissileBullet.h"
#include "App/Game/Player/PlayerBullet/NormalBullet.h"
#include <cmath>
#include "App/Game/Common/CombatTarget.h"
#include "Engine/Time/TimeManager.h"
#include "App/Game/Enemy/BaseEnemy.h"
#include <algorithm>
#include "Engine/audio/SoundManager.h"
#include "Engine/Camera/Camera.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/Input/Input.h"
#include "Engine/CollisionManager/CollisionManager.h"
#include "Engine/Debug/DebugRenderer.h"
#include "Engine/Winapp/WinApp.h"
#include <numbers>
#include "Engine/math/Easing.h"
#include "Engine/math/MathUtility.h"
#include "Engine/math/MatrixMath.h"
#include "Engine/3D/Object3dManager.h"
#include <cassert>

namespace {
constexpr float kCooldownToleranceSeconds = 0.000001f;
constexpr float kMinRayLengthSquared = 0.000001f;
constexpr int kConeRayLeadIterations = 2;
#ifdef _DEBUG
constexpr float kAimDebugLineWidth = 3.0f;
#endif
}

// 武器切替・冷却・ミサイル間隔を更新し、選択中の武器へ射撃入力を渡す。
void PlayerWeaponController::UpdateInput(Input* input, bool isDebugMode)
{
	// デバッグカメラ操作中でなければ、武器切替の入力を処理する
	if (!isDebugMode) {
		UpdateWeaponSwitch(input);
	}
	const float dt = TimeManager::GetInstance()->GetDeltaTime();
	UpdateCooldowns(dt);

	// ホーミングを選択中か
	const bool isHoming = currentWeapon_ == WeaponType::HomingMissile;
	// アサルトを選択中か
	const bool isAssault = currentWeapon_ == WeaponType::Assault;
	// デバッグ中かホーミング以外ならロック解除
	if (isDebugMode || !isHoming) { ResetHomingLock(); }

	// 射撃の基本条件を満たしているか
	const bool canFire = CanFire(isDebugMode);

	// 射撃入力を取得
	const FireInput fireInput = ReadFireInput(input);

	// 射撃状態に応じて熱量を更新
	const bool isAssaultFiring = canFire && isAssault && fireInput.isHeld;
	UpdateAssaultHeat(dt, isAssaultFiring);

	if (isAssaultFiring) {
		const auto& assault = PlayerConfigLoader::Get().weapons.assault;
		const float heatRatio = isOverheated_ ? 1.0f : std::clamp(heatGauge_, 0.0f, 1.0f);
		const float leftMotor = std::clamp(
			assault.vibrationLeftBase + assault.vibrationLeftHeatScale * (heatRatio * heatRatio), 0.0f, 1.0f);
		const float rightMotor = std::clamp(
			assault.vibrationRightBase + assault.vibrationRightHeatScale * heatRatio, 0.0f, 1.0f);
		input->SetGamepadVibration(leftMotor, rightMotor);
	} else {
		input->StopGamepadVibration();
	}

	
	if (!canFire) {
		ResetHomingLock();
		return;
	}

	switch (currentWeapon_) {
	case WeaponType::Assault:
		UpdateAssaultInput(dt, fireInput.isHeld, fireInput.isTriggered);
		break;
	case WeaponType::HomingMissile:
		UpdateHomingInput(fireInput.isHeld);
		break;
	}
}

// ボタン状態と入力禁止を確認
PlayerWeaponController::FireInput PlayerWeaponController::ReadFireInput(Input* input)
{
	// 開発ウィンドウ操作中やカーソルがゲーム画面外にある間は誤射を防ぐ。
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
	if (DevelopmentToolWindow::GetInstance().ShouldBlockGameMouseInput()) {
		return {};
	}
#endif
	// 射撃ボタンを押しているか
	const bool isPhysicalFireHeld = IsPhysicalFireHeld(input);
	// メニュー操作後は一度離すまで待つ
	if (isFireBlocked_) {
		if (!isPhysicalFireHeld) { isFireBlocked_ = false; }
		return {};
	}
	// いずれかの射撃ボタンを押した瞬間
	const bool isTriggered = input->IsKeyTrigger(DIK_SPACE)|| input->IsMouseTrigger(MouseButton::Left)|| input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_A)|| input->IsGamepadRightTriggerTrigger();

	// 長押しと押した瞬間をまとめて返す
	return { isPhysicalFireHeld, isTriggered };
}

// アサルトは押した瞬間と、押し続けた時間に応じて連射する。
void PlayerWeaponController::UpdateAssaultInput(float deltaTimeSeconds, bool isFireHeld, bool isTriggered)
{
	const int requestedShotCount = GetRequestedShotCount(isFireHeld, isTriggered, deltaTimeSeconds);
	for (int shotIndex = 0; shotIndex < requestedShotCount; ++shotIndex) {
		FireBullet();
	}
}

// ホーミングは押している間にロックし、離した瞬間に発射する。
void PlayerWeaponController::UpdateHomingInput(bool isFireHeld)
{
	const bool shouldFire = UpdateHomingFireInput(isFireHeld, IsWeaponReady(),
		camera_, transform_.translate, player_.GetFlightForward(), player_.GetAimScreenPosition());
	if (shouldFire) {
		const bool isFired = FireBullet();
		if (isFired) {
			lockedTargets_.clear();
		}
	}
}


// 前回の戦闘状態を破棄し、プレイヤー弾の表示に使うモデルを読み込む。
void PlayerWeaponController::Initialize()
{
	ResetCombatState();
	bulletModel_ = ModelManager::GetInstance()->Load(PlayerConfigLoader::Get().weapons.bulletModelPath);
}
// クールダウンの残り時間を減らし、0未満になった場合は0に揃える。
void PlayerWeaponController::UpdateCooldowns(float deltaTimeSeconds)
{
	homingCooldownRemainingSeconds_ -= deltaTimeSeconds;
	if (homingCooldownRemainingSeconds_ < 0.0) {
		homingCooldownRemainingSeconds_ = 0.0;
	}
}

// 選択中の武器が発射可能かどうかを返す。クールダウン中はfalse。
bool PlayerWeaponController::IsWeaponReady() const
{
	if (currentWeapon_ == WeaponType::HomingMissile) {
		if (homingCooldownRemainingSeconds_ > kCooldownToleranceSeconds) {
			return false;
		}
		return true;
	}
	return true;
}

// 発射後に、選択中の武器のクールダウンを開始する。
void PlayerWeaponController::StartCooldown()
{
	if (currentWeapon_ == WeaponType::HomingMissile) {
		homingCooldownRemainingSeconds_ = PlayerConfigLoader::Get().weapons.homing.fireIntervalSeconds;
	}
}

// ミサイル再読み込みの比率を返す。
float PlayerWeaponController::GetMissileReloadRatio() const
{
	if (IsWeaponReady()) { return 1.0f; }
	const float fireInterval = PlayerConfigLoader::Get().weapons.homing.fireIntervalSeconds;
	if (fireInterval <= 0.0f) { return 1.0f; }
	return std::clamp(static_cast<float>(1.0 - homingCooldownRemainingSeconds_ / fireInterval), 0.0f, 1.0f);
}

// 要求済み射撃の数を返す。
int PlayerWeaponController::GetRequestedShotCount(bool isHeld, bool isTriggered, float deltaTimeSeconds)
{
	if (currentWeapon_ != WeaponType::Assault) {
		if (isTriggered) { return 1; }
		return 0;
	}
	constexpr float kMinFireIntervalSeconds = 0.001f;
	constexpr int kMaxShotsPerFrame = 8;
	const float fireInterval = (std::max)(kMinFireIntervalSeconds, PlayerConfigLoader::Get().weapons.assault.fireIntervalSeconds);
	int requestedShotCount = 0;
	if (isTriggered) {
		assaultCooldownSeconds_ = 0.0f;
		++requestedShotCount;
	}
	if (isHeld) {
		assaultCooldownSeconds_ += deltaTimeSeconds;
		while (requestedShotCount < kMaxShotsPerFrame &&
			assaultCooldownSeconds_ + kCooldownToleranceSeconds >= fireInterval) {
			assaultCooldownSeconds_ = (std::max)(0.0f, assaultCooldownSeconds_ - fireInterval);
			++requestedShotCount;
		}
		if (requestedShotCount >= kMaxShotsPerFrame) {
			assaultCooldownSeconds_ = 0.0f;
		}
	}
	return requestedShotCount;
}
// 機体の姿勢と状態を参照する。参照先のホストは、この管理クラスより長く生存する必要がある。
PlayerWeaponController::PlayerWeaponController(const IPlayerWeaponHost& player)
	: transform_(player.GetWeaponTransform()), player_(player)
{
}



// 戦闘の状態を初期状態に戻す。
void PlayerWeaponController::ResetCombatState()
{
	// ミサイルの航跡など、弾種固有の終了処理を実行してから破棄する。
	for (const auto& bullet : bullets_) {
		bullet->SetDead();
	}
	bullets_.clear();
	ClearHomingTargets();
	heatGauge_ = 0.0f;
	isOverheated_ = false;
	graceRemainingSeconds_ = 0.0f;
	shotsFired_ = 0;
	isFireBlocked_ = false;
	SetWeaponType(WeaponType::Assault);
	assaultCooldownSeconds_ = 0.0f;
	isNextAssaultShotLeft_ = true;
	homingCooldownRemainingSeconds_ = 0.0;
#ifdef _DEBUG
	shouldDrawDebugLines_ = false;
	debugAimRayOrigin_ = {};
	debugAimPoint_ = {};
	debugMuzzlePosition_ = {};
	debugDrawRayOrigin_ = {};
	debugDrawAimPoint_ = {};
#endif
}

// 新しいカメラを記録し、すでに発射済みの弾にも同じカメラを設定する。
void PlayerWeaponController::SetCamera(Camera* camera)
{
	camera_ = camera;
	for (const auto& bullet : bullets_) {
		bullet->SetCamera(camera);
	}
}

// ボタンをすべて離すまで射撃とロックを受け付けない。
void PlayerWeaponController::BlockFireUntilRelease()
{
	isFireBlocked_ = true;
	ResetHomingLock();
}
//撃てるかどうかを判定する関数。
bool PlayerWeaponController::CanFire(bool isDebugMode) const
{
	//プレイヤーが生きているかつバレットモデルがあるときかつカメラがあるかつデバッグモードではない場合
	return !player_.IsDead()&& bulletModel_ != nullptr&& camera_ != nullptr&& !isDebugMode;
}

// 入力機器のいずれかで射撃ボタンが押されているかを確認する。
bool PlayerWeaponController::IsPhysicalFireHeld(Input* input) const
{
	return input->IsKeyPressed(DIK_SPACE)
		|| input->IsMousePressed(MouseButton::Left)
		|| input->IsGamepadButtonPressed(XINPUT_GAMEPAD_A)
		|| input->IsGamepadRightTriggerPressed();
}

// 追尾ミサイル選択中だけ、ロック表示に必要な敵の位置を書き出す。
void PlayerWeaponController::GetHomingLockPositions(std::vector<Vector3>& positions) const
{
	positions.clear();
	if (IsHomingMissileSelected()) {
		GetLockedPositions(positions);
	}
}

// 弾を描画する。
void PlayerWeaponController::DrawBullets()
{
	for (const auto& bullet : bullets_) {
		bullet->Draw();
	}
}

// 描画対象をレイトレーシング用のシーンへ登録する。
void PlayerWeaponController::SubmitRaytracing(DxrRenderer& renderer) {
	for (const auto& bullet : bullets_) {
		if (bullet) { bullet->SubmitRaytracing(renderer); }
	}
}

// 現在の武器へ発射を要求し、その武器固有の過熱やクールダウン判定を使う。
bool PlayerWeaponController::FireBullet()
{
	if (player_.IsDead() || bulletModel_ == nullptr || camera_ == nullptr) { return false; }
	const bool isAssault = currentWeapon_ == WeaponType::Assault;
	const bool isHoming = IsHomingMissileSelected();
	if (!IsWeaponReady()) { return false; }
	if (isHoming) {
		RemoveInvalidHomingLocks();
		if (lockedTargets_.empty()) { return false; }

		SoundManager::GetInstance()->Play(PlayerConfigLoader::Get().weapons.homing.shotSoundName);
		for (const HomingTarget& target : lockedTargets_) {
			FireSingleBullet(target);
		}
	}
	else {
		SoundManager::GetInstance()->Play(PlayerConfigLoader::Get().weapons.assault.shotSoundName);
		FireSingleBullet({});
	}
	StartCooldown();
	if (isAssault) {
		isNextAssaultShotLeft_ = !isNextAssaultShotLeft_;
		AddShotHeat();
	}
	return true;
}
// 武器に弾を生成させ、熱量の色・銃口位置・照準方向・機体速度を反映して所有する。
void PlayerWeaponController::FireSingleBullet(const HomingTarget& homingTarget)
{
	const auto& weapons = PlayerConfigLoader::Get().weapons;
	const auto& assault = weapons.assault;
	float shotSpeed = assault.bulletSpeed;
	std::unique_ptr<PlayerBullet> bullet;
	NormalBullet* assaultBullet = nullptr;
	if (currentWeapon_ == WeaponType::Assault) {
		auto normalBullet = std::make_unique<NormalBullet>();
		normalBullet->Initialize(bulletModel_);
		normalBullet->SetDamage(GetShotDamage(assault.baseDamage));
		assaultBullet = normalBullet.get();
		bullet = std::move(normalBullet);
	}
	else {
		auto homingBullet = std::make_unique<HomingMissileBullet>();
		shotSpeed = weapons.homing.speed / GameTiming::kReferenceFramesPerSecond;
		homingBullet->Initialize(bulletModel_);
		homingBullet->SetTarget(homingTarget.target, homingTargets_, homingTarget.partIndex);
		bullet = std::move(homingBullet);
	}
	const Vector4& coldColor = assault.coldBulletColor;
	const Vector4& hotColor = assault.hotBulletColor;
	const float heatRatio = isOverheated_ ? 1.0f : Easing::Clamp01(GetHeatRatio());
	Vector4 bulletColor = MathUtility::LerpColor(coldColor, hotColor, heatRatio);
	bulletColor.w = 1.0f;
	bullet->SetColor(bulletColor);
	bullet->SetCamera(camera_);
	Vector3 muzzlePosition = CalculateShotMuzzlePosition();

	// 照準更新時に求めた目標点へ銃口を向ける。
	Vector3 aimPoint = player_.GetAimPoint();
	Vector3 bulletVelocity = Normalize(aimPoint - muzzlePosition) * shotSpeed + player_.GetWorldVelocity();
	if (assaultBullet) {
		const float worldSpeed = Vector3Length(bulletVelocity);
		const auto target = FindConeRayPoint({muzzlePosition, bullet->GetCollisionRadius()}, worldSpeed,
			player_.GetAimRayOrigin(), aimPoint);
		if (target) {
			// 自機速度を含む元の弾道から、速さを変えずに方向だけを補間する。
			const Vector3 offset = target->point - muzzlePosition;
			const Vector3 assistedVelocity = Normalize(offset) * worldSpeed;
			const Vector3 direction = Normalize(bulletVelocity + (assistedVelocity - bulletVelocity) * target->weight);
			bulletVelocity = direction * worldSpeed;
#ifdef _DEBUG
			aimPoint = muzzlePosition + direction * Vector3Length(offset);
#endif
		}
	}


#ifdef _DEBUG
	shouldDrawDebugLines_ = true;
	debugAimRayOrigin_ = player_.GetAimRayOrigin();
	debugAimPoint_ = aimPoint;
	debugMuzzlePosition_ = muzzlePosition;

	debugDrawRayOrigin_ = player_.GetAimRayOrigin();
	debugDrawAimPoint_ = player_.GetAimPoint();
#endif

	bullet->SetVelocity(bulletVelocity);
	if (assaultBullet != nullptr) {
		assaultBullet->AlignToFlight(bulletVelocity);
		EffectManager::GetInstance()->RequestCombatLight(CombatLight::Muzzle, muzzlePosition);
	}
	bullet->SetTranslate(muzzlePosition);

	// 発射後の弾は管理側が所有し、以後の更新・衝突判定・削除の対象にする。
	bullets_.push_back(std::move(bullet));
	++shotsFired_;
}

// 画面の照準を動かさず、発射時に見えている部位だけを角度順に選ぶ。
std::optional<PlayerWeaponController::ConeRayTarget> PlayerWeaponController::FindConeRayPoint(const Sphere& muzzle, float speedPerFrame,
	const Vector3& rayOrigin, const Vector3& aimPoint) const
{
	const auto& settings = PlayerConfigLoader::Get().aim;
	const Vector3 ray = aimPoint - rayOrigin;
	if (!settings.isConeRayEnabled || !assaultSight_ || settings.coneRayHalfAngleDegrees <= 0 ||
		settings.coneRayMaxDistance <= 0 || speedPerFrame <= 0 || Dot(ray, ray) < kMinRayLengthSquared) {
		return std::nullopt;
	}

	struct Candidate {
		const CombatTarget* target;
		Vector3 position;
		float cosine;
		float distanceSquared;
	};
	constexpr size_t kMaxCandidates = 4;
	std::array<Candidate, kMaxCandidates> candidates {};
	size_t count = 0;
	const Vector3 axis = Normalize(ray);
	const float minCosine = std::cos(MathUtility::DegreesToRadians(settings.coneRayHalfAngleDegrees));
	const float maxDistanceSquared = settings.coneRayMaxDistance * settings.coneRayMaxDistance;
	std::vector<EnemyCollisionPart> parts;
	for (const CombatTarget* target : *homingTargets_) {
		if (!target || target->IsDead()) { continue; }
		parts.clear();
		target->GetCollisionParts(parts);
		for (const auto& part : parts) {
			const Vector3 offset = part.position - muzzle.center;
			const float distanceSquared = Dot(offset, offset);
			if (distanceSquared > maxDistanceSquared || Dot(offset, axis) <= 0 ||
				Dot(offset, player_.GetFlightForward()) <= 0 || !target->IsCollisionPartDamageable(part.partIndex)) { continue; }
			const Vector3 view = part.position - rayOrigin;
			if (Dot(view, view) < kMinRayLengthSquared) { continue; }
			const float cosine = Dot(axis, Normalize(view));
			if (cosine < minCosine) { continue; }
			size_t index = 0;
			while (index < count && (candidates[index].cosine > cosine ||
				(candidates[index].cosine == cosine && candidates[index].distanceSquared <= distanceSquared))) {
				++index;
			}
			if (index == kMaxCandidates) { continue; }
			count = (std::min)(count + 1, kMaxCandidates);
			for (size_t next = count - 1; next > index; --next) { candidates[next] = candidates[next - 1]; }
			candidates[index] = {target, part.position, cosine, distanceSquared};
		}
	}

	for (size_t index = 0; index < count; ++index) {
		const auto& candidate = candidates[index];
		if (assaultSight_->IsAssaultPathBlocked({rayOrigin, 0.0f}, candidate.position - rayOrigin)) { continue; }
		Vector3 point = candidate.position;
		if (settings.coneRayLeadRatio > 0) {
			const float speedPerSecond = speedPerFrame * GameTiming::kReferenceFramesPerSecond;
			for (int iteration = 0; iteration < kConeRayLeadIterations; ++iteration) {
				const float seconds = Vector3Length(point - muzzle.center) / speedPerSecond;
				point = candidate.position + candidate.target->PredictDisplacement(seconds * settings.coneRayLeadRatio);
			}
		}
		if (assaultSight_->IsAssaultPathBlocked(muzzle, point - muzzle.center)) { continue; }
		// 先読み後の位置ではなく、画面上の敵が円錐のどこにいるかで重みを決める。
		float weight = 1.0f;
		if (settings.coneRayBlendWidthDegrees > 0.0f) {
			const float angleDegrees = MathUtility::RadiansToDegrees(std::acos(std::clamp(candidate.cosine, -1.0f, 1.0f)));
			const float fraction = (settings.coneRayHalfAngleDegrees - angleDegrees) /
				settings.coneRayBlendWidthDegrees;
			weight = Easing::SmoothStep(fraction);
		}
		return ConeRayTarget {point, weight};
	}
	return std::nullopt;
}

// 機体に対する銃口の相対位置を、現在の姿勢でワールド位置へ変換する。
Vector3 PlayerWeaponController::CalculateMuzzlePosition() const
{
	const auto& assault = PlayerConfigLoader::Get().weapons.assault;
	const Matrix4x4 worldMatrix = MatrixMath::MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
	return MatrixMath::Transform({ 0.0f, assault.bulletSpawnOffsetY, assault.bulletSpawnOffsetZ }, worldMatrix);
}

// 射撃銃口の位置を計算する。
Vector3 PlayerWeaponController::CalculateShotMuzzlePosition() const
{
	if (currentWeapon_ == WeaponType::Assault) {
		if (const auto muzzlePosition = player_.GetAssaultMuzzlePosition(isNextAssaultShotLeft_)) {
			return *muzzlePosition;
		}
	}
	const auto& assault = PlayerConfigLoader::Get().weapons.assault;
	Matrix4x4 worldMatrix = MatrixMath::MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
	Vector3 localMuzzle = { 0.0f, assault.bulletSpawnOffsetY, assault.bulletSpawnOffsetZ };
	if (currentWeapon_ == WeaponType::Assault) {
		// 羽の骨を持たないモデルでも左右交互に発射する。
		localMuzzle.x = isNextAssaultShotLeft_ ? -assault.muzzleLateralOffset : assault.muzzleLateralOffset;
	}
	return MatrixMath::Transform(localMuzzle, worldMatrix);
}

void PlayerWeaponController::ToggleWeapon()
{
	if (IsHomingMissileSelected()) {
		SetWeaponType(WeaponType::Assault);
	} else {
		SetWeaponType(WeaponType::HomingMissile);
	}
}

// ホイール・LB/RB・数字キーの入力を武器選択に反映する。
void PlayerWeaponController::UpdateWeaponSwitch(Input* input)
{
	const auto previousWeapon = currentWeapon_;
	if (input->GetMouseWheel() > 0 || input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_RIGHT_SHOULDER)) {
		ToggleWeapon();
	}

	if (input->GetMouseWheel() < 0 || input->IsGamepadButtonTrigger(XINPUT_GAMEPAD_LEFT_SHOULDER)) {
		ToggleWeapon();
	}

	if (input->IsKeyTrigger(DIK_1)) SetWeaponType(WeaponType::Assault);
	if (input->IsKeyTrigger(DIK_2) || input->IsKeyTrigger(DIK_3)) SetWeaponType(WeaponType::HomingMissile);
	if (input->IsKeyTrigger(DIK_Q)) ToggleWeapon();
	if (currentWeapon_ != previousWeapon) {
		SoundManager::GetInstance()->Play("WeaponSwitch");
	}
}

// 現在武器の名前を返す。
const char* PlayerWeaponController::GetCurrentWeaponName() const
{
	if (currentWeapon_ == WeaponType::HomingMissile) { return "ホーミングミサイル"; }
	return "アサルト";
}
// 演出中も発射済みのミサイルの追尾先を維持し、新規のロックだけ解除する。
void PlayerWeaponController::UpdateWithoutInput(float deltaTimeSeconds)
{
	ResetHomingLock();
	UpdateCooldowns(deltaTimeSeconds);
	UpdateAssaultHeat(deltaTimeSeconds, false);
	UpdateBullets();
}

// 所有しているプレイヤー弾を更新し、命中や寿命で消滅した弾を取り除く。
void PlayerWeaponController::UpdateBullets()
{
	for (std::unique_ptr<PlayerBullet>& bullet : bullets_) {
		bullet->Update();
	}
	std::erase_if(bullets_, [](const auto& bullet) {
		return !bullet->IsAlive();
	});
}

#ifdef _DEBUG
// 照準レイと銃口からの射線を線で表示し、狙いのずれを確認できるようにする。
void PlayerWeaponController::DrawAimDebugLines()
{
	if (shouldDrawDebugLines_) {
		// AimCameraから飛ぶRay (青)
		DebugRenderer::GetInstance()->AddLine(debugAimRayOrigin_, debugAimPoint_, { 0.0f, 0.0f, 1.0f, 1.0f }, kAimDebugLineWidth);

		// Playerのマズルから飛ぶ実際の弾の進行方向 (赤)
		DebugRenderer::GetInstance()->AddLine(debugMuzzlePosition_, debugAimPoint_, { 1.0f, 0.0f, 0.0f, 1.0f }, kAimDebugLineWidth);

		// 描画用Cameraから飛ぶRay (黄色 - デバッグ比較専用)
		DebugRenderer::GetInstance()->AddLine(debugDrawRayOrigin_, debugDrawAimPoint_, { 1.0f, 1.0f, 0.0f, 1.0f }, kAimDebugLineWidth);
	}
}
#endif

// 発熱と冷却の共通処理。
// 熱量が高いほど威力を増やす。発射時点の熱量でその弾の威力を決める。
int PlayerWeaponController::GetShotDamage(int baseDamage) const
{
	// 発射時の熱量で威力を確定する。0%で等倍、100%およびオーバーヒート中は上限2倍。
	if (baseDamage <= 0) { return 0; }
	if (isOverheated_) {
		return static_cast<int>(std::lround(baseDamage * PlayerConfigLoader::Get().weapons.assault.overheatDamageMultiplier));
	}
	return static_cast<int>(std::lround(baseDamage * (1.0f + heatGauge_)));
}

// 連射中の過熱猶予と、射撃停止中・過熱中の冷却を進める。
void PlayerWeaponController::UpdateAssaultHeat(float deltaTimeSeconds, bool isAssaultFireActive)
{
	if (deltaTimeSeconds <= 0.0f) {
		return;
	}

	// 射撃停止中は過熱を解除して冷却
	if (!isAssaultFireActive) {
		isOverheated_ = false;
		graceRemainingSeconds_ = 0.0f;
		heatGauge_ = (std::max)(0.0f, heatGauge_ - PlayerConfigLoader::Get().weapons.assault.coolingPerSecond * deltaTimeSeconds);
		return;
	}

	// 過熱中に撃ち続けている間はゲージをクールダウンさせずMAXのまま維持
	if (isOverheated_) {
		return;
	}

	// 満タンで撃ち続けると猶予が減り、時間切れで過熱
	if (heatGauge_ >= 1.0f) {
		graceRemainingSeconds_ -= deltaTimeSeconds;
		if (graceRemainingSeconds_ <= 0.0f) {
			isOverheated_ = true;
		}
	}
}

// アサルト一発分の熱量を加え、満タンになったときの猶予を準備する。
void PlayerWeaponController::AddShotHeat()
{
	if (isOverheated_) {
		return;
	}
	const auto& assault = PlayerConfigLoader::Get().weapons.assault;
	//ヒートゲージ追加 100パーセント(0～1)を超えないようにminを使用
	heatGauge_ = (std::min)(1.0f, heatGauge_ + assault.shotHeat);
	// 熱量が100％以上で、猶予が0秒以下なら猶予を設定
	if (heatGauge_ >= 1.0f && graceRemainingSeconds_ <= 0.0f) {
		graceRemainingSeconds_ = assault.graceDurationSeconds;
	}
}

// ロック対象の管理と発射タイミング。
bool PlayerWeaponController::CompareHomingLockCandidates(
	const HomingLockCandidate& left, const HomingLockCandidate& right)
{
	return left.screenDistanceSquared < right.screenDistanceSquared;
}

// 現在の候補一覧を共有データへ反映し、弾が対象の生存を確認できるようにする。
void PlayerWeaponController::SetHomingTargets(const std::vector<CombatTarget*>& targets)
{
	*homingTargets_ = targets;
	RemoveInvalidHomingLocks();
}

// 無効追尾ロックを取り除く。
void PlayerWeaponController::RemoveInvalidHomingLocks()
{
	for (auto targetIterator = lockedTargets_.begin(); targetIterator != lockedTargets_.end();) {
		CombatTarget* target = targetIterator->target;
		Vector3 position {};
		if (target == nullptr ||
			std::find(homingTargets_->begin(), homingTargets_->end(), target) == homingTargets_->end() ||
			!target->TryGetHomingPosition(targetIterator->partIndex, position)) {
			targetIterator = lockedTargets_.erase(targetIterator);
		}
		else {
			++targetIterator;
		}
	}
}

// 追尾対象を消去する。
void PlayerWeaponController::ClearHomingTargets()
{
	homingTargets_->clear();
	ResetHomingLock();
}

// ロック対象と前回の押下状態を消し、次の射撃入力を新しく受け付ける。
void PlayerWeaponController::ResetHomingLock()
{
	lockedTargets_.clear();
	wasHomingFireHeld_ = false;
}

// 押下中のロック更新と、ボタンを離した瞬間の発射要求を判定する。
bool PlayerWeaponController::UpdateHomingFireInput(bool isFireHeld, bool isEnabled, Camera* camera,
	const Vector3& position, const Vector3& forward, const Vector2& aimPosition)
{
	if (!isEnabled) {
		ResetHomingLock();
		return false;
	}
	if (isFireHeld && !wasHomingFireHeld_) {
		lockedTargets_.clear();
	}
	UpdateHomingTargets(isFireHeld, camera, position, forward, aimPosition);
	const bool shouldFire = !isFireHeld && wasHomingFireHeld_ && camera != nullptr && !lockedTargets_.empty();
	wasHomingFireHeld_ = isFireHeld;
	return shouldFire;
}

// 前方距離と画面上の照準との近さを調べ、条件を満たす部位を上限数までロックする。
void PlayerWeaponController::UpdateHomingTargets(bool isLocking, Camera* camera,
	const Vector3& position, const Vector3& forward, const Vector2& aimPosition)
{
	const auto& weapons = PlayerConfigLoader::Get().weapons;
	const size_t maxLockCount = weapons.homing.maxLockCount;
	if (!isLocking ||
		camera == nullptr || lockedTargets_.size() >= maxLockCount) {
		return;
	}

	const std::size_t previousLockCount = lockedTargets_.size();
	const float lockRadiusPixels = weapons.homing.lockRadiusPixels;
	const float maxForwardDistance = weapons.assault.maxForwardDistance;
	std::vector<HomingLockCandidate> candidates;
	for (CombatTarget* target : *homingTargets_) {
		if (target == nullptr || target->IsDead()) {
			continue;
		}
		const int32_t partCount = target->GetHomingPartCount();
		for (int32_t partIndex = 0; partIndex < partCount; ++partIndex) {
			Vector3 targetPosition {};
			if (!target->TryGetHomingPosition(partIndex, targetPosition)) {
				continue;
			}
			const float forwardDistance = Dot(targetPosition - position, forward);
			if (forwardDistance <= 0.0f || forwardDistance > maxForwardDistance) {
				continue;
			}
			const Vector2 screenPosition = camera->WorldToScreen(targetPosition);
			const float differenceX = screenPosition.x - aimPosition.x;
			const float differenceY = screenPosition.y - aimPosition.y;
			const float distanceSquared = differenceX * differenceX + differenceY * differenceY;
			if (distanceSquared <= lockRadiusPixels * lockRadiusPixels) {
				candidates.push_back({ { target, partIndex }, distanceSquared });
			}
		}
	}

	std::sort(candidates.begin(), candidates.end(), CompareHomingLockCandidates);
	for (const HomingLockCandidate& candidate : candidates) {
		if (std::find(
			lockedTargets_.begin(),
			lockedTargets_.end(),
			candidate.target) != lockedTargets_.end()) {
			continue;
		}
		lockedTargets_.push_back(candidate.target);
		if (lockedTargets_.size() >= maxLockCount) {
			break;
		}
	}
	if (lockedTargets_.size() > previousLockCount) {
		SoundManager::GetInstance()->Play("HomingLock");
	}
}

// 生存中のロック対象の位置を集め、画面のロックマーカー表示に使う。
void PlayerWeaponController::GetLockedPositions(std::vector<Vector3>& positions) const
{
	positions.clear();
	for (const HomingTarget& target : lockedTargets_) {
		Vector3 position {};
		if (target.target != nullptr && target.target->TryGetHomingPosition(target.partIndex, position)) {
			positions.push_back(position);
		}
	}
}

