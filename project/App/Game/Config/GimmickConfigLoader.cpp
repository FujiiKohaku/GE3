// ステージギミック・ハザード・アイテム・環境生物の設定を SettingsJson/Gimmick/ から読み込む設定ローダー。
#include "App/Game/Config/GimmickConfigLoader.h"
#include "App/Game/Config/JsonReadHelper.h"

namespace {
using namespace JsonReadHelper;
constexpr const char* kHazardsAndItemsPath = "resources/SettingsJson/Gimmick/HazardsAndItems.json";
constexpr const char* kEnvironmentPath = "resources/SettingsJson/Gimmick/Environment.json";

GimmickSettingsConfig gGimmickSettings;
bool gIsGimmickSettingsLoaded = false;

void LoadHazardsAndItems(GimmickSettingsConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kHazardsAndItemsPath, root, "GimmickSettingsConfig")) {
        return;
    }

    if (const auto it = root.find("SavePoint"); it != root.end() && it->is_object()) {
        const auto& s = *it;
        ReadFloat(s, "BoundaryHalfWidth", dst.savePoint.boundaryHalfWidth, 0.1f);
        ReadFloat(s, "BoundaryHeight", dst.savePoint.boundaryHeight, 0.1f);
        ReadFloat(s, "BoundaryCenterHeight", dst.savePoint.boundaryCenterHeight);
        ReadFloat(s, "BoundaryOpacity", dst.savePoint.boundaryOpacity, 0.0f);
        ReadFloat(s, "BoundaryOpacityAmplitude", dst.savePoint.boundaryOpacityAmplitude, 0.0f);
        ReadFloat(s, "ArrivalDurationSeconds", dst.savePoint.arrivalDurationSeconds, 0.1f);
        ReadFloat(s, "ArrivalFadeSeconds", dst.savePoint.arrivalFadeSeconds, 0.01f);
        ReadFloat(s, "BoundaryFadeSeconds", dst.savePoint.boundaryFadeSeconds, 0.01f);
        ReadFloat(s, "PreviewDistance", dst.savePoint.previewDistance, 10.0f);
        ReadFloat(s, "BehindDistance", dst.savePoint.behindDistance, 0.0f);
        ReadFloat(s, "MinTriggerHalfWidth", dst.savePoint.minTriggerHalfWidth, 0.1f);
        ReadFloat(s, "MinTriggerHalfHeight", dst.savePoint.minTriggerHalfHeight, 0.1f);
        ReadString(s, "ArrivalText", dst.savePoint.arrivalText);
        ReadFloat(s, "BodyRoughness", dst.savePoint.bodyRoughness, 0.0f);
        ReadFloat(s, "BodyMetallic", dst.savePoint.bodyMetallic, 0.0f);
        ReadFloat(s, "BodySpecularStrength", dst.savePoint.bodySpecularStrength, 0.0f);
        ReadVec3(s, "BoundaryColor", dst.savePoint.boundaryColor);
        ReadFloat(s, "IdlePulseSpeed", dst.savePoint.idlePulseSpeed, 0.0f);
        ReadFloat(s, "IdleGlowBaseStrength", dst.savePoint.idleGlowBaseStrength, 0.0f);
        ReadFloat(s, "IdleGlowAmplitude", dst.savePoint.idleGlowAmplitude, 0.0f);
        ReadFloat(s, "ActivatedBoundaryInitialAlpha", dst.savePoint.activatedBoundaryInitialAlpha, 0.0f);
        ReadFloat(s, "ActivatedGlowBaseStrength", dst.savePoint.activatedGlowBaseStrength, 0.0f);
        ReadFloat(s, "ActivatedGlowBurstStrength", dst.savePoint.activatedGlowBurstStrength, 0.0f);
        ReadFloat(s, "HudBaseScale", dst.savePoint.hudBaseScale, 0.05f);
        ReadFloat(s, "ArrivalPanelCenterYRatio", dst.savePoint.arrivalPanelCenterYRatio);
        ReadFloat(s, "ArrivalFlashDurationSeconds", dst.savePoint.arrivalFlashDurationSeconds, 0.01f);
        ReadFloat(s, "ArrivalTextOffsetX", dst.savePoint.arrivalTextOffsetX);
        ReadFloat(s, "ArrivalTextOffsetY", dst.savePoint.arrivalTextOffsetY);
        ReadFloat(s, "ArrivalTextBaseFontSize", dst.savePoint.arrivalTextBaseFontSize, 1.0f);
        ReadFloat(s, "ArrivalPanelWidth", dst.savePoint.arrivalPanelWidth, 1.0f);
        ReadFloat(s, "ArrivalPanelHeight", dst.savePoint.arrivalPanelHeight, 1.0f);
        ReadVec4(s, "ArrivalPanelColor", dst.savePoint.arrivalPanelColor);
    }

    if (const auto it = root.find("ElectricGate"); it != root.end() && it->is_object()) {
        const auto& e = *it;
        ReadIntMin(e, "ContactDamage", dst.electricGate.contactDamage, 0);
        ReadFloat(e, "ShapeIntervalSeconds", dst.electricGate.shapeIntervalSeconds, 0.005f);
        ReadFloat(e, "LowerArcHeight", dst.electricGate.lowerArcHeight);
        ReadFloat(e, "ArcHeightInterval", dst.electricGate.arcHeightInterval, 0.05f);
        ReadFloat(e, "ArcHalfWidth", dst.electricGate.arcHalfWidth, 0.1f);
        ReadFloat(e, "ArcJitterHeight", dst.electricGate.arcJitterHeight, 0.0f);
        ReadFloat(e, "ArcVisualWidth", dst.electricGate.arcVisualWidth, 0.01f);
        ReadFloat(e, "VisibleDistance", dst.electricGate.visibleDistance, 10.0f);
        ReadFloat(e, "BehindVisibleDistance", dst.electricGate.behindVisibleDistance, 0.0f);
        ReadVec3(e, "DischargeColor", dst.electricGate.dischargeColor);
        ReadFloat(e, "BodyRoughness", dst.electricGate.bodyRoughness, 0.0f);
        ReadFloat(e, "BodyMetallic", dst.electricGate.bodyMetallic, 0.0f);
        ReadFloat(e, "BodySpecularStrength", dst.electricGate.bodySpecularStrength, 0.0f);
        ReadFloat(e, "BranchMidOffsetX", dst.electricGate.branchMidOffsetX);
        ReadFloat(e, "BranchMidJitterY", dst.electricGate.branchMidJitterY, 0.0f);
        ReadFloat(e, "BranchEndOffsetX", dst.electricGate.branchEndOffsetX);
        ReadFloat(e, "BranchEndJitterY", dst.electricGate.branchEndJitterY, 0.0f);
        ReadFloat(e, "BranchMidSegmentWidth", dst.electricGate.branchMidSegmentWidth, 0.001f);
        ReadFloat(e, "BranchEndSegmentWidth", dst.electricGate.branchEndSegmentWidth, 0.001f);
        ReadFloat(e, "DischargeAlphaBase", dst.electricGate.dischargeAlphaBase, 0.0f);
        ReadFloat(e, "DischargeAlphaFlickerAmplitude", dst.electricGate.dischargeAlphaFlickerAmplitude, 0.0f);
        ReadFloat(e, "DischargeAlphaFlickerSpeed", dst.electricGate.dischargeAlphaFlickerSpeed, 0.0f);
        ReadFloat(e, "EmitterIdleBrightness", dst.electricGate.emitterIdleBrightness, 0.0f);
        ReadFloat(e, "EmitterWarningMinBrightness", dst.electricGate.emitterWarningMinBrightness, 0.0f);
        ReadFloat(e, "EmitterWarningBrightnessGain", dst.electricGate.emitterWarningBrightnessGain, 0.0f);
        ReadFloat(e, "EmitterDischargeBrightness", dst.electricGate.emitterDischargeBrightness, 0.0f);
        ReadFloat(e, "EmitterColorGreenRatio", dst.electricGate.emitterColorGreenRatio, 0.0f);
        ReadFloat(e, "EmitterColorBlueRatio", dst.electricGate.emitterColorBlueRatio, 0.0f);
    }

    if (const auto it = root.find("WaterPillars"); it != root.end() && it->is_object()) {
        const auto& w = *it;
        ReadIntMin(w, "ContactDamage", dst.waterPillars.contactDamage, 0);
        ReadFloat(w, "WarningDurationSeconds", dst.waterPillars.warningDurationSeconds, 0.05f);
        ReadFloat(w, "WarningLeadDistance", dst.waterPillars.warningLeadDistance, 0.0f);
        ReadFloat(w, "WarningEffectHeightOffset", dst.waterPillars.warningEffectHeightOffset);
        ReadFloat(w, "WarningPreviewStartRatio", dst.waterPillars.warningPreviewStartRatio, 0.0f);
        ReadFloat(w, "WarningPreviewDurationRatio", dst.waterPillars.warningPreviewDurationRatio, 0.01f);
        ReadFloat(w, "RisingDurationSeconds", dst.waterPillars.risingDurationSeconds, 0.05f);
        ReadFloat(w, "ActiveDurationSeconds", dst.waterPillars.activeDurationSeconds, 0.05f);
        ReadFloat(w, "FadingDurationSeconds", dst.waterPillars.fadingDurationSeconds, 0.05f);
        ReadFloat(w, "PreviewHeightRatio", dst.waterPillars.previewHeightRatio, 0.0f);
        ReadFloat(w, "CollisionHeightRatio", dst.waterPillars.collisionHeightRatio, 0.0f);
        ReadFloat(w, "PillarHeight", dst.waterPillars.pillarHeight, 1.0f);
        ReadFloat(w, "PillarRadius", dst.waterPillars.pillarRadius, 0.1f);
        ReadVec4(w, "PillarColor", dst.waterPillars.pillarColor);
    }

    if (const auto it = root.find("RecoveryItems"); it != root.end() && it->is_object()) {
        const auto& r = *it;
        ReadVec3(r, "Scale", dst.recoveryItems.scale);
        ReadVec4(r, "Color", dst.recoveryItems.color);
        ReadFloat(r, "CollisionRadius", dst.recoveryItems.collisionRadius, 0.1f);
        ReadFloat(r, "RotationSpeed", dst.recoveryItems.rotationSpeed);
        ReadFloat(r, "RotationXMultiplier", dst.recoveryItems.rotationXMultiplier);
        ReadFloat(r, "BobSpeed", dst.recoveryItems.bobSpeed);
        ReadFloat(r, "BobHeight", dst.recoveryItems.bobHeight, 0.0f);
        ReadIntMin(r, "HealAmount", dst.recoveryItems.healAmount, 0);
        ReadString(r, "PickupEffectName", dst.recoveryItems.pickupEffectName);
    }
}

void LoadEnvironment(GimmickSettingsConfig& dst)
{
    nlohmann::json root;
    if (!LoadJsonObject(kEnvironmentPath, root, "GimmickSettingsConfig")) {
        return;
    }

    if (const auto it = root.find("StageFloor"); it != root.end() && it->is_object()) {
        const auto& f = *it;
        auto& sf = dst.stageFloor;
        ReadFloat(f, "Stage01OceanSideMargin", sf.stage01OceanSideMargin, 0.0f);
        ReadFloat(f, "OceanForwardMargin", sf.oceanForwardMargin, 0.0f);
        ReadFloat(f, "OpenOceanRadiusMultiplier", sf.openOceanRadiusMultiplier, 0.1f);
        ReadFloat(f, "OpenOceanWidthPadding", sf.openOceanWidthPadding, 0.0f);
        ReadFloat(f, "OpenOceanWaveAmplitude", sf.openOceanWaveAmplitude, 0.0f);
        ReadFloat(f, "PlaneWidth", sf.planeWidth, 10.0f);
        ReadFloat(f, "DefaultPlaneTileWidth", sf.defaultPlaneTileWidth, 1.0f);
        ReadFloat(f, "DefaultPlaneTileLength", sf.defaultPlaneTileLength, 1.0f);
        ReadFloat(f, "PlaneRoughness", sf.planeRoughness, 0.0f);
        ReadFloat(f, "PlaneSpecularStrength", sf.planeSpecularStrength, 0.0f);
        ReadFloat(f, "IceRoughness", sf.iceRoughness, 0.0f);
        ReadFloat(f, "IceSpecularStrength", sf.iceSpecularStrength, 0.0f);
        ReadVec4(f, "IceColor", sf.iceColor);
        ReadIntMin(f, "BossSceneryClusterCount", sf.bossSceneryClusterCount, 0);
        ReadFloat(f, "BossSceneryClusterSpacing", sf.bossSceneryClusterSpacing, 1.0f);
        ReadFloat(f, "BossSceneryDistanceJitter", sf.bossSceneryDistanceJitter, 0.0f);
        ReadFloat(f, "BossSceneryMinSideDistance", sf.bossSceneryMinSideDistance, 0.0f);
        ReadFloat(f, "BossSceneryMaxSideDistance", sf.bossSceneryMaxSideDistance, sf.bossSceneryMinSideDistance);
        ReadFloat(f, "BossSceneryMinHeightOffset", sf.bossSceneryMinHeightOffset);
        ReadFloat(f, "BossSceneryMaxHeightOffset", sf.bossSceneryMaxHeightOffset, sf.bossSceneryMinHeightOffset);
        ReadFloat(f, "BossSceneryMinScale", sf.bossSceneryMinScale, 0.05f);
        ReadFloat(f, "BossSceneryMaxScale", sf.bossSceneryMaxScale, sf.bossSceneryMinScale);
        ReadFloat(f, "BossSceneryMinBrightness", sf.bossSceneryMinBrightness, 0.0f);
        ReadFloat(f, "BossSceneryMaxBrightness", sf.bossSceneryMaxBrightness, sf.bossSceneryMinBrightness);
        ReadIntMin(f, "BossSceneryMinPartCount", sf.bossSceneryMinPartCount, 1);
        ReadFloat(f, "BossSceneryMinFirstDistance", sf.bossSceneryMinFirstDistance, 0.0f);
        ReadFloat(f, "BossSceneryPreSpawnMargin", sf.bossSceneryPreSpawnMargin, 0.0f);
        ReadFloat(f, "BossSceneryFarClipMargin", sf.bossSceneryFarClipMargin, 0.0f);
        ReadFloat(f, "BossSceneryDrawDistanceAhead", sf.bossSceneryDrawDistanceAhead, 10.0f);
        ReadFloat(f, "BossSceneryDrawDistanceBehind", sf.bossSceneryDrawDistanceBehind, 0.0f);
        if (const auto lit = f.find("BossSceneryLayouts"); lit != f.end() && lit->is_array()) {
            std::vector<std::vector<BossSceneryPartConfig>> parsedLayouts;
            for (const auto& layoutJson : *lit) {
                if (!layoutJson.is_array()) { continue; }
                std::vector<BossSceneryPartConfig> layout;
                for (const auto& partJson : layoutJson) {
                    if (!partJson.is_object()) { continue; }
                    BossSceneryPartConfig part {};
                    ReadString(partJson, "Model", part.modelPath);
                    ReadVec3(partJson, "Offset", part.offset);
                    ReadFloat(partJson, "Scale", part.scale, 0.01f);
                    ReadString(partJson, "Material", part.materialPath);
                    if (!part.modelPath.empty()) {
                        layout.push_back(std::move(part));
                    }
                }
                if (!layout.empty()) {
                    parsedLayouts.push_back(std::move(layout));
                }
            }
            if (!parsedLayouts.empty()) {
                sf.bossSceneryLayouts = std::move(parsedLayouts);
            }
        }
    }

    if (const auto it = root.find("FishSchool"); it != root.end() && it->is_object()) {
        const auto& f = *it;
        ReadIntMin(f, "FishCount", dst.fishSchool.fishCount, 0);
        ReadVec3(f, "Scale", dst.fishSchool.scale);
        ReadFloat(f, "CrossingDurationSeconds", dst.fishSchool.crossingDurationSeconds, 0.1f);
        ReadFloat(f, "HeightOffset", dst.fishSchool.heightOffset);
        ReadFloat(f, "JumpHeight", dst.fishSchool.jumpHeight, 0.0f);
        ReadIntMin(f, "DepthBandCount", dst.fishSchool.depthBandCount, 1);
        ReadFloat(f, "DepthBandSpacing", dst.fishSchool.depthBandSpacing);
        ReadFloat(f, "PitchAmplitude", dst.fishSchool.pitchAmplitude, 0.0f);
        ReadFloat(f, "CooldownBaseSeconds", dst.fishSchool.cooldownBaseSeconds, 0.0f);
        ReadFloat(f, "CooldownVariationFrequency", dst.fishSchool.cooldownVariationFrequency, 0.0f);
        ReadFloat(f, "CooldownVariationSeconds", dst.fishSchool.cooldownVariationSeconds, 0.01f);
        ReadFloat(f, "CrossingHalfWidth", dst.fishSchool.crossingHalfWidth, 1.0f);
        ReadFloat(f, "InitialCooldownSeconds", dst.fishSchool.initialCooldownSeconds, 0.0f);
        ReadFloat(f, "WaveFrequency", dst.fishSchool.waveFrequency, 0.0f);
        ReadFloat(f, "WavePhaseStep", dst.fishSchool.wavePhaseStep);
        ReadIntMin(f, "FormationColumnCount", dst.fishSchool.formationColumnCount, 1);
        ReadFloat(f, "FormationCenterColumnOffset", dst.fishSchool.formationCenterColumnOffset);
        ReadFloat(f, "FormationSideSpacing", dst.fishSchool.formationSideSpacing);
        ReadFloat(f, "FormationBaseAheadDistance", dst.fishSchool.formationBaseAheadDistance);
        ReadFloat(f, "FormationColumnAheadSpacing", dst.fishSchool.formationColumnAheadSpacing);
        ReadFloat(f, "FormationRowAheadSpacing", dst.fishSchool.formationRowAheadSpacing);
    }

    if (const auto it = root.find("Seabirds"); it != root.end() && it->is_object()) {
        const auto& b = *it;
        ReadIntMin(b, "BirdCount", dst.seabirds.birdCount, 0);
        ReadVec3(b, "Scale", dst.seabirds.scale);
        ReadVec4(b, "Color", dst.seabirds.color);
        ReadFloat(b, "HeightAboveSea", dst.seabirds.heightAboveSea);
        ReadIntMin(b, "HeightBandCount", dst.seabirds.heightBandCount, 1);
        ReadFloat(b, "HeightBandSpacing", dst.seabirds.heightBandSpacing);
        ReadFloat(b, "BobbingFrequency", dst.seabirds.bobbingFrequency, 0.0f);
        ReadFloat(b, "BobbingAmplitude", dst.seabirds.bobbingAmplitude, 0.0f);
        ReadFloat(b, "BankingFrequency", dst.seabirds.bankingFrequency, 0.0f);
        ReadFloat(b, "BankingAmplitude", dst.seabirds.bankingAmplitude, 0.0f);
        ReadFloat(b, "BasePhaseSpeed", dst.seabirds.basePhaseSpeed, 0.0f);
        ReadIntMin(b, "SpeedVariationBandCount", dst.seabirds.speedVariationBandCount, 1);
        ReadFloat(b, "SpeedVariationStep", dst.seabirds.speedVariationStep);
        ReadFloat(b, "PhaseOffsetStep", dst.seabirds.phaseOffsetStep);
        ReadIntMin(b, "FormationLaneCount", dst.seabirds.formationLaneCount, 1);
        ReadFloat(b, "FormationCenterLaneOffset", dst.seabirds.formationCenterLaneOffset);
        ReadFloat(b, "FormationLaneSpacing", dst.seabirds.formationLaneSpacing);
        ReadFloat(b, "SideSwayAmplitude", dst.seabirds.sideSwayAmplitude, 0.0f);
        ReadFloat(b, "BaseAheadDistance", dst.seabirds.baseAheadDistance);
        ReadFloat(b, "LaneAheadSpacing", dst.seabirds.laneAheadSpacing);
    }
}
} // namespace

const GimmickSettingsConfig& GetGimmickSettingsConfig()
{
    if (!gIsGimmickSettingsLoaded) {
        ReloadGimmickSettingsConfig();
    }
    return gGimmickSettings;
}

void ReloadGimmickSettingsConfig()
{
    GimmickSettingsConfig loaded {};
    LoadHazardsAndItems(loaded);
    LoadEnvironment(loaded);
    gGimmickSettings = std::move(loaded);
    gIsGimmickSettingsLoaded = true;
}
