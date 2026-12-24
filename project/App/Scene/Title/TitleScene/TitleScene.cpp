#include "Engine/Math/Bezier.h"
#include "Engine/Math/Easing.h"
#include "Engine/Debug/Profiler/StartupTiming.h"
#include "Engine/Debug/Profiler/FpsMonitor.h"
// タイトルの基地背景・ステージ選択・設定画面と、各画面をつなぐカメラ演出を扱う。
#include "App/Scene/Title/TitleScene/TitleScene.h"
#include "App/Scene/Title/Base/TitleStateFactory.h"
#include "App/Game/Config/TitleConfigLoader.h"
#include "App/Game/Config/AudioConfigLoader.h"

#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/2D/Text/Text.h"
#include "Engine/2D/Text/TextRenderer.h"
#include "Engine/3D/Object3d.h"
#include "Engine/3D/OceanSurface.h"
#include "Engine/Camera/Camera.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Input/Input.h"
#include "Engine/Light/LightManager.h"
#include "Engine/PostEffect/Volumetric/FogVolumeManager.h"
#include "Engine/Time/TimeManager.h"
#include "Engine/audio/SoundManager.h"
#include "App/Game/Stage/StageCatalog.h"
#include "App/Game/Config/VisualPresetLibrary.h"
#include "App/Scene/Common/SceneManager.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <iterator>
#include <numbers>

namespace {
// Named tuning values; keep literals and their types unchanged.
constexpr Vector4 kInitializeInterfaceAtmosphereTintColor = { 0.02f, 0.055f, 0.12f, 0.18f };
constexpr Vector2 kInitializeInterfaceLogoTextPosition = { 84.0f, 92.0f };
constexpr Vector4 kInitializeInterfaceLogoTextColor = { 0.88f, 0.97f, 1.0f, 1.0f };
constexpr Vector2 kInitializeInterfaceLogoTextShadowOffset = { 8.0f, 8.0f };
constexpr Vector2 kInitializeInterfacePushToStartTextPosition = { 88.0f, 550.0f };
constexpr Vector4 kInitializeStageSelectionStagePanelColor = { 0.008f, 0.026f, 0.055f, 0.0f };
constexpr Vector4 kInitializeStageSelectionFrozenFogOverlayColor = { 0.72f, 0.90f, 1.0f, 0.0f };
constexpr Vector4 kInitializeStageSelectionStageHeaderTextColor = { 0.20f, 0.90f, 1.0f, 0.0f };
constexpr Vector4 kInitializeStageSelectionStageNameTextColor = { 1.0f, 0.78f, 0.22f, 0.0f };
constexpr Vector4 kInitializeStageSelectionStageDescriptionTextColor = { 0.82f, 0.92f, 1.0f, 0.0f };
constexpr Vector4 kInitializeStageSelectionStagePageTextColor = { 0.36f, 0.88f, 1.0f, 0.0f };
constexpr Vector4 kInitializeStageSelectionStageControlsTextColor = { 0.70f, 0.88f, 0.96f, 0.0f };
constexpr Vector2 kInitializeTutorialAnimationSimulationTextPosition = { 640.0f, 560.0f };
constexpr Vector3 kInitializeFogPresetParametersColor = { 0.68f, 0.60f, 0.50f };
constexpr Vector4 kTitleClearColor = { 0.16f, 0.29f, 0.46f, 1.0f };
constexpr Vector3 kHangarFogColor = Vector3 { 0.68f, 0.60f, 0.50f };
constexpr Vector3 kFrozenFogColor = Vector3 { 0.58f, 0.80f, 0.96f };
constexpr Vector3 kHangarSunDirection = { -0.55f, -0.70f, 0.45f };
constexpr float kHangarFirstPathEnd = 0.52f;
constexpr float kHangarSecondPathEnd = 0.78f;
constexpr float kHangarFinalControlAY = 8.31f;
constexpr float kHangarFinalControlAZ = 11.23f;
constexpr float kHangarFinalControlBY = 7.9f;
constexpr float kHangarFinalControlBZMagnitude = 8.0f;
constexpr float kHangarTargetTransitionStart = 0.78f;
constexpr float kHangarTargetBlendStart = 0.78f;
constexpr float kHangarTargetBlendDuration = 0.22f;
constexpr float kInitializeFogPresetParametersNoiseScaleDefault = 0.025f;
constexpr float kDistanceFogStart = 300.0f;
constexpr float kDistanceFogEnd = 1100.0f;
constexpr float kDistanceFogPower = 1.4f;
constexpr float kFloorFogEdgeSoftness = 3.0f;
constexpr float kRoomImpactOscillationHalfCycles = 3.0f;
constexpr float kLogoOutlineWidth = 2.0f;

constexpr float kStageNameMaxWidth = 640.0f;
constexpr float kStageDescriptionMaxWidth = 610.0f;
constexpr float kUpdateStageRoomObjectGroupPositionXMultiplier = 0.75f;
constexpr float kUpdateStageRoomObjectGroupPositionYMultiplier = 0.42f;
constexpr float kUpdateStageRoomObjectGroupRotationZMultiplier = 0.055f;
constexpr float kUpdateTutorialStartPresentationAircraftColorRed = 0.6f;
constexpr float kUpdateTutorialStartPresentationAircraftColorBlue = 0.5f;
constexpr float kSimulationScanStartYMagnitude = 10.0f;
constexpr float kSimulationScanTravelDistance = 740.0f;
constexpr float kUpdateTutorialStartPresentationSimulationScanColorRed = 0.10f;
constexpr float kUpdateTutorialStartPresentationSimulationScanColorGreen = 0.85f;
constexpr float kUpdateTutorialStartPresentationSimulationScanColorAlpha = 0.75f;
constexpr float kUpdateTutorialStartPresentationSimulationTintColorRed = 0.015f;
constexpr float kUpdateTutorialStartPresentationSimulationTintColorGreen = 0.02f;
constexpr float kUpdateTutorialStartPresentationSimulationTintColorBlue = 0.04f;
constexpr float kSimulationTintFadeStart = 0.30f;
constexpr float kSimulationTintFadeDuration = 0.70f;
constexpr float kUpdateTutorialStartPresentationSimulationTextColorRed = 0.35f;
constexpr float kUpdateTutorialStartPresentationSimulationTextColorGreen = 0.90f;
constexpr float kUpdateTutorialStartPresentationSimulationTextColorAlpha = 0.25f;
constexpr float kUpdateInterfaceFrozenFogOverlayColorRed = 0.72f;
constexpr float kUpdateInterfaceFrozenFogOverlayColorGreen = 0.90f;
constexpr float kUpdateInterfaceStageTitleExitDivisor = 0.35f;
constexpr float kUpdateInterfaceLogoTextPositionX = 84.0f;
constexpr float kUpdateInterfaceLogoTextPositionY = 92.0f;
constexpr float kUpdateInterfaceLogoTextColorRed = 0.88f;
constexpr float kUpdateInterfaceLogoTextColorGreen = 0.97f;
constexpr float kLogoShadowAlpha = 0.6f;
constexpr float kStartPromptBaseX = 88.0f;
constexpr float kStartPromptExitOffsetScale = 1.18f;
constexpr float kStartPromptY = 550.0f;
constexpr float kUpdateInterfacePushToStartTextColorRed = 0.78f;
constexpr float kUpdateInterfacePushToStartTextColorGreen = 0.94f;
constexpr float kUpdateInterfaceStagePanelPositionX = 640.0f;
constexpr float kUpdateInterfaceProgressThreshold = 0.46f;
constexpr float kUpdateInterfaceRoomUiOffsetMultiplier = 260.0f;
constexpr float kUpdateInterfaceStagePanelRotationMultiplier = 0.025f;
constexpr float kUpdateInterfaceStagePanelColorRed = 0.008f;
constexpr float kUpdateInterfaceStagePanelColorGreen = 0.026f;
constexpr float kUpdateInterfaceStagePanelColorBlue = 0.055f;
constexpr float kUpdateInterfaceStagePanelColorAlpha = 0.80f;
constexpr float kUpdateInterfaceStageHeaderTextPositionX = 640.0f;
constexpr float kUpdateInterfaceStageHeaderTextPositionY = 10.0f;
constexpr float kUpdateInterfaceStageHeaderTextColorRed = 0.20f;
constexpr float kUpdateInterfaceStageHeaderTextColorGreen = 0.90f;
constexpr float kUpdateInterfaceStageNameTextPositionX = 640.0f;
constexpr float kUpdateInterfaceStageNameTextPositionY = 40.0f;
constexpr float kUpdateInterfaceStageNameTextColorGreen = 0.78f;
constexpr float kUpdateInterfaceStageNameTextColorBlue = 0.22f;
constexpr float kStageDescriptionBaseX = 640.0f;
constexpr float kStageDescriptionSlideScale = 1.08f;
constexpr float kStageDescriptionOffsetY = 88.0f;
constexpr float kUpdateInterfaceStageDescriptionTextColorRed = 0.82f;
constexpr float kUpdateInterfaceStageDescriptionTextColorGreen = 0.92f;
constexpr float kStagePageBaseX = 640.0f;
constexpr float kStagePageSlideScale = 0.84f;
constexpr float kStagePageOffsetY = 154.0f;
constexpr float kUpdateInterfaceStagePageTextColorRed = 0.36f;
constexpr float kUpdateInterfaceStagePageTextColorGreen = 0.88f;
constexpr float kUpdateInterfaceStageControlsTextPositionX = 640.0f;
constexpr float kUpdateInterfaceStageControlsTextPositionY = 194.0f;
constexpr float kUpdateInterfaceStageControlsTextColorRed = 0.70f;
constexpr float kUpdateInterfaceStageControlsTextColorGreen = 0.88f;
constexpr float kUpdateInterfaceStageControlsTextColorBlue = 0.96f;
constexpr float kShadowDistance = 240.0f;
constexpr float kHangarSunIntensity = 0.95f;
constexpr float kUpdateSceneLightingLightsSpotLightColorGreen = 0.72f;
constexpr float kHangarWindowLightGreen = 0.86f;
constexpr float kFrozenWindowLightGreen = 0.88f;
constexpr float kHangarWindowLightBlue = 0.65f;
}

namespace {
constexpr const char* kWhiteTexture = "resources/Textures/white.png";
constexpr const char* kDefaultFont =
    "resources/Fonts/KurobaraGothic/kurobara-gothic-heavy.ttf";
constexpr const char* kLaunchBase = "Environment/LaunchBase/";
constexpr const char* kOceanEnvironment = "Environment/Ocean/";
constexpr const char* kAircraftModel =
    "Characters/Player/AirPlane/AirPlane.obj";

constexpr float kStageRoomTransitionDuration = 0.72f;

const Vector3 kOverviewEye = { 92.0f, 82.0f, -118.0f };
const Vector3 kOverviewTarget = { 0.0f, 8.0f, -30.0f };
// 俯瞰位置は格納庫の背面側にあるため、右外周を大きく回って
// 滑走路側の正面入口へ向かう。
const Vector3 kHangarOrbitFirstControlA = { 170.0f, 70.0f, -90.0f };
const Vector3 kHangarOrbitFirstControlB = { 170.0f, 38.0f, 10.0f };
const Vector3 kHangarOrbitMidEye = { 110.0f, 24.0f, 48.0f };
const Vector3 kHangarOrbitSecondControlA = { 80.0f, 17.0f, 67.0f };
const Vector3 kHangarOrbitSecondControlB = { 0.0f, 12.0f, 26.0f };
const Vector3 kHangarOpeningEye = { 0.0f, 10.0f, 18.0f };
const Vector3 kHangarFocusTarget = { 0.0f, 8.0f, -30.0f };
const Vector3 kStageEntryEye = { 0.0f, 7.5f, -10.0f };
const Vector3 kStageEntryTarget = { 0.0f, 7.0f, -45.0f };
const Vector3 kStageConfirmEye = { 0.0f, 7.0f, -27.0f };
const Vector3 kStageConfirmTarget = { 0.0f, 7.0f, -48.0f };
const Vector3 kSettingsEye = { -78.0f, 34.0f, -58.0f };
const Vector3 kSettingsTarget = { -24.0f, 3.0f, -4.0f };

// カメラ・ライト・フォグ・シャドウ基本定数
constexpr float kDefaultCameraFovY = 0.64f;
constexpr float kCameraFarClip = 3000.0f;
constexpr float kHangarSecondPathSpan = kHangarSecondPathEnd - kHangarFirstPathEnd;
constexpr float kHangarFinalPathSpan = 1.0f - kHangarSecondPathEnd;
constexpr Vector4 kWindowSpotLightColor { 1.0f, 0.86f, 0.65f, 1.0f };
constexpr Vector3 kWindowSpotLightPosition { 14.0f, 22.0f, 4.0f };
constexpr Vector3 kWindowSpotLightDirection { -0.30f, -0.28f, -0.91f };
constexpr float kWindowSpotLightIntensity = 5.0f;
constexpr float kWindowSpotLightDistance = 100.0f;
constexpr float kWindowSpotLightCosAngle = 0.97f;
constexpr float kWindowSpotLightCosFalloffStart = 0.99f;
constexpr Vector3 kFloorFogCenter { 0.0f, 1.0f, -30.0f };
constexpr Vector3 kFloorFogHalfExtents { 45.0f, 5.0f, 70.0f };
constexpr float kFloorFogBaseDensity = 0.0015f;
constexpr float kFloorFogFrozenDensity = 0.006f;
constexpr Vector3 kWindowFogCenter { 0.0f, 10.0f, -22.0f };
constexpr Vector3 kWindowFogHalfExtents { 18.0f, 10.0f, 26.0f };
constexpr float kWindowFogBaseDensity = 0.0015f;
constexpr float kWindowFogFrozenDensity = 0.0025f;
constexpr float kWindowFogEdgeSoftness = 5.0f;
constexpr float kShadowCasterMargin = 180.0f;
constexpr float kShadowStrength = 0.70f;
constexpr float kShadowNormalBias = 0.12f;
constexpr Vector3 kHangarSunBaseColor { 0.98f, 0.80f, 0.64f };
constexpr Vector3 kHangarAmbientBaseColor { 0.34f, 0.42f, 0.56f };
constexpr float kHangarAmbientBaseIntensity = 0.32f;
constexpr float kFrozenAmbientIntensity = 0.28f;
constexpr Vector3 kHangarSceneFogColor { 0.22f, 0.38f, 0.54f };
constexpr Vector3 kFrozenSceneFogColor { 0.58f, 0.80f, 0.96f };

// UIサイズ・フォントサイズ・演出タイムライン定数
constexpr Vector2 kFullScreenSize { 1280.0f, 720.0f };
constexpr float kLogoFontSize = 70.0f;
constexpr float kPushToStartFontSize = 26.0f;
constexpr Vector2 kStagePanelSize { 720.0f, 240.0f };
constexpr float kStageHeaderFontSize = 22.0f;
constexpr float kStageNameFontSize = 36.0f;
constexpr float kStageDescriptionFontSize = 16.0f;
constexpr float kStageDescriptionLineSpacing = 4.0f;
constexpr float kStagePageFontSize = 20.0f;
constexpr float kStageControlsFontSize = 17.0f;
constexpr float kSimulationScanThickness = 3.0f;
constexpr float kSimulationTextFontSize = 26.0f;
constexpr float kMaxUpdateDeltaSeconds = 1.0f / 20.0f;

// ステージルーム切替・バネ揺れ・カメラ演出定数
constexpr float kRoomSettleMinSpan = 0.01f;
constexpr float kRoomSpringHalfCycles = 5.0f;
constexpr float kRoomSpringDecayRate = 4.2f;
constexpr float kRoomOutgoingEndProgress = 0.46f;
constexpr float kRoomIncomingStartProgress = 0.32f;
constexpr float kRoomIncomingDurationProgress = 0.52f;
constexpr float kRoomSlideDistance = 62.0f;
constexpr float kRoomFrozenEnterStartProgress = 0.18f;
constexpr float kRoomFrozenEnterSpanProgress = 0.62f;
constexpr float kRoomFrozenLeaveEndProgress = 0.52f;
constexpr float kRoomOutgoingVisibleEndProgress = 0.56f;
constexpr float kRoomIncomingVisibleStartProgress = 0.30f;
constexpr Vector3 kSimulationCameraControlA { 120.0f, 45.0f, 38.0f };
constexpr Vector3 kSimulationCameraControlB { 28.0f, 15.0f, 30.0f };
constexpr Vector3 kSimulationCameraEndEye { 10.0f, 8.0f, 14.0f };
constexpr Vector3 kSimulationCameraEndTarget { 0.0f, 3.0f, -5.0f };
constexpr float kSimulationFovZoomAmount = 0.10f;
constexpr float kSimulationScanStartProgress = 0.15f;
constexpr float kSimulationScanSpanProgress = 0.65f;
constexpr float kStageCameraBreatheFreq = 1.3f;
constexpr float kStageCameraBreatheAmp = 0.08f;
constexpr float kRoomImpactStartProgress = 0.80f;
constexpr float kRoomImpactSpanProgress = 0.20f;
constexpr float kRoomImpactEnvelopeDecay = 0.35f;
constexpr float kRoomImpactShakeCyclesX = 4.0f;
constexpr float kRoomImpactShakeAmpX = 0.24f;
constexpr float kRoomImpactShakeCyclesY = 5.0f;
constexpr float kRoomImpactShakePhaseY = 0.8f;
constexpr float kRoomImpactShakeAmpY = 0.11f;
constexpr float kRoomImpactTargetFollowX = 0.32f;
constexpr float kRoomImpactTargetFollowY = 0.18f;
constexpr float kStageConfirmFovZoomAmount = 0.08f;
constexpr float kSettingsCameraWhipEyeX = 10.0f;
constexpr float kSettingsCameraWhipTargetX = 6.0f;

// インターフェース遷移定数
constexpr float kStageEnterUiStartProgress = 0.74f;
constexpr float kStageEnterUiSpanProgress = 0.26f;
constexpr float kStageEnterTitleExitEndProgress = 0.22f;
constexpr float kStageLeaveUiEndProgress = 0.35f;
constexpr float kStageLeaveTitleReturnStartProgress = 0.55f;
constexpr float kStageLeaveTitleReturnSpanProgress = 0.45f;
constexpr float kTitleExitSlideOffsetX = -520.0f;
constexpr float kLogoExitRotationRadians = -0.035f;
constexpr float kPromptBlinkBaseAlpha = 0.58f;
constexpr float kPromptBlinkAmpAlpha = 0.42f;
constexpr float kPromptBlinkFreq = 3.2f;
constexpr float kFrozenFogPulseBase = 0.045f;
constexpr float kFrozenFogPulseAmp = 0.012f;
constexpr float kFrozenFogPulseFreq = 0.85f;
constexpr float kStagePanelHiddenY = 790.0f;
constexpr float kStagePanelVisibleY = 558.0f;
constexpr float kRoomPanelKickAmpRadians = 0.012f;
constexpr float kRoomUiEnterSpanProgress = 0.54f;
constexpr float kStageTextTopOffsetFromPanel = 112.0f;

// 格納庫目の経路を評価する。
Vector3 EvaluateHangarEyePath(float pathTime)
{
    pathTime = std::clamp(pathTime, 0.0f, 1.0f);
    if (pathTime < kHangarFirstPathEnd) {
        const float localTime = pathTime / kHangarFirstPathEnd;
        return CubicBezier(
            kOverviewEye,
            kHangarOrbitFirstControlA,
            kHangarOrbitFirstControlB,
            kHangarOrbitMidEye,
            localTime);
    }
    if (pathTime < kHangarSecondPathEnd) {
        const float localTime = (pathTime - kHangarFirstPathEnd) / kHangarSecondPathSpan;
        return CubicBezier(
            kHangarOrbitMidEye,
            kHangarOrbitSecondControlA,
            kHangarOrbitSecondControlB,
            kHangarOpeningEye,
            localTime);
    }

    const float localTime = (pathTime - kHangarSecondPathEnd) / kHangarFinalPathSpan;
    return CubicBezier(
        kHangarOpeningEye,
        { 0.0f, kHangarFinalControlAY, kHangarFinalControlAZ },
        { 0.0f, kHangarFinalControlBY, -kHangarFinalControlBZMagnitude },
        kStageEntryEye,
        localTime);
}

// 格納庫の対象の経路を評価する。
Vector3 EvaluateHangarTargetPath(float pathTime)
{
    // 外周では格納庫中央を見続け、正面に揃ってから奥へ視線を送る。
    if (pathTime <= kHangarTargetTransitionStart) {
        return kHangarFocusTarget;
    }
    float localTime = std::clamp(
        (pathTime - kHangarTargetBlendStart) / kHangarTargetBlendDuration, 0.0f, 1.0f);
    localTime = Easing::SmoothStep(localTime);
    return Lerp(kHangarFocusTarget, kStageEntryTarget, localTime);
}

// 格納庫の経路の時間別の距離を探す。
float FindHangarPathTimeByDistance(float distanceProgress)
{
    constexpr int kSampleCount = 128;
    distanceProgress = std::clamp(distanceProgress, 0.0f, 1.0f);

    float totalLength = 0.0f;
    Vector3 previous = EvaluateHangarEyePath(0.0f);
    for (int index = 1; index <= kSampleCount; ++index) {
        const float time = static_cast<float>(index) / kSampleCount;
        const Vector3 current = EvaluateHangarEyePath(time);
        const Vector3 delta = current - previous;
        totalLength += Vector3Length(delta);
        previous = current;
    }

    const float targetLength = totalLength * distanceProgress;
    float accumulated = 0.0f;
    previous = EvaluateHangarEyePath(0.0f);
    for (int index = 1; index <= kSampleCount; ++index) {
        const float currentTime = static_cast<float>(index) / kSampleCount;
        const Vector3 current = EvaluateHangarEyePath(currentTime);
        const Vector3 delta = current - previous;
        const float segmentLength = Vector3Length(delta);
        if (accumulated + segmentLength >= targetLength) {
            constexpr float kSegmentLengthEpsilon = 0.0001f;
            float segmentProgress = 0.0f;
            if (segmentLength > kSegmentLengthEpsilon) {
                segmentProgress = (targetLength - accumulated) / segmentLength;
            }
            const float previousTime =
                static_cast<float>(index - 1) / kSampleCount;
            return previousTime +
                (currentTime - previousTime) * segmentProgress;
        }
        accumulated += segmentLength;
        previous = current;
    }
    return 1.0f;
}
}

bool TitleScene::hasStartedTutorial_ = false;

TitleScene::TitleScene(Entry entry) : entry_(entry) {}
TitleScene::~TitleScene() = default;

// タイトルの背景・UI・ステージ情報を準備し、入場時の表示状態を選ぶ。
void TitleScene::Initialize()
{
    StartupTimingScope startupScope("Title.Total");
    TitleConfigLoader::Reload();
    Renderer* renderer = SceneManager::GetInstance()->GetRenderer();
    if (renderer != nullptr) {
        renderer->SetTemporalAntiAliasing(true, false);
    }
    {
        StartupTimingScope audioScope("Title.AudioRegistration");
        AudioConfigLoader::Reload();
        RegisterAudioSoundGroup("Title");
        PlayAudioBgm("Title");
    }

    DirectXCommon* dxCommon = DirectXCommon::GetInstance();
    Object3dManager::GetInstance()->Initialize(dxCommon);
    {
        StartupTimingScope lightScope("Title.Lighting");
        LightManager::GetInstance()->Initialize(dxCommon);
    }

    camera_ = std::make_unique<Camera>();
    camera_->Initialize();
    camera_->SetFovY(kDefaultCameraFovY);
    camera_->SetFarClip(kCameraFarClip);
    camera_->LookAt(kOverviewEye, kOverviewTarget);
    camera_->Update();
    Object3dManager::GetInstance()->SetDefaultCamera(camera_.get());

    InitializeLaunchBase();
    // Light enters the open upper frame and falls diagonally across the hangar.
    LightManager* lights = LightManager::GetInstance();
    windowLightHandle_ = lights->AddSpotLight(
        kWindowSpotLightColor, kWindowSpotLightPosition,
        kWindowSpotLightDirection, kWindowSpotLightIntensity, kWindowSpotLightDistance, 1.0f, kWindowSpotLightCosAngle);
    lights->SetSpotLightCosFalloffStart(windowLightHandle_, kWindowSpotLightCosFalloffStart);
    lights->SetSpotLightShadowEnabled(windowLightHandle_, true);
    lights->SetSpotLightVolumetricEnabled(windowLightHandle_, true);
    InitializeInterface();
    InitializeStageSelection();
    ChangeState(ViewState::Title);
    if (entry_ == Entry::StageSelect) {
        ChangeState(ViewState::StageSelect);
        UpdateStageSelection(0.0f);
    }
    UpdateInterface(0.0f);

    if (FogVolumeManager* fogVolumeManager = SceneManager::GetInstance()->GetFogVolumeManager()) {
        FogPreset fogPreset;
        fogPreset.parameters.isEnabled = true;
        fogPreset.parameters.color = kInitializeFogPresetParametersColor;
        fogPreset.parameters.noiseScale = kInitializeFogPresetParametersNoiseScaleDefault;
        FogVolumeSettings& floorFog = fogPreset.volumes[0];
        floorFog.isEnabled = true;
        floorFog.shape = FogVolumeShape::Box;
        floorFog.center = kFloorFogCenter;
        floorFog.halfExtents = kFloorFogHalfExtents;
        floorFog.density = kFloorFogBaseDensity;
        floorFog.edgeSoftness = kFloorFogEdgeSoftness;
        FogVolumeSettings& windowFog = fogPreset.volumes[1];
        windowFog.isEnabled = true;
        windowFog.shape = FogVolumeShape::Box;
        windowFog.center = kWindowFogCenter;
        windowFog.halfExtents = kWindowFogHalfExtents;
        windowFog.density = kWindowFogBaseDensity;
        windowFog.edgeSoftness = kWindowFogEdgeSoftness;
        fogVolumeManager->ApplyPreset(fogPreset);
    }

    UpdateSceneLighting();

    SceneManager::GetInstance()->SetSceneClearColor(
        kTitleClearColor);
    SceneManager::GetInstance()->SetSceneDistanceFog({ kDistanceFogStart, kDistanceFogEnd, 1.0f, kDistanceFogPower });
    SceneManager::GetInstance()->SetPostEffectType(PostEffectType::Copy);
}

// 基地の共通背景として使うモデルを生成し、位置・向き・大きさを設定する。
Object3d* TitleScene::AddBaseObject(
    const std::string& modelPath,
    const Vector3& position,
    const Vector3& scale,
    const Vector3& rotation)
{
    const char* categoryName = "Title.OtherBaseObjects";
    if (modelPath.starts_with(kLaunchBase)) {
        categoryName = "Title.LaunchBaseObjects";
    } else if (modelPath.starts_with(kOceanEnvironment)) {
        categoryName = "Title.OceanBackgroundObjects";
    }
    StartupTimingScope startupScope(categoryName);
    auto object = std::make_unique<Object3d>();
    object->Initialize(Object3dManager::GetInstance());
    object->SetModel(ModelManager::GetInstance()->Load(modelPath));
    object->SetCamera(camera_.get());
    object->SetTranslate(position);
    object->SetScale(scale);
    object->SetRotate(rotation);
    object->SetEnableLighting(true);
    object->SetMaterial("resources/Shaders/3D/Object3D/ShadowToon");
    object->SetCastShadow(true);
    if (modelPath.ends_with("deck_tile.obj")) { object->SetCastShadow(false); }
    object->SetReceiveShadow(true);
    object->Update();
    Object3d* result = object.get();
    baseObjects_.push_back(std::move(object));
    return result;
}

// ステージ紹介用の部屋にモデルを追加し、遷移中の配置情報も保存する。
Object3d* TitleScene::AddStageRoomObject(
    std::vector<StageRoomObject>& roomObjects,
    const std::string& modelPath,
    const Vector3& position,
    const Vector3& scale,
    const Vector3& rotation,
    float motionScale,
    float delay)
{
    StartupTimingScope startupScope("Title.StageRoomObjects");
    constexpr float kRoomObjectScale = 0.82f;
    constexpr float kRoomPositionSpread = 0.86f;
    constexpr float kRoomCenterZ = -35.0f;
    const Vector3 fittedPosition = {
        position.x * kRoomPositionSpread,
        position.y * 0.90f,
        kRoomCenterZ + (position.z - kRoomCenterZ) * kRoomPositionSpread,
    };
    const Vector3 fittedScale = {
        scale.x * kRoomObjectScale,
        scale.y * kRoomObjectScale,
        scale.z * kRoomObjectScale,
    };

    StageRoomObject roomObject;
    roomObject.object = std::make_unique<Object3d>();
    roomObject.object->Initialize(Object3dManager::GetInstance());
    roomObject.object->SetModel(ModelManager::GetInstance()->Load(modelPath));
    roomObject.object->SetCamera(camera_.get());
    roomObject.object->SetTranslate(fittedPosition);
    roomObject.object->SetScale(fittedScale);
    roomObject.object->SetRotate(rotation);
    roomObject.object->SetEnableLighting(true);
    roomObject.object->SetMaterial("resources/Shaders/3D/Object3D/ShadowToon");
    roomObject.object->SetCastShadow(true);
    roomObject.object->SetReceiveShadow(true);
    roomObject.object->Update();
    roomObject.basePosition = fittedPosition;
    roomObject.baseRotation = rotation;
    roomObject.motionScale = motionScale;
    roomObject.delay = delay;
    Object3d* result = roomObject.object.get();
    roomObjects.push_back(std::move(roomObject));
    return result;
}

// タイトル背景の基地を構成する建物や小物を、LaunchBase.json から汎用ループで配置する。
void TitleScene::InitializeLaunchBase()
{
    StartupTimingScope startupScope("Title.LaunchBase");
    const auto& launchBase = TitleConfigLoader::Get().launchBase;
    const auto& ocean = launchBase.ocean;

    oceanSurface_ = std::make_unique<OceanSurface>();
    {
        StartupTimingScope oceanScope("Title.OceanSurface");
        oceanSurface_->Initialize(camera_.get(), ocean.width, ocean.depth, ocean.height);
    }
    // OceanSurfaceは既定でZ=0から前方へ伸びるため、タイトルでは
    // 格納庫背後も覆うよう海面をマイナスZ側へ移す。
    oceanSurface_->SetStartZ(ocean.startZ);
    oceanSurface_->SetWaveAmplitude(ocean.waveAmplitude);
    oceanSurface_->SetWaveFrequency(ocean.waveFrequency);
    oceanSurface_->SetColors(ocean.deepColor, ocean.shallowColor);

    auto applyOptionalBaseOverrides = [](Object3d* obj, bool enableLighting, const std::optional<Vector4>& color, const std::string& material = {}) {
        if (obj == nullptr) { return; }
        if (!enableLighting) { obj->SetEnableLighting(false); }
        if (color.has_value()) { obj->SetColor(*color); }
        if (!material.empty()) { obj->SetMaterial(material); }
    };

    for (const auto& grid : launchBase.gridRepeaters) {
        for (int xIndex = grid.startXIndex; xIndex <= grid.endXIndex; ++xIndex) {
            for (int zIndex = grid.startZIndex; zIndex <= grid.endZIndex; ++zIndex) {
                const Vector3 pos {
                    grid.basePosition.x + static_cast<float>(xIndex) * grid.stepX,
                    grid.basePosition.y,
                    grid.basePosition.z + static_cast<float>(zIndex) * grid.stepZ
                };
                Object3d* obj = AddBaseObject(grid.model, pos, grid.scale, grid.rotation);
                applyOptionalBaseOverrides(obj, grid.enableLighting, grid.color);
            }
        }
    }

    for (const auto& line : launchBase.lineRepeaters) {
        for (int index = 0; index < line.count; ++index) {
            const float fIndex = static_cast<float>(index);
            const Vector3 pos {
                line.startPosition.x + line.step.x * fIndex,
                line.startPosition.y + line.step.y * fIndex,
                line.startPosition.z + line.step.z * fIndex
            };
            Object3d* obj = AddBaseObject(line.model, pos, line.scale, line.rotation);
            applyOptionalBaseOverrides(obj, line.enableLighting, line.color);
        }
    }

    for (const auto& prop : launchBase.props) {
        Object3d* obj = AddBaseObject(prop.model, prop.position, prop.scale, prop.rotation);
        applyOptionalBaseOverrides(obj, prop.enableLighting, prop.color, prop.material);
    }

    {
        StartupTimingScope aircraftScope("Title.Aircraft");
        const auto& aircraftCfg = launchBase.aircraft;
        aircraft_ = std::make_unique<Object3d>();
        aircraft_->Initialize(Object3dManager::GetInstance());
        aircraft_->SetModel(ModelManager::GetInstance()->Load(aircraftCfg.model));
        aircraft_->SetCamera(camera_.get());
        aircraft_->SetTranslate(aircraftCfg.position);
        aircraft_->SetScale(aircraftCfg.scale);
        aircraft_->SetRotate(aircraftCfg.rotation);
        aircraft_->SetEnableLighting(aircraftCfg.enableLighting);
        if (!aircraftCfg.material.empty()) {
            aircraft_->SetMaterial(aircraftCfg.material);
        }
        if (aircraftCfg.color.has_value()) {
            aircraft_->SetColor(*aircraftCfg.color);
        }
        aircraft_->SetCastShadow(true);
        aircraft_->SetReceiveShadow(true);
        aircraft_->Update();
    }

    InitializeStageRoomSets();
}

// 各ステージを紹介する部屋ごとに、StageRooms.json の辞書から背景モデルを生成する。
void TitleScene::InitializeStageRoomSets()
{
    StartupTimingScope startupScope("Title.StageRoomSets");
    stageRooms_.clear();

    for (const auto& [stageId, props] : TitleConfigLoader::Get().stageRooms) {
        auto& roomObjects = stageRooms_[stageId];
        roomObjects.reserve(props.size());
        for (const auto& prop : props) {
            Object3d* obj = AddStageRoomObject(
                roomObjects, prop.model, prop.position, prop.scale, prop.rotation,
                prop.motionScale, prop.delay);
            if (obj == nullptr) { continue; }
            if (!prop.enableLighting) { obj->SetEnableLighting(false); }
            if (prop.color.has_value()) { obj->SetColor(*prop.color); }
            if (prop.useVisualPresetIce) {
                obj->SetMaterial(VisualPresetLibrary::GetInstance().GetMaterial(prop.model));
                obj->SetShininess(VisualPresetLibrary::GetInstance().GetShininess("ice"));
                obj->SetEnableEnvironmentMap(false);
                obj->SetEnvironmentMapStrength(0.0f);
            } else if (!prop.material.empty()) {
                obj->SetMaterial(prop.material);
            }
        }
    }
}

// タイトル・設定画面の文字やパネルなどを準備する。
void TitleScene::InitializeInterface()
{
    StartupTimingScope startupScope("Title.Interface");
    atmosphereTint_ = std::make_unique<Sprite>();
    atmosphereTint_->Initialize(SpriteManager::GetInstance(), kWhiteTexture);
    atmosphereTint_->SetSize(kFullScreenSize);
    atmosphereTint_->SetColor(kInitializeInterfaceAtmosphereTintColor);

    logoText_ = std::make_unique<Text>();
    logoText_->Initialize(kDefaultFont);
    logoText_->SetText("OVERFLOW");
    logoText_->SetPosition(kInitializeInterfaceLogoTextPosition);
    logoText_->SetFontSize(kLogoFontSize);
    logoText_->SetLetterSpacing(2.0f);
    logoText_->SetColor(kInitializeInterfaceLogoTextColor);
    logoText_->SetOutlineWidth(kLogoOutlineWidth);
    logoText_->SetShadowOffset(kInitializeInterfaceLogoTextShadowOffset);

    pushToStartText_ = std::make_unique<Text>();
    pushToStartText_->Initialize(kDefaultFont);
    pushToStartText_->SetText("PRESS SPACE  /  GAME START");
    pushToStartText_->SetPosition(kInitializeInterfacePushToStartTextPosition);
    pushToStartText_->SetFontSize(kPushToStartFontSize);
    pushToStartText_->SetLetterSpacing(1.0f);
    pushToStartText_->SetOutlineWidth(1.0f);
    settingsUi_.Initialize(kDefaultFont, kWhiteTexture);


}

// ステージ一覧から選択画面に必要なカードと表示情報を準備する。
void TitleScene::InitializeStageSelection()
{
    StartupTimingScope startupScope("Title.StageSelection");
    stages_.clear();
    StageCatalog* catalog = StageCatalog::GetInstance();
    if (catalog->Load()) {
        for (const StageSettings& stage : catalog->GetStages()) {
            if (stage.id == "gimmick_test") {
                continue;
            }
            stages_.push_back({ stage.id, stage.name, stage.description });
        }
    }

    stagePanel_ = std::make_unique<Sprite>();
    stagePanel_->Initialize(SpriteManager::GetInstance(), kWhiteTexture);
    stagePanel_->SetAnchorPoint({ 0.5f, 0.5f });
    stagePanel_->SetSize(kStagePanelSize);
    stagePanel_->SetColor(kInitializeStageSelectionStagePanelColor);

    frozenFogOverlay_ = std::make_unique<Sprite>();
    frozenFogOverlay_->Initialize(
        SpriteManager::GetInstance(), kWhiteTexture);
    frozenFogOverlay_->SetSize(kFullScreenSize);
    frozenFogOverlay_->SetColor(kInitializeStageSelectionFrozenFogOverlayColor);

    stageHeaderText_ = std::make_unique<Text>();
    stageHeaderText_->Initialize(kDefaultFont);
    stageHeaderText_->SetText("MISSION HANGAR");
    stageHeaderText_->SetAnchorPoint({ 0.5f, 0.0f });
    stageHeaderText_->SetFontSize(kStageHeaderFontSize);
    stageHeaderText_->SetLetterSpacing(2.0f);
    stageHeaderText_->SetColor(kInitializeStageSelectionStageHeaderTextColor);

    stageNameText_ = std::make_unique<Text>();
    stageNameText_->Initialize(kDefaultFont);
    stageNameText_->SetAnchorPoint({ 0.5f, 0.0f });
    stageNameText_->SetFontSize(kStageNameFontSize);
    stageNameText_->SetMaxWidth(kStageNameMaxWidth);
    stageNameText_->SetHorizontalAlignment(TextHorizontalAlignment::Center);
    stageNameText_->SetColor(kInitializeStageSelectionStageNameTextColor);
    stageNameText_->SetOutlineWidth(1.0f);

    stageDescriptionText_ = std::make_unique<Text>();
    stageDescriptionText_->Initialize(kDefaultFont);
    stageDescriptionText_->SetAnchorPoint({ 0.5f, 0.0f });
    stageDescriptionText_->SetFontSize(kStageDescriptionFontSize);
    stageDescriptionText_->SetMaxWidth(kStageDescriptionMaxWidth);
    stageDescriptionText_->SetHorizontalAlignment(TextHorizontalAlignment::Center);
    stageDescriptionText_->SetLineSpacing(kStageDescriptionLineSpacing);
    stageDescriptionText_->SetColor(kInitializeStageSelectionStageDescriptionTextColor);

    stagePageText_ = std::make_unique<Text>();
    stagePageText_->Initialize(kDefaultFont);
    stagePageText_->SetAnchorPoint({ 0.5f, 0.0f });
    stagePageText_->SetFontSize(kStagePageFontSize);
    stagePageText_->SetColor(kInitializeStageSelectionStagePageTextColor);

    stageControlsText_ = std::make_unique<Text>();
    stageControlsText_->Initialize(kDefaultFont);
    stageControlsText_->SetText(
        "A / D  SELECT     SPACE  DEPLOY     BACKSPACE  OVERVIEW");
    stageControlsText_->SetAnchorPoint({ 0.5f, 0.0f });
    stageControlsText_->SetFontSize(kStageControlsFontSize);
    stageControlsText_->SetColor(kInitializeStageSelectionStageControlsTextColor);

    currentStageIndex_ = 0;
    RefreshStageSelectionText();
}

// 選択中のステージに合わせて名前と説明文を更新する。
void TitleScene::RefreshStageSelectionText()
{
    if (stages_.empty()) {
        stageNameText_->SetText("NO MISSION DATA");
        stageDescriptionText_->SetText(
            StageCatalog::GetInstance()->GetLastError());
        stagePageText_->SetText("-- / --");
        return;
    }

    const StagePanelData& stage = stages_[currentStageIndex_];
    stageNameText_->SetText(stage.name);
    stageDescriptionText_->SetText(stage.description);
    stagePageText_->SetText(std::format(
        "A  <   {} / {}   >  D",
        currentStageIndex_ + 1,
        stages_.size()));
}

// ステージIDに対応する部屋のオブジェクト一覧を探す。対応する部屋がなければnullptrを返す。
std::vector<TitleScene::StageRoomObject>*
TitleScene::FindStageRoomObjects(const std::string& stageId)
{
    if (auto it = stageRooms_.find(stageId); it != stageRooms_.end()) {
        return &it->second;
    }
    return nullptr;
}

// ステージIDに対応する部屋のオブジェクト一覧を探す。対応する部屋がなければnullptrを返す。
const std::vector<TitleScene::StageRoomObject>*
TitleScene::FindStageRoomObjects(const std::string& stageId) const
{
    if (auto it = stageRooms_.find(stageId); it != stageRooms_.end()) {
        return &it->second;
    }
    return nullptr;
}

// 左右のステージ切替を開始し、遷移元と遷移先の配置を記録する。
void TitleScene::StartStageRoomTransition(int direction)
{
    if (stages_.empty() || stageRoomTransitionActive_) {
        return;
    }

    previousStageIndex_ = currentStageIndex_;
    if (direction >= 0) {
        stageRoomTransitionDirection_ = 1;
    } else {
        stageRoomTransitionDirection_ = -1;
    }
    if (stageRoomTransitionDirection_ > 0) {
        nextStageIndex_ = (currentStageIndex_ + 1) % stages_.size();
    } else {
        nextStageIndex_ =
            (currentStageIndex_ + stages_.size() - 1) % stages_.size();
    }

    stageRoomTransitionTime_ = 0.0f;
    stageRoomTransitionActive_ = true;
    stageRoomSelectionSwapped_ = false;
    SoundManager::GetInstance()->Play("UiSelect");
}

// 部屋に属するモデル群を、切替演出中の位置と見た目へ揃える。
void TitleScene::UpdateStageRoomObjectGroup(
    std::vector<StageRoomObject>& roomObjects,
    float offsetX,
    float settleAmount,
    float settleDirection)
{
    for (StageRoomObject& roomObject : roomObjects) {
        const float delayedSettle = Easing::Clamp01(
            (settleAmount - roomObject.delay) /
            (std::max)(kRoomSettleMinSpan, 1.0f - roomObject.delay));
        const float spring =
            std::sin(delayedSettle * kRoomSpringHalfCycles * std::numbers::pi_v<float>) *
            std::exp(-kRoomSpringDecayRate * delayedSettle);

        Vector3 position = roomObject.basePosition;
        position.x += offsetX * roomObject.motionScale;
        position.x += settleDirection * spring * kUpdateStageRoomObjectGroupPositionXMultiplier * roomObject.motionScale;
        position.y += std::abs(spring) * kUpdateStageRoomObjectGroupPositionYMultiplier * roomObject.motionScale;

        Vector3 rotation = roomObject.baseRotation;
        rotation.z += settleDirection * spring * kUpdateStageRoomObjectGroupRotationZMultiplier * roomObject.motionScale;
        roomObject.object->SetTranslate(position);
        roomObject.object->SetRotate(rotation);
        roomObject.object->Update();
    }
}

// 部屋を入れ替えるアニメーションを進め、完了時に選択を確定する。
void TitleScene::UpdateStageRoomTransition(float deltaTime)
{
    if (stages_.empty()) {
        return;
    }

    if (!stageRoomTransitionActive_) {
        for (auto& [roomId, roomObjects] : stageRooms_) {
            UpdateStageRoomObjectGroup(roomObjects, 0.0f, 1.0f, 0.0f);
        }
        if (stages_[currentStageIndex_].id == "stage03") {
            frozenRoomAmount_ = 1.0f;
        } else {
            frozenRoomAmount_ = 0.0f;
        }
        return;
    }

    stageRoomTransitionTime_ += deltaTime;
    const float progress = Easing::Clamp01(
        stageRoomTransitionTime_ / TitleConfigLoader::Get().transitions.stageRoomTransitionDurationSeconds);
    const float outgoingProgress = Easing::SmoothStep(progress / kRoomOutgoingEndProgress);
    const float incomingProgress = Easing::Clamp01((progress - kRoomIncomingStartProgress) / kRoomIncomingDurationProgress);
    const float incomingEase = Easing::SmoothStep(incomingProgress);
    const float direction = static_cast<float>(stageRoomTransitionDirection_);

    // 前回の遷移で残った座標を先に戻し、今回描く2セットだけ動かす。
    for (auto& [roomId, roomObjects] : stageRooms_) {
        UpdateStageRoomObjectGroup(roomObjects, 0.0f, 1.0f, 0.0f);
    }

    if (std::vector<StageRoomObject>* outgoing =
            FindStageRoomObjects(stages_[previousStageIndex_].id)) {
        UpdateStageRoomObjectGroup(
            *outgoing,
            -direction * kRoomSlideDistance * outgoingProgress,
            0.0f,
            -direction);
    }
    if (std::vector<StageRoomObject>* incoming =
            FindStageRoomObjects(stages_[nextStageIndex_].id)) {
        UpdateStageRoomObjectGroup(
            *incoming,
            direction * kRoomSlideDistance * (1.0f - incomingEase),
            incomingProgress,
            direction);
    }

    if (!stageRoomSelectionSwapped_ && progress >= kRoomOutgoingEndProgress) {
        currentStageIndex_ = nextStageIndex_;
        stageRoomSelectionSwapped_ = true;
        RefreshStageSelectionText();
    }

    const bool leavingFrozen =
        stages_[previousStageIndex_].id == "stage03";
    const bool enteringFrozen =
        stages_[nextStageIndex_].id == "stage03";
    if (enteringFrozen) {
        frozenRoomAmount_ = Easing::SmoothStep((progress - kRoomFrozenEnterStartProgress) / kRoomFrozenEnterSpanProgress);
    } else if (leavingFrozen) {
        frozenRoomAmount_ = 1.0f - Easing::SmoothStep(progress / kRoomFrozenLeaveEndProgress);
    } else {
        frozenRoomAmount_ = 0.0f;
    }

    if (progress >= 1.0f) {
        currentStageIndex_ = nextStageIndex_;
        stageRoomTransitionActive_ = false;
        stageRoomTransitionTime_ = 0.0f;
        if (std::vector<StageRoomObject>* current =
                FindStageRoomObjects(stages_[currentStageIndex_].id)) {
            UpdateStageRoomObjectGroup(*current, 0.0f, 1.0f, 0.0f);
        }
    }
}

// 現在のタイトル状態へ入力と更新を渡し、背景とUIの演出を進める。
void TitleScene::Update()
{
    FpsMonitor::GetInstance().SetContext("Title");
    const float deltaTime =
        (std::min)(TimeManager::GetInstance()->GetDeltaTime(), kMaxUpdateDeltaSeconds);
    idleTime_ += deltaTime;

    if (!currentState_) ChangeState(viewState_);
    if (Input* input = Input::GetInstance()) {
        currentState_->HandleInput(*this, *input);
    }
    // 入力で状態が変わった場合は、新しい状態を同じフレームから更新する。
    currentState_->Update(*this, deltaTime);
    UpdateStageRoomTransition(deltaTime);
    UpdateSceneLighting();

    oceanSurface_->Update(deltaTime);
    for (const auto& object : baseObjects_) {
        object->Update();
    }
    aircraft_->Update();
    UpdateInterface(deltaTime);
}

// チュートリアルの進行状況などに応じて、ゲーム開始後の行き先を決める。
void TitleScene::StartGame()
{
    if (viewState_ != ViewState::Title) return;
    if (ShouldOpenStageSelect()) {
        StartStageSelectTransition();
        return;
    }
    StartTutorial();
}

bool TitleScene::ShouldOpenStageSelect() const
{
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
    return hasStartedTutorial_ && entry_ != Entry::AfterClear;
#else
    return false;
#endif
}

// チュートリアルへ進むための開始演出に切り替える。
void TitleScene::StartTutorial()
{
    if (viewState_ != ViewState::Title) return;
    hasStartedTutorial_ = true;
    ChangeState(ViewState::StartingTutorial);
}

// 訓練開始前のカメラと機体アニメーションの初期状態を作る。
void TitleScene::InitializeTutorialAnimation()
{
    StartupTimingScope startupScope("Title.TutorialAnimation");
    SoundManager::GetInstance()->Play("UiConfirm");
    simulationStartEye_ = camera_->GetTranslate();
    animationTime_ = 0.0f;
    stageTransitionQueued_ = false;

    simulationTint_ = std::make_unique<Sprite>();
    simulationTint_->Initialize(SpriteManager::GetInstance(), kWhiteTexture);
    simulationTint_->SetSize(kFullScreenSize);
    simulationScan_ = std::make_unique<Sprite>();
    simulationScan_->Initialize(SpriteManager::GetInstance(), kWhiteTexture);
    simulationScan_->SetSize({ kFullScreenSize.x, kSimulationScanThickness });
    simulationText_ = std::make_unique<Text>();
    simulationText_->Initialize(kDefaultFont);
    simulationText_->SetText("SIMULATION INITIALIZING");
    simulationText_->SetAnchorPoint({ 0.5f, 0.5f });
    simulationText_->SetPosition(kInitializeTutorialAnimationSimulationTextPosition);
    simulationText_->SetFontSize(kSimulationTextFontSize);
}

// Stateが決めた進行度を、訓練への出発演出へ反映する。
void TitleScene::UpdateTutorialStartPresentation(float progress)
{
    const float eased = Easing::SmoothStep(progress);
    camera_->LookAt(CubicBezier(simulationStartEye_, kSimulationCameraControlA,
        kSimulationCameraControlB, kSimulationCameraEndEye, eased),
        Lerp(kOverviewTarget, kSimulationCameraEndTarget, eased));
    camera_->SetFovY(kDefaultCameraFovY - kSimulationFovZoomAmount * eased);
    camera_->Update();
    const float scan = Easing::SmoothStep(Easing::Clamp01((progress - kSimulationScanStartProgress) / kSimulationScanSpanProgress));
    aircraft_->SetColor({ 1.0f - kUpdateTutorialStartPresentationAircraftColorRed * scan, 1.0f, 1.0f + kUpdateTutorialStartPresentationAircraftColorBlue * scan, 1.0f });
    simulationScan_->SetPosition({ 0.0f, -kSimulationScanStartYMagnitude + kSimulationScanTravelDistance * scan });
    simulationScan_->SetColor({ kUpdateTutorialStartPresentationSimulationScanColorRed, kUpdateTutorialStartPresentationSimulationScanColorGreen, 1.0f, kUpdateTutorialStartPresentationSimulationScanColorAlpha * std::sin(progress * std::numbers::pi_v<float>) });
    simulationScan_->Update();
    simulationTint_->SetColor({ kUpdateTutorialStartPresentationSimulationTintColorRed, kUpdateTutorialStartPresentationSimulationTintColorGreen, kUpdateTutorialStartPresentationSimulationTintColorBlue,
        Easing::SmoothStep(Easing::Clamp01((progress - kSimulationTintFadeStart) / kSimulationTintFadeDuration)) });
    simulationTint_->Update();
    simulationText_->SetColor({ kUpdateTutorialStartPresentationSimulationTextColorRed, kUpdateTutorialStartPresentationSimulationTextColorGreen, 1.0f, Easing::SmoothStep(Easing::Clamp01((progress - kUpdateTutorialStartPresentationSimulationTextColorAlpha) / kUpdateTutorialStartPresentationSimulationTextColorAlpha)) });
    simulationText_->Update();
}

// タイトルからステージ選択へ移る演出を開始する。
void TitleScene::StartStageSelectTransition()
{
    if (viewState_ != ViewState::Title) {
        return;
    }
    SoundManager::GetInstance()->Play("UiConfirm");
    animationTime_ = 0.0f;
    ChangeState(ViewState::EnteringStageSelect);
}

// ステージ選択からタイトルへ戻る演出を開始する。
void TitleScene::StartTitleReturn()
{
    if (viewState_ != ViewState::StageSelect) {
        return;
    }
    ChangeState(ViewState::LeavingStageSelect);
}

// 選んだステージを確定し、出発の演出へ進める。
void TitleScene::ConfirmStage()
{
    if (viewState_ != ViewState::StageSelect || stages_.empty()) {
        return;
    }
    ChangeState(ViewState::ConfirmingStage);
}

bool TitleScene::WantsMouseCursor() const
{
    return viewState_ == ViewState::EnteringSettings || viewState_ == ViewState::Settings ||
        viewState_ == ViewState::LeavingSettings;
}

// 設定画面を開く・閉じる方向を記録し、画面遷移を開始する。
void TitleScene::StartSettingsTransition(bool opening)
{
    if (opening && viewState_ != ViewState::Title) {
        return;
    }
    if (!opening && viewState_ != ViewState::Settings) {
        return;
    }
    animationTime_ = 0.0f;
    if (opening) {
        settingsUi_.Reset();
        SoundManager::GetInstance()->Play("UiConfirm");
        ChangeState(ViewState::EnteringSettings);
    } else {
        ChangeState(ViewState::LeavingSettings);
    }
}

// タイトル待機中のカメラを更新する。
void TitleScene::UpdateTitleCamera(float deltaTime)
{
    (void)deltaTime;
    // 遷移開始時に位置が飛ばないよう、待機中のカメラは固定する。
    camera_->LookAt(kOverviewEye, kOverviewTarget);
    camera_->Update();
}

// タイトルとステージ選択の間で、カメラや表示位置を滑らかに切り替える。
void TitleScene::UpdateStageSelectTransitionCamera(float distanceProgress)
{
    // ベジェ曲線の時刻ではなく移動距離を基準に進め、速度むらをなくす。
    const float pathTime = FindHangarPathTimeByDistance(distanceProgress);
    const Vector3 eye = EvaluateHangarEyePath(pathTime);
    const Vector3 target = EvaluateHangarTargetPath(pathTime);
    camera_->LookAt(eye, target);
    // 移動中にズーム感を混ぜず、純粋なカメラ移動として見せる。
    camera_->SetFovY(kDefaultCameraFovY);
    camera_->Update();
}

// ステージ選択中の表示と背景の動きを更新する。
void TitleScene::UpdateStageSelection(float deltaTime)
{
    (void)deltaTime;
    const float breathe = std::sin(idleTime_ * kStageCameraBreatheFreq) * kStageCameraBreatheAmp;
    Vector3 eye = {
        kStageEntryEye.x,
        kStageEntryEye.y + breathe,
        kStageEntryEye.z,
    };
    Vector3 target = kStageEntryTarget;

    if (stageRoomTransitionActive_) {
        const float progress = Easing::Clamp01(
            stageRoomTransitionTime_ / kStageRoomTransitionDuration);
        if (progress >= kRoomImpactStartProgress) {
            const float impactProgress =
                Easing::Clamp01((progress - kRoomImpactStartProgress) / kRoomImpactSpanProgress);
            const float envelope =
                std::sin(impactProgress * std::numbers::pi_v<float>) *
                (1.0f - impactProgress * kRoomImpactEnvelopeDecay);
            const float horizontalShake =
                std::sin(impactProgress * kRoomImpactShakeCyclesX *
                    std::numbers::pi_v<float>) * kRoomImpactShakeAmpX * envelope;
            const float verticalShake =
                std::sin(impactProgress * kRoomImpactShakeCyclesY *
                    std::numbers::pi_v<float> + kRoomImpactShakePhaseY) *
                kRoomImpactShakeAmpY * envelope;
            eye.x += horizontalShake;
            eye.y += verticalShake;
            target.x -= horizontalShake * kRoomImpactTargetFollowX;
            target.y -= verticalShake * kRoomImpactTargetFollowY;
        }
    }

    camera_->LookAt(eye, target);
    camera_->Update();
}

// Stateが決めた進行度を、ステージ出発時のカメラへ反映する。
void TitleScene::UpdateStageConfirmationCamera(float progress)
{
    const float eased = Easing::SmoothStep(progress);
    camera_->LookAt(
        Lerp(kStageEntryEye, kStageConfirmEye, eased),
        Lerp(kStageEntryTarget, kStageConfirmTarget, eased));
    camera_->SetFovY(kDefaultCameraFovY - kStageConfirmFovZoomAmount * eased);
    camera_->Update();
}

// Stateが決めた設定画面の開閉量を、カメラへ反映する。
void TitleScene::UpdateSettingsTransitionCamera(float settingsAmount, float progress, float whipDirection)
{
    // 中盤で大きく横へ振ることで、部屋が切り替わるような勢いを出す。
    const float whip = std::sin(progress * std::numbers::pi_v<float>);
    Vector3 eye = Lerp(kOverviewEye, kSettingsEye, settingsAmount);
    Vector3 target = Lerp(kOverviewTarget, kSettingsTarget, settingsAmount);
    eye.x += whipDirection * whip * kSettingsCameraWhipEyeX;
    target.x += whipDirection * whip * kSettingsCameraWhipTargetX;
    camera_->LookAt(eye, target);
    camera_->Update();
}

// 現在の状態と遷移の進み具合を、各UIの位置・透明度へ反映する。
void TitleScene::UpdateInterface(float deltaTime)
{
    const Input* input = Input::GetInstance();
    const bool pad = input->IsUsingGamepad();
    pushToStartText_->SetText(pad ? "PRESS A  /  GAME START" : "PRESS SPACE  /  GAME START");
    stageControlsText_->SetText(pad ? "D-PAD  SELECT     A  DEPLOY     B  OVERVIEW" :
        "A / D  SELECT     SPACE  DEPLOY     BACKSPACE  OVERVIEW");
    (void)deltaTime;
    float stageAmount = 0.0f;
    float stageTitleExit = 0.0f;
    if (viewState_ == ViewState::StartingTutorial) {
        stageTitleExit = Easing::SmoothStep(Easing::Clamp01(animationTime_ / kUpdateInterfaceStageTitleExitDivisor));
    }
    const auto& trans = TitleConfigLoader::Get().transitions;
    if (viewState_ == ViewState::StageSelect) {
        stageAmount = 1.0f;
        stageTitleExit = 1.0f;
    } else if (viewState_ == ViewState::EnteringStageSelect) {
        const float progress =
            Easing::Clamp01(animationTime_ / trans.stageEnterDurationSeconds);
        stageAmount = Easing::EaseOutBack((progress - kStageEnterUiStartProgress) / kStageEnterUiSpanProgress);
        stageTitleExit = Easing::SmoothStep(progress / kStageEnterTitleExitEndProgress);
    } else if (viewState_ == ViewState::LeavingStageSelect) {
        const float progress =
            Easing::Clamp01(animationTime_ / trans.stageReturnDurationSeconds);
        stageAmount = 1.0f - Easing::SmoothStep(progress / kStageLeaveUiEndProgress);
        stageTitleExit = 1.0f - Easing::SmoothStep((progress - kStageLeaveTitleReturnStartProgress) / kStageLeaveTitleReturnSpanProgress);
    } else if (viewState_ == ViewState::ConfirmingStage) {
        stageAmount = 1.0f - Easing::SmoothStep(
            Easing::Clamp01(animationTime_ / trans.stageConfirmDurationSeconds));
        stageTitleExit = 1.0f;
    }

    float settingsAmount = 0.0f;
    if (viewState_ == ViewState::Settings) {
        settingsAmount = 1.0f;
    } else if (viewState_ == ViewState::EnteringSettings) {
        settingsAmount = Easing::EaseOutBack(
            Easing::Clamp01(animationTime_ / trans.settingsDurationSeconds));
    } else if (viewState_ == ViewState::LeavingSettings) {
        settingsAmount = 1.0f - Easing::SmoothStep(
            Easing::Clamp01(animationTime_ / trans.settingsDurationSeconds));
    }

    const float titleExit =
        Easing::Clamp01((std::max)(stageTitleExit, settingsAmount));
    const float titleOffset = kTitleExitSlideOffsetX * titleExit;
    const float titleAlpha = 1.0f - Easing::Clamp01(titleExit);
    logoText_->SetPosition({ kUpdateInterfaceLogoTextPositionX + titleOffset, kUpdateInterfaceLogoTextPositionY });
    logoText_->SetRotation(kLogoExitRotationRadians * titleExit);
    logoText_->SetColor({ kUpdateInterfaceLogoTextColorRed, kUpdateInterfaceLogoTextColorGreen, 1.0f, titleAlpha });
    logoText_->SetOutlineColor({ 0.0f, 0.0f, 0.0f, titleAlpha });
    logoText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, kLogoShadowAlpha * titleAlpha });

    const float promptAlpha =
        (kPromptBlinkBaseAlpha + kPromptBlinkAmpAlpha * std::sin(idleTime_ * kPromptBlinkFreq)) * titleAlpha;
    pushToStartText_->SetPosition({ kStartPromptBaseX + titleOffset * kStartPromptExitOffsetScale, kStartPromptY });
    pushToStartText_->SetColor({ kUpdateInterfacePushToStartTextColorRed, kUpdateInterfacePushToStartTextColorGreen, 1.0f, promptAlpha });
    pushToStartText_->SetOutlineColor({ 0.0f, 0.0f, 0.0f, promptAlpha });
    pushToStartText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, kLogoShadowAlpha * promptAlpha });
    settingsUi_.Update(input, settingsAmount, titleOffset, titleAlpha, deltaTime);

    // 格納庫内の端末表示。カメラが入口を越えてから起動する。
    const float stageAlpha = Easing::Clamp01(stageAmount);
    const float fogPulse = kFrozenFogPulseBase + kFrozenFogPulseAmp * std::sin(idleTime_ * kFrozenFogPulseFreq);
    frozenFogOverlay_->SetColor({
        kUpdateInterfaceFrozenFogOverlayColorRed, kUpdateInterfaceFrozenFogOverlayColorGreen, 1.0f,
        fogPulse * frozenRoomAmount_ * stageAlpha });
    const float stagePanelY =
        kStagePanelHiddenY + (kStagePanelVisibleY - kStagePanelHiddenY) * stageAmount;
    stagePanel_->SetPosition({ kUpdateInterfaceStagePanelPositionX, stagePanelY });
    float roomUiAlpha = 1.0f;
    float roomUiOffset = 0.0f;
    float panelKick = 0.0f;
    if (stageRoomTransitionActive_) {
        const float progress = Easing::Clamp01(
            stageRoomTransitionTime_ / kStageRoomTransitionDuration);
        const float direction =
            static_cast<float>(stageRoomTransitionDirection_);
        if (progress >= kRoomImpactStartProgress) {
            const float impactProgress =
                Easing::Clamp01((progress - kRoomImpactStartProgress) / kRoomImpactSpanProgress);
            panelKick = direction *
                std::sin(impactProgress * kRoomImpactOscillationHalfCycles *
                    std::numbers::pi_v<float>) *
                (1.0f - impactProgress) * kRoomPanelKickAmpRadians;
        }
        if (progress < kUpdateInterfaceProgressThreshold) {
            const float exit = Easing::SmoothStep(progress / kRoomOutgoingEndProgress);
            roomUiAlpha = 1.0f - exit;
            roomUiOffset = -direction * kUpdateInterfaceRoomUiOffsetMultiplier * exit;
        } else {
            const float enter = Easing::Clamp01((progress - kRoomOutgoingEndProgress) / kRoomUiEnterSpanProgress);
            const float uiEase = Easing::SmoothStep(enter);
            roomUiAlpha = uiEase;
            roomUiOffset =
                direction * kUpdateInterfaceRoomUiOffsetMultiplier * (1.0f - uiEase);
        }
    }
    stagePanel_->SetRotation(
        (1.0f - stageAlpha) * kUpdateInterfaceStagePanelRotationMultiplier + panelKick);
    stagePanel_->SetColor({ kUpdateInterfaceStagePanelColorRed, kUpdateInterfaceStagePanelColorGreen, kUpdateInterfaceStagePanelColorBlue, kUpdateInterfaceStagePanelColorAlpha * stageAlpha });

    const float stageTextY = stagePanelY - kStageTextTopOffsetFromPanel;
    stageHeaderText_->SetPosition({ kUpdateInterfaceStageHeaderTextPositionX, stageTextY + kUpdateInterfaceStageHeaderTextPositionY });
    stageHeaderText_->SetColor(
        { kUpdateInterfaceStageHeaderTextColorRed, kUpdateInterfaceStageHeaderTextColorGreen, 1.0f, stageAlpha });
    const float changingTextAlpha = stageAlpha * roomUiAlpha;
    stageNameText_->SetPosition(
        { kUpdateInterfaceStageNameTextPositionX + roomUiOffset, stageTextY + kUpdateInterfaceStageNameTextPositionY });
    stageNameText_->SetColor(
        { 1.0f, kUpdateInterfaceStageNameTextColorGreen, kUpdateInterfaceStageNameTextColorBlue, changingTextAlpha });
    stageDescriptionText_->SetPosition(
        { kStageDescriptionBaseX + roomUiOffset * kStageDescriptionSlideScale, stageTextY + kStageDescriptionOffsetY });
    stageDescriptionText_->SetColor(
        { kUpdateInterfaceStageDescriptionTextColorRed, kUpdateInterfaceStageDescriptionTextColorGreen, 1.0f, changingTextAlpha });
    stagePageText_->SetPosition(
        { kStagePageBaseX + roomUiOffset * kStagePageSlideScale, stageTextY + kStagePageOffsetY });
    stagePageText_->SetColor(
        { kUpdateInterfaceStagePageTextColorRed, kUpdateInterfaceStagePageTextColorGreen, 1.0f, changingTextAlpha });
    stageControlsText_->SetPosition({ kUpdateInterfaceStageControlsTextPositionX, stageTextY + kUpdateInterfaceStageControlsTextPositionY });
    stageControlsText_->SetColor(
        { kUpdateInterfaceStageControlsTextColorRed, kUpdateInterfaceStageControlsTextColorGreen, kUpdateInterfaceStageControlsTextColorBlue, stageAlpha });
    stageHeaderText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, kLogoShadowAlpha * stageAlpha });
    stageNameText_->SetOutlineColor({ 0.0f, 0.0f, 0.0f, changingTextAlpha });
    stageNameText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, kLogoShadowAlpha * changingTextAlpha });
    stageDescriptionText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, kLogoShadowAlpha * changingTextAlpha });
    stagePageText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, kLogoShadowAlpha * changingTextAlpha });
    stageControlsText_->SetShadowColor({ 0.0f, 0.0f, 0.0f, kLogoShadowAlpha * stageAlpha });

    atmosphereTint_->Update();
    frozenFogOverlay_->Update();
    stagePanel_->Update();
    logoText_->Update();
    pushToStartText_->Update();
    settingsUi_.UpdateObjects();
    stageHeaderText_->Update();
    stageNameText_->Update();
    stageDescriptionText_->Update();
    stagePageText_->Update();
    stageControlsText_->Update();
}

// 画面に重ねるスプライトや文字を描画する。
void TitleScene::Draw2D()
{
    bool isTitleUiVisible = false;
    bool isSettingsUiVisible = false;
    bool isStageUiVisible = false;
    switch (viewState_) {
    case ViewState::Title:
    case ViewState::StartingTutorial:
        isTitleUiVisible = true;
        break;
    case ViewState::EnteringSettings:
    case ViewState::LeavingSettings:
        isTitleUiVisible = true;
        isSettingsUiVisible = true;
        break;
    case ViewState::Settings:
        isSettingsUiVisible = true;
        break;
    case ViewState::EnteringStageSelect:
    case ViewState::LeavingStageSelect:
        isTitleUiVisible = true;
        isStageUiVisible = true;
        break;
    case ViewState::StageSelect:
    case ViewState::ConfirmingStage:
        isStageUiVisible = true;
        break;
    }

    SpriteManager::GetInstance()->PreDraw();
    atmosphereTint_->Draw();
    if (isStageUiVisible) {
        frozenFogOverlay_->Draw();
        stagePanel_->Draw();
    }
    if (isSettingsUiVisible) {
        settingsUi_.DrawBackground();
    }

    TextRenderer::GetInstance()->PreDraw();
    if (isTitleUiVisible) {
        logoText_->Draw();
        pushToStartText_->Draw();
        settingsUi_.DrawShortcut();
    }
    if (isSettingsUiVisible) {
        settingsUi_.DrawSettingsText();
    }
    if (isStageUiVisible) {
        stageHeaderText_->Draw();
        stageNameText_->Draw();
        stageDescriptionText_->Draw();
        stagePageText_->Draw();
        stageControlsText_->Draw();
    }
    if (viewState_ == ViewState::StartingTutorial) {
        SpriteManager::GetInstance()->PreDraw();
        simulationTint_->Draw();
        simulationScan_->Draw();
        TextRenderer::GetInstance()->PreDraw();
        simulationText_->Draw();
    }
}

// 現在表示するモデルや追加パーツを描画する。
void TitleScene::Draw3D()
{
    if (oceanSurface_ != nullptr) {
        oceanSurface_->Draw();
    }
    Object3dManager::GetInstance()->PreDraw();
    for (const auto& object : baseObjects_) {
        object->Draw();
    }
    if (aircraft_ != nullptr) {
        aircraft_->Draw();
    }

    DrawVisibleRoomObjects(nullptr);
}

// 指定されたステージ紹介部屋のモデル群を描画する。
void TitleScene::DrawRoomObjects(
    const std::vector<StageRoomObject>* roomObjects, ShadowMapRenderer* shadows)
{
    if (roomObjects == nullptr) { return; }
    for (const StageRoomObject& roomObject : *roomObjects) {
        if (shadows != nullptr) {
            roomObject.object->DrawShadow(*shadows);
        } else {
            roomObject.object->Draw();
        }
    }
}

// 部屋のモデルをレイトレーシング用のシーンへ登録する。
void TitleScene::SubmitRaytracingRoom(const std::vector<StageRoomObject>* roomObjects, DxrRenderer& renderer) {
    if (!roomObjects) { return; }
    for (const StageRoomObject& roomObject : *roomObjects) {
        if (roomObject.object) { roomObject.object->SubmitRaytracing(renderer); }
    }
}

// 描画対象をレイトレーシング用のシーンへ登録する。
bool TitleScene::SubmitRaytracingScene(DxrRenderer& renderer) {
    for (const auto& object : baseObjects_) {
        if (object) { object->SubmitRaytracing(renderer); }
    }
    if (aircraft_) { aircraft_->SubmitRaytracing(renderer); }
    if (!stages_.empty()) {
        if (stageRoomTransitionActive_) {
            float progress = Easing::Clamp01(stageRoomTransitionTime_ / kStageRoomTransitionDuration);
            if (progress < kRoomOutgoingVisibleEndProgress) { SubmitRaytracingRoom(FindStageRoomObjects(stages_[previousStageIndex_].id), renderer); }
            if (progress >= kRoomIncomingVisibleStartProgress) { SubmitRaytracingRoom(FindStageRoomObjects(stages_[nextStageIndex_].id), renderer); }
        } else { SubmitRaytracingRoom(FindStageRoomObjects(stages_[currentStageIndex_].id), renderer); }
    }
    return true;
}

// 遷移元と遷移先を考慮し、今必要な部屋だけを通常描画または影描画へ渡す。
void TitleScene::DrawVisibleRoomObjects(ShadowMapRenderer* shadows)
{

    if (!stages_.empty()) {
        if (stageRoomTransitionActive_) {
            const float progress = Easing::Clamp01(
                stageRoomTransitionTime_ / kStageRoomTransitionDuration);
            if (progress < kRoomOutgoingVisibleEndProgress) {
                DrawRoomObjects(
                    FindStageRoomObjects(stages_[previousStageIndex_].id), shadows);
            }
            if (progress >= kRoomIncomingVisibleStartProgress) {
                DrawRoomObjects(
                    FindStageRoomObjects(stages_[nextStageIndex_].id), shadows);
            }
        } else {
            DrawRoomObjects(
                FindStageRoomObjects(stages_[currentStageIndex_].id), shadows);
        }
    }
}

// 影を落とす対象のモデルを、影用の描画処理へ渡す。
void TitleScene::DrawShadow(ShadowMapRenderer& renderer)
{
    for (const auto& object : baseObjects_) { object->DrawShadow(renderer); }
    if (aircraft_ != nullptr) { aircraft_->DrawShadow(renderer); }
    // Use the same visibility rules during room swaps as the color pass.
    DrawVisibleRoomObjects(&renderer);
}

// タイトル背景に適した影の描画範囲と設定を返す。
ShadowSettings TitleScene::GetShadowSettings() const
{
    ShadowSettings settings;
    settings.enabled = true;
    settings.distance = kShadowDistance;
    settings.casterMargin = kShadowCasterMargin;
    settings.strength = kShadowStrength;
    settings.normalBias = kShadowNormalBias;
    settings.pcfRadius = 1.0f;
    return settings;
}

// 表示中の背景とステージに合わせて、照明や霧を更新する。
void TitleScene::UpdateSceneLighting()
{
    const auto& trans = TitleConfigLoader::Get().transitions;
    float roomAmount = 1.0f;
    if (viewState_ == ViewState::Title || viewState_ == ViewState::Settings ||
        viewState_ == ViewState::EnteringSettings || viewState_ == ViewState::LeavingSettings) {
        roomAmount = 0.0f;
    } else if (viewState_ == ViewState::EnteringStageSelect) {
        roomAmount = Easing::SmoothStep(animationTime_ / trans.stageEnterDurationSeconds);
    } else if (viewState_ == ViewState::LeavingStageSelect) {
        roomAmount = 1.0f - Easing::SmoothStep(animationTime_ / trans.stageReturnDurationSeconds);
    }
    const float frozenAmount = Easing::Clamp01(frozenRoomAmount_) * roomAmount;
    if (FogVolumeManager* fogVolumeManager = SceneManager::GetInstance()->GetFogVolumeManager()) {
        fogVolumeManager->SetColor(Lerp(kHangarFogColor,
            kFrozenFogColor, frozenAmount));
        const auto& volumes = fogVolumeManager->GetVolumes();
        if (volumes.size() > 0) {
            FogVolumeSettings floorFog = volumes[0];
            floorFog.density = std::lerp(kFloorFogBaseDensity, kFloorFogFrozenDensity, frozenAmount);
            fogVolumeManager->SetVolume(0, floorFog);
        }
        if (volumes.size() > 1) {
            FogVolumeSettings windowFog = volumes[1];
            windowFog.density = std::lerp(kWindowFogBaseDensity, kWindowFogFrozenDensity, frozenAmount);
            fogVolumeManager->SetVolume(1, windowFog);
        }
    }
    const auto ice = VisualPresetLibrary::GetInstance().GetLighting("stage03");
    const Vector3 color = Lerp(kHangarSunBaseColor,
        Vector3 { ice.color.x, ice.color.y, ice.color.z }, frozenAmount);
    const Vector3 ambient = Lerp(kHangarAmbientBaseColor,
        Vector3 { ice.ambient.x, ice.ambient.y, ice.ambient.z }, frozenAmount);
    LightManager* lights = LightManager::GetInstance();
    lights->SetDirectional({ color.x, color.y, color.z, 1.0f },
        kHangarSunDirection, std::lerp(kHangarSunIntensity, ice.intensity, frozenAmount));
    lights->SetAmbientColor(ambient);
    lights->SetAmbientIntensity(std::lerp(kHangarAmbientBaseIntensity, kFrozenAmbientIntensity, frozenAmount));
    lights->SetSpotLightColor(windowLightHandle_, {
        std::lerp(1.0f, kUpdateSceneLightingLightsSpotLightColorGreen, frozenAmount),
        std::lerp(kHangarWindowLightGreen, kFrozenWindowLightGreen, frozenAmount),
        std::lerp(kHangarWindowLightBlue, 1.0f, frozenAmount), 1.0f });
    const Vector3 fog = Lerp(kHangarSceneFogColor,
        kFrozenSceneFogColor, frozenAmount);
    SceneManager::GetInstance()->SetSceneFogColor({ fog.x, fog.y, fog.z, 1.0f });
}

// タイトル内のリソースと演出状態を片付ける。
void TitleScene::Finalize()
{
    SoundManager::GetInstance()->StopBgm();
    if (currentState_) currentState_->Exit(*this);
    currentState_ = nullptr;
    LightManager::GetInstance()->RemoveSpotLight(windowLightHandle_);
    windowLightHandle_ = kInvalidSpotLightHandle;
    Object3dManager::GetInstance()->SetDefaultCamera(nullptr);
}

// このクラスではこの描画経路を使用しないため、処理を行わない。
void TitleScene::DrawParticle() {}
// このクラスではこの描画経路を使用しないため、処理を行わない。
void TitleScene::DrawImGui() {}

// タイトルの操作状態を切り替え、遷移先の開始処理を呼ぶ。
void TitleScene::ChangeState(ViewState state)
{
    ChangeState(GetTitleState(state));
}

// タイトルの操作状態を切り替え、遷移先の開始処理を呼ぶ。
void TitleScene::ChangeState(const BaseTitleState& state)
{
    if (currentState_ == &state) return;
    if (currentState_) currentState_->Exit(*this);
    animationTime_ = 0.0f;
    currentState_ = &state;
    viewState_ = state.GetType();
    currentState_->Enter(*this);
}

// 設定画面が見やすい位置へカメラを配置する。
void TitleScene::UpdateSettingsCamera()
{
    camera_->LookAt(kSettingsEye, kSettingsTarget);
    camera_->Update();
}
