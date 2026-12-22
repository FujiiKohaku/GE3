#pragma once
#include "Engine/Animation/PlayAnimation.h"
#include "Engine/math/MathStruct.h"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class AnimationActor;
class Camera;
class Skeleton;

// 飛行モデルの姿勢、各クリップの再生時間と骨格に依存する座標を管理する。
class PlayerAnimation {
public:
    // コンストラクタ。
    PlayerAnimation();
    // デストラクタ。
    ~PlayerAnimation();
    // 飛行モデル・アニメーションクリップ・操舵連動ジョイントを初期化する。
    void Initialize(const std::string& flightModelPath, std::optional<Animation> preparedFlightAnimation,
        Camera* camera);
    // 飛行用スキニングモデル本体を返す。未初期化時は nullptr。
    AnimationActor* GetVisual() const { return flightVisual_.get(); }
    // 通常飛行時のクリップ進行と巡航ポーズ更新を行う。
    void UpdateFlight(float deltaTimeSeconds);
    // 墜落進行度（0〜1）に合わせて死亡落下ポーズを更新する。
    void UpdateDeath(float fallProgress);
    // ロール進行度（0〜1）と向きに合わせてロール演出ポーズを更新する。
    void UpdateRoll(float rollProgress, bool isRollingRight);
    // 操舵入力から機体バンク角・翼ひれ・上下傾きを滑らかに追従させる。
    void UpdateSteering(const Vector2& steering, float deltaTimeSeconds);
    // 操舵によるバンク角・翼ひれ・上下傾きを初期状態に戻す。
    void ResetSteering();
    // クリア演出などで翼の傾きと翼ひれを水平へ戻す。
    void LevelWings(float blend);
    // スキニングモデルへ現在の巡航ポーズを適用して更新する。
    void UpdateCruise(float deltaTimeSeconds);
    struct VictoryCamera {
        Vector3 position;
        Vector3 rotation;
        float verticalFovRadians;
    };
    std::optional<VictoryCamera> UpdateVictory(float progress);
    // 被弾リアクションクリップの再生を開始する。
    void PlayHit() { hitClipTime_ = 0.0f; }
    // 機体の基準姿勢に飛行補助の傾き・腰高さを反映してモデルへ適用する。
    void ApplyTransform(const EulerTransform& transform, bool useFlightVisualAssist, bool isAlive);
    // 死亡移行時の初期回転に現在の飛行見た目ピッチ・バンクを引き継ぐ。
    void ApplyDeathRotation(Vector3& rotation) const;
    // 設定画面演出時の機体配置・カメラ相対姿勢・専用アニメを更新する。
    void SetSettingsPresentation(Camera* camera, float progress, bool isActive);
    // 設定画面のUI合わせ用に、右外翼の基準点2か所のスクリーンUV座標を返す。
    std::optional<std::array<Vector2, 2>> GetSettingsWingScreenMatch(Camera* camera) const;
    // 左右アサルト銃口ジョイントのワールド座標を返す。
    std::optional<Vector3> GetAssaultMuzzlePosition(bool isLeft) const;

private:
    // 機体のピッチ角に見た目用の倍率・上限・前傾角を適用する。
    static float CalculateFlightVisualPitch(float pitchRadians);
    // 現在のバンク角を最大バンク角で割った正規化値（-1〜1目安）を返す。
    float CalculateNormalizedBank() const;
    // 左右バンク・上昇・下降の4方向クリップ用の重み配列を返す。
    std::array<float, 4> CalculateCruiseClipWeights(float normalizedBank) const;
    // 巡航時の腕・脚ジョイントの傾き姿勢を更新する。
    void UpdateCruiseLimbPose(Skeleton& skeleton, float steering);
    // 羽ばたき・4方向姿勢・被弾・設定画面クリップを骨格へ合成する。
    void ApplyCruisePose(Skeleton& skeleton);
    // 指定クリップの姿勢を現在の骨格へ上書きまたは加算合成する。
    void ApplyFlightClip(Skeleton& skeleton, const Animation& clip, float time, float weight, bool additive = false);
    // 羽ばたき・4方向姿勢・被弾クリップの再生時刻を進める。
    void AdvanceFlightClips(float deltaTime);
    // 操舵に応じた翼ひれジョイントの開閉姿勢を更新する。
    void UpdateWingFinPose(Skeleton& skeleton, float steering);
    // 指定クリップを進行度（0〜1）で評価して骨格へ適用する。
    void ApplyPose(size_t clipIndex, float progress, Skeleton& skeleton);
    std::unique_ptr<AnimationActor> flightVisual_;
    float flightVisualBank_ = 0.0f;
    float settingsPresentationProgress_ = 1.0f;
    std::optional<EulerTransform> settingsVisualTransform_;
    Animation settingsOpenAnimation_;
    Animation victoryAnimation_;
    void ApplyVictoryPose(float timeSeconds, Skeleton& skeleton);
    enum FlightClipIndex : size_t {
        Wingbeat, BankLeft, BankRight, UnusedFlightClip, Climb, Dive, HitReact, DeathFall, RollLeft, RollRight, FlightClipCount
    };
    // モデルに収録されたクリップ番号を維持する。
    static constexpr std::array kCruisePoseClips{ BankLeft, BankRight, Climb, Dive };
    std::array<Animation, FlightClipCount> flightClips_;
    std::array<float, HitReact> flightClipTimes_ {};
    float hitClipTime_ = -1.0f;
    float wingFinSteering_ = 0.0f;
    struct WingFinJoint {
        int32_t index;
        Quaternion restRotation;
        Vector3 restTranslation;
        float maxAngleRadians;
        bool opensOnRightSteering;
    };
    std::vector<WingFinJoint> wingFinJoints_;
    struct CruiseLimbJoint {
        int32_t index;
        Vector3 hingeAxis;
        float horizontalDegrees;
        float verticalDegrees;
    };
    std::vector<CruiseLimbJoint> cruiseLimbJoints_;
    float flightVisualVertical_ = 0.0f;
};
