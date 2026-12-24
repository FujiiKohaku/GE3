// シーン切替後に画面へ色を重ね、徐々に薄くする引き継ぎ演出を扱う。
#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/SpriteManager.h"
#include "Engine/Math/Easing.h"
#include <algorithm>
#include <memory>
#include <cmath>

namespace PageTransition {
// 次に開くシーンへ渡す色と時間を保持する、一度限りの演出予約。
class RevealRequest {
public:
    // 共有インスタンスを返す。
    static RevealRequest& GetInstance() { static RevealRequest request; return request; }
    // 次のシーンで開始する画面色・継続時間などを予約する。
    void Request(const Vector4& color, float duration)
    {
        if (!std::isfinite(duration) || !std::isfinite(color.x) ||
            !std::isfinite(color.y) || !std::isfinite(color.z) || !std::isfinite(color.w)) { return; }
        constexpr float kMinTransitionDurationSeconds = 0.01f;
        hasPendingTransition_ = true;
        color_ = color;
        duration_ = (std::max)(duration, kMinTransitionDurationSeconds);
    }
    // 予約された演出を受け取り、同じ予約を繰り返し使わないよう消費する。
    bool Consume(Vector4& color, float& duration)
    {
        if (!hasPendingTransition_) { return false; }
        hasPendingTransition_ = false;
        color = color_;
        duration = duration_;
        return true;
    }
private:
    // 表示開始要求のインスタンスを作る。
    RevealRequest() = default;
    // コピー構築を禁止する。
    RevealRequest(const RevealRequest&) = delete;
    // コピー代入を禁止する。
    RevealRequest& operator=(const RevealRequest&) = delete;
    bool hasPendingTransition_ = false;
    Vector4 color_ = { 1.0f, 0.91f, 0.68f, 1.0f };
    float duration_ = 0.40f;
};

// 表示開始を要求する。
inline void RequestReveal(
    const Vector4& color = { 1.0f, 0.91f, 0.68f, 1.0f }, float duration = 0.40f)
{
    RevealRequest::GetInstance().Request(color, duration);
}

// 遷移先で予約を受け取り、画面を覆う色を時間とともに薄くする。
class RevealOverlay {
public:
    // 演出の予約がある場合だけ、画面全体を覆うスプライトを作る。
    void InitializeIfRequested()
    {
        if (!RevealRequest::GetInstance().Consume(color_, duration_)) {
            return;
        }
        elapsedTime_ = 0.0f;
        sprite_ = std::make_unique<Sprite>();
        sprite_->Initialize(
            SpriteManager::GetInstance(),
            "resources/Textures/white.png");
        sprite_->SetAnchorPoint({ 0.5f, 0.5f });
        sprite_->SetPosition({ 640.0f, 360.0f });
        sprite_->SetSize({ 1280.0f, 720.0f });
        sprite_->SetColor(color_);
        sprite_->Update();
    }

    // 重ねた色を徐々に薄くし、演出時間が終わったらスプライトを破棄する。
    void Update(float deltaTime)
    {
        if (!sprite_) {
            return;
        }
        elapsedTime_ += deltaTime;
        const float progress = std::clamp(elapsedTime_ / duration_, 0.0f, 1.0f);
        const float eased = Easing::SmoothStep(progress);
        Vector4 fadedColor = color_;
        fadedColor.w = color_.w * (1.0f - eased);
        sprite_->SetColor(fadedColor);
        sprite_->Update();
        if (progress >= 1.0f) {
            sprite_.reset();
        }
    }

    // 切替演出が残っている間だけ、画面を覆うスプライトを描画する。
    void Draw()
    {
        if (sprite_) {
            SpriteManager::GetInstance()->PreDraw();
            sprite_->Draw();
        }
    }

    // 保持しているスプライトを直ちに解放する。
    void Reset()
    {
        sprite_.reset();
        elapsedTime_ = 0.0f;
    }

private:
    std::unique_ptr<Sprite> sprite_;
    float elapsedTime_ = 0.0f;
    float duration_ = 0.40f;
    Vector4 color_ = { 1.0f, 0.91f, 0.68f, 1.0f };
};
}
