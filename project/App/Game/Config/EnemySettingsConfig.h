// 通常敵の戦闘バランス・落下演出パラメータを SettingsJson/Enemy/ から読み込む設定ローダー。
#pragma once

#include "Engine/math/MathStruct.h"
#include <cstdint>

struct EnemyFallOutConfig {
    float gravity = 42.0f;
    float maxDurationSeconds = 4.0f;
    float smokeIntervalSeconds = 0.09f;
    float offscreenMarginPixels = 160.0f;
    Vector3 initialVelocity { 6.0f, 5.0f, 3.0f };
    Vector3 initialAngularVelocity { 3.2f, 4.5f, 5.2f };
};

struct EnemyCommonConfig {
    Vector3 defaultScale { 2.0f, 2.0f, 2.0f };
    float defaultCollisionRadius = 3.0f;
    EnemyFallOutConfig fallOut;
};

struct NormalEnemyTypeConfig {
    float hp = 4.0f;
    Vector3 scale { 3.0f, 3.0f, 3.0f };
    float fireIntervalSeconds = 2.0f;
    float bulletSpeed = 0.48f;
    bool radialShotEnabled = true;
    float leadPredictionRatio = 0.65f;
    float maxLeadDistanceRatio = 0.75f;
};

struct ArmoredEnemyTypeConfig {
    float hp = 10.0f;
    Vector3 scale { 2.6f, 2.6f, 2.6f };
    Vector4 color { 0.38f, 0.42f, 0.50f, 1.0f };
    int32_t fireIntervalFrames = 60;
    float bulletSpeed = 0.80f;
    bool radialShotEnabled = false;
};

struct MoveEnemyTypeConfig {
    float hp = 4.0f;
    float moveSpeed = 2.0f;
    float amplitude = 5.0f;
    float frequency = 2.0f;
    float fireIntervalSeconds = 1.0f;
    float bulletSpeed = 0.80f;
};

struct SwarmEnemyTypeConfig {
    float hp = 1.0f;
    Vector3 scale { 0.58f, 0.58f, 0.58f };
    float collisionRadius = 1.15f;
    float exitX = 40.0f;
    float startX = 38.0f;
    float bulletSpeed = 1.15f;
    float fadeOutDurationSeconds = 0.70f;
    float attackIntervalBaseSeconds = 0.90f;
    float initialAttackDelayBaseSeconds = 0.35f;
    int32_t maximumShots = 2;
};

struct PaintShooterEnemyTypeConfig {
    float hp = 7.0f;
    float fireIntervalSeconds = 1.5f;
    float bulletSpeed = 0.85f;
};

struct DashEnemyTypeConfig {
    float teleportDespawnDistance = 300.0f;
    Vector4 idleColor { 0.70f, 0.78f, 0.88f, 1.0f };
    Vector4 lockedColor { 1.0f, 0.20f, 0.16f, 1.0f };
    Vector4 dashColor { 1.0f, 0.04f, 0.02f, 1.0f };
};

struct StrafeEnemyTypeConfig {
    Vector3 scale { 4.0f, 2.5f, 4.0f };
    Vector4 color { 1.0f, 0.65f, 0.08f, 1.0f };
    float passedDistance = 30.0f;
    float teleportDistance = 240.0f;
};

struct LoopEnemyTypeConfig {
    Vector3 scale { 2.4f, 1.8f, 4.2f };
    Vector4 color { 1.0f, 0.48f, 0.12f, 1.0f };
    float defaultActivationDistance = 120.0f;
    float passedDistance = 30.0f;
    float teleportDistance = 240.0f;
};

struct PaceEnemyTypeConfig {
    float displayScale = 4.0f;
    float passedDistance = 30.0f;
    float teleportDistance = 240.0f;
};

struct TurretEnemyTypeConfig {
    float passedDistance = 40.0f;
    float aimToleranceCosine = 0.9961947f;
};

struct EnemySettingsConfig {
    EnemyCommonConfig common;
    NormalEnemyTypeConfig normal;
    ArmoredEnemyTypeConfig armored;
    MoveEnemyTypeConfig move;
    SwarmEnemyTypeConfig swarm;
    PaintShooterEnemyTypeConfig paintShooter;
    DashEnemyTypeConfig dash;
    StrafeEnemyTypeConfig strafe;
    LoopEnemyTypeConfig loop;
    PaceEnemyTypeConfig pace;
    TurretEnemyTypeConfig turret;
};

// 読み込み済みの通常敵設定を返す（初回は自動読み込み）。
const EnemySettingsConfig& GetEnemySettingsConfig();

// SettingsJson/Enemy/ の各JSONファイルを再読み込みする。
void ReloadEnemySettingsConfig();
