#pragma once

#include "Engine/math/MathStruct.h"
#include "Engine/math/MathUtility.h"
#include <cstddef>
#include <numbers>
#include <string>
#include <vector>

// プレイヤー本体（HP・無敵・姿勢・死亡落下）の設定。
struct PlayerCoreSettings {
    int maxHp = 10;
    float invincibleDurationSeconds = 1.0f;
    float invincibilityBlinkStepsPerSecond = 15.0f;
    Vector3 initialPosition { 0.0f, -2.0f, 0.0f };
    Vector3 initialScale { 1.0f, 1.0f, 1.0f };
    Vector3 initialRotation { 0.0f, 0.0f, 0.0f };
    Vector3 exhaustLocalPosition { 0.0f, 0.0f, -1.0f };
    std::string damageSoundName = "PlayerDamage";
    std::string healSoundName = "HealPickup";
    std::string jetEffectName = "Jet";
    std::string jetSparkEffectName = "JetSpark";
    std::vector<std::string> deathExplosionEffects { "ExplosionSmoke", "ExplosionFlame", "ExplosionSparks" };
    float jetSpeed = 4.0f;
    float jetSparkSpeed = 10.0f;
    float aimRailResponse = 1.5f;
    float maxVisualBankRadians = 0.38f;
    float forwardLeanRadians = MathUtility::DegreesToRadians(8.0f);
    float verticalVisualPitchRatio = 0.18f;
    float maxVerticalVisualPitchRadians = MathUtility::DegreesToRadians(5.0f);
    float flightVisualScale = 2.5f;
    float cruiseHipHeight = 1.02f;
    float levelingBlend = 0.08f;
    float closingSweepRatio = 0.55f;
    float overheatFlashDurationSeconds = 0.28f;
    float deathFallDurationSeconds = 1.2f;
    float deathForwardSpeedRetention = 0.65f;
    float deathMinimumForwardSpeedPerSecond = 8.0f;
    float deathInitialFallSpeedPerSecond = 0.65f;
    float deathFallAccelerationPerSecondSquared = 2.0f;
    float deathFinalForwardSpeedRatio = 0.70f;
    float deathPitchBlendSeconds = 0.70f;
    float deathDivePitchRadians = MathUtility::DegreesToRadians(25.0f);
};

// プレイヤー移動（レール飛行・全方向飛行・マウス/スティック応答）の設定。
struct PlayerMovementSettings {
    float cruiseSpeed = 0.5f;
    float railSteeringSpeed = 0.2f;
    float yawSpeedRadiansPerSecond = 1.35f;
    float pitchSpeed = 0.85f;
    float maxPitch = 0.95f;
    float deadZone = 0.05f;
    float returnStartInset = 90.0f;
    float returnEndInset = 150.0f;
    float returnYawRadiansPerSecond = 2.0f;
    float heightCorrectionBand = 12.0f;
    float heightCorrectionPitchRadians = 0.25f;
    float heightCorrectionResponsePerSecond = 4.0f;
    float defaultMouseSensitivity = 1.0f;
    float minMouseSensitivity = 0.5f;
    float maxMouseSensitivity = 2.0f;
    float mouseFlightResponsePerSecond = 13.4f;
    float railMoveLimitX = 20.0f;
    float railMoveLimitY = 15.0f;
    float clampMarginX = 10.0f;
    float clampMarginY = 10.0f;
    float boundsHalfWidth = 1.5f;
    float boundsHalfHeight = 1.0f;
    float autopilotCenterRatePerSecond = 10.0f;
};

// プレイヤー照準（レティクル・ダイレクトエイム・パッド感度）の設定。
struct PlayerAimSettings {
    Vector2 reticleSizeUi { 128.0f, 128.0f };
    Vector2 halfReticleSizeUi { 64.0f, 64.0f }; // 派生値
    float directAimYawRadians = 0.45f;
    float directAimPitchRadians = 0.33f;
    float aimConvergenceDistance = 220.0f;
    bool isConeRayEnabled = true;
    float coneRayHalfAngleDegrees = 3.0f;
    float coneRayBlendWidthDegrees = 1.5f;
    float coneRayMaxDistance = 250.0f;
    float coneRayLeadRatio = 0.5f;
    float defaultGamepadAimSensitivity = 0.85f;
    float minGamepadAimSensitivity = 0.5f;
    float maxGamepadAimSensitivity = 2.0f;
    float minStickResponse = 0.5f;
    float directAimFollowSpeedPerSecond = 4.5f;
    float directAimReturnHalfLifeSeconds = 0.25f;
    float directAimReturnSpeedPerSecond = std::numbers::ln2_v<float> / 0.25f; // 派生値
    float nearAimDistance = 45.0f;
    float nearAimMaxDistanceRatio = 0.5f;
};

// アサルト武器と通常弾の設定。
struct PlayerAssaultWeaponSettings {
    float fireIntervalSeconds = 0.05f;
    float bulletSpeed = 5.8f;
    int baseDamage = 1;
    float hitDamageMultiplier = 0.5f;
    float shotHeat = 0.0075f;
    float coolingPerSecond = 0.3f;
    float graceDurationSeconds = 0.5f;
    float overheatDamageMultiplier = 2.0f;
    float maxForwardDistance = 250.0f;
    float bulletSpawnOffsetY = 0.3f;
    float bulletSpawnOffsetZ = 4.0f;
    float muzzleLateralOffset = 1.25f;
    Vector4 coldBulletColor { 0.12f, 0.48f, 1.0f, 1.0f };
    Vector4 hotBulletColor { 0.85f, 0.015f, 0.008f, 1.0f };
    Vector4 tracerColor { 0.12f, 0.48f, 1.0f, 1.0f };
    Vector3 tracerScale { 0.36f, 0.36f, 0.50f };
    float vibrationLeftBase = 0.08f;
    float vibrationLeftHeatScale = 0.72f;
    float vibrationRightBase = 0.12f;
    float vibrationRightHeatScale = 0.78f;
    std::string shotSoundName = "AssaultShot";
};

// ホーミングミサイルの設定。
struct PlayerHomingWeaponSettings {
    size_t maxLockCount = 6;
    float fireIntervalSeconds = 16.0f;
    float lockRadiusPixels = 120.0f;
    int damage = 10;
    float speed = 180.0f;
    float scale = 2.0f;
    float homingStrength = 0.08f;
    float closeHomingDistance = 50.0f;
    float closeHomingStrength = 0.32f;
    float targetSnapDistance = 10.0f;
    int maxTargetPassCount = 2;
    float trailOffset = 2.0f;
    Vector4 tracerColor { 0.12f, 0.48f, 1.0f, 1.0f };
    std::string shotSoundName = "MissileShot";
};

struct PlayerWeaponsSettings {
    std::string bulletModelPath = "Enemy/Bullet/LowPolySphere/lowPolySphere.obj";
    PlayerAssaultWeaponSettings assault;
    PlayerHomingWeaponSettings homing;
};

// プレイヤーシールド（耐久・回復・破片・演出）の設定。
struct PlayerShieldSettings {
    int maxHits = 4;
    float radius = 3.6f;
    float contactHitIntervalSeconds = 1.0f;
    double normalRecoveryDelaySeconds = 1.0;
    double brokenRecoveryDelaySeconds = 4.0;
    double recoverySecondsPerHit = 2.0;
    int lowDurabilityHits = 1;
    float lowDurabilityBrightness = 0.75f;
    float lowDurabilityPulseAmplitude = 0.25f;
    float lowDurabilityPulseRadiansPerSecond = 12.566371f;
    float activationBrightnessBoost = 0.6f;
    float activationFlashSeconds = 0.18f;
    float fadeDurationSeconds = 0.14f;
    float breakDurationSeconds = 0.54f;
    float breakFlashSeconds = 0.07f;
    float shardFadeStartSeconds = 0.10f;
    float impactDurationSeconds = 0.42f;
    float minShardSpeed = 9.0f;
    float maxShardSpeed = 26.0f;
    float maxShardSpin = 16.0f;
    float minShardLifetimeSeconds = 0.32f;
    Vector3 patternColor { 0.06f, 0.66f, 0.96f };
    Vector3 shardColor { 0.46f, 1.35f, 1.95f };
    float heavyDeflectImpactDurationMultiplier = 1.45f;
    Vector3 heavyDeflectSecondaryImpactOffset { 0.14f, 0.12f, 0.0f };
    std::string shellModelPath = "Debug/Sphere/sphere.obj";
    std::string shellMaterialPath = "resources/Shaders/3D/Object3D/PlayerShield";
    std::string shellVertexShaderPath = "resources/Shaders/3D/Object3D/PlayerShield/Render.VS.hlsl";
    std::string shardModelPath = "Player/ShieldShard.obj";
    std::string shardPixelShaderPath = "resources/Shaders/3D/Object3D/Unlit/Render.PS.hlsl";
    std::string deflectSoundName = "ShieldDeflect";
};

// 左右の浮遊砲台。設定ファイルの角度は読み込み時にラジアンへ変換する。
struct PlayerWingPodSettings {
    std::string modelPath = "Player/WingPod.obj";
    Vector3 muzzleOffset {};
    float scale = 1.0f;
    float pitchRadians = 0.0f;
    float rollRadians = 0.67f;
    float hoverRateRadiansPerSecond = 3.6f;
    float phaseDifferenceRadians = 0.85f;
    float hoverRollRadians = 0.042f;
    float hoverPitchRadians = 0.035f;
    float recoilRadians = 0.12f;
    float recoilDecayPerSecond = 18.0f;
    float minAimDot = 0.5f;
};

// 操舵に連動して傾く四肢ジョイントの設定。
struct PlayerLimbResponseSettings {
    std::string joint;
    Vector3 axis { 0.0f, 0.0f, 1.0f };
    float lateralDegrees = 0.0f;
    float verticalDegrees = 0.0f;
};

// プレイヤー機体の質感・熱量エッジ演出・見た目追従応答の設定。
struct PlayerVisualSettings {
    std::string bodyMaterialPath = "resources/Shaders/3D/Object3D/ShadowStandard";
    std::string bodyNormalMapPath = "resources/Textures/Normals/metal_detail.png";
    float normalMapStrength = 0.25f;
    float bodyRoughness = 0.30f;
    float bodyMetallic = 0.72f;
    float bodySpecularStrength = 0.90f;
    float flightModelAlphaCutoff = 0.35f;
    float recoveryFlashDurationSeconds = 0.45f;
    float heatWarningStartRatio = 0.50f;
    float heatEdgeRiseRate = 4.0f;
    float heatEdgeFadeRate = 3.0f;
    float directMovementResponse = 1.5f;
    float visualBankResponse = 11.0f;
    float wingFinResponse = 36.0f;
    float limbResponse = 7.0f;
    float maxAimYaw = 0.42f;
    float maxAimPitch = 0.34f;
    // 操舵時に翼フラップが開く最大角度（度）。
    float wingFlapMaxDegrees = 6.0f;
    // 操舵時に翼端が開く最大角度（度）。
    float wingTipMaxDegrees = 11.0f;
    // 羽ばたきクリップ再生中に翼ひれの手動開閉を弱める倍率（0〜1）。
    float wingFinSteeringScaleWithWingbeat = 0.30f;
    // 羽ばたき（Wingbeat）クリップの合成ウェイト（0〜1）。
    float wingbeatClipWeight = 0.80f;
    // 左右バンク・上昇・下降クリップの最大合成ウェイト（0〜1）。
    float cruisePoseClipMaxWeight = 0.75f;
    // 操舵入力があるときの4方向姿勢クリップの追従速度（毎秒）。
    float cruiseClipEngageResponse = 11.0f;
    // 操舵入力がないときの4方向姿勢クリップの戻り速度（毎秒）。
    float cruiseClipReturnResponse = 8.0f;
    // 被弾リアクションクリップのフェードイン時間（秒）。
    float hitReactFadeInSeconds = 0.06f;
    // 被弾リアクションクリップのフェードアウト時間（秒）。
    float hitReactFadeOutSeconds = 0.18f;
    // 墜落クリップが最大ウェイトへ立ち上がるまでの落下進行割合（0〜1）。
    float deathFallFadeInProgress = 0.10f;
    // オーバーヒート中の熱量エッジ最低強度（0〜1）。
    float overheatEdgeMinIntensity = 0.25f;
    // 4方向姿勢クリップが入力ありとみなす正規化ウェイトのしきい値。
    float cruiseClipInputThreshold = 0.025f;
    // 設定画面演出でポーズ補間が完了する進行割合（0〜1）。
    float settingsPoseBlendEndProgress = 0.16f;
    // 設定画面演出で機体トランスフォーム補間が完了する進行割合（0〜1）。
    float settingsTransformBlendEndProgress = 0.62f;
    // クリアカメラの平滑化半径（フレーム数）。
    int victoryCameraSmoothRadiusFrames = 5;
    // クリアカメラのガウス平滑化シグマ（フレーム数）。
    float victoryCameraSmoothSigmaFrames = 1.35f;
    std::string settingsOpenAnimationPath = "Characters/AI_Android/AI_Android_Settings_Open.gltf";
    std::string whiteWingActionsPath = "Characters/AI_Android/AI_Android_White_Wing_Actions.gltf";
    std::vector<PlayerLimbResponseSettings> limbResponses {
        { "J_Bip_L_LowerArm", { 0.0f, 0.0f, 1.0f }, 5.0f, -3.0f },
        { "J_Bip_R_LowerArm", { 0.0f, 0.0f, 1.0f }, 5.0f, 3.0f },
        { "J_Bip_L_Hand",     { 0.0f, 0.0f, 1.0f }, 3.0f, -2.0f },
        { "J_Bip_R_Hand",     { 0.0f, 0.0f, 1.0f }, 3.0f, 2.0f },
        { "J_Bip_L_LowerLeg", { 1.0f, 0.0f, 0.0f }, 9.0f, 10.0f },
        { "J_Bip_R_LowerLeg", { 1.0f, 0.0f, 0.0f }, -9.0f, 10.0f },
        { "J_Bip_L_Foot",     { 1.0f, 0.0f, 0.0f }, 5.0f, 5.0f },
        { "J_Bip_R_Foot",     { 1.0f, 0.0f, 0.0f }, -5.0f, 5.0f },
    };
};

// ヒットマーカー1種類ぶんの見た目設定。
struct PlayerHitMarkerVisualSettings {
    float startRadius = 12.0f;
    float endRadius = 21.0f;
    float tickLength = 11.0f;
    float tickThickness = 2.6f;
    Vector3 color { 1.0f, 1.0f, 1.0f };
};

// プレイヤーHUD（ゲージ・武器パネル・武器切替ポップアップ・HP配色・ヒットマーカー）の設定。
struct PlayerHudSettings {
    Vector2 playerGaugeSizeUi { 144.0f, 144.0f };
    Vector2 playerShieldGaugeCanvasSizeUi { 192.0f, 192.0f };
    Vector2 nearReticleSizeUi { 144.0f, 144.0f };
    Vector2 overheatGaugeSizeUi { 112.0f, 112.0f };
    Vector2 lockMarkerSizeUi { 84.0f, 84.0f };

    Vector2 weaponHudFramePositionUi { 8.0f, 8.0f };
    Vector2 weaponHudBackgroundSizeUi { 304.0f, 108.0f };
    float weaponLabelFontSize = 13.5f;
    float weaponLabelLetterSpacing = 1.2f;
    float weaponNameFontSize = 21.0f;
    float weaponNameMinFontSize = 12.5f;
    float weaponNameSingleLineMaxWidth = 144.0f;
    float weaponNameOutlineWidth = 0.8f;
    Vector4 weaponNameColor { 0.97f, 0.99f, 1.0f, 1.0f };
    Vector2 persistentWeaponIconSizeUi { 42.0f, 42.0f };
    Vector2 persistentWeaponIconInsetUi { 85.5f, 49.6f };
    Vector2 weaponHudLabelTextOffset { 126.0f, 76.5f };
    Vector2 weaponHudNameTextOffset { 126.0f, 50.0f };
    Vector4 weaponLabelDarkColor { 0.008f, 0.015f, 0.030f, 1.0f };

    float weaponSwitchIconSizeUi = 64.0f;
    float weaponSwitchIconHeightAbovePlayer = 126.0f;
    float weaponSwitchHorizontalMargin = 100.0f;
    float weaponSwitchTopMargin = 48.0f;
    float weaponSwitchBottomMargin = 70.0f;
    float weaponSwitchAimClearanceX = 100.0f;
    float weaponSwitchAimClearanceY = 90.0f;
    float weaponSwitchAimOffset = 108.0f;
    float weaponSwitchPopScale = 0.14f;
    float weaponSwitchDisplaySeconds = 0.8f;
    float weaponSwitchFadeDurationSeconds = 0.2f;
    float weaponSwitchPopDurationSeconds = 0.12f;
    float weaponSwitchReticlePulseSeconds = 0.40f;
    float weaponSwitchCrosshairTurnSeconds = 0.16f;
    float weaponSwitchNameOffsetY = 40.0f;
    float weaponSwitchNameFontSize = 18.0f;
    float weaponSwitchNameOutlineWidth = 2.0f;
    Vector3 weaponSwitchNameColor { 0.95f, 0.97f, 1.0f };
    float weaponSwitchShadowOpacity = 0.6f;

    float normalShieldFlashDurationSeconds = 0.16f;
    float qteShieldFlashDurationSeconds = 1.15f;
    float qteShieldDamageHoldDurationSeconds = 0.34f;
    float qteShieldDamageTrailDropSpeed = 1.05f;
    float qteHitPopScaleGain = 0.42f;
    float qteHitPopExponent = 2.0f;
    float qteHighlightPopScaleGain = 0.18f;
    float qteShakeStartRatio = 0.62f;
    float qteShakeRangeRatio = 0.38f;
    float qteShakeFrequencyX = 68.0f;
    float qteShakeAmplitudeX = 8.0f;
    float qteShakeFrequencyY = 54.0f;
    float qteShakeAmplitudeY = 4.0f;
    float shieldHighlightLerpFactor = 0.45f;
    Vector4 activeShieldPipColor { 1.0f, 0.72f, 0.27f, 1.0f };
    Vector4 shieldHighlightColor { 0.94f, 1.0f, 1.0f, 1.0f };

    float missileReadyFlashDurationSeconds = 0.22f;
    float overheatReadyFlashDurationSeconds = 0.22f;

    float normalHitMarkerDurationSeconds = 0.14f;
    float killHitMarkerDurationSeconds = 0.24f;
    PlayerHitMarkerVisualSettings normalHitMarker { 12.0f, 21.0f, 11.0f, 2.6f, { 1.0f, 1.0f, 1.0f } };
    PlayerHitMarkerVisualSettings killHitMarker { 14.0f, 28.0f, 15.0f, 3.2f, { 1.0f, 0.24f, 0.20f } };
    PlayerHitMarkerVisualSettings guardedHitMarker { 11.0f, 15.0f, 8.5f, 2.2f, { 0.52f, 0.58f, 0.64f } };
    float hitMarkerOutlinePadding = 2.4f;
    Vector3 hitMarkerOutlineColorRgb { 0.02f, 0.03f, 0.05f };
    float hitMarkerOutlineAlphaScale = 0.85f;

    Vector3 assaultWeaponColor { 1.0f, 0.62f, 0.24f };
    Vector3 homingWeaponColor { 0.63f, 0.68f, 1.0f };
    Vector4 lockMarkerColor { 1.0f, 0.15f, 0.05f, 0.95f };
    Vector4 hpGreenColor { 0.240f, 0.840f, 0.350f, 1.0f };
    Vector4 hpCautionColor { 0.714f, 0.541f, 0.290f, 1.0f };
    Vector4 hpDangerColor { 1.000f, 0.353f, 0.239f, 1.0f };
    float hpCautionRatioThreshold = 0.45f;
    int lowHpWarningThreshold = 3;
};

struct PlayerSettingsConfig {
    PlayerCoreSettings core;
    PlayerMovementSettings movement;
    PlayerAimSettings aim;
    PlayerWeaponsSettings weapons;
    PlayerShieldSettings shield;
    PlayerWingPodSettings wingPods;
    PlayerVisualSettings visual;
    PlayerHudSettings hud;
};

// ロード済みのプレイヤー設定を返す（初回アクセス時に自動ロード）。
const PlayerSettingsConfig& GetPlayerSettingsConfig();

// resources/SettingsJson/Player/ 配下の各セクションJSONを再読み込みする。
void ReloadPlayerSettingsConfig();

// プレイヤー設定JSONの読み込み・保持・再読み込みを担当するローダークラス。
class PlayerConfigLoader final {
public:
    static const PlayerSettingsConfig& Get() { return GetPlayerSettingsConfig(); }
    static void Reload() { ReloadPlayerSettingsConfig(); }
};
