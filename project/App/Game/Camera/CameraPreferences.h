#pragma once
#include <filesystem>

class CameraPreferences {
public:
    float distance = 35.0f;
    float verticalFovDegrees = 25.783f;
    int preset = 0; // -1 means custom.
    // プリセットを順に切り替える。
    void CyclePreset(int direction);
    // 距離を調整する。
    void AdjustDistance(float amount);
    // 視野角を調整する。
    void AdjustFov(float degrees);
    // 垂直視野角を度からラジアンに換算して返す。
    float FovRadians() const;
    // 視野角ラジアンを増加させる。
    float BoostFovRadians() const;
    // 名前のプリセットを返す。
    const char* PresetName() const;
    // カメラ環境設定を読み込む。
    bool Load(const std::filesystem::path& path = "generated/settings/camera.json");
    // カメラ環境設定を保存する。
    bool Save(const std::filesystem::path& path = "generated/settings/camera.json") const;
};
