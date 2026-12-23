#include "App/Game/Player/PlayerWingPods.h"
#include "App/Game/Config/PlayerSettingsConfig.h"
#include "App/Game/Player/PlayerAnimation.h"
#include "Engine/3D/ModelManager.h"
#include "Engine/3D/Object3dManager.h"
#include "Engine/Animation/AnimationActor.h"
#include "Engine/math/MathUtility.h"
#include <cmath>
#include <numbers>

void PlayerWingPods::Initialize(const PlayerAnimation& animation, Camera* camera)
{
    recoil_ = {};
    phaseRadians_ = 0.0f;
    for (size_t index = 0; index < pods_.size(); ++index) {
        auto& pod = pods_[index];
        pod.reset();
        if (!animation.GetAssaultMuzzlePosition(index == 0)) { continue; }
        pod = std::make_unique<Object3d>();
        pod->Initialize(Object3dManager::GetInstance());
        pod->SetModel(ModelManager::GetInstance()->Load(GetPlayerSettingsConfig().wingPods.modelPath));
        pod->SetCamera(camera);
        pod->SetEnableLighting(false);
        pod->SetCastShadow(false);
        pod->SetReceiveShadow(false);
        pod->SetRaytracingEnabled(false);
    }
}

void PlayerWingPods::SetCamera(Camera* camera)
{
    for (auto& pod : pods_) {
        if (pod) { pod->SetCamera(camera); }
    }
}

void PlayerWingPods::Draw() const
{
    for (const auto& pod : pods_) {
        if (pod) { pod->Draw(); }
    }
}

void PlayerWingPods::Update(const PlayerAnimation& animation, const Vector3& scale, const Vector3& aimPoint,
    float deltaTimeSeconds, bool hasFired, bool isLeftShot)
{
    if (!pods_[0] && !pods_[1]) { return; }
    const auto& settings = GetPlayerSettingsConfig().wingPods;
    phaseRadians_ = std::fmod(phaseRadians_ + deltaTimeSeconds * settings.hoverRateRadiansPerSecond,
        2.0f * std::numbers::pi_v<float>);
    const auto& visual = animation.GetVisual()->GetObject()->GetWorldMatrix();
    const Vector3 visualUp = Normalize(MathUtility::TransformDirection({ 0, 1, 0 }, visual));
    const Vector3 forward = Normalize(MathUtility::TransformDirection({ 0, 0, 1 }, visual));
    for (size_t index = 0; index < pods_.size(); ++index) {
        auto& pod = pods_[index];
        if (!pod) { continue; }
        const bool isLeft = index == 0;
        const auto muzzle = animation.GetAssaultMuzzlePosition(isLeft);
        if (!muzzle) { continue; }
        float& recoil = recoil_[index];
        recoil *= std::exp(-settings.recoilDecayPerSecond * deltaTimeSeconds);
        if (hasFired && isLeft == isLeftShot) { recoil = 1.0f; }

        // モデル原点が砲口。照準と機体の傾きに追従し、揺れと反動は砲口を支点にする。
        Vector3 direction = Normalize(aimPoint - *muzzle);
        if (Dot(direction, forward) < settings.minAimDot) { direction = forward; }
        const Vector3 right = Normalize(Cross(visualUp, direction));
        const Vector3 up = Cross(direction, right);
        const Matrix4x4 aimWorld {{
            { right.x, right.y, right.z, 0 }, { up.x, up.y, up.z, 0 },
            { direction.x, direction.y, direction.z, 0 }, { muzzle->x, muzzle->y, muzzle->z, 1 }
        }};
        const float phase = phaseRadians_ + static_cast<float>(index) * settings.phaseDifferenceRadians;
        float roll = settings.rollRadians + settings.hoverRollRadians * std::sin(phase);
        if (!isLeft) { roll = -roll; }
        const float pitch = settings.pitchRadians + settings.hoverPitchRadians * std::cos(phase) + recoil * settings.recoilRadians;
        const Vector3 pivot { pitch, 0.0f, roll };
        const auto local = MatrixMath::MakeAffineMatrix(scale * settings.scale, pivot, {});
        pod->SetCustomWorldMatrix(MatrixMath::Multiply(local, aimWorld));
        pod->Update();
    }
}
