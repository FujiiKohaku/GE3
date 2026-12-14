#pragma once
#include "Engine/DirectXCommon/DirectXCommon.h"
#include "ModelCommon.h"
#include "Object3d.h"

#include <string_view>
#include <vector>
#include <wrl.h>

// ===============================================
// モデルクラス：3Dモデルの描画を担当
// ===============================================
class Model {
public:
    // ===============================
    // メイン関数
    // ===============================
    void Initialize(ModelCommon* modelCommon, const std::string& directorypath, const std::string& filename); // 初期化（共通設定の受け取り）
    void Initialize(ModelCommon* modelCommon, const ModelData& modelData);
    void Draw(); // 描画
    void DrawDepth(uint32_t textureRootIndex = UINT_MAX);
    const Vector3& GetBoundsCenter() const { return boundsCenter_; }
    float GetBoundsRadius() const { return boundsRadius_; }

    // ===============================
    // 構造体定義
    // ===============================

    // ===============================
    // メンバ変数
    // ===============================
    // Objファイルから読み込んだモデルデータ
private:
    ModelData modelData_;
public:

    // getter
    const ModelData& GetModelData() const { return modelData_; }
    void SetTexture(const std::string& filePath, uint32_t materialIndex = 0);
    const std::string& GetTexture(uint32_t materialIndex = 0) const;
    const MaterialData& GetMaterial(uint32_t materialIndex) const;

private:
    friend class ModelManager;

    void CreateMeshResources(std::string_view modelPath);
    void ReleaseMeshBuffersForShutdownDiagnostics(std::string_view modelPath);
    Vector3 boundsCenter_ {};
    float boundsRadius_ = 0.0f;

    // 共通設定へのポインタ（DirectXデバイス・コマンドなどを使う）
    ModelCommon* modelCommon_ = nullptr;
};
