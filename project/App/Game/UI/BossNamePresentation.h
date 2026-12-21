// ボス登場時に機械仕掛けのエンブレムとボス名を画面下部へ演出表示するHUDコンポーネント。
#pragma once

#include "Engine/2D/Sprite.h"
#include "Engine/2D/Text/Text.h"
#include <array>
#include <memory>
#include <string>

class BaseBoss;

class BossNamePresentation {
public:
    // ロード画面中にボス名演出で使用する文字グリフを事前生成する。
    static void PrepareFont(const char* fontPath);
    // スプライトとテキストを初期化する。
    void Initialize(const char* fontPath);
    // 再生状態を初期化する（ステージリスタートや再戦時用）。
    void Reset();
    // ボスの登場トリガーを監視し、演出タイムラインを更新する。
    void Update(const BaseBoss* boss, float deltaTimeSeconds);
    // エンブレム・装甲バナー・二重歯車・装飾ラインのスプライトを描画する。
    void DrawSprites();
    // 二つ名・英字名・カタカナ名のテキストを描画する。
    void DrawText();
    // 文字の上を走る光スウィープと退場フラッシュを描画する（DrawTextの後にSpriteManager::PreDraw()経由で呼ぶ）。
    void DrawLightSweep();

    // 現在演出を再生中かを返す。
    bool IsPlaying() const { return isPlaying_; }
    // 前面オーバーレイ（光スウィープ・退場フラッシュ）を描画すべき区間かを返す。
    bool IsLightSweepVisible() const { return isPlaying_ && isForegroundOverlayVisible_; }

private:
    void StartForBoss(const BaseBoss& boss);
    void ApplyTextAppearance(Text& text, const Vector4& fillColor, const Vector4& outlineColor,
        const Vector4& shadowColor, float alpha) const;

    // 多層装甲バナー＆中央透かし歯車
    std::unique_ptr<Sprite> backdropOuterSprite_;
    std::unique_ptr<Sprite> backdropSprite_;
    std::unique_ptr<Sprite> backdropInnerPanelSprite_;
    std::unique_ptr<Sprite> crestGearSprite_;
    std::unique_ptr<Sprite> leftSlashAccentSprite_;
    std::unique_ptr<Sprite> rightSlashAccentSprite_;

    // 上下フレーム＆四隅L字ブラケット
    std::unique_ptr<Sprite> topGoldBorderSprite_;
    std::unique_ptr<Sprite> bottomGoldBorderSprite_;
    std::unique_ptr<Sprite> topAccentLineSprite_;
    std::unique_ptr<Sprite> bottomAccentLineSprite_;
    std::array<std::unique_ptr<Sprite>, 8> cornerBrackets_;

    // メイン名左右の複線装飾ライン
    std::unique_ptr<Sprite> leftGlowLineSprite_;
    std::unique_ptr<Sprite> rightGlowLineSprite_;
    std::unique_ptr<Sprite> leftLineSprite_;
    std::unique_ptr<Sprite> rightLineSprite_;
    std::unique_ptr<Sprite> leftSubLineTopSprite_;
    std::unique_ptr<Sprite> leftSubLineBottomSprite_;
    std::unique_ptr<Sprite> rightSubLineTopSprite_;
    std::unique_ptr<Sprite> rightSubLineBottomSprite_;

    // 左右の噛み合う二重歯車機構
    std::unique_ptr<Sprite> leftGearBackdropSprite_;
    std::unique_ptr<Sprite> rightGearBackdropSprite_;
    std::unique_ptr<Sprite> leftGearGlowSprite_;
    std::unique_ptr<Sprite> rightGearGlowSprite_;
    std::unique_ptr<Sprite> leftSubGearSprite_;
    std::unique_ptr<Sprite> rightSubGearSprite_;
    std::unique_ptr<Sprite> leftGearSprite_;
    std::unique_ptr<Sprite> rightGearSprite_;

    // 二つ名装飾（── ◇ 海淵の機械大蛇 ◇ ──）
    std::unique_ptr<Sprite> leftTitleLineSprite_;
    std::unique_ptr<Sprite> rightTitleLineSprite_;
    std::unique_ptr<Sprite> leftDiamondSprite_;
    std::unique_ptr<Sprite> rightDiamondSprite_;

    // インパクト衝撃波・ダブル光スウィープ・退場シャットダウン閃光
    std::unique_ptr<Sprite> impactShockLineSprite_;
    std::unique_ptr<Sprite> lightSweepSprite_;
    std::unique_ptr<Sprite> lightSweepCoreSprite_;
    std::unique_ptr<Sprite> lightSweepTrailSprite_;
    std::unique_ptr<Sprite> exitFlashLineSprite_;

    std::unique_ptr<Text> titleText_;
    std::unique_ptr<Text> mainNameText_;
    std::unique_ptr<Text> subtitleText_;

    bool isInitialized_ = false;
    bool isPlaying_ = false;
    bool isForegroundOverlayVisible_ = false;
    bool hasPlayedForCurrentBoss_ = false;
    bool hasTitleText_ = false;
    bool hasSubtitleText_ = false;
    const BaseBoss* trackedBoss_ = nullptr;

    float elapsedSeconds_ = 0.0f;
    float gearAngleRadians_ = 0.0f;
    float crestGearAngleRadians_ = 0.0f;
    float baseMainHalfWidth_ = 140.0f;
    float baseTitleHalfWidth_ = 90.0f;
    float lastAppliedMainFontSize_ = 0.0f;
};
