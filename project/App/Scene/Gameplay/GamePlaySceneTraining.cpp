#include "App/Scene/Gameplay/GamePlayScene.h"
#include "Engine/Math/Easing.h"

#include "App/Game/Enemy/BaseEnemy.h"
#include "App/Game/Tutorial/TutorialCommPanel.h"
#include "App/Game/Config/TutorialConfigLoader.h"
#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/3D/OceanSurface.h"
#include "Engine/Camera/Camera.h"
#include "Engine/debugcamera/DebugCameraController.h"
#include "Engine/CollisionManager/CollisionManager.h"
#include "Engine/Effect/EffectManager.h"
#include "Engine/Input/Input.h"
#include "Engine/Logger/Logger.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/WinApp/WinApp.h"
#include "Engine/audio/SoundManager.h"
#include "Engine/math/MathUtility.h"
#include "Engine/math/MatrixMath.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <optional>
#include <utility>

namespace {
constexpr float kTrainingRailLength = 940.0f;
constexpr float kTrainingReferenceRailLength = 2550.0f;
constexpr float kTrainingCheckpointScale = kTrainingRailLength / kTrainingReferenceRailLength;
constexpr float kTrainingRoomRearDepth = 100.0f;
constexpr float kTrainingRoomHalfWidth = 270.0f;
constexpr float kTrainingRoomHalfHeight = 150.0f;
constexpr float kTrainingFloorDrop = 22.0f;
constexpr float kTrainingFloorTileSize = 48.0f;
constexpr float kTrainingRoomWallThickness = 6.0f;
constexpr float kTrainingRiftHalfWidth = kTrainingRoomHalfWidth - kTrainingRoomWallThickness * 0.5f;
constexpr float kTrainingRiftHalfHeight = kTrainingRoomHalfHeight - kTrainingRoomWallThickness * 0.5f;
constexpr Vector4 kRoomColor { 0.009f, 0.023f, 0.052f, 1.0f };
constexpr Vector4 kFloorColor { 0.014f, 0.039f, 0.088f, 1.0f };
constexpr const char* kRiftMaterial = "resources/Shaders/3D/Object3D/TrainingRift";
constexpr const char* kRiftVertexShader = "resources/Shaders/3D/Object3D/TrainingRift/Render.VS.hlsl";
constexpr const char* kTrainingFloorMaterial = "resources/Shaders/3D/Object3D/TrainingFloor";
constexpr const char* kTrainingRingsModel = "Environment/Tutorial/training_rings.obj";
constexpr const char* kQteRingPixelShader = "resources/Shaders/2D/Sprite/QteRing/Sprite.PS.hlsl";
constexpr const char* kQteWeaponIconPixelShader = "resources/Shaders/2D/Sprite/WeaponIcon/Sprite.PS.hlsl";
constexpr const char* kQteFontPath = "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr const char* kQteWingFeatherTexture = "resources/Textures/UI/SettingsFeather.png";
constexpr const char* kQteAccentFeatherTexture = "resources/Textures/UI/HudFeatherPip.png";

constexpr size_t kHomingQteFormationCount = 4;

constexpr float kQteActionPress = 0.0f;
constexpr float kQteActionHold = 1.0f;
constexpr float kQteActionRelease = 2.0f;
constexpr float kQteActionSwitch = 3.0f;
constexpr float kQteActionClear = 4.0f;

constexpr float kQteShapeKeycap = 0.0f;
constexpr float kQteShapeGamepadCircle = 1.0f;
constexpr float kQteShapeMouseWheel = 2.0f;
constexpr float kQteShapeMouseLeftClick = 3.0f;
constexpr float kQteShapeGamepadBumper = 4.0f;
constexpr float kQteShapeGamepadTrigger = 5.0f;

// 導入QTEドローンの登場・浮遊・姿勢バンク定数
constexpr float kQteEnemyDefaultEntryDuration = 0.85f;
constexpr float kQteEnemyMinEntryDuration = 0.05f;
constexpr Vector3 kQteEnemyScale { 2.2f, 2.2f, 2.2f };
constexpr float kQteEnemyHoverFreqX = 1.4f;
constexpr float kQteEnemyHoverAmpX = 2.2f;
constexpr float kQteEnemyHoverFreqY = 1.9f;
constexpr float kQteEnemyHoverAmpY = 1.6f;
constexpr float kQteEnemyEntryArcHeight = 6.5f;
constexpr float kQteEnemyYawPerDeltaX = 0.0040f;
constexpr float kQteEnemyMaxYaw = 0.55f;
constexpr float kQteEnemyPitchPerDeltaY = 0.0038f;
constexpr float kQteEnemyMaxPitch = 0.35f;
constexpr float kQteEnemyRollPerDeltaX = 0.0046f;
constexpr float kQteEnemyMaxRoll = 0.68f;

// 訓練室マーカー・装飾リングの配置定数
constexpr std::array<float, 5> kTrainingMarkerDistances { 130.0f, 300.0f, 480.0f, 650.0f, 805.0f };
constexpr float kTrainingMarkerSideOffset = 48.0f;
constexpr float kTrainingMarkerBaseHeight = 10.0f;
constexpr Vector3 kTrainingMarkerBaseScale { 7.0f, 20.0f, 10.0f };
constexpr float kTrainingMarkerLightHeight = 20.0f;
constexpr Vector3 kTrainingMarkerLightScale { 8.0f, 3.0f, 11.0f };
constexpr float kTrainingRingsHeightOffset = 8.0f;
constexpr float kTrainingRingsScaleY = 0.8f;
constexpr Vector4 kTrainingRingsColor { 0.08f, 0.34f, 0.52f, 1.0f };

// 導入QTE UIサイズ・アンカー・シェーダーモード定数
constexpr float kQteModeShieldRing = 0.0f;
constexpr float kQteModeHomingRing = 1.0f;
constexpr float kQteModeKeycapBadge = 2.0f;
constexpr float kQteModeTargetGuide = 3.0f;
constexpr float kQteModeSwitchPlate = 4.0f;
constexpr float kQteModeAimGuide = 5.0f;
constexpr float kQteWeaponIconAssaultThreshold = 0.0f;
constexpr float kQteWeaponIconHomingThreshold = 2.0f;
constexpr float kQtePrimeCenterY = 540.0f;
constexpr Vector2 kQteShieldRingSize { 210.0f, 210.0f };
constexpr Vector2 kQteSwitchRingSize { 166.0f, 166.0f };
constexpr Vector2 kQteLockRingSize { 172.0f, 172.0f };
constexpr Vector2 kQteBadgeDefaultSize { 180.0f, 122.0f };
constexpr Vector2 kQteSwitchPlateSize { 448.0f, 122.0f };
constexpr Vector2 kQteLeftFeatherAnchor { 0.90f, 0.52f };
constexpr Vector2 kQteRightFeatherAnchor { 0.10f, 0.52f };
constexpr Vector2 kQteWingFeatherSize { 84.0f, 42.0f };
constexpr Vector2 kQteSwitchWingFeatherSize { 88.0f, 44.0f };
constexpr Vector2 kQteRingFeatherSize { 28.0f, 42.0f };
constexpr Vector2 kQteAssaultIconDefaultSize { 38.0f, 38.0f };
constexpr Vector2 kQteHomingIconDefaultSize { 46.0f, 46.0f };
constexpr float kQteAimGuideBaseSize = 136.0f;
constexpr Vector2 kQteTargetGuideSize { 68.0f, 68.0f };
constexpr float kQtePromptOutlineWidth = 2.4f;
constexpr float kQteSubOutlineWidth = 2.0f;
constexpr float kQteAimGuideOutlineWidth = 2.2f;

// 導入QTE キーキャップ・羽根アニメーション定数
constexpr float kQtePopScaleAmplitude = 0.14f;
constexpr float kQtePopScaleDecayRate = 14.0f;
constexpr float kQteCheckIconThreshold = 3.5f;
constexpr float kQteMouseShapeMin = 1.5f;
constexpr float kQteMouseShapeMax = 3.5f;
constexpr float kQteCompactShapeMin = 0.5f;
constexpr float kQteCompactShapeHighMin = 4.5f;
constexpr float kQteGamepadCircleMax = 1.5f;
constexpr float kQteMouseWheelMax = 2.5f;
constexpr float kQteActionHoldMin = 0.5f;
constexpr float kQteActionHoldMax = 1.5f;
constexpr float kQteActionReleaseMax = 2.5f;
constexpr float kQteCheckIconSize = 140.0f;
constexpr float kQteMouseBadgeHeight = 128.0f;
constexpr float kQteDefaultBadgeHeight = 122.0f;
constexpr float kQteDefaultBadgeWidth = 120.0f;
constexpr float kQteEmptyLabelBadgeWidth = 114.0f;
constexpr float kQteGamepadCircleFontSize = 32.0f;
constexpr float kQteKeycapFontSize = 29.0f;
constexpr float kQteCompactMinWidth = 118.0f;
constexpr float kQteCompactWidthPadding = 56.0f;
constexpr float kQteWideMinWidth = 182.0f;
constexpr float kQteWideWidthPadding = 78.0f;
constexpr float kQteBadgeClampMarginX = 72.0f;
constexpr float kQteBadgeClampMarginY = 28.0f;
constexpr float kQteCheckFadeSeconds = 0.48f;
constexpr float kQteCompactWingAttachX = 32.0f;
constexpr float kQteWideWingAttachXRatio = 0.39f;
constexpr float kQteWheelWingAttachY = 4.0f;
constexpr float kQteHoldWingAttachY = 20.0f;
constexpr float kQteDefaultWingAttachY = 14.0f;
constexpr float kQteWingDefaultAngle = 0.24f;
constexpr float kQteWingBaseScale = 1.04f;
constexpr float kQteWingPressBaseAngle = 0.14f;
constexpr float kQteWingPressAmp = 0.18f;
constexpr float kQteWingPressFreq = 7.5f;
constexpr float kQteWingHoldBaseAngle = 0.38f;
constexpr float kQteWingHoldAmp = 0.04f;
constexpr float kQteWingHoldFreq = 11.0f;
constexpr float kQteWingHoldScaleBoost = 1.08f;
constexpr float kQteWingReleaseBaseAngle = 0.22f;
constexpr float kQteWingReleaseAmp = 0.30f;
constexpr float kQteWingReleaseFreq = 6.5f;
constexpr float kQteWingReleaseScaleBoost = 1.12f;
constexpr float kQteWingSwitchBaseAngle = 0.20f;
constexpr float kQteWingSwitchAmp = 0.14f;
constexpr float kQteWingSwitchFreq = 7.0f;
constexpr float kQteFeatherTintRedBase = 0.92f;
constexpr float kQteFeatherTintRedAccent = 0.08f;
constexpr float kQteFeatherTintGreenBase = 0.96f;
constexpr float kQteFeatherTintGreenAccent = 0.04f;
constexpr float kQteFeatherTintAlpha = 0.98f;
constexpr float kQteHoldLabelOffsetY = 20.5f;
constexpr float kQteDefaultLabelOffsetY = 14.0f;
constexpr float kQteSubTextFontSize = 26.0f;
constexpr float kQteSubTextOffsetY = 66.0f;
constexpr float kQteLockCounterOffsetY = 72.0f;
constexpr float kQteRingFeatherBobFreq = 5.0f;
constexpr float kQteRingFeatherBobAmp = 2.5f;
constexpr float kQteRingFeatherOffsetRatio = 0.72f;
constexpr float kQteRingFeatherBaseRotation = -0.62f;
constexpr float kQteRingFeatherSwingFreq = 4.0f;
constexpr float kQteRingFeatherSwingAmp = 0.08f;

// 導入QTE シールド・ホーミングフェーズ定数
constexpr Vector3 kShieldQteBulletScale { 2.3f, 2.3f, 2.3f };
constexpr Vector3 kShieldQteEntryOffset { 165.0f, 72.0f, 128.0f };
constexpr Vector3 kShieldQteLocalOffset { 0.0f, 3.5f, 114.0f };
constexpr float kShieldQteHoldVignetteRatio = 0.55f;
constexpr float kShieldQteBulletRadiusRatio = 0.55f;
constexpr float kShieldQteDeflectDistance = 4.2f;
constexpr float kShieldQteShakeDuration = 0.18f;
constexpr float kShieldQteShakeStrength = 0.0055f;
constexpr float kShieldQteDeflectRumbleLeft = 0.75f;
constexpr float kShieldQteDeflectRumbleRight = 0.90f;
constexpr float kShieldQteDeflectRumbleSeconds = 0.18f;
constexpr float kShieldQteMissDistance = -2.0f;
constexpr float kShieldQteMissFlashSeconds = 0.55f;
constexpr float kShieldQteRetrySpawnDistanceRatio = 0.82f;
constexpr float kShieldQteRingImpactDistance = 4.0f;
constexpr float kShieldQteJustProgressThreshold = 0.62f;
constexpr float kShieldQteJustRumbleLeft = 0.16f;
constexpr float kShieldQteJustRumbleRight = 0.28f;
constexpr float kShieldQteJustRumbleSeconds = 0.10f;
constexpr float kShieldQteRingClampMargin = 96.0f;
constexpr float kShieldQteJustHighlight = 0.55f;
constexpr float kShieldQtePreSlowRingAlpha = 0.60f;
constexpr float kShieldQteRingFeatherRadius = 64.0f;
constexpr Vector4 kShieldQteHoldFeatherTint { 1.0f, 0.94f, 0.70f, 1.0f };
constexpr float kShieldQteSlowFeatherAlpha = 0.96f;
constexpr float kShieldQtePreSlowFeatherAlpha = 0.55f;
constexpr float kShieldQteReleaseRumbleLeft = 0.15f;
constexpr float kShieldQteReleaseRumbleRight = 0.30f;
constexpr float kShieldQteReleaseRumbleSeconds = 0.08f;
constexpr float kShieldQteReleaseVignette = 0.18f;
constexpr float kShieldQteReleaseHighlightBase = 0.55f;
constexpr float kShieldQteReleaseHighlightAmp = 0.45f;
constexpr float kShieldQteReleaseHighlightFreq = 14.0f;

constexpr float kHomingQteFormationXOuter = 26.0f;
constexpr float kHomingQteFormationXInner = 9.0f;
constexpr float kHomingQteFormationYOuter = 6.5f;
constexpr float kHomingQteFormationYInner = -2.5f;
constexpr float kHomingQteFormationInnerZInset = 5.0f;
constexpr float kHomingQteSecondWaveDelaySeconds = 0.14f;
constexpr float kHomingQtePhaseStep = 1.3f;
constexpr float kHomingQteAimClampMargin = 88.0f;
constexpr float kHomingQteLockedDistanceSquared = 36.0f;
constexpr float kHomingQteSwitchRumbleLeft = 0.22f;
constexpr float kHomingQteSwitchRumbleRight = 0.35f;
constexpr float kHomingQteSwitchRumbleSeconds = 0.09f;
constexpr float kHomingQteSwitchRingPhase = 0.45f;
constexpr float kHomingQteSwitchRingAlpha = 0.90f;
constexpr float kHomingQteSwitchRingFeatherRadius = 60.0f;
constexpr Vector4 kHomingQteSwitchRingFeatherTint { 0.86f, 0.94f, 1.0f, 0.95f };
constexpr float kHomingQteSwitchPulseFreq = 8.0f;
constexpr float kHomingQteSwitchWingBaseAngle = 0.22f;
constexpr float kHomingQteSwitchWingAmp = 0.14f;
constexpr float kHomingQteSwitchWingFreq = 6.5f;
constexpr float kHomingQteSwitchWingOffsetRatio = 0.47f;
constexpr Vector4 kHomingQteWingNeutralTint { 0.94f, 0.98f, 1.0f, 0.98f };
constexpr float kHomingQteGamepadKeycapOffsetY = -14.0f;
constexpr float kHomingQteMouseKeycapOffsetY = -4.0f;
constexpr float kHomingQteAssaultPreviewSize = 54.0f;
constexpr float kHomingQteWeaponPreviewOffsetX = 154.0f;
constexpr Vector4 kHomingQteAssaultPreviewColor { 0.65f, 0.50f, 0.36f, 0.62f };
constexpr float kHomingQteHomingPreviewBaseSize = 72.0f;
constexpr float kHomingQteHomingPreviewPulseSize = 8.0f;
constexpr float kHomingQteHomingPreviewRedBase = 0.55f;
constexpr float kHomingQteHomingPreviewRedPulse = 0.42f;
constexpr float kHomingQteHomingPreviewGreenBase = 0.85f;
constexpr float kHomingQteHomingPreviewGreenPulse = 0.15f;
constexpr float kHomingQteLockTickRumbleLeft = 0.18f;
constexpr float kHomingQteLockTickRumbleRight = 0.42f;
constexpr float kHomingQteLockTickRumbleSeconds = 0.07f;
constexpr float kHomingQteFullLockRumbleLeft = 0.35f;
constexpr float kHomingQteFullLockRumbleRight = 0.58f;
constexpr float kHomingQteFullLockRumbleSeconds = 0.14f;
constexpr float kHomingQteBarrageShakeDuration = 0.16f;
constexpr float kHomingQteBarrageShakeStrength = 0.0045f;
constexpr float kHomingQteBarrageRumbleLeft = 0.65f;
constexpr float kHomingQteBarrageRumbleRight = 0.82f;
constexpr float kHomingQteBarrageRumbleSeconds = 0.22f;
constexpr float kHomingQteLockRingFeatherRadius = 62.0f;
constexpr Vector4 kHomingQteFullLockFeatherTint { 1.0f, 0.95f, 0.72f, 1.0f };
constexpr Vector4 kHomingQteLockingFeatherTint { 0.92f, 0.98f, 1.0f, 0.98f };
constexpr float kHomingQteDualPromptOffsetX = 86.0f;
constexpr float kHomingQteAimGuideIdlePhase = 0.45f;
constexpr float kHomingQteStickAnimFreqX = 3.2f;
constexpr float kHomingQteStickAnimAmpX = 11.5f;
constexpr float kHomingQteStickAnimBaseY = 6.0f;
constexpr float kHomingQteStickAnimFreqY = 6.4f;
constexpr float kHomingQteStickAnimAmpY = 0.48f * 9.0f;
constexpr float kHomingQteLockWingAmp = 0.12f;
constexpr float kHomingQteDualWingOffsetX = 160.0f;
constexpr float kHomingQteDualWingOffsetY = 10.0f;

// 導入QTE タイムスケール・ビネット追従定数
constexpr float kQteTimeScaleSlowDownRate = 18.0f;
constexpr float kQteTimeScaleRecoverRate = 12.0f;
constexpr float kQteVignetteFollowRate = 10.0f;
constexpr float kQteVignetteMinThreshold = 0.005f;


// 導入QTE専用の並走ドローン。画面外から弧を描いて侵入し、レールの前方で編隊を組んで飛ぶ。
class OpeningQteEnemy final : public BaseEnemy {
public:
    OpeningQteEnemy(const StageRail* rail, const float* railDistance,
        Vector3 entryOffset, Vector3 localOffset, float phaseOffset,
        float entryDelaySeconds = 0.0f, float entryDurationSeconds = kQteEnemyDefaultEntryDuration)
        : rail_(rail)
        , railDistance_(railDistance)
        , entryOffset_(entryOffset)
        , localOffset_(localOffset)
        , phaseOffset_(phaseOffset)
        , entryDelaySeconds_(entryDelaySeconds)
        , entryDurationSeconds_((std::max)(entryDurationSeconds, kQteEnemyMinEntryDuration))
    {
    }

    std::string_view GetAppearanceId() const override { return "NormalEnemy"; }

    void Initialize(Model* model) override
    {
        BaseEnemy::Initialize(model);
        transform_.scale = kQteEnemyScale;
        InitializeHealth(TutorialConfigLoader::Get().openingQte.homing.formationEnemyHp);
        ApplyPoseAtTime(0.0f);
        BaseEnemy::Update();
    }

    void Move() override
    {
        if (rail_ == nullptr || railDistance_ == nullptr) { return; }
        elapsedSeconds_ += TimeManager::GetInstance()->GetDeltaTime();
        ApplyPoseAtTime(elapsedSeconds_);
    }

    void Attack() override {}

private:
    void ApplyPoseAtTime(float timeSeconds)
    {
        if (rail_ == nullptr || railDistance_ == nullptr) { return; }
        const StageRailPose pose = rail_->GetPose(*railDistance_);

        const float entryT = std::clamp(
            (timeSeconds - entryDelaySeconds_) / entryDurationSeconds_, 0.0f, 1.0f);
        const float invT = 1.0f - entryT;
        const float easeOut = 1.0f - invT * invT * invT;
        const float arc = std::sin(entryT * std::numbers::pi_v<float>);
        const float hoverBlend = entryT * entryT;
        const float hoverX = std::sin(timeSeconds * kQteEnemyHoverFreqX + phaseOffset_) * kQteEnemyHoverAmpX * hoverBlend;
        const float hoverY = std::cos(timeSeconds * kQteEnemyHoverFreqY + phaseOffset_) * kQteEnemyHoverAmpY * hoverBlend;

        const Vector3 blendedOffset = Lerp(entryOffset_, localOffset_, easeOut);
        const float currentX = blendedOffset.x + hoverX;
        const float currentY = blendedOffset.y + hoverY + arc * kQteEnemyEntryArcHeight;
        const float currentZ = blendedOffset.z;

        const Vector3 targetPos = pose.position
            + pose.forward * currentZ
            + pose.right * currentX
            + pose.up * currentY;
        SetPosition(targetPos);

        const Vector3 travelDelta = localOffset_ - entryOffset_;
        const float bankStrength = invT * invT;
        const float baseYaw = std::atan2(-pose.forward.x, -pose.forward.z);
        const float yawOffset = std::clamp(travelDelta.x * kQteEnemyYawPerDeltaX, -kQteEnemyMaxYaw, kQteEnemyMaxYaw) * bankStrength;
        const float pitch = std::clamp(-travelDelta.y * kQteEnemyPitchPerDeltaY, -kQteEnemyMaxPitch, kQteEnemyMaxPitch) * bankStrength;
        const float roll = std::clamp(-travelDelta.x * kQteEnemyRollPerDeltaX, -kQteEnemyMaxRoll, kQteEnemyMaxRoll) * bankStrength;
        SetRotate({ pitch, baseYaw + yawOffset, roll });
    }

    const StageRail* rail_ = nullptr;
    const float* railDistance_ = nullptr;
    Vector3 entryOffset_{};
    Vector3 localOffset_{};
    float phaseOffset_ = 0.0f;
    float entryDelaySeconds_ = 0.0f;
    float entryDurationSeconds_ = kQteEnemyDefaultEntryDuration;
    float elapsedSeconds_ = 0.0f;
};

std::optional<Vector2> ProjectWorldToUi(const Vector3& worldPosition, const Camera& camera)
{
    const Vector3 viewPosition = MatrixMath::Transform(worldPosition, camera.GetViewMatrix());
    if (!std::isfinite(viewPosition.z) || viewPosition.z <= camera.GetNearClip()) {
        return std::nullopt;
    }
    const Vector2 clientPos = camera.WorldToScreen(worldPosition);
    if (!std::isfinite(clientPos.x) || !std::isfinite(clientPos.y)) {
        return std::nullopt;
    }
    return WinApp::GetInstance()->ClientToUi(clientPos);
}

Vector2 ClampUiPoint(const Vector2& pos, float marginX, float marginY)
{
    return MathUtility::Clamp2DWithMargin(
        pos,
        static_cast<float>(WinApp::kClientWidth),
        static_cast<float>(WinApp::kClientHeight),
        marginX,
        marginY);
}

std::unique_ptr<Sprite> CreateQteSprite(float mode, const Vector2& size)
{
    auto sprite = std::make_unique<Sprite>();
    sprite->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
    sprite->SetShaderPaths(
        "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl",
        kQteRingPixelShader);
    sprite->SetAnchorPoint({ 0.5f, 0.5f });
    sprite->SetSize(size);
    sprite->SetEffectStrength(mode);
    sprite->Update();
    return sprite;
}

// 訓練オブジェクトを作成する。
std::unique_ptr<Object3d> CreateTrainingObject(Model* model, Camera& camera,
    const Vector3& position, const Vector3& rotation, const Vector3& scale, const Vector4& color)
{
    auto object = std::make_unique<Object3d>();
    object->Initialize(Object3dManager::GetInstance());
    object->SetModel(model);
    object->SetCamera(&camera);
    object->SetTranslate(position);
    object->SetRotate(rotation);
    object->SetScale(scale);
    object->SetColor(color);
    object->SetEnableLighting(false);
    object->SetEnableEnvironmentMap(false);
    object->SetFogEnabled(false);
    object->SetCastShadow(false);
    object->SetReceiveShadow(false);
    object->SetRaytracingEnabled(false);
    object->Update();
    return object;
}
}

// ステージ01訓練を作成する。
std::unique_ptr<GamePlayScene> GamePlayScene::CreateStage01Training()
{
    auto scene = std::make_unique<GamePlayScene>("stage01", true);
    scene->SetResourcePreloadEnabled(true);
    return scene;
}

// 接続済み訓練アセットを予約する。
void GamePlayScene::QueueConnectedTrainingAssets()
{
    loadingAssets_.push_back({ LoadingAssetType::Model, kTrainingRingsModel });
}

// 接続済み訓練を開始する。
void GamePlayScene::BeginConnectedTraining()
{
    TutorialConfigLoader::Reload();
    const auto& flow = TutorialConfigLoader::Get().trainingFlow;
    stageRail_->SetTrainingDescent(flow.trainingRoomRise, flow.trainingDescentHorizontalLength);
    const StageRailPose gatePose = stageRail_->GetPose(stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate));
    trainingGatePose_ = gatePose;
    constexpr int kTrainingRailSegmentCount = 8;
    std::array<Vector3, kTrainingRailSegmentCount + 1> trainingPoints{};
    const Vector3 trainingStart = gatePose.position - gatePose.forward * flow.trainingRailLength;
    for (int pointIndex = 0; pointIndex <= kTrainingRailSegmentCount; ++pointIndex) {
        const float progress = static_cast<float>(pointIndex) / kTrainingRailSegmentCount;
        trainingPoints[pointIndex] = Lerp(trainingStart, gatePose.position, progress);
    }
    stageRail_->SetTrainingRail(trainingPoints);
    isConnectedTrainingActive_ = true;
    ResetOpeningQteState();
    if (!isStageOpeningActive_) {
        mainEnemiesAfterOpening_.swap(enemies_);
        for (const auto& enemy : mainEnemiesAfterOpening_) {
            enemy->PreparePlacementVisual();
        }
    }

    isConnectedTrainingExiting_ = false;
    trainingRiftOpeningSeconds_ = 0.0f;
    railDistance_ = stageRail_->GetStartDistance();
    const StageRailPose start = player_->WarpToRail(railDistance_);
    player_->SetRotate({ 0.0f, -std::atan2(start.forward.x, start.forward.z), 0.0f });
    ConfigureBossEncounter("None", 0.0f, {}, false);
    stageObjectiveBanner_ = {};
    InitializeTutorialHud();
    CreateConnectedTrainingGeometry(gatePose);

    if (OceanSurface* ocean = stageFloor_.GetOceanSurface()) {
        const float mainLength = (std::max)(stageSettings_.railLength, stageRail_->GetTotalLength());
        ocean->SetStartZ((std::min)(ocean->GetStartZ(), gatePose.position.z));
        stageFloor_.ExtendToRailLength(mainLength, camera_->GetFarClip());
    }
    Logger::Log("[TrainingRift] Training and Stage 1 share the same scene");
}

// 接続済み訓練形状を作成する。
void GamePlayScene::CreateConnectedTrainingGeometry(const StageRailPose& gatePose)
{
    constexpr float kDecorativeCourseScale = 0.22f;
    const float roomLength = kTrainingRailLength + kTrainingRoomRearDepth;
    const float roomWidth = 2.0f * kTrainingRoomHalfWidth + kTrainingRoomWallThickness;
    const float roomHeight = 2.0f * kTrainingRoomHalfHeight + kTrainingRoomWallThickness;
    const Vector3 midPoint = gatePose.position - gatePose.forward * (roomLength * 0.5f);
    const Vector3 rotation {
        -std::atan2(gatePose.forward.y, std::hypot(gatePose.forward.x, gatePose.forward.z)),
        -std::atan2(gatePose.forward.x, gatePose.forward.z), 0.0f
    };
    auto* models = ModelManager::GetInstance();
    Model* wall = models->CreateCube("resources/Textures/white.png");

    for (float direction : {-1.0f, 1.0f}) {
        connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
            midPoint + gatePose.right * (direction * kTrainingRoomHalfWidth), rotation,
            { kTrainingRoomWallThickness, roomHeight, roomLength }, kRoomColor));
    }
    connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
        midPoint + gatePose.up * kTrainingRoomHalfHeight, rotation,
        { roomWidth, kTrainingRoomWallThickness, roomLength }, kRoomColor));
    connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
        gatePose.position - gatePose.forward * roomLength, rotation,
        { roomWidth, roomHeight, kTrainingRoomWallThickness }, kRoomColor));

    const float floorWidth = 2.0f * kTrainingRiftHalfWidth;
    const Vector3 floorRotation { rotation.x + std::numbers::pi_v<float> * 0.5f, rotation.y, rotation.z };
    const Vector3 floorCenter = midPoint - gatePose.up * kTrainingFloorDrop;
    auto floor = CreateTrainingObject(
        models->CreatePlane("resources/Textures/white.png",
            floorWidth / kTrainingFloorTileSize, roomLength / kTrainingFloorTileSize),
        *camera_, floorCenter, floorRotation,
        { floorWidth, roomLength, 1.0f }, kFloorColor);
    floor->SetMaterial(kTrainingFloorMaterial);
    connectedTrainingObjects_.push_back(std::move(floor));

    // 壁と発光する縁を一枚で描画し、裂け目だけ海が見えるようにする。
    auto rift = CreateTrainingObject(models->CreatePlane("resources/Textures/white.png"), *camera_,
        gatePose.position, rotation, { 2.0f * kTrainingRiftHalfWidth, 2.0f * kTrainingRiftHalfHeight, 1.0f }, kRoomColor);
    rift->SetMaterial(kRiftMaterial);
    rift->SetVertexShaderPath(kRiftVertexShader);
    // 描画済みの壁と深度が一致するところだけ、室内のほかの面と同じように霧を除外する。
    rift->SetVertexShaderParameters({ 0.0f, 0.0f, kTrainingRiftHalfWidth, kTrainingRiftHalfHeight });
    trainingRift_ = rift.get();
    connectedTrainingObjects_.push_back(std::move(rift));

    const Vector3 trainingStart = stageRail_->GetPositionByDistance(stageRail_->GetStartDistance());
    const Vector3 floorOffset = floorCenter - midPoint;
    constexpr Vector4 kMarkerBaseColor { 0.026f, 0.10f, 0.19f, 1.0f };
    constexpr Vector4 kMarkerLightColor { 0.08f, 0.64f, 0.92f, 1.0f };
    for (float distance : kTrainingMarkerDistances) {
        for (float side : { -1.0f, 1.0f }) {
            const Vector3 floorPosition = trainingStart + gatePose.forward * distance
                + gatePose.right * (side * kTrainingMarkerSideOffset) + floorOffset;
            connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
                floorPosition + gatePose.up * kTrainingMarkerBaseHeight, rotation, kTrainingMarkerBaseScale, kMarkerBaseColor));
            connectedTrainingObjects_.push_back(CreateTrainingObject(wall, *camera_,
                floorPosition + gatePose.up * kTrainingMarkerLightHeight, rotation, kTrainingMarkerLightScale, kMarkerLightColor));
        }
    }
    connectedTrainingObjects_.push_back(CreateTrainingObject(models->Load(kTrainingRingsModel), *camera_,
        trainingStart + gatePose.up * kTrainingRingsHeightOffset, rotation, { 1.0f, kTrainingRingsScaleY, kDecorativeCourseScale }, kTrainingRingsColor));
}

// 接続済み訓練演出を更新する。
void GamePlayScene::UpdateConnectedTrainingPresentation(const Input& input)
{
    const bool shouldSkip = input.IsKeyTrigger(DIK_RETURN) ||
        input.IsGamepadButtonTrigger(XINPUT_GAMEPAD_BACK);
    if (!isConnectedTrainingExiting_ && (shouldSkip || tutorialController_.IsComplete())) {
        isConnectedTrainingExiting_ = true;
        player_->ClearHomingTargets();
        player_->BlockFireUntilRelease();
        enemies_.clear();
        gameplayCollisionSystem_->SyncRaycastTargets(enemies_, nullptr);
    }

    const auto& flow = TutorialConfigLoader::Get().trainingFlow;
    const float deltaTimeSeconds = TimeManager::GetInstance()->GetUnscaledDeltaTime();
    if (isConnectedTrainingExiting_) {
        const float viewingStartDistance = stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate) - flow.gateViewingDistance;
        if (railDistance_ >= viewingStartDistance) {
            trainingRiftOpeningSeconds_ = (std::min)(
                trainingRiftOpeningSeconds_ + deltaTimeSeconds, flow.gateOpeningDurationSeconds + flow.gateOpenHoldSeconds);
            const float animationSeconds = (std::min)(trainingRiftOpeningSeconds_, flow.gateOpeningDurationSeconds);
            const float openingProgress = animationSeconds / flow.gateOpeningDurationSeconds;
            trainingRift_->SetVertexShaderParameters(
                { openingProgress, animationSeconds, kTrainingRiftHalfWidth, kTrainingRiftHalfHeight });
        }
        return;
    }

    tutorialTitleText_->SetText(tutorialController_.GetTitle());
    const std::string& skipText = input.IsUsingGamepad() ? flow.skipTextGamepad : flow.skipTextKeyboard;
    tutorialSkipText_->SetText(skipText);
    tutorialCommPanel_->ShowMessage(tutorialController_.GetInstructionText(input),
        tutorialController_.GetOperation(input, *player_), tutorialController_.GetButtonHints(input));
    tutorialCommPanel_->SetCompact(tutorialController_.IsCompact());
    tutorialCommPanel_->SetProgress(tutorialController_.GetCompletedCount(), TutorialController::kStepCount);
    tutorialCommPanel_->Update(deltaTimeSeconds);
    tutorialTitleText_->Update();
    tutorialSkipText_->Update();
}

// 接続済み訓練の距離を進める。
float GamePlayScene::AdvanceConnectedTrainingDistance(float frameScale) const
{
    const auto& flow = TutorialConfigLoader::Get().trainingFlow;
    const float gateDistance = stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate);
    const float viewingStartDistance = gateDistance - flow.gateViewingDistance;
    if (isConnectedTrainingExiting_) {
        if (trainingRiftOpeningSeconds_ < flow.gateOpeningDurationSeconds + flow.gateOpenHoldSeconds) {
            const float distanceToView = (std::max)(0.0f, viewingStartDistance - railDistance_);
            const float approach = Easing::Clamp01(distanceToView / flow.gateApproachEaseDistance);
            const float speed = std::lerp(railSpeed_, flow.gateApproachSpeed, approach);
            return (std::max)(railDistance_, (std::min)(viewingStartDistance, railDistance_ + speed * frameScale));
        }

        const float remainingDistance = gateDistance - railDistance_;
        const float approach = Easing::Clamp01(remainingDistance / flow.gateApproachEaseDistance);
        const float speed = std::lerp(railSpeed_, flow.gateFlyThroughSpeed, approach);
        return (std::min)(gateDistance, railDistance_ + speed * frameScale);
    }

    const float nextDistance = (std::min)(viewingStartDistance, railDistance_ + flow.trainingCruiseSpeed * frameScale);
    const float startDistance = stageRail_->GetStartDistance();
    const float referenceDistance = (nextDistance - startDistance) / kTrainingCheckpointScale;
    return (std::max)(railDistance_, startDistance + tutorialController_.LimitRailDistance(referenceDistance) * kTrainingCheckpointScale);
}

// 接続済み訓練を完了する。
void GamePlayScene::FinishConnectedTraining()
{
    player_->ClearHomingTargets();
    enemies_.clear();
    gameplayCollisionSystem_->SyncRaycastTargets(enemies_, nullptr);
    railDistance_ = stageRail_->GetMarkerDistance(StageRailMarker::TutorialGate);
    player_->RefreshRailFrame(railDistance_);
    isConnectedTrainingActive_ = false;
    trainingRift_ = nullptr;
    if (isStageOpeningActive_) {
        // 導入QTE区間ではボスを出さず、シールドQTE→ホーミングQTEを行う。
        ConfigureBossEncounter("None", 0.0f, {}, false);
        ResetOpeningQteState();
        openingQtePhase_ = OpeningQtePhase::ShieldPending;
        stageObjectiveBanner_.Initialize(stageSettings_.name, "シールド防御とホーミングで前衛編隊を突破せよ");
        Logger::Log("[TrainingRift] Crossed into the opening QTE encounter (boss disabled)");
    } else {
        if (OceanSurface* ocean = stageFloor_.GetOceanSurface()) {
            const float farClip = camera_->GetFarClip();
            ocean->SetStartZ(stageRail_->GetPose(0.0f).position.z - farClip);
            stageFloor_.ExtendToRailLength((std::max)(stageSettings_.railLength, stageRail_->GetTotalLength()), farClip);
        }
        mainEnemiesAfterOpening_.swap(enemies_);
        ConfigureBossEncounter(stageSettings_.bossType, stageSettings_.bossSpawnDistance,
            stageSettings_.bossPosition, stageSettings_.bossRailAutoExtension);
        InitializeStageObjectiveBanner();
        Logger::Log("[TrainingRift] Crossed directly into the main stage");
    }
}

void GamePlayScene::ResetOpeningQteState()
{
    TutorialConfigLoader::Reload();
    openingQtePhase_ = OpeningQtePhase::Inactive;
    shieldPracticeBullet_.reset();
    openingQteFormationEnemies_.clear();
    isOpeningQteRingVisible_ = false;
    isOpeningQteBadgeVisible_ = false;
    isOpeningQteFeathersVisible_ = false;
    isOpeningQteWeaponPreviewVisible_ = false;
    isOpeningQteAimGuideVisible_ = false;
    openingQteTargetGuideVisible_.fill(false);
    openingQtePhaseSeconds_ = 0.0f;
    openingQteHitstopSeconds_ = 0.0f;
    openingQteVignetteStrength_ = 0.0f;
    openingQteShieldHighlight_ = 0.0f;
    openingQteMissFlashSeconds_ = 0.0f;
    openingQteRumbleRemainingSeconds_ = 0.0f;
    openingQteRumbleLeft_ = 0.0f;
    openingQteRumbleRight_ = 0.0f;
    Input::GetInstance()->StopGamepadVibration();
    shieldPracticeDistance_ = 0.0f;
    openingQteJustChimePlayed_ = false;
    openingQteFullLockChimePlayed_ = false;
    openingQtePreviousLockCount_ = 0;
    openingQteShotsBeforeLock_ = 0;
    if (openingQtePromptText_) {
        openingQtePromptText_->SetText("");
        openingQtePromptText_->Update();
    }
    if (openingQteSubText_) {
        openingQteSubText_->SetText("");
        openingQteSubText_->Update();
    }
    TimeManager::GetInstance()->SetTimeScale(1.0f);
}

void GamePlayScene::EnsureOpeningQteUi()
{
    if (!openingQteRingSprite_) {
        openingQteRingSprite_ = CreateQteSprite(kQteModeShieldRing, kQteShieldRingSize);
    }
    if (!openingQteBadgeSprite_) {
        openingQteBadgeSprite_ = CreateQteSprite(kQteModeKeycapBadge, kQteBadgeDefaultSize);
    }
    if (!openingQteSwitchPlateSprite_) {
        openingQteSwitchPlateSprite_ = CreateQteSprite(kQteModeSwitchPlate, kQteSwitchPlateSize);
    }
    if (!openingQteLeftFeatherSprite_) {
        openingQteLeftFeatherSprite_ = std::make_unique<Sprite>();
        openingQteLeftFeatherSprite_->Initialize(SpriteManager::GetInstance(), kQteWingFeatherTexture);
        openingQteLeftFeatherSprite_->SetAnchorPoint(kQteLeftFeatherAnchor);
        openingQteLeftFeatherSprite_->SetIsFlipX(true);
        openingQteLeftFeatherSprite_->SetSize(kQteWingFeatherSize);
        openingQteLeftFeatherSprite_->Update();
    }
    if (!openingQteRightFeatherSprite_) {
        openingQteRightFeatherSprite_ = std::make_unique<Sprite>();
        openingQteRightFeatherSprite_->Initialize(SpriteManager::GetInstance(), kQteWingFeatherTexture);
        openingQteRightFeatherSprite_->SetAnchorPoint(kQteRightFeatherAnchor);
        openingQteRightFeatherSprite_->SetIsFlipX(false);
        openingQteRightFeatherSprite_->SetSize(kQteWingFeatherSize);
        openingQteRightFeatherSprite_->Update();
    }
    if (!openingQteRingFeatherSprite_) {
        openingQteRingFeatherSprite_ = std::make_unique<Sprite>();
        openingQteRingFeatherSprite_->Initialize(SpriteManager::GetInstance(), kQteAccentFeatherTexture);
        openingQteRingFeatherSprite_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteRingFeatherSprite_->SetSize(kQteRingFeatherSize);
        openingQteRingFeatherSprite_->Update();
    }
    if (!openingQteAssaultIconSprite_) {
        openingQteAssaultIconSprite_ = std::make_unique<Sprite>();
        openingQteAssaultIconSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
        openingQteAssaultIconSprite_->SetShaderPaths(
            "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl", kQteWeaponIconPixelShader);
        openingQteAssaultIconSprite_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteAssaultIconSprite_->SetSize(kQteAssaultIconDefaultSize);
        openingQteAssaultIconSprite_->SetEffectThreshold(kQteWeaponIconAssaultThreshold);
        openingQteAssaultIconSprite_->Update();
    }
    if (!openingQteHomingIconSprite_) {
        openingQteHomingIconSprite_ = std::make_unique<Sprite>();
        openingQteHomingIconSprite_->Initialize(SpriteManager::GetInstance(), "resources/Textures/white.png");
        openingQteHomingIconSprite_->SetShaderPaths(
            "resources/Shaders/2D/Sprite/Standard/Render.VS.hlsl", kQteWeaponIconPixelShader);
        openingQteHomingIconSprite_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteHomingIconSprite_->SetSize(kQteHomingIconDefaultSize);
        openingQteHomingIconSprite_->SetEffectThreshold(kQteWeaponIconHomingThreshold);
        openingQteHomingIconSprite_->Update();
    }
    if (!openingQteAimGuideSprite_) {
        openingQteAimGuideSprite_ = CreateQteSprite(kQteModeAimGuide, { kQteAimGuideBaseSize, kQteAimGuideBaseSize });
    }
    for (size_t i = 0; i < openingQteTargetGuides_.size(); ++i) {
        if (!openingQteTargetGuides_[i]) {
            openingQteTargetGuides_[i] = CreateQteSprite(kQteModeTargetGuide, kQteTargetGuideSize);
        }
    }
    const auto& qteCfg = TutorialConfigLoader::Get().openingQte;
    if (!openingQtePromptText_) {
        openingQtePromptText_ = std::make_unique<Text>();
        openingQtePromptText_->Initialize(kQteFontPath);
        openingQtePromptText_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQtePromptText_->SetOutlineColor(qteCfg.colors.textOutline);
        openingQtePromptText_->SetOutlineWidth(kQtePromptOutlineWidth);
    }
    if (!openingQteSubText_) {
        openingQteSubText_ = std::make_unique<Text>();
        openingQteSubText_->Initialize(kQteFontPath);
        openingQteSubText_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteSubText_->SetOutlineColor(qteCfg.colors.textOutline);
        openingQteSubText_->SetOutlineWidth(kQteSubOutlineWidth);
    }
    if (!openingQteAimGuideLabelText_) {
        openingQteAimGuideLabelText_ = std::make_unique<Text>();
        openingQteAimGuideLabelText_->Initialize(kQteFontPath);
        openingQteAimGuideLabelText_->SetAnchorPoint({ 0.5f, 0.5f });
        openingQteAimGuideLabelText_->SetOutlineColor(qteCfg.colors.textOutline);
        openingQteAimGuideLabelText_->SetOutlineWidth(kQteAimGuideOutlineWidth);
    }
}

void GamePlayScene::ShowOpeningQteKeycap(
    const Vector2& center,
    const std::string& keyLabel,
    const std::string& counterText,
    float actionMode,
    float inputShape,
    const Vector4& accentColor,
    bool attachWings)
{
    EnsureOpeningQteUi();
    const auto& qteColors = TutorialConfigLoader::Get().openingQte.colors;
    const float popScale = 1.0f + kQtePopScaleAmplitude * std::exp(-openingQtePhaseSeconds_ * kQtePopScaleDecayRate);
    const bool isCheckIcon = actionMode >= kQteCheckIconThreshold;
    const bool isMouseShape = inputShape >= kQteMouseShapeMin && inputShape < kQteMouseShapeMax;
    const bool isCompactShape = (inputShape >= kQteCompactShapeMin && inputShape < kQteMouseShapeMax) || inputShape >= kQteCompactShapeHighMin;
    const float baseHeight = isCheckIcon ? kQteCheckIconSize : (isMouseShape ? kQteMouseBadgeHeight : kQteDefaultBadgeHeight);
    float baseWidth = isCheckIcon ? kQteCheckIconSize : kQteDefaultBadgeWidth;
    if (!isCheckIcon) {
        if (!keyLabel.empty()) {
            openingQtePromptText_->SetFontSize(
                inputShape >= kQteCompactShapeMin && inputShape < kQteGamepadCircleMax ? kQteGamepadCircleFontSize : kQteKeycapFontSize);
            openingQtePromptText_->SetColor(qteColors.text);
            openingQtePromptText_->SetText(keyLabel);
            openingQtePromptText_->Update();
            const float labelWidth = openingQtePromptText_->Measure().x;
            baseWidth = isCompactShape
                ? (std::max)(kQteCompactMinWidth, labelWidth + kQteCompactWidthPadding)
                : (std::max)(kQteWideMinWidth, labelWidth + kQteWideWidthPadding);
        } else {
            baseWidth = kQteEmptyLabelBadgeWidth;
        }
    }
    const float spriteWidth = baseWidth * popScale;
    const float spriteHeight = baseHeight * popScale;

    const Vector2 clampedCenter = ClampUiPoint(center, spriteWidth * 0.5f + kQteBadgeClampMarginX, spriteHeight * 0.5f + kQteBadgeClampMarginY);
    openingQteBadgeSprite_->SetEffectStrength(kQteModeKeycapBadge);
    openingQteBadgeSprite_->SetSize({ spriteWidth, spriteHeight });
    openingQteBadgeSprite_->SetPosition(clampedCenter);
    openingQteBadgeSprite_->SetColor(accentColor);
    openingQteBadgeSprite_->SetEffectAmplitude(actionMode);
    openingQteBadgeSprite_->SetEffectSpeed(inputShape);
    openingQteBadgeSprite_->SetEffectPhase(
        isCheckIcon ? Easing::Clamp01(openingQtePhaseSeconds_ / kQteCheckFadeSeconds) : 1.0f);
    openingQteBadgeSprite_->Update();
    isOpeningQteBadgeVisible_ = true;

    if (attachWings && !isCheckIcon) {
        const float animTime = static_cast<float>(TimeManager::GetInstance()->GetUnscaledTotalTime());
        const float keyAttachX = isCompactShape ? (kQteCompactWingAttachX * popScale) : (spriteWidth * kQteWideWingAttachXRatio);
        const float keyAttachY = (inputShape >= kQteMouseShapeMin && inputShape < kQteMouseWheelMax) ? kQteWheelWingAttachY
            : ((actionMode >= kQteActionHoldMin && actionMode < kQteActionHoldMax) ? kQteHoldWingAttachY : kQteDefaultWingAttachY);
        float wingAngle = kQteWingDefaultAngle;
        float wingScale = kQteWingBaseScale * popScale;
        if (actionMode < kQteActionHoldMin) {
            wingAngle = kQteWingPressBaseAngle - kQteWingPressAmp * (0.5f + 0.5f * std::sin(animTime * kQteWingPressFreq));
        } else if (actionMode < kQteActionHoldMax) {
            wingAngle = kQteWingHoldBaseAngle + kQteWingHoldAmp * std::sin(animTime * kQteWingHoldFreq);
            wingScale *= kQteWingHoldScaleBoost;
        } else if (actionMode < kQteActionReleaseMax) {
            wingAngle = kQteWingReleaseBaseAngle + kQteWingReleaseAmp * std::sin(animTime * kQteWingReleaseFreq);
            wingScale *= kQteWingReleaseScaleBoost;
        } else {
            wingAngle = kQteWingSwitchBaseAngle + kQteWingSwitchAmp * std::sin(animTime * kQteWingSwitchFreq);
        }
        const Vector4 featherTint {
            kQteFeatherTintRedBase + kQteFeatherTintRedAccent * accentColor.x,
            kQteFeatherTintGreenBase + kQteFeatherTintGreenAccent * accentColor.y,
            1.0f,
            kQteFeatherTintAlpha
        };
        const Vector2 wingSize { kQteWingFeatherSize.x * wingScale, kQteWingFeatherSize.y * wingScale };
        openingQteLeftFeatherSprite_->SetSize(wingSize);
        openingQteLeftFeatherSprite_->SetPosition({ clampedCenter.x - keyAttachX, clampedCenter.y + keyAttachY });
        openingQteLeftFeatherSprite_->SetRotation(wingAngle);
        openingQteLeftFeatherSprite_->SetColor(featherTint);
        openingQteLeftFeatherSprite_->Update();

        openingQteRightFeatherSprite_->SetSize(wingSize);
        openingQteRightFeatherSprite_->SetPosition({ clampedCenter.x + keyAttachX, clampedCenter.y + keyAttachY });
        openingQteRightFeatherSprite_->SetRotation(-wingAngle);
        openingQteRightFeatherSprite_->SetColor(featherTint);
        openingQteRightFeatherSprite_->Update();
        isOpeningQteFeathersVisible_ = true;
    }

    if (!isCheckIcon && !keyLabel.empty()) {
        const float labelOffsetY = ((actionMode >= kQteActionHoldMin && actionMode < kQteActionHoldMax) ? kQteHoldLabelOffsetY : kQteDefaultLabelOffsetY) * popScale;
        openingQtePromptText_->SetPosition({ clampedCenter.x, clampedCenter.y + labelOffsetY });
        openingQtePromptText_->Update();
    } else {
        openingQtePromptText_->SetText("");
        openingQtePromptText_->Update();
    }

    if (!counterText.empty()) {
        openingQteSubText_->SetFontSize(kQteSubTextFontSize);
        openingQteSubText_->SetColor(accentColor);
        openingQteSubText_->SetText(counterText);
        openingQteSubText_->SetPosition({ clampedCenter.x, clampedCenter.y + kQteSubTextOffsetY });
        openingQteSubText_->Update();
    } else {
        openingQteSubText_->SetText("");
        openingQteSubText_->Update();
    }
}

void GamePlayScene::ClearOpeningQtePromptText()
{
    if (openingQtePromptText_) {
        openingQtePromptText_->SetText("");
        openingQtePromptText_->Update();
    }
    if (openingQteSubText_) {
        openingQteSubText_->SetText("");
        openingQteSubText_->Update();
    }
    if (openingQteAimGuideLabelText_) {
        openingQteAimGuideLabelText_->SetText("");
        openingQteAimGuideLabelText_->Update();
    }
}

void GamePlayScene::UpdateOpeningQteRingFeather(const Vector2& ringCenter, float offsetRadius, const Vector4& tint)
{
    if (!openingQteRingFeatherSprite_) { return; }
    const float animTime = static_cast<float>(TimeManager::GetInstance()->GetUnscaledTotalTime());
    const float bob = std::sin(animTime * kQteRingFeatherBobFreq) * kQteRingFeatherBobAmp;
    openingQteRingFeatherSprite_->SetPosition({
        ringCenter.x - offsetRadius * kQteRingFeatherOffsetRatio,
        ringCenter.y - offsetRadius * kQteRingFeatherOffsetRatio + bob
    });
    openingQteRingFeatherSprite_->SetRotation(
        kQteRingFeatherBaseRotation + std::sin(animTime * kQteRingFeatherSwingFreq) * kQteRingFeatherSwingAmp);
    openingQteRingFeatherSprite_->SetColor(tint);
    openingQteRingFeatherSprite_->Update();
}

void GamePlayScene::TriggerOpeningQteRumble(const Input& input, float leftMotor, float rightMotor, float durationSeconds)
{
    if (!input.IsUsingGamepad()) { return; }
    openingQteRumbleLeft_ = leftMotor;
    openingQteRumbleRight_ = rightMotor;
    openingQteRumbleRemainingSeconds_ = (std::max)(openingQteRumbleRemainingSeconds_, durationSeconds);
}

void GamePlayScene::UpdateOpeningQteShieldPhase(
    const Input& input,
    float unscaledDt,
    float scaledDt,
    float& targetTimeScale,
    float& targetVignette)
{
    const auto& qteCfg = TutorialConfigLoader::Get().openingQte;
    const auto& shieldCfg = qteCfg.shield;
    const auto& qteColors = qteCfg.colors;
    const Vector2 kPrimeQteCenter { static_cast<float>(WinApp::kClientWidth) * 0.5f, kQtePrimeCenterY };

    auto spawnShieldOrb = [&](float spawnDistance) {
        const StageRailPose pose = stageRail_->GetPose(railDistance_);
        shieldPracticeDirection_ = pose.forward;
        shieldPracticeDistance_ = spawnDistance;
        shieldPracticeBullet_ = enemyBulletManager_.AcquireNormalBullet(enemyBulletModel_);
        shieldPracticeBullet_->SetCamera(camera_.get());
        shieldPracticeBullet_->SetScale(kShieldQteBulletScale);
        shieldPracticeBullet_->SetColor(qteColors.danger);
        shieldPracticeBullet_->SetTranslate(player_->GetTranslate() + shieldPracticeDirection_ * shieldPracticeDistance_);
        openingQteJustChimePlayed_ = false;
        SoundManager::GetInstance()->Play("EnemyShot");
    };

    if (openingQtePhase_ == OpeningQtePhase::ShieldPending) {
        if (railDistance_ >= stageRail_->GetMarkerDistance(StageRailMarker::ShieldPracticeArm)) {
            auto shooter = std::make_unique<OpeningQteEnemy>(
                stageRail_.get(), &railDistance_,
                kShieldQteEntryOffset,
                kShieldQteLocalOffset,
                0.0f, 0.0f, shieldCfg.entrySeconds);
            shooter->Initialize(enemyModel_);
            enemySpawner_.ConfigureEnemyAppearance(*shooter);
            openingQteFormationEnemies_.clear();
            openingQteFormationEnemies_.push_back(shooter.get());
            enemies_.push_back(std::move(shooter));

            openingQtePhase_ = OpeningQtePhase::ShieldEntry;
            openingQtePhaseSeconds_ = 0.0f;
            ClearOpeningQtePromptText();
            Logger::Log("[OpeningQTE] Shield QTE drone flying in from off-screen");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::ShieldEntry) {
        ClearOpeningQtePromptText();
        if (openingQtePhaseSeconds_ >= shieldCfg.entrySeconds) {
            spawnShieldOrb(shieldCfg.spawnDistance);
            openingQtePhase_ = OpeningQtePhase::ShieldIncoming;
            openingQtePhaseSeconds_ = 0.0f;
            player_->BlockFireUntilRelease();
            Logger::Log("[OpeningQTE] Shield QTE started");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::ShieldIncoming) {
        if (!shieldPracticeBullet_) {
            spawnShieldOrb(shieldCfg.spawnDistance);
        }

        const bool isInSlowZone = shieldPracticeDistance_ <= shieldCfg.slowDistance;
        const bool isHoldingShield = player_->IsShieldActive();
        if (isInSlowZone) {
            targetTimeScale = isHoldingShield ? shieldCfg.holdTimeScale : shieldCfg.slowTimeScale;
            targetVignette = isHoldingShield ? shieldCfg.vignetteStrength * kShieldQteHoldVignetteRatio : shieldCfg.vignetteStrength;
        }

        const Vector3 previousPos = shieldPracticeBullet_->GetPosition();
        shieldPracticeDistance_ -= shieldCfg.bulletSpeed * scaledDt;
        const Vector3 nextPos = player_->GetTranslate() + shieldPracticeDirection_ * shieldPracticeDistance_;
        const Vector3 movement = nextPos - previousPos;
        const Sphere bulletSphere{ previousPos, shieldPracticeBullet_->GetCollisionRadius() * kShieldQteBulletRadiusRatio };
        const SweepHit hit = CollisionManager::SweepSphere(bulletSphere, movement, player_->GetShieldCollisionSphere());

        if (isHoldingShield && (hit.isHit || shieldPracticeDistance_ <= kShieldQteDeflectDistance)) {
            const Vector3 impactPos = hit.isHit ? (previousPos + movement * hit.time) : nextPos;
            player_->OnShieldBulletHit(impactPos, movement, true);
            shieldPracticeBullet_.reset();
            for (BaseEnemy* drone : openingQteFormationEnemies_) {
                const bool isOwned = std::ranges::any_of(enemies_, [drone](const auto& owned) { return owned.get() == drone; });
                if (isOwned && drone && !drone->IsDead()) { drone->SetDead(true); }
            }
            openingQteFormationEnemies_.clear();

            openingQteHitstopSeconds_ = shieldCfg.hitstopSeconds;
            cameraShakeTime_ = kShieldQteShakeDuration;
            cameraShakeDuration_ = kShieldQteShakeDuration;
            cameraShakeStrength_ = kShieldQteShakeStrength;
            TriggerOpeningQteRumble(input, kShieldQteDeflectRumbleLeft, kShieldQteDeflectRumbleRight, kShieldQteDeflectRumbleSeconds);
            openingQteShieldHighlight_ = 1.0f;
            openingQtePhase_ = OpeningQtePhase::ShieldRelease;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Shield QTE deflect succeeded");
        } else if (shieldPracticeDistance_ <= kShieldQteMissDistance) {
            openingQteMissFlashSeconds_ = kShieldQteMissFlashSeconds;
            spawnShieldOrb(shieldCfg.spawnDistance * kShieldQteRetrySpawnDistanceRatio);
        } else {
            shieldPracticeBullet_->SetTranslate(nextPos);
            const float ringProgress = std::clamp(
                1.0f - (shieldPracticeDistance_ - kShieldQteRingImpactDistance) / (shieldCfg.slowDistance - kShieldQteRingImpactDistance), 0.0f, 1.0f);
            if (isInSlowZone && ringProgress >= kShieldQteJustProgressThreshold && !openingQteJustChimePlayed_) {
                openingQteJustChimePlayed_ = true;
                SoundManager::GetInstance()->Play("HomingLock");
                TriggerOpeningQteRumble(input, kShieldQteJustRumbleLeft, kShieldQteJustRumbleRight, kShieldQteJustRumbleSeconds);
            }

            if (const auto bulletUi = ProjectWorldToUi(nextPos, *camera_)) {
                EnsureOpeningQteUi();
                const Vector2 ringCenter = ClampUiPoint(*bulletUi, kShieldQteRingClampMargin, kShieldQteRingClampMargin);
                const float highlight = isHoldingShield ? 1.0f : (ringProgress >= kShieldQteJustProgressThreshold ? kShieldQteJustHighlight : 0.0f);
                openingQteRingSprite_->SetEffectStrength(kQteModeShieldRing);
                openingQteRingSprite_->SetSize(kQteShieldRingSize);
                openingQteRingSprite_->SetPosition(ringCenter);
                openingQteRingSprite_->SetEffectThreshold(isInSlowZone ? ringProgress : 0.0f);
                openingQteRingSprite_->SetEffectPhase(highlight);
                openingQteRingSprite_->SetColor({ 1.0f, 1.0f, 1.0f, isInSlowZone ? 1.0f : kShieldQtePreSlowRingAlpha });
                openingQteRingSprite_->Update();
                UpdateOpeningQteRingFeather(ringCenter, kShieldQteRingFeatherRadius,
                    isHoldingShield ? kShieldQteHoldFeatherTint : Vector4{ 1.0f, 1.0f, 1.0f, isInSlowZone ? kShieldQteSlowFeatherAlpha : kShieldQtePreSlowFeatherAlpha });
                isOpeningQteRingVisible_ = true;

                if (isInSlowZone) {
                    const bool useGamepad = input.IsUsingGamepad();
                    const std::string keyLabel = useGamepad ? "X" : "SHIFT";
                    const float shape = useGamepad ? kQteShapeGamepadCircle : kQteShapeKeycap;
                    const float actionMode = isHoldingShield ? kQteActionHold : kQteActionPress;
                    const Vector4 accent = isHoldingShield
                        ? qteColors.gold
                        : (openingQteMissFlashSeconds_ > 0.0f ? qteColors.danger : qteColors.cyan);
                    ShowOpeningQteKeycap(kPrimeQteCenter, keyLabel, "", actionMode, shape, accent);
                } else {
                    ClearOpeningQtePromptText();
                }
            }
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::ShieldRelease) {
        if (openingQteHitstopSeconds_ > 0.0f) {
            openingQteHitstopSeconds_ = (std::max)(0.0f, openingQteHitstopSeconds_ - unscaledDt);
            targetTimeScale = shieldCfg.hitstopTimeScale;
            openingQteShieldHighlight_ = 1.0f;
            ShowOpeningQteKeycap(kPrimeQteCenter, "", "", kQteActionClear, kQteShapeKeycap, qteColors.gold);
        } else if (!player_->IsShieldActive() || openingQtePhaseSeconds_ >= shieldCfg.releaseTimeoutSeconds) {
            SoundManager::GetInstance()->Play("HealPickup");
            TriggerOpeningQteRumble(input, kShieldQteReleaseRumbleLeft, kShieldQteReleaseRumbleRight, kShieldQteReleaseRumbleSeconds);
            openingQteShieldHighlight_ = 1.0f;
            openingQtePhase_ = OpeningQtePhase::ShieldSuccess;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Shield released -> recovery confirmed");
        } else {
            targetTimeScale = shieldCfg.releaseSlowTimeScale;
            targetVignette = kShieldQteReleaseVignette;
            openingQteShieldHighlight_ = kShieldQteReleaseHighlightBase +
                kShieldQteReleaseHighlightAmp * std::cos(openingQtePhaseSeconds_ * kShieldQteReleaseHighlightFreq);
            const bool useGamepad = input.IsUsingGamepad();
            const std::string keyLabel = useGamepad ? "X" : "SHIFT";
            const float shape = useGamepad ? kQteShapeGamepadCircle : kQteShapeKeycap;
            ShowOpeningQteKeycap(kPrimeQteCenter, keyLabel, "", kQteActionRelease, shape, qteColors.cyan);
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::ShieldSuccess) {
        const float fade = Easing::Clamp01(1.0f - openingQtePhaseSeconds_ / shieldCfg.successSeconds);
        openingQteShieldHighlight_ = fade;
        ShowOpeningQteKeycap(kPrimeQteCenter, "", "", kQteActionClear, kQteShapeKeycap, qteColors.gold);

        if (openingQtePhaseSeconds_ >= shieldCfg.successSeconds) {
            openingQtePhase_ = OpeningQtePhase::HomingPending;
            openingQtePhaseSeconds_ = 0.0f;
            ClearOpeningQtePromptText();
        }
    }
}

void GamePlayScene::UpdateOpeningQteHomingPhase(
    const Input& input,
    float& targetTimeScale,
    float& targetVignette)
{
    const auto& qteCfg = TutorialConfigLoader::Get().openingQte;
    const auto& homingCfg = qteCfg.homing;
    const auto& qteColors = qteCfg.colors;
    const Vector2 kPrimeQteCenter { static_cast<float>(WinApp::kClientWidth) * 0.5f, kQtePrimeCenterY };
    const float popScale = 1.0f + kQtePopScaleAmplitude * std::exp(-openingQtePhaseSeconds_ * kQtePopScaleDecayRate);

    if (openingQtePhase_ == OpeningQtePhase::HomingPending) {
        ClearOpeningQtePromptText();
        if (openingQtePhaseSeconds_ >= homingCfg.delaySeconds) {
            openingQteFormationEnemies_.clear();
            constexpr std::array<Vector3, kHomingQteFormationCount> kEntryOffsets {{
                { -165.0f, 62.0f, 98.0f },
                { -155.0f, 34.0f, 72.0f },
                {  155.0f, 34.0f, 72.0f },
                {  165.0f, 62.0f, 98.0f },
            }};
            const std::array<Vector3, kHomingQteFormationCount> formationOffsets {{
                { -kHomingQteFormationXOuter, kHomingQteFormationYOuter, homingCfg.formationForwardDistance },
                { -kHomingQteFormationXInner, kHomingQteFormationYInner, homingCfg.formationForwardDistance - kHomingQteFormationInnerZInset },
                {  kHomingQteFormationXInner, kHomingQteFormationYInner, homingCfg.formationForwardDistance - kHomingQteFormationInnerZInset },
                {  kHomingQteFormationXOuter, kHomingQteFormationYOuter, homingCfg.formationForwardDistance },
            }};
            const std::array<float, kHomingQteFormationCount> entryDelays {{
                0.00f, kHomingQteSecondWaveDelaySeconds, kHomingQteSecondWaveDelaySeconds, homingCfg.entryMaxStaggerSeconds
            }};
            for (size_t i = 0; i < kHomingQteFormationCount; ++i) {
                auto enemy = std::make_unique<OpeningQteEnemy>(
                    stageRail_.get(), &railDistance_,
                    kEntryOffsets[i], formationOffsets[i],
                    static_cast<float>(i) * kHomingQtePhaseStep,
                    entryDelays[i], homingCfg.entrySeconds);
                enemy->Initialize(enemyModel_);
                enemySpawner_.ConfigureEnemyAppearance(*enemy);
                openingQteFormationEnemies_.push_back(enemy.get());
                enemies_.push_back(std::move(enemy));
            }
            openingQtePhase_ = OpeningQtePhase::HomingEntry;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Homing formation flying in from off-screen");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::HomingEntry) {
        ClearOpeningQtePromptText();
        std::erase_if(openingQteFormationEnemies_, [this](BaseEnemy* ptr) {
            return ptr == nullptr ||
                std::ranges::none_of(enemies_, [ptr](const auto& owned) { return owned.get() == ptr; }) ||
                ptr->IsDead();
        });
        if (openingQteFormationEnemies_.empty()) {
            openingQtePhase_ = OpeningQtePhase::HomingClear;
            openingQtePhaseSeconds_ = 0.0f;
        } else if (openingQtePhaseSeconds_ >= homingCfg.entrySeconds + homingCfg.entryMaxStaggerSeconds) {
            player_->ResetHomingCooldown();
            openingQteFullLockChimePlayed_ = false;
            openingQtePreviousLockCount_ = 0;
            openingQteShotsBeforeLock_ = player_->GetShotsFired();
            openingQtePhase_ = player_->IsHomingMissileSelected()
                ? OpeningQtePhase::HomingLock
                : OpeningQtePhase::HomingSwitchWeapon;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Homing Missile QTE started");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::HomingSwitchWeapon ||
        openingQtePhase_ == OpeningQtePhase::HomingLock) {
        std::erase_if(openingQteFormationEnemies_, [this](BaseEnemy* ptr) {
            return ptr == nullptr ||
                std::ranges::none_of(enemies_, [ptr](const auto& owned) { return owned.get() == ptr; }) ||
                ptr->IsDead();
        });
        if (openingQteFormationEnemies_.empty()) {
            openingQtePhase_ = OpeningQtePhase::HomingClear;
            openingQtePhaseSeconds_ = 0.0f;
            return;
        }

        player_->ResetHomingCooldown();
        targetTimeScale = homingCfg.slowTimeScale;
        targetVignette = homingCfg.vignetteStrength;

        const Vector2 aimUi = ClampUiPoint(
            WinApp::GetInstance()->ClientToUi(player_->GetAimScreenPosition()), kHomingQteAimClampMargin, kHomingQteAimClampMargin);

        std::vector<Vector3> lockedPositions;
        player_->GetHomingLockPositions(lockedPositions);
        EnsureOpeningQteUi();
        for (size_t i = 0; i < openingQteFormationEnemies_.size() && i < openingQteTargetGuides_.size(); ++i) {
            const Vector3 enemyPos = openingQteFormationEnemies_[i]->GetPosition();
            const bool alreadyLocked = std::ranges::any_of(lockedPositions, [&](const Vector3& lockedPos) {
                const Vector3 diff = lockedPos - enemyPos;
                return Dot(diff, diff) < kHomingQteLockedDistanceSquared;
            });
            if (alreadyLocked) { continue; }
            if (const auto enemyUi = ProjectWorldToUi(enemyPos, *camera_)) {
                openingQteTargetGuides_[i]->SetEffectStrength(kQteModeTargetGuide);
                openingQteTargetGuides_[i]->SetPosition(*enemyUi);
                openingQteTargetGuides_[i]->SetColor(qteColors.homing);
                openingQteTargetGuides_[i]->Update();
                openingQteTargetGuideVisible_[i] = true;
            }
        }

        if (openingQtePhase_ == OpeningQtePhase::HomingSwitchWeapon) {
            if (player_->IsHomingMissileSelected()) {
                TriggerOpeningQteRumble(input, kHomingQteSwitchRumbleLeft, kHomingQteSwitchRumbleRight, kHomingQteSwitchRumbleSeconds);
                openingQtePhase_ = OpeningQtePhase::HomingLock;
                openingQtePhaseSeconds_ = 0.0f;
                openingQteShotsBeforeLock_ = player_->GetShotsFired();
            } else {
                openingQteRingSprite_->SetEffectStrength(kQteModeHomingRing);
                openingQteRingSprite_->SetSize(kQteSwitchRingSize);
                openingQteRingSprite_->SetPosition(aimUi);
                openingQteRingSprite_->SetEffectThreshold(0.0f);
                openingQteRingSprite_->SetEffectAmplitude(static_cast<float>(openingQteFormationEnemies_.size()));
                openingQteRingSprite_->SetEffectPhase(kHomingQteSwitchRingPhase);
                openingQteRingSprite_->SetColor({ 1.0f, 1.0f, 1.0f, kHomingQteSwitchRingAlpha });
                openingQteRingSprite_->Update();
                UpdateOpeningQteRingFeather(aimUi, kHomingQteSwitchRingFeatherRadius, kHomingQteSwitchRingFeatherTint);
                isOpeningQteRingVisible_ = true;

                const bool useGamepad = input.IsUsingGamepad();
                const float animTime = static_cast<float>(TimeManager::GetInstance()->GetUnscaledTotalTime());
                const float pulse = 0.5f + 0.5f * std::sin(animTime * kHomingQteSwitchPulseFreq);
                const Vector2 plateCenter = kPrimeQteCenter;
                const float plateWidth = kQteSwitchPlateSize.x * popScale;
                const float plateHeight = kQteSwitchPlateSize.y * popScale;
                openingQteSwitchPlateSprite_->SetEffectStrength(kQteModeSwitchPlate);
                openingQteSwitchPlateSprite_->SetSize({ plateWidth, plateHeight });
                openingQteSwitchPlateSprite_->SetPosition(plateCenter);
                openingQteSwitchPlateSprite_->SetColor(qteColors.homing);
                openingQteSwitchPlateSprite_->Update();

                const float wingAngle = kHomingQteSwitchWingBaseAngle + kHomingQteSwitchWingAmp * std::sin(animTime * kHomingQteSwitchWingFreq);
                const Vector2 wingSize { kQteSwitchWingFeatherSize.x * popScale, kQteSwitchWingFeatherSize.y * popScale };
                openingQteLeftFeatherSprite_->SetSize(wingSize);
                openingQteLeftFeatherSprite_->SetPosition({ plateCenter.x - plateWidth * kHomingQteSwitchWingOffsetRatio, plateCenter.y });
                openingQteLeftFeatherSprite_->SetRotation(wingAngle);
                openingQteLeftFeatherSprite_->SetColor(kHomingQteWingNeutralTint);
                openingQteLeftFeatherSprite_->Update();

                openingQteRightFeatherSprite_->SetSize(wingSize);
                openingQteRightFeatherSprite_->SetPosition({ plateCenter.x + plateWidth * kHomingQteSwitchWingOffsetRatio, plateCenter.y });
                openingQteRightFeatherSprite_->SetRotation(-wingAngle);
                openingQteRightFeatherSprite_->SetColor(kHomingQteWingNeutralTint);
                openingQteRightFeatherSprite_->Update();
                isOpeningQteFeathersVisible_ = true;

                if (useGamepad) {
                    ShowOpeningQteKeycap({ plateCenter.x, plateCenter.y + kHomingQteGamepadKeycapOffsetY }, "RB", "",
                        kQteActionSwitch, kQteShapeGamepadBumper, qteColors.cyan, false);
                } else {
                    ShowOpeningQteKeycap({ plateCenter.x, plateCenter.y + kHomingQteMouseKeycapOffsetY }, "", "",
                        kQteActionSwitch, kQteShapeMouseWheel, qteColors.cyan, false);
                }

                openingQteAssaultIconSprite_->SetSize({ kHomingQteAssaultPreviewSize * popScale, kHomingQteAssaultPreviewSize * popScale });
                openingQteAssaultIconSprite_->SetPosition({ plateCenter.x - kHomingQteWeaponPreviewOffsetX * popScale, plateCenter.y });
                openingQteAssaultIconSprite_->SetColor(kHomingQteAssaultPreviewColor);
                openingQteAssaultIconSprite_->Update();

                const float homingSize = (kHomingQteHomingPreviewBaseSize + pulse * kHomingQteHomingPreviewPulseSize) * popScale;
                openingQteHomingIconSprite_->SetSize({ homingSize, homingSize });
                openingQteHomingIconSprite_->SetPosition({ plateCenter.x + kHomingQteWeaponPreviewOffsetX * popScale, plateCenter.y });
                openingQteHomingIconSprite_->SetColor({
                    kHomingQteHomingPreviewRedBase + kHomingQteHomingPreviewRedPulse * pulse,
                    kHomingQteHomingPreviewGreenBase + kHomingQteHomingPreviewGreenPulse * pulse,
                    1.0f, 1.0f });
                openingQteHomingIconSprite_->Update();
                isOpeningQteWeaponPreviewVisible_ = true;
            }
            return;
        }

        // HomingLock
        if (!player_->IsHomingMissileSelected()) {
            openingQtePhase_ = OpeningQtePhase::HomingSwitchWeapon;
            openingQtePhaseSeconds_ = 0.0f;
            return;
        }

        const size_t targetCount = openingQteFormationEnemies_.size();
        const size_t lockedCount = (std::min)(lockedPositions.size(), targetCount);
        const bool isFullLock = targetCount > 0 && lockedCount >= targetCount;
        if (lockedCount > openingQtePreviousLockCount_) {
            TriggerOpeningQteRumble(input, kHomingQteLockTickRumbleLeft, kHomingQteLockTickRumbleRight, kHomingQteLockTickRumbleSeconds);
        }
        if (isFullLock && !openingQteFullLockChimePlayed_) {
            openingQteFullLockChimePlayed_ = true;
            SoundManager::GetInstance()->Play("HomingLock");
            TriggerOpeningQteRumble(input, kHomingQteFullLockRumbleLeft, kHomingQteFullLockRumbleRight, kHomingQteFullLockRumbleSeconds);
        } else if (!isFullLock) {
            openingQteFullLockChimePlayed_ = false;
        }

        const uint64_t currentShots = player_->GetShotsFired();
        const bool didFireHoming = currentShots > openingQteShotsBeforeLock_;
        if (didFireHoming && openingQtePreviousLockCount_ >= 1) {
            targetTimeScale = 1.0f;
            targetVignette = 0.0f;
            cameraShakeTime_ = kHomingQteBarrageShakeDuration;
            cameraShakeDuration_ = kHomingQteBarrageShakeDuration;
            cameraShakeStrength_ = kHomingQteBarrageShakeStrength;
            TriggerOpeningQteRumble(input, kHomingQteBarrageRumbleLeft, kHomingQteBarrageRumbleRight, kHomingQteBarrageRumbleSeconds);
            openingQtePhase_ = OpeningQtePhase::HomingBarrage;
            openingQtePhaseSeconds_ = 0.0f;
            ClearOpeningQtePromptText();
            Logger::Log("[OpeningQTE] Homing barrage launched");
            return;
        }

        openingQteShotsBeforeLock_ = currentShots;
        openingQtePreviousLockCount_ = lockedCount;

        const float progress = targetCount > 0
            ? static_cast<float>(lockedCount) / static_cast<float>(targetCount)
            : 1.0f;
        openingQteRingSprite_->SetEffectStrength(kQteModeHomingRing);
        openingQteRingSprite_->SetSize(kQteLockRingSize);
        openingQteRingSprite_->SetPosition(aimUi);
        openingQteRingSprite_->SetEffectThreshold(progress);
        openingQteRingSprite_->SetEffectAmplitude(static_cast<float>(targetCount));
        openingQteRingSprite_->SetEffectPhase(isFullLock ? 1.0f : 0.0f);
        openingQteRingSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
        openingQteRingSprite_->Update();
        UpdateOpeningQteRingFeather(aimUi, kHomingQteLockRingFeatherRadius,
            isFullLock ? kHomingQteFullLockFeatherTint : kHomingQteLockingFeatherTint);
        isOpeningQteRingVisible_ = true;

        const bool isFireHeld = input.IsKeyPressed(DIK_SPACE)
            || input.IsMousePressed(MouseButton::Left)
            || input.IsGamepadButtonPressed(XINPUT_GAMEPAD_A)
            || input.IsGamepadRightTriggerPressed();
        const bool useGamepad = input.IsUsingGamepad();
        const std::string keyLabel = useGamepad ? "RT" : "";
        const float shape = useGamepad ? kQteShapeGamepadTrigger : kQteShapeMouseLeftClick;
        const std::string counter = std::format("{}/{}", lockedCount, targetCount);
        if (isFullLock) {
            if (openingQteAimGuideLabelText_) {
                openingQteAimGuideLabelText_->SetText("");
                openingQteAimGuideLabelText_->Update();
            }
            ShowOpeningQteKeycap(kPrimeQteCenter, keyLabel, counter, kQteActionRelease, shape, qteColors.gold);
        } else {
            const float animTime = static_cast<float>(TimeManager::GetInstance()->GetUnscaledTotalTime());
            const float actionMode = isFireHeld ? kQteActionHold : kQteActionPress;
            const Vector2 fireCenter { kPrimeQteCenter.x - kHomingQteDualPromptOffsetX, kPrimeQteCenter.y };
            const Vector2 aimGuideCenter { kPrimeQteCenter.x + kHomingQteDualPromptOffsetX, kPrimeQteCenter.y };

            // 左側: 長押しボタン（RT / マウス左クリック）
            ShowOpeningQteKeycap(fireCenter, keyLabel, "", actionMode, shape, qteColors.cyan, false);

            // 右側: スティック / マウスを動かしてエイムするガイド
            const float guideSize = kQteAimGuideBaseSize * popScale;
            openingQteAimGuideSprite_->SetEffectStrength(kQteModeAimGuide);
            openingQteAimGuideSprite_->SetSize({ guideSize, guideSize });
            openingQteAimGuideSprite_->SetPosition(aimGuideCenter);
            openingQteAimGuideSprite_->SetColor(qteColors.cyan);
            openingQteAimGuideSprite_->SetEffectAmplitude(animTime);
            openingQteAimGuideSprite_->SetEffectSpeed(useGamepad ? 0.0f : 1.0f);
            openingQteAimGuideSprite_->SetEffectPhase(isFireHeld ? 1.0f : kHomingQteAimGuideIdlePhase);
            openingQteAimGuideSprite_->Update();
            isOpeningQteAimGuideVisible_ = true;

            if (openingQteAimGuideLabelText_) {
                if (useGamepad) {
                    const float stickOffsetX = std::sin(animTime * kHomingQteStickAnimFreqX) * kHomingQteStickAnimAmpX * popScale;
                    const float stickOffsetY = (kHomingQteStickAnimBaseY + std::sin(animTime * kHomingQteStickAnimFreqY) * kHomingQteStickAnimAmpY) * popScale;
                    openingQteAimGuideLabelText_->SetFontSize(kQteSubTextFontSize);
                    openingQteAimGuideLabelText_->SetColor(qteColors.text);
                    openingQteAimGuideLabelText_->SetText("L");
                    openingQteAimGuideLabelText_->SetPosition({
                        aimGuideCenter.x + stickOffsetX,
                        aimGuideCenter.y + stickOffsetY
                    });
                    openingQteAimGuideLabelText_->Update();
                } else {
                    openingQteAimGuideLabelText_->SetText("");
                    openingQteAimGuideLabelText_->Update();
                }
            }

            // 2つの操作アイコン全体を包むように左右外側へ羽根を配置
            const float wingAngle = kHomingQteSwitchWingBaseAngle + kHomingQteLockWingAmp * std::sin(animTime * kHomingQteSwitchWingFreq);
            const Vector2 wingSize { kQteWingFeatherSize.x * popScale, kQteWingFeatherSize.y * popScale };
            openingQteLeftFeatherSprite_->SetSize(wingSize);
            openingQteLeftFeatherSprite_->SetPosition({
                kPrimeQteCenter.x - kHomingQteDualWingOffsetX * popScale,
                kPrimeQteCenter.y + kHomingQteDualWingOffsetY });
            openingQteLeftFeatherSprite_->SetRotation(wingAngle);
            openingQteLeftFeatherSprite_->SetColor(kHomingQteWingNeutralTint);
            openingQteLeftFeatherSprite_->Update();

            openingQteRightFeatherSprite_->SetSize(wingSize);
            openingQteRightFeatherSprite_->SetPosition({
                kPrimeQteCenter.x + kHomingQteDualWingOffsetX * popScale,
                kPrimeQteCenter.y + kHomingQteDualWingOffsetY });
            openingQteRightFeatherSprite_->SetRotation(-wingAngle);
            openingQteRightFeatherSprite_->SetColor(kHomingQteWingNeutralTint);
            openingQteRightFeatherSprite_->Update();
            isOpeningQteFeathersVisible_ = true;

            // ロック数カウンターは2つの操作の中央下に表示
            if (openingQteSubText_) {
                openingQteSubText_->SetFontSize(kQteSubTextFontSize);
                openingQteSubText_->SetColor(qteColors.cyan);
                openingQteSubText_->SetText(counter);
                openingQteSubText_->SetPosition({ kPrimeQteCenter.x, kPrimeQteCenter.y + kQteLockCounterOffsetY });
                openingQteSubText_->Update();
            }
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::HomingBarrage) {
        std::erase_if(openingQteFormationEnemies_, [this](BaseEnemy* ptr) {
            return ptr == nullptr ||
                std::ranges::none_of(enemies_, [ptr](const auto& owned) { return owned.get() == ptr; }) ||
                ptr->IsDead();
        });
        if (openingQteFormationEnemies_.empty() || openingQtePhaseSeconds_ >= homingCfg.barrageTimeoutSeconds) {
            for (BaseEnemy* remaining : openingQteFormationEnemies_) {
                if (remaining && !remaining->IsDead()) { remaining->SetDead(true); }
            }
            openingQteFormationEnemies_.clear();
            openingQtePhase_ = OpeningQtePhase::HomingClear;
            openingQtePhaseSeconds_ = 0.0f;
            Logger::Log("[OpeningQTE] Homing Missile QTE cleared");
        }
        return;
    }

    if (openingQtePhase_ == OpeningQtePhase::HomingClear) {
        ShowOpeningQteKeycap(kPrimeQteCenter, "", "", kQteActionClear, kQteShapeKeycap, qteColors.gold);
        if (openingQtePhaseSeconds_ >= homingCfg.clearSeconds) {
            openingQtePhase_ = OpeningQtePhase::Completed;
            openingQtePhaseSeconds_ = 0.0f;
            ClearOpeningQtePromptText();
        }
    }
}

void GamePlayScene::UpdateOpeningQte(const Input& input)
{
    isOpeningQteRingVisible_ = false;
    isOpeningQteBadgeVisible_ = false;
    isOpeningQteFeathersVisible_ = false;
    isOpeningQteWeaponPreviewVisible_ = false;
    isOpeningQteAimGuideVisible_ = false;
    openingQteTargetGuideVisible_.fill(false);
    openingQteShieldHighlight_ = 0.0f;

    if (!isStageOpeningActive_ || IsConnectedTrainingActive() ||
        openingQtePhase_ == OpeningQtePhase::Inactive ||
        openingQtePhase_ == OpeningQtePhase::Completed ||
        debugCameraController_->GetDebugMode() ||
        player_ == nullptr || player_->IsDead()) {
        openingQteVignetteStrength_ = 0.0f;
        TimeManager::GetInstance()->SetTimeScale(1.0f);
        return;
    }

    const float unscaledDt = TimeManager::GetInstance()->GetUnscaledDeltaTime();
    const float scaledDt = TimeManager::GetInstance()->GetDeltaTime();
    openingQtePhaseSeconds_ += unscaledDt;
    openingQteMissFlashSeconds_ = (std::max)(0.0f, openingQteMissFlashSeconds_ - unscaledDt);

    float targetTimeScale = 1.0f;
    float targetVignette = 0.0f;

    switch (openingQtePhase_) {
    case OpeningQtePhase::ShieldPending:
    case OpeningQtePhase::ShieldEntry:
    case OpeningQtePhase::ShieldIncoming:
    case OpeningQtePhase::ShieldRelease:
    case OpeningQtePhase::ShieldSuccess:
        UpdateOpeningQteShieldPhase(input, unscaledDt, scaledDt, targetTimeScale, targetVignette);
        break;
    case OpeningQtePhase::HomingPending:
    case OpeningQtePhase::HomingEntry:
    case OpeningQtePhase::HomingSwitchWeapon:
    case OpeningQtePhase::HomingLock:
    case OpeningQtePhase::HomingBarrage:
    case OpeningQtePhase::HomingClear:
        UpdateOpeningQteHomingPhase(input, targetTimeScale, targetVignette);
        break;
    default:
        break;
    }

    // コントローラー振動の更新（QTEイベント中の触覚フィードバック）。
    if (openingQteRumbleRemainingSeconds_ > 0.0f) {
        openingQteRumbleRemainingSeconds_ = (std::max)(0.0f, openingQteRumbleRemainingSeconds_ - unscaledDt);
        if (openingQteRumbleRemainingSeconds_ > 0.0f && input.IsUsingGamepad()) {
            Input::GetInstance()->SetGamepadVibration(openingQteRumbleLeft_, openingQteRumbleRight_);
        } else {
            openingQteRumbleRemainingSeconds_ = 0.0f;
            Input::GetInstance()->StopGamepadVibration();
        }
    }

    // タイムスケールとビネットを滑らかに追従させる。
    const auto& shieldCfg = TutorialConfigLoader::Get().openingQte.shield;
    const float currentScale = TimeManager::GetInstance()->GetTimeScale();
    const float scaleRate = targetTimeScale < currentScale ? kQteTimeScaleSlowDownRate : kQteTimeScaleRecoverRate;
    const float nextScale = targetTimeScale == shieldCfg.hitstopTimeScale
        ? targetTimeScale
        : currentScale + (targetTimeScale - currentScale) * Easing::Clamp01(unscaledDt * scaleRate);
    TimeManager::GetInstance()->SetTimeScale(nextScale);

    openingQteVignetteStrength_ += (targetVignette - openingQteVignetteStrength_) *
        Easing::Clamp01(unscaledDt * kQteVignetteFollowRate);
    if (openingQteVignetteStrength_ < kQteVignetteMinThreshold) { openingQteVignetteStrength_ = 0.0f; }
}

void GamePlayScene::DrawOpeningQteSprites() const
{
    if (!IsOpeningQteRunning()) { return; }
    for (size_t i = 0; i < openingQteTargetGuides_.size(); ++i) {
        if (openingQteTargetGuideVisible_[i] && openingQteTargetGuides_[i]) {
            openingQteTargetGuides_[i]->Draw();
        }
    }
    if (isOpeningQteRingVisible_ && openingQteRingSprite_) {
        openingQteRingSprite_->Draw();
        if (openingQteRingFeatherSprite_) {
            openingQteRingFeatherSprite_->Draw();
        }
    }
    if (isOpeningQteFeathersVisible_) {
        if (openingQteLeftFeatherSprite_) { openingQteLeftFeatherSprite_->Draw(); }
        if (openingQteRightFeatherSprite_) { openingQteRightFeatherSprite_->Draw(); }
    }
    if (isOpeningQteWeaponPreviewVisible_ && openingQteSwitchPlateSprite_) {
        openingQteSwitchPlateSprite_->Draw();
    }
    if (isOpeningQteBadgeVisible_ && openingQteBadgeSprite_) {
        openingQteBadgeSprite_->Draw();
    }
    if (isOpeningQteAimGuideVisible_ && openingQteAimGuideSprite_) {
        openingQteAimGuideSprite_->Draw();
    }
    if (isOpeningQteWeaponPreviewVisible_) {
        if (openingQteAssaultIconSprite_) { openingQteAssaultIconSprite_->Draw(); }
        if (openingQteHomingIconSprite_) { openingQteHomingIconSprite_->Draw(); }
    }
}

void GamePlayScene::DrawOpeningQteText() const
{
    if (!IsOpeningQteRunning()) { return; }
    if (openingQtePromptText_) { openingQtePromptText_->Draw(); }
    if (openingQteSubText_) { openingQteSubText_->Draw(); }
    if (isOpeningQteAimGuideVisible_ && openingQteAimGuideLabelText_) { openingQteAimGuideLabelText_->Draw(); }
}

// 接続済み訓練形状を描画する。
bool GamePlayScene::ShouldDrawLevelObject(const Object3d& object) const
{
    if (!IsConnectedTrainingActive()) { return true; }
    // 裂け目が開く間は、訓練室に張り出さない本編の地形だけを奥に描く。
    return trainingRiftOpeningSeconds_ > 0.0f &&
        object.IsModelBeyondPlane(trainingGatePose_.position, trainingGatePose_.forward);
}

void GamePlayScene::DrawConnectedTrainingGeometry()
{
    // 通過後も、追従カメラが出口の外へ出るまで訓練室を描画する。
    if (!IsConnectedTrainingActive() && railDistance_ >= TutorialConfigLoader::Get().trainingFlow.retireGeometryDistance) {
        return;
    }
    for (const auto& object : connectedTrainingObjects_) {
        object->Draw();
    }
}
