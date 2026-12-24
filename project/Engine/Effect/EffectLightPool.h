#pragma once
#include "Engine/Math/MathStruct.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

enum class CombatLight { Shield, Muzzle, Beam, Count };

struct CombatLightSettings {
    Vector4 color { 1, 1, 1, 1 };
    float intensity = 0;
    float radius = 10;
    float maxDistance = 150;
    int priority = 50;
};

struct EffectLightPoolSettings {
    bool isEnabled = true;
    bool isMergingEnabled = true;
    bool areShadowsEnabled = false;
    int maxActiveLights = 8;
    int maxCandidates = 64;
    std::array<CombatLightSettings, static_cast<size_t>(CombatLight::Count)> combatLights {};
};

struct EffectLightProfile {
    int priority = 50;
    int maxInstances = 8;
    float maxDistance = 150.0f;
    float mergeDistance = 0.0f;
    float durationSeconds = 0.0f;
};

struct EffectLightRequest {
    uint64_t sourceId = 0;
    const void* group = nullptr;
    Vector3 position {};
    Vector4 color {};
    float intensity = 0;
    float radius = 0;
    float decay = 2;
    EffectLightProfile profile {};
};

// Requests live for one update. Only source IDs survive between frames.
class EffectLightPool {
public:
    static constexpr int kCapacity = 8;
    static constexpr int kCandidateCapacity = 64;

    void BeginFrame(const EffectLightPoolSettings& settings, const Vector3& cameraPosition)
    {
        settings_ = settings;
        settings_.maxCandidates = std::clamp(settings.maxCandidates, 0, kCandidateCapacity);
        settings_.maxActiveLights = std::clamp(settings.maxActiveLights, 0, kCapacity);
        cameraPosition_ = cameraPosition;
        count_ = 0;
        submitted_ = 0;
        merged_ = 0;
    }

    void Request(const EffectLightRequest& request)
    {
        constexpr float kMinLightRadius = 0.1f;
        constexpr float kDistanceScorePenalty = 10.0f;
        if (!settings_.isEnabled || settings_.maxCandidates == 0 || settings_.maxActiveLights == 0 ||
            request.profile.maxInstances <= 0 || !(request.intensity > 0) || !(request.radius > kMinLightRadius)) { return; }
        ++submitted_;
        const float distanceSquared = DistanceSquared(request.position, cameraPosition_);
        const float reach = request.profile.maxDistance + request.radius;
        if (!std::isfinite(distanceSquared) || distanceSquared > reach * reach) { return; }

        float score = static_cast<float>(request.profile.priority);
        score -= kDistanceScorePenalty * distanceSquared / (reach * reach);
        for (const auto& slot : slots_) {
            if (slot.handle_ != kInvalidHandle && slot.sourceId_ == request.sourceId) {
                score += 2.0f;
                break;
            }
        }

        int groupCount = 0;
        int weakestGroup = -1;
        int weakest = 0;
        for (int index = 0; index < count_; ++index) {
            auto& candidate = candidates_[index];
            if (candidate.score_ < candidates_[weakest].score_) { weakest = index; }
            if (candidate.request_.group != request.group) { continue; }
            const float mergeDistance = request.profile.mergeDistance;
            if (settings_.isMergingEnabled && mergeDistance > 0 &&
                DistanceSquared(candidate.request_.position, request.position) <= mergeDistance * mergeDistance) {
                Merge(candidate, request);
                if (score > candidate.score_) {
                    candidate.score_ = score;
                    candidate.request_.sourceId = request.sourceId;
                }
                ++merged_;
                return;
            }
            ++groupCount;
            if (weakestGroup < 0 || candidate.score_ < candidates_[weakestGroup].score_) { weakestGroup = index; }
        }
        if (groupCount >= request.profile.maxInstances) {
            weakest = weakestGroup;
        } else if (count_ < settings_.maxCandidates) {
            candidates_[count_++] = { request, score, 1, request.radius, request.intensity };
            return;
        }
        if (score > candidates_[weakest].score_) {
            candidates_[weakest] = { request, score, 1, request.radius, request.intensity };
        }
    }

    int Select()
    {
        const int selected = (std::min)(count_, settings_.maxActiveLights);
        for (int index = 0; index < selected; ++index) {
            int best = index;
            for (int next = index + 1; next < count_; ++next) {
                if (candidates_[next].score_ > candidates_[best].score_) { best = next; }
            }
            if (best != index) { std::swap(candidates_[index], candidates_[best]); }
        }
        return selected;
    }

    const EffectLightRequest& GetRequest(int index) const { return candidates_[index].request_; }
    int GetSubmittedCount() const { return submitted_; }
    int GetMergedCount() const { return merged_; }
    int GetCandidateCount() const { return count_; }
    int GetActiveCount() const { return activeCount_; }
    const EffectLightRequest& GetActiveLight(int index) const { return slots_[index].light_; }
    void RequestCombatLight(CombatLight type, const Vector3& position, float strength)
    {
        const auto index = static_cast<size_t>(type);
        const auto& light = settings_.combatLights[index];
        constexpr uint64_t kFirstCombatId = 1ull << 32;
        Request({ kFirstCombatId + index, &light, position, light.color, light.intensity * strength,
            light.radius, 2.0f, { light.priority, 1, light.maxDistance } });
    }
    void Commit();
    void Clear();

private:
    static constexpr uint32_t kInvalidHandle = 0xffffffffu;
    struct Slot {
        uint32_t handle_ = kInvalidHandle;
        uint64_t sourceId_ = 0;
        EffectLightRequest light_ {};
    };
    struct Candidate {
        EffectLightRequest request_;
        float score_;
        int members_;
        float baseRadius_;
        float peakIntensity_;
    };
    static float DistanceSquared(const Vector3& a, const Vector3& b)
    {
        const float x = a.x - b.x;
        const float y = a.y - b.y;
        const float z = a.z - b.z;
        return x * x + y * y + z * z;
    }

    static void Merge(Candidate& candidate, const EffectLightRequest& other)
    {
        auto& light = candidate.request_;
        ++candidate.members_;
        light.position.x += (other.position.x - light.position.x) / candidate.members_;
        light.position.y += (other.position.y - light.position.y) / candidate.members_;
        light.position.z += (other.position.z - light.position.z) / candidate.members_;
        constexpr float kMergeMaxIntensityScale = 1.5f;
        constexpr float kMergeAddedIntensityFactor = 0.25f;
        constexpr float kMaxMergedLightIntensity = 64.0f;
        constexpr float kMergeMaxRadiusScale = 1.4f;
        constexpr float kMergeAddedRadiusFactor = 0.1f;
        candidate.peakIntensity_ = (std::max)(candidate.peakIntensity_, other.intensity);
        light.intensity = (std::min)(candidate.peakIntensity_ * kMergeMaxIntensityScale, light.intensity + other.intensity * kMergeAddedIntensityFactor);
        light.intensity = (std::min)(kMaxMergedLightIntensity, (std::max)(candidate.peakIntensity_, light.intensity));
        light.radius = (std::min)(candidate.baseRadius_ * kMergeMaxRadiusScale, light.radius + candidate.baseRadius_ * kMergeAddedRadiusFactor);
    }

    EffectLightPoolSettings settings_ {};
    Vector3 cameraPosition_ {};
    std::array<Candidate, kCandidateCapacity> candidates_ {};
    std::array<Slot, kCapacity> slots_ {};
    int count_ = 0;
    int submitted_ = 0;
    int merged_ = 0;
    int activeCount_ = 0;
};
