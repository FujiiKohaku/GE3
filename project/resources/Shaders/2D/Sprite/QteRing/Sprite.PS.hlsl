#include "../Common/SpritePixelCommon.hlsli"
#include "../Common/ReticleStyle.hlsli"

// 洗練版 QTE UIシェーダー（羽根＋斜め面取りHUDテイスト、暗背景ハロー付きで明るい空・海でも高視認性）
// gEffect.strength:
//   0 = シールドQTE収縮タイミングリング（threshold: 0→1 接近度, phase: 展開/ジャスト発光）
//   1 = ホーミングQTEロック進捗リング（threshold: 0→1 ロック割合, amplitude: 目標数, phase: 全ロック完了パルス）
//   2 = 大きめ＆高精細 入力アイコン（キーキャップ／丸ボタン／マウスホイール／左クリック／RBバンパー／RTトリガー／✓）
//       amplitude: 0=長押し促し(▼), 1=押下キープ中(沈み発光), 2=離す促し(▲), 3=切替(⇄), 4=成功(✓)
//       speed:     0=PCキー, 1=コントローラー丸ボタン(X), 2=マウスホイール, 3=マウス左クリック, 4=肩バンパー(RB), 5=トリガー(RT)
//   3 = 未ロック敵ターゲット菱形ガイド
//   4 = 武器切替専用ワイドプレート（左:アサルト → 中央:入力 → 右:ホーミング を繋ぐ流れ矢印付き背景パネル）
//   5 = エイム移動ガイド（speed: 0=左スティック移動アニメーション, 1=マウス移動アニメーション, phase: 強調度）

static const float kTwoPi = 6.2831853f;

float BoxDistance(float2 position, float2 halfSize)
{
    float2 offset = abs(position) - halfSize;
    return length(max(offset, 0.0f)) + min(max(offset.x, offset.y), 0.0f);
}

float RoundedBoxDistance(float2 position, float2 halfSize, float radius)
{
    return BoxDistance(position, halfSize - radius) - radius;
}

float SegmentDistance(float2 p, float2 a, float2 b)
{
    float2 pa = p - a;
    float2 ba = b - a;
    float h = saturate(dot(pa, ba) / max(dot(ba, ba), 1e-5f));
    return length(pa - ba * h);
}

float DownChevronDistance(float2 p, float halfWidth, float height)
{
    float d1 = SegmentDistance(p, float2(-halfWidth, -height * 0.5f), float2(0.0f, height * 0.5f));
    float d2 = SegmentDistance(p, float2(0.0f, height * 0.5f), float2(halfWidth, -height * 0.5f));
    return min(d1, d2);
}

float UpChevronDistance(float2 p, float halfWidth, float height)
{
    float d1 = SegmentDistance(p, float2(-halfWidth, height * 0.5f), float2(0.0f, -height * 0.5f));
    float d2 = SegmentDistance(p, float2(0.0f, -height * 0.5f), float2(halfWidth, height * 0.5f));
    return min(d1, d2);
}

float RightChevronDistance(float2 p, float halfHeight, float width)
{
    float d1 = SegmentDistance(p, float2(-width * 0.5f, -halfHeight), float2(width * 0.5f, 0.0f));
    float d2 = SegmentDistance(p, float2(width * 0.5f, 0.0f), float2(-width * 0.5f, halfHeight));
    return min(d1, d2);
}

float LeftChevronDistance(float2 p, float halfHeight, float width)
{
    float d1 = SegmentDistance(p, float2(width * 0.5f, -halfHeight), float2(-width * 0.5f, 0.0f));
    float d2 = SegmentDistance(p, float2(-width * 0.5f, 0.0f), float2(width * 0.5f, halfHeight));
    return min(d1, d2);
}

float CheckmarkDistance(float2 p, float scale)
{
    float d1 = SegmentDistance(p, float2(-0.52f, 0.06f) * scale, float2(-0.12f, 0.46f) * scale);
    float d2 = SegmentDistance(p, float2(-0.12f, 0.46f) * scale, float2(0.60f, -0.44f) * scale);
    return min(d1, d2);
}

float FeatherTickDistance(float2 p, float halfLength, float halfWidth)
{
    float2 q = abs(p);
    return (q.x / max(halfLength, 1e-4f) + q.y / max(halfWidth, 1e-4f) - 1.0f) * min(halfLength, halfWidth);
}

float ChamferBoxDistance(float2 p, float2 halfSize, float chamfer)
{
    float2 q = abs(p) - halfSize;
    float box = length(max(q, 0.0f)) + min(max(q.x, q.y), 0.0f);
    float diag = (abs(p.x) + abs(p.y) - (halfSize.x + halfSize.y - chamfer)) * 0.70710678f;
    return max(box, diag);
}

float ClockwiseAngle01(float2 position)
{
    float angle = atan2(position.x, -position.y);
    return frac(angle / kTwoPi + 1.0f);
}

float4 RenderShieldTimingRing(float2 position, float2 spriteSize)
{
    float progress = saturate(gEffect.threshold);
    float holdingOrJust = saturate(gEffect.phase);
    float radius = length(position);
    float halfExtent = min(spriteSize.x, spriteSize.y) * 0.5f;

    float targetRadius = halfExtent * 0.30f;
    float outerStartRadius = halfExtent * 0.90f;
    float shrinkRadius = lerp(outerStartRadius, targetRadius, progress);

    // 明るい空や海の上でもリングが浮き立つ薄いダークハロー
    float darkHalo = (1.0f - smoothstep(targetRadius * 0.7f, shrinkRadius + 14.0f, radius)) * 0.24f;

    // 繊細な外周ガイド細線＋内側のジャスト判定リング＋収縮リング
    float guideRingDist = abs(radius - (targetRadius + 6.5f)) - 0.35f;
    float targetDist = abs(radius - targetRadius) - (1.3f + holdingOrJust * 1.1f);
    float shrinkDist = abs(radius - shrinkRadius) - (1.7f + holdingOrJust * 1.1f);

    float2 absPos = abs(position);
    float tickX = FeatherTickDistance(float2(absPos.x - (targetRadius + 11.0f), position.y), 8.0f, 2.3f);
    float tickY = FeatherTickDistance(float2(position.y, absPos.y - (targetRadius + 11.0f)), 2.3f, 8.0f);
    float ticksDist = min(tickX, tickY);

    float guideMask = ReticleStrokeMask(guideRingDist) * 0.45f;
    float targetMask = ReticleStrokeMask(targetDist);
    float shrinkMask = ReticleStrokeMask(shrinkDist);
    float ticksMask = ReticleStrokeMask(ticksDist);

    float3 dangerColor = float3(1.00f, 0.35f, 0.24f);
    float3 readyColor = float3(0.30f, 0.90f, 0.98f);
    float3 goldColor = float3(1.00f, 0.86f, 0.36f);

    float justWindow = smoothstep(0.50f, 0.86f, progress);
    float3 shrinkColor = lerp(dangerColor, readyColor, justWindow);
    shrinkColor = lerp(shrinkColor, goldColor, holdingOrJust);
    float3 targetColor = lerp(float3(0.95f, 0.98f, 1.0f), goldColor, max(justWindow * 0.55f, holdingOrJust));

    float innerGlow = (1.0f - smoothstep(0.0f, targetRadius, radius)) * (0.12f + 0.24f * max(justWindow, holdingOrJust));

    float strokeAlpha = saturate(max(max(targetMask, shrinkMask), max(ticksMask, guideMask)));
    float3 strokeColor = targetColor * max(max(targetMask, ticksMask), guideMask);
    strokeColor = lerp(strokeColor, shrinkColor, shrinkMask);

    float outlineDist = min(min(targetDist, shrinkDist), ticksDist);
    float4 lineResult = ComposeReticleColor(strokeColor, strokeAlpha, ReticleOutlineMask(outlineDist));

    float3 bgCol = lerp(float3(0.02f, 0.05f, 0.10f), shrinkColor, innerGlow / max(darkHalo + innerGlow, 0.0001f));
    float bgAlpha = saturate(darkHalo + innerGlow);
    float3 finalColor = lerp(bgCol, lineResult.rgb, lineResult.a / max(lineResult.a + bgAlpha * (1.0f - lineResult.a), 0.0001f));
    float finalAlpha = saturate(lineResult.a + bgAlpha * (1.0f - lineResult.a)) * gMaterial.color.a;
    return float4(finalColor, finalAlpha);
}

float4 RenderHomingProgressRing(float2 position, float2 spriteSize)
{
    float progress = saturate(gEffect.threshold);
    float segmentCount = max(gEffect.amplitude, 1.0f);
    float readyPulse = saturate(gEffect.phase);
    float radius = length(position);
    float halfExtent = min(spriteSize.x, spriteSize.y) * 0.5f;

    float ringRadius = halfExtent * 0.62f;
    float angle01 = ClockwiseAngle01(position);

    float segmentPhase = frac(angle01 * segmentCount);
    float notchGap = smoothstep(0.024f, 0.046f, min(segmentPhase, 1.0f - segmentPhase));

    float ringDist = abs(radius - ringRadius) - (2.4f + readyPulse * 0.9f);
    float hairlineDist = abs(radius - (ringRadius + 7.5f)) - 0.35f;
    float trackMask = ReticleStrokeMask(ringDist) * notchGap;
    float filledMask = trackMask * step(angle01, progress + 0.001f);
    float hairlineMask = ReticleStrokeMask(hairlineDist) * (0.35f + 0.35f * readyPulse);

    float pulseWavePhase = frac(gFrame.elapsedTime * 1.9f);
    float pulseWaveRadius = lerp(ringRadius, halfExtent * 0.94f, pulseWavePhase);
    float pulseWaveFade = (1.0f - pulseWavePhase) * readyPulse;
    float pulseDist = abs(radius - pulseWaveRadius) - 1.3f;
    float pulseMask = ReticleStrokeMask(pulseDist) * pulseWaveFade;

    float3 trackColor = float3(0.20f, 0.28f, 0.38f);
    float3 lockColor = float3(0.36f, 0.88f, 1.00f);
    float3 fullColor = float3(1.00f, 0.86f, 0.34f);
    float3 activeColor = lerp(lockColor, fullColor, readyPulse);

    float strokeAlpha = saturate(max(max(trackMask * 0.60f, hairlineMask), max(filledMask, pulseMask)));
    float3 strokeColor = lerp(trackColor, activeColor, saturate(filledMask + pulseMask + hairlineMask * 0.7f));
    float outlineMask = ReticleOutlineMask(ringDist) * notchGap * 0.88f;
    float4 result = ComposeReticleColor(strokeColor, strokeAlpha, outlineMask);
    result.a *= gMaterial.color.a;
    return result;
}

float4 RenderKeycapPrompt(float2 position, float2 spriteSize)
{
    float actionMode = gEffect.amplitude;
    float inputShape = gEffect.speed;
    float t = gFrame.elapsedTime;
    float3 accent = gMaterial.color.rgb;

    // Mode 4: 高視認性クリアチェックマークエンブレム（羽根を廃し、不透明ネイビー＋ゴールド二重枠＋拡散リングで構成）
    if (actionMode >= 3.5f) {
        float phase = saturate(gEffect.phase);
        float halfExtent = min(spriteSize.x, spriteSize.y) * 0.5f;
        float radius = length(position);
        float badgeR = halfExtent * 0.54f;

        // 出現直後に外へ広がるゴールドのショックウェーブリング
        float waveEase = 1.0f - pow(1.0f - phase, 3.0f);
        float waveR = lerp(badgeR + 2.0f, halfExtent * 0.94f, waveEase);
        float waveFade = (1.0f - smoothstep(0.15f, 1.0f, phase)) * smoothstep(0.0f, 0.06f, phase);
        float waveMask = ReticleStrokeMask(abs(radius - waveR) - 1.4f) * waveFade * 0.90f;

        // 明るい海・空の上でも輪郭が立つソフトなダークドロップシャドウ＋ゴールドグロー
        float dropShadow = (1.0f - smoothstep(badgeR - 2.0f, badgeR + 13.0f, length(position - float2(0.0f, 2.5f)))) * 0.42f;
        float rimGlow = (1.0f - smoothstep(badgeR, badgeR + 15.0f, radius)) * (0.28f + 0.18f * (1.0f - phase));

        // ほぼ完全不透明の深いネイビー円盤（中央に向かう放射グラデーション＋斜めガラス光沢）
        float discMask = 1.0f - smoothstep(badgeR - 0.8f, badgeR + 0.8f, radius);
        float radialGrad = 1.0f - saturate(radius / max(badgeR, 1.0f));
        float diagSheen = smoothstep(-badgeR * 0.8f, badgeR * 0.8f, -position.y + position.x * 0.45f) * 0.10f;
        float3 discCol = lerp(float3(0.028f, 0.062f, 0.125f), float3(0.068f, 0.135f, 0.235f), radialGrad * 0.72f)
            + diagSheen * float3(0.55f, 0.80f, 1.0f);

        // 内側の繊細なインナーヘアライン＆外周メインゴールドリング＆四方ノッチ
        float innerHair = ReticleStrokeMask(abs(radius - (badgeR - 6.2f)) - 0.25f) * 0.45f;
        float mainRingDist = abs(radius - badgeR) - 2.6f;
        float mainRingMask = ReticleStrokeMask(mainRingDist);
        float mainRingOutline = ReticleOutlineMask(mainRingDist);

        float2 absPos = abs(position);
        float notchOffset = badgeR + 7.5f;
        float tickX = FeatherTickDistance(float2(absPos.x - notchOffset, position.y), 5.5f, 2.0f);
        float tickY = FeatherTickDistance(float2(position.x, absPos.y - notchOffset), 2.0f, 5.5f);
        float notchDist = min(tickX, tickY);
        float notchMask = ReticleStrokeMask(notchDist) * 0.92f;
        float notchOutline = ReticleOutlineMask(notchDist) * 0.85f;

        // くっきり太めの純白チェックマーク（下にわずかなドロップシャドウ＋シャープな暗色縁取り）
        float2 checkPos = position - float2(0.0f, 1.0f);
        float checkScale = badgeR * 0.74f;
        float checkDist = CheckmarkDistance(checkPos, checkScale) - 3.6f;
        float checkShadow = (1.0f - smoothstep(-0.5f, 4.5f, CheckmarkDistance(checkPos - float2(0.0f, 2.6f), checkScale) - 3.4f)) * 0.52f;
        float checkStroke = ReticleStrokeMask(checkDist);
        float checkOutline = ReticleOutlineMask(checkDist);

        // ベース（ドロップシャドウ＋グロー＋不透明ネイビー円盤）
        float outerAlpha = saturate(max(dropShadow, rimGlow));
        float3 outerCol = lerp(float3(0.015f, 0.035f, 0.075f), accent, rimGlow / max(outerAlpha + 0.0001f, 0.0001f) * 0.78f);

        float baseAlpha = saturate(discMask * 0.97f + outerAlpha * (1.0f - discMask * 0.97f));
        float3 baseCol = lerp(outerCol, discCol, (discMask * 0.97f) / max(baseAlpha, 0.0001f));

        // 円盤上のチェックマーク影とインナーラインを合成
        baseCol = lerp(baseCol, lerp(accent, float3(1.0f, 1.0f, 1.0f), 0.35f), innerHair * discMask);
        baseCol *= (1.0f - checkShadow * discMask);

        // リング＋ノッチ＋ショックウェーブの合成
        float3 goldBright = lerp(accent, float3(1.0f, 0.98f, 0.88f), 0.32f);
        float frameAlpha = saturate(max(mainRingMask, max(notchMask, waveMask)));
        float frameOutline = saturate(max(mainRingOutline, notchOutline));
        float4 frameRes = ComposeReticleColor(goldBright, frameAlpha, frameOutline);

        // チェックマーク本体（出現直後の閃きフラッシュ付き）
        float flash = (1.0f - smoothstep(0.0f, 0.30f, phase)) * 0.25f;
        float3 checkCol = lerp(float3(0.98f, 0.99f, 1.0f), float3(1.0f, 0.96f, 0.82f), flash);
        float4 checkRes = ComposeReticleColor(checkCol, checkStroke, checkOutline);

        // レイヤー合成：ベース → ゴールド枠 → 純白チェックマーク
        float midAlpha = saturate(frameRes.a + baseAlpha * (1.0f - frameRes.a));
        float3 midCol = lerp(baseCol, frameRes.rgb, frameRes.a / max(midAlpha, 0.0001f));

        float finalAlpha = saturate(checkRes.a + midAlpha * (1.0f - checkRes.a)) * gMaterial.color.a;
        float3 finalCol = lerp(midCol, checkRes.rgb, checkRes.a / max(finalAlpha / max(gMaterial.color.a, 0.0001f), 0.0001f));
        return float4(finalCol, finalAlpha);
    }

    bool isPressPrompt = actionMode < 0.5f;
    bool isHolding = actionMode >= 0.5f && actionMode < 1.5f;
    bool isReleasePrompt = actionMode >= 1.5f && actionMode < 2.5f;
    bool isSwitchPrompt = actionMode >= 2.5f && actionMode < 3.5f;

    float pressAnim = 0.5f + 0.5f * sin(t * 7.5f);
    float keyOffsetY = 14.0f;
    float lipHeight = 7.5f;
    if (isPressPrompt) {
        float sink = smoothstep(0.25f, 0.85f, pressAnim) * 5.5f;
        keyOffsetY += sink;
        lipHeight = max(2.0f, 7.5f - sink);
    } else if (isHolding) {
        keyOffsetY += 6.5f;
        lipHeight = 1.6f;
    } else if (isReleasePrompt) {
        float lift = smoothstep(0.15f, 0.85f, frac(t * 1.6f)) * 6.0f;
        keyOffsetY += 5.5f - lift;
        lipHeight = 2.4f + lift * 0.90f;
    }

    // 背面ソフトダークハロー（明るい海・雲の前でも輪郭がくっきり立つ）
    float softShadow = (1.0f - smoothstep(20.0f, min(spriteSize.x, spriteSize.y) * 0.56f, length(position - float2(0.0f, keyOffsetY)))) * 0.28f;

    float2 keyCenter = float2(0.0f, keyOffsetY);
    float2 keyHalfSize = float2(spriteSize.x * 0.41f, 27.0f);
    float keyAlpha = 0.0f;
    float3 keyColor = float3(0.024f, 0.055f, 0.105f);
    float holdGlow = 0.0f;

    // ガラス風の斜めハイライト帯（洗練された光沢感）
    float sheen = smoothstep(-28.0f, 28.0f, -position.y + position.x * 0.35f) * 0.14f;

    if (inputShape >= 1.5f && inputShape < 3.5f) {
        // 大きめマウス図形（2=スクロールホイール強調、3=左クリック強調）
        bool isWheelMode = inputShape < 2.5f;
        float2 mouseCenter = float2(0.0f, isWheelMode ? 4.0f : keyOffsetY - 2.0f);
        float2 mouseHalf = float2(26.0f, 36.0f);
        float2 lp = position - mouseCenter;

        float bodyDist = RoundedBoxDistance(lp, mouseHalf, 21.0f);
        float bodyFill = 1.0f - smoothstep(-0.5f, 1.0f, bodyDist);
        float bodyBorder = 1.0f - smoothstep(0.0f, 1.4f, abs(bodyDist + 1.4f) - 1.7f);
        float bodyOutline = ReticleOutlineMask(abs(bodyDist + 1.4f) - 1.7f);

        float splitY = -4.0f;
        float hLine = SegmentDistance(lp, float2(-mouseHalf.x + 2.5f, splitY), float2(mouseHalf.x - 2.5f, splitY)) - 1.0f;
        float vLine = SegmentDistance(lp, float2(0.0f, -mouseHalf.y + 2.5f), float2(0.0f, splitY)) - 1.0f;
        float seamMask = ReticleStrokeMask(min(hLine, vLine)) * bodyFill;

        float wheelShiftY = isWheelMode ? sin(t * 7.5f) * 4.2f : 0.0f;
        float wheelDist = RoundedBoxDistance(lp - float2(0.0f, -17.0f + wheelShiftY), float2(5.2f, 9.5f), 3.5f);
        float wheelFill = 1.0f - smoothstep(-0.5f, 1.0f, wheelDist);

        float leftClickMask = bodyFill * step(lp.x, -0.5f) * step(lp.y, splitY - 0.5f) * (1.0f - wheelFill);

        float3 baseBg = float3(0.025f, 0.062f, 0.118f) + sheen * float3(0.4f, 0.7f, 1.0f);
        keyColor = baseBg;
        if (isWheelMode) {
            float wheelPulse = 0.78f + 0.22f * sin(t * 9.0f);
            keyColor = lerp(keyColor, float3(0.22f, 0.36f, 0.52f), seamMask * 0.92f);
            keyColor = lerp(keyColor, lerp(accent, float3(1.0f, 1.0f, 1.0f), 0.48f) * wheelPulse, wheelFill);
            keyColor = lerp(keyColor, accent, bodyBorder * 0.96f);
            holdGlow = (1.0f - smoothstep(0.0f, 13.0f, max(wheelDist, 0.0f))) * 0.52f;
        } else {
            float clickBright = isHolding ? 0.98f : (0.58f + 0.36f * pressAnim);
            keyColor = lerp(keyColor, lerp(accent, float3(1.0f, 1.0f, 1.0f), isHolding ? 0.38f : 0.16f),
                leftClickMask * clickBright);
            keyColor = lerp(keyColor, float3(0.35f, 0.52f, 0.68f), seamMask * 0.92f);
            keyColor = lerp(keyColor, float3(0.50f, 0.68f, 0.85f), wheelFill * 0.85f);
            keyColor = lerp(keyColor, accent, bodyBorder * 0.96f);
            holdGlow = isHolding ? (1.0f - smoothstep(0.0f, 14.0f, max(bodyDist, 0.0f))) * 0.48f : 0.0f;
        }
        keyAlpha = saturate(max(bodyFill * 0.94f, max(bodyBorder, bodyOutline * 0.65f)));
    } else if (inputShape >= 0.5f && inputShape < 1.5f) {
        // 大きめコントローラー丸ボタン（X）
        float btnRadius = 32.0f;
        float baseDist = length(position - (keyCenter + float2(0.0f, lipHeight))) - btnRadius;
        float topDist = length(position - keyCenter) - btnRadius;
        float baseFill = 1.0f - smoothstep(-0.5f, 1.0f, baseDist);
        float topFill = 1.0f - smoothstep(-0.5f, 1.0f, topDist);
        float topBorder = 1.0f - smoothstep(0.0f, 1.3f, abs(topDist + 1.4f) - (isHolding ? 2.4f : 1.8f));
        float innerRing = 1.0f - smoothstep(0.0f, 1.2f, abs(topDist + 6.5f) - 0.7f);
        holdGlow = isHolding ? (1.0f - smoothstep(0.0f, 16.0f, max(topDist, 0.0f))) * 0.52f : 0.0f;

        float3 topBg = (isHolding ? lerp(float3(0.04f, 0.16f, 0.26f), accent * 0.48f, 0.48f) : float3(0.026f, 0.062f, 0.122f))
            + sheen * float3(0.45f, 0.75f, 1.0f);
        keyColor = lerp(accent * 0.34f, topBg, topFill);
        keyColor = lerp(keyColor, accent, saturate(topBorder * 0.96f + innerRing * 0.38f));
        keyAlpha = saturate(max(baseFill * 0.94f, max(topFill * 0.95f, topBorder)));
        keyHalfSize = float2(btnRadius, btnRadius);
    } else if (inputShape >= 3.5f && inputShape < 4.5f) {
        // 大きめコントローラー肩バンパー（RB / LB）
        float2 bumperHalf = float2(spriteSize.x * 0.40f, 24.0f);
        float2 lp = position - keyCenter;
        float arch = (lp.x * lp.x) / max(bumperHalf.x * bumperHalf.x, 1.0f) * 5.5f;
        float baseDist = RoundedBoxDistance(lp - float2(0.0f, lipHeight + arch * 0.42f), bumperHalf, 15.0f);
        float topDist = RoundedBoxDistance(lp - float2(0.0f, arch * 0.42f), bumperHalf, 15.0f);
        float baseFill = 1.0f - smoothstep(-0.5f, 1.0f, baseDist);
        float topFill = 1.0f - smoothstep(-0.5f, 1.0f, topDist);
        float topBorder = 1.0f - smoothstep(0.0f, 1.3f, abs(topDist + 1.4f) - 1.8f);
        float topRidge = topFill * smoothstep(-bumperHalf.y + 7.0f, -bumperHalf.y + 2.0f, lp.y - arch * 0.42f);
        float pulse = 0.85f + 0.15f * sin(t * 8.0f);

        float3 topBg = float3(0.026f, 0.062f, 0.118f) + sheen * float3(0.4f, 0.7f, 1.0f);
        keyColor = lerp(accent * 0.34f, topBg, topFill);
        keyColor = lerp(keyColor, lerp(accent, float3(1.0f, 1.0f, 1.0f), 0.45f) * pulse, topRidge * 0.72f);
        keyColor = lerp(keyColor, accent, topBorder * 0.96f);
        keyAlpha = saturate(max(baseFill * 0.92f, max(topFill * 0.95f, topBorder)));
        keyHalfSize = bumperHalf;
    } else if (inputShape >= 4.5f) {
        // 大きめコントローラートリガー（RT）
        float2 trigHalf = float2(34.0f, 28.0f);
        float2 lp = position - keyCenter;
        float taper = lerp(1.0f, 0.78f, saturate((lp.y + trigHalf.y) / (2.0f * trigHalf.y)));
        float2 taperedP = float2(lp.x / taper, lp.y);
        float baseDist = RoundedBoxDistance(taperedP - float2(0.0f, lipHeight), trigHalf, 11.0f);
        float topDist = RoundedBoxDistance(taperedP, trigHalf, 11.0f);
        float baseFill = 1.0f - smoothstep(-0.5f, 1.0f, baseDist);
        float topFill = 1.0f - smoothstep(-0.5f, 1.0f, topDist);
        float topBorder = 1.0f - smoothstep(0.0f, 1.3f, abs(topDist + 1.4f) - (isHolding ? 2.3f : 1.7f));
        holdGlow = isHolding ? (1.0f - smoothstep(0.0f, 15.0f, max(topDist, 0.0f))) * 0.48f : 0.0f;

        float3 topBg = (isHolding ? lerp(float3(0.04f, 0.16f, 0.26f), accent * 0.48f, 0.48f) : float3(0.026f, 0.062f, 0.118f))
            + sheen * float3(0.4f, 0.7f, 1.0f);
        keyColor = lerp(accent * 0.34f, topBg, topFill);
        keyColor = lerp(keyColor, accent, topBorder * 0.96f);
        keyAlpha = saturate(max(baseFill * 0.92f, max(topFill * 0.95f, topBorder)));
        keyHalfSize = trigHalf;
    } else {
        // 大きめ斜め面取りPCキーキャップ（SHIFT等）
        float baseDist = ChamferBoxDistance(position - (keyCenter + float2(0.0f, lipHeight)), keyHalfSize, 12.0f);
        float topDist = ChamferBoxDistance(position - keyCenter, keyHalfSize, 12.0f);

        float baseFill = 1.0f - smoothstep(-0.5f, 1.0f, baseDist);
        float topFill = 1.0f - smoothstep(-0.5f, 1.0f, topDist);
        float topBorder = 1.0f - smoothstep(0.0f, 1.3f, abs(topDist + 1.4f) - (isHolding ? 2.2f : 1.6f));
        float topAccentStrip = topFill * smoothstep(-keyHalfSize.y + 5.5f, -keyHalfSize.y + 1.8f, position.y - keyCenter.y);
        holdGlow = isHolding ? (1.0f - smoothstep(0.0f, 15.0f, max(topDist, 0.0f))) * 0.48f : 0.0f;

        float3 lipColor = accent * 0.34f;
        float3 topBgColor = (isHolding ? lerp(float3(0.04f, 0.15f, 0.24f), accent * 0.46f, 0.46f) : float3(0.024f, 0.058f, 0.112f))
            + sheen * float3(0.4f, 0.7f, 1.0f);
        keyColor = lipColor;
        keyColor = lerp(keyColor, topBgColor, topFill);
        keyColor = lerp(keyColor, lerp(accent, float3(1.0f, 1.0f, 1.0f), 0.40f), topAccentStrip * 0.60f);
        keyColor = lerp(keyColor, accent, topBorder * 0.96f);
        keyAlpha = saturate(max(baseFill * 0.92f, max(topFill * 0.95f, topBorder)));
    }

    // 上部／側面のアニメーション矢印アイコン（明るい空・海でも一目で分かる濃く太い矢印＋ダークインク縁取り）
    float arrowDist = 1000.0f;
    float arrowFade = 0.0f;
    if (isSwitchPrompt && inputShape >= 1.5f && inputShape < 2.5f) {
        float pulseY = sin(t * 7.5f) * 3.5f;
        float dUp = UpChevronDistance(position - float2(0.0f, -43.0f - pulseY), 13.5f, 8.5f) - 2.6f;
        float dDown = DownChevronDistance(position - float2(0.0f, 51.0f + pulseY), 13.5f, 8.5f) - 2.6f;
        arrowDist = min(dUp, dDown);
        arrowFade = 1.0f;
    } else if (isPressPrompt) {
        float phase1 = frac(t * 1.7f);
        float phase2 = frac(t * 1.7f + 0.5f);
        float topY = (inputShape >= 2.5f && inputShape < 3.5f) ? -51.0f : -47.0f;
        float botY = (inputShape >= 2.5f && inputShape < 3.5f) ? -29.0f : -22.0f;
        float y1 = lerp(topY, botY, phase1);
        float y2 = lerp(topY, botY, phase2);
        float d1 = DownChevronDistance(position - float2(0.0f, y1), 16.0f, 10.5f) - 3.0f;
        float d2 = DownChevronDistance(position - float2(0.0f, y2), 16.0f, 10.5f) - 3.0f;
        float f1 = smoothstep(0.0f, 0.14f, phase1) * (1.0f - smoothstep(0.74f, 1.0f, phase1));
        float f2 = smoothstep(0.0f, 0.14f, phase2) * (1.0f - smoothstep(0.74f, 1.0f, phase2));
        float s1 = (1.0f - smoothstep(-0.2f, 1.0f, d1)) * f1;
        float s2 = (1.0f - smoothstep(-0.2f, 1.0f, d2)) * f2;
        if (s1 >= s2) {
            arrowDist = d1;
            arrowFade = f1;
        } else {
            arrowDist = d2;
            arrowFade = f2;
        }
        // アウトライン同士も正しく勝つように、両方フェード中の近傍距離を採用
        if (s1 < 0.01f && s2 < 0.01f) {
            float o1 = (1.0f - smoothstep(1.8f, 3.4f, d1)) * f1;
            float o2 = (1.0f - smoothstep(1.8f, 3.4f, d2)) * f2;
            if (o1 >= o2) {
                arrowDist = d1;
                arrowFade = f1;
            } else {
                arrowDist = d2;
                arrowFade = f2;
            }
        }
    } else if (isHolding) {
        float barY = (inputShape >= 2.5f && inputShape < 3.5f) ? -28.0f : -22.0f;
        float barDist = BoxDistance(position - float2(0.0f, barY), float2(24.0f, 3.2f));
        float chevDist = DownChevronDistance(position - float2(0.0f, barY - 12.0f), 12.5f, 8.0f) - 2.6f;
        arrowDist = min(barDist, chevDist);
        arrowFade = 0.92f + 0.08f * sin(t * 10.0f);
    } else if (isReleasePrompt) {
        float phase1 = frac(t * 1.8f);
        float phase2 = frac(t * 1.8f + 0.5f);
        float startY = (inputShape >= 2.5f && inputShape < 3.5f) ? -26.0f : -19.0f;
        float endY = (inputShape >= 2.5f && inputShape < 3.5f) ? -55.0f : -49.0f;
        float y1 = lerp(startY, endY, phase1);
        float y2 = lerp(startY, endY, phase2);
        float d1 = UpChevronDistance(position - float2(0.0f, y1), 17.0f, 11.0f) - 3.2f;
        float d2 = UpChevronDistance(position - float2(0.0f, y2), 17.0f, 11.0f) - 3.2f;
        float f1 = smoothstep(0.0f, 0.14f, phase1) * (1.0f - smoothstep(0.74f, 1.0f, phase1));
        float f2 = smoothstep(0.0f, 0.14f, phase2) * (1.0f - smoothstep(0.74f, 1.0f, phase2));
        float s1 = (1.0f - smoothstep(-0.2f, 1.0f, d1)) * f1;
        float s2 = (1.0f - smoothstep(-0.2f, 1.0f, d2)) * f2;
        if (s1 >= s2) {
            arrowDist = d1;
            arrowFade = f1;
        } else {
            arrowDist = d2;
            arrowFade = f2;
        }
        if (s1 < 0.01f && s2 < 0.01f) {
            float o1 = (1.0f - smoothstep(1.8f, 3.4f, d1)) * f1;
            float o2 = (1.0f - smoothstep(1.8f, 3.4f, d2)) * f2;
            if (o1 >= o2) {
                arrowDist = d1;
                arrowFade = f1;
            } else {
                arrowDist = d2;
                arrowFade = f2;
            }
        }
    }

    float arrowFill = (1.0f - smoothstep(-0.2f, 1.0f, arrowDist)) * arrowFade;
    float arrowInkOutline = (1.0f - smoothstep(2.4f, 3.8f, arrowDist)) * saturate(arrowFade * 1.15f);
    float3 arrowInkColor = float3(0.015f, 0.035f, 0.075f);
    float3 arrowBodyColor = lerp(accent, float3(1.0f, 1.0f, 1.0f), 0.22f);
    float arrowTotalAlpha = saturate(max(arrowFill, arrowInkOutline));
    float3 arrowFinalCol = lerp(arrowInkColor, arrowBodyColor, arrowFill / max(arrowTotalAlpha, 0.0001f));

    float3 shadowBase = float3(0.015f, 0.035f, 0.070f);
    float3 combinedColor = lerp(shadowBase, accent, holdGlow / max(softShadow + holdGlow, 0.0001f));
    float bgAlpha = saturate(softShadow + holdGlow);
    combinedColor = lerp(combinedColor, keyColor, keyAlpha / max(keyAlpha + bgAlpha * (1.0f - keyAlpha), 0.0001f));
    float combinedAlpha = saturate(keyAlpha + bgAlpha * (1.0f - keyAlpha));
    combinedColor = lerp(combinedColor, arrowFinalCol, arrowTotalAlpha);
    combinedAlpha = saturate(max(combinedAlpha, arrowTotalAlpha)) * gMaterial.color.a;
    return float4(combinedColor, combinedAlpha);
}

// Mode 4: 武器切替専用ワイドプレート（左:アサルト ❯❯ 中央:操作アイコン ❯❯ 右:ホーミング）
float4 RenderWeaponSwitchPlate(float2 position, float2 spriteSize)
{
    float t = gFrame.elapsedTime;
    float3 accent = gMaterial.color.rgb;
    float2 halfSize = spriteSize * 0.5f - float2(6.0f, 6.0f);

    float plateDist = ChamferBoxDistance(position, halfSize, 18.0f);
    float plateFill = 1.0f - smoothstep(-0.5f, 1.2f, plateDist);
    float plateBorder = 1.0f - smoothstep(0.0f, 1.4f, abs(plateDist + 1.4f) - 1.7f);
    float plateOuterInk = 1.0f - smoothstep(0.8f, 3.6f, plateDist);

    // 上辺のシアンアクセントライン（既存SCORE / WEAPON枠と統一）
    float topBar = plateFill * smoothstep(-halfSize.y + 5.0f, -halfSize.y + 1.5f, position.y);

    // 右側（ホーミング武器スロット）の背面を力強くハイライトして「ここへ切替！」を強調
    float rightSpot = plateFill * (1.0f - smoothstep(18.0f, 84.0f, length(position - float2(halfSize.x - 58.0f, 0.0f))));
    float rightPulse = 0.72f + 0.28f * sin(t * 7.5f);

    // 左右2箇所に流れる太く濃い ❯❯ シェブロン（左のアサルト → 中央の操作 → 右のホーミング の流れを明示）
    float flowFill = 0.0f;
    float flowInk = 0.0f;
    float flowSideMix = 0.0f;
    float flowX[2] = { -78.0f, 78.0f };
    [unroll]
    for (int side = 0; side < 2; ++side) {
        [unroll]
        for (int k = 0; k < 2; ++k) {
            float phase = frac(t * 1.55f - k * 0.35f - side * 0.22f);
            float cx = flowX[side] + (k - 0.5f) * 19.0f + sin(t * 5.2f) * 2.8f;
            float d = RightChevronDistance(position - float2(cx, 0.0f), 12.5f, 10.5f) - 2.8f;
            float wave = 0.76f + 0.24f * sin(phase * 3.14159f);
            float fillM = (1.0f - smoothstep(-0.2f, 1.0f, d)) * wave;
            float inkM = (1.0f - smoothstep(2.2f, 3.6f, d)) * 0.96f;
            if (fillM > flowFill) {
                flowFill = fillM;
                flowSideMix = (float)side;
            }
            flowInk = max(flowInk, inkM);
        }
    }

    float3 inkCol = float3(0.012f, 0.028f, 0.062f);
    float3 bgCol = float3(0.018f, 0.044f, 0.090f);
    bgCol = lerp(bgCol, accent * 0.62f, rightSpot * 0.48f * rightPulse);
    bgCol = lerp(bgCol, lerp(accent, float3(1.0f, 1.0f, 1.0f), 0.35f), topBar * 0.78f);
    bgCol = lerp(bgCol, accent, plateBorder * 0.96f);

    float3 plateCol = lerp(inkCol, bgCol, plateFill);
    float plateAlpha = saturate(max(plateFill * 0.92f, max(plateBorder * 0.98f, plateOuterInk * 0.65f)));

    float3 flowColor = lerp(float3(0.32f, 0.94f, 1.00f), float3(1.00f, 0.88f, 0.34f), 0.28f + 0.45f * flowSideMix);
    float flowAlpha = saturate(max(flowFill, flowInk));
    float3 flowFinalCol = lerp(inkCol, flowColor, flowFill / max(flowAlpha, 0.0001f));

    float3 finalCol = lerp(plateCol, flowFinalCol, flowAlpha);
    float finalAlpha = saturate(max(plateAlpha, flowAlpha)) * gMaterial.color.a;
    return float4(finalCol, finalAlpha);
}

float4 RenderTargetGuide(float2 position, float2 spriteSize)
{
    float pulse = 0.86f + 0.14f * sin(gFrame.elapsedTime * 8.0f);
    float halfExtent = min(spriteSize.x, spriteSize.y) * 0.34f * pulse;
    float2 absPos = abs(position);
    float diamondDist = abs(absPos.x + absPos.y - halfExtent) * 0.70710678f - 2.0f;

    float strokeMask = 1.0f - smoothstep(-0.2f, 1.0f, diamondDist);
    float outlineMask = (1.0f - smoothstep(2.0f, 3.4f, diamondDist)) * 0.95f;
    float3 inkCol = float3(0.015f, 0.035f, 0.075f);
    float alpha = saturate(max(strokeMask, outlineMask));
    float3 col = lerp(inkCol, gMaterial.color.rgb, strokeMask / max(alpha, 0.0001f));
    return float4(col, alpha * gMaterial.color.a);
}

// Mode 5: エイム移動ガイド（左スティック／マウスを動かして敵に合わせるアニメーション付き）
float4 RenderAimMoveGuide(float2 position, float2 spriteSize)
{
    float t = (gEffect.amplitude > 0.0001f) ? gEffect.amplitude : gFrame.elapsedTime;
    float isMouseMode = step(0.5f, gEffect.speed);
    float highlight = saturate(gEffect.phase);
    float3 accent = gMaterial.color.rgb;

    // 8の字に近い滑らかなスキャン軌道（エイムを動かす動きを直感的に表現）
    float2 orbit = float2(sin(t * 3.2f), sin(t * 6.4f) * 0.48f);
    float2 moveOffset = orbit * float2(11.5f, 9.0f);

    float softShadow = (1.0f - smoothstep(18.0f, min(spriteSize.x, spriteSize.y) * 0.50f, length(position - float2(0.0f, 4.0f)))) * 0.28f;
    float sheen = smoothstep(-28.0f, 28.0f, -position.y + position.x * 0.35f) * 0.14f;

    float bodyAlpha = 0.0f;
    float3 bodyColor = float3(0.024f, 0.058f, 0.112f);
    float glowAlpha = 0.0f;

    if (isMouseMode < 0.5f) {
        // コントローラー左スティック：外周の可動ソケット＋中で動くスティックトップ
        float2 baseCenter = float2(0.0f, 6.0f);
        float baseR = 31.0f;
        float baseDist = length(position - baseCenter) - baseR;
        float baseFill = 1.0f - smoothstep(-0.5f, 1.0f, baseDist);
        float baseRing = 1.0f - smoothstep(0.0f, 1.3f, abs(baseDist + 1.5f) - 1.7f);
        float innerTrack = 1.0f - smoothstep(0.0f, 1.2f, abs(length(position - baseCenter) - (baseR - 7.5f)) - 0.6f);

        // スティックの軸（台座中心から頭へ伸びる陰影）
        float2 capCenter = baseCenter + moveOffset;
        float shaftDist = SegmentDistance(position, baseCenter, capCenter) - 9.5f;
        float shaftMask = (1.0f - smoothstep(-0.5f, 1.2f, shaftDist)) * baseFill;

        // スティックの頭（丸型立体トップ）
        float capR = 20.5f;
        float capLipDist = length(position - (capCenter + float2(0.0f, 4.0f))) - capR;
        float capDist = length(position - capCenter) - capR;
        float capLipFill = 1.0f - smoothstep(-0.5f, 1.0f, capLipDist);
        float capFill = 1.0f - smoothstep(-0.5f, 1.0f, capDist);
        float capBorder = 1.0f - smoothstep(0.0f, 1.3f, abs(capDist + 1.3f) - (1.8f + highlight * 0.6f));
        float capRim = 1.0f - smoothstep(0.0f, 1.2f, abs(capDist + 5.2f) - 0.7f);

        float3 socketBg = float3(0.018f, 0.042f, 0.085f);
        float3 capBg = lerp(float3(0.032f, 0.082f, 0.148f), accent * 0.52f, 0.25f + highlight * 0.35f)
            + sheen * float3(0.45f, 0.78f, 1.0f);

        bodyColor = socketBg;
        bodyColor = lerp(bodyColor, accent * 0.65f, innerTrack * 0.45f);
        bodyColor = lerp(bodyColor, accent * 0.28f, shaftMask * 0.70f);
        bodyColor = lerp(bodyColor, accent * 0.36f, capLipFill);
        bodyColor = lerp(bodyColor, capBg, capFill);
        bodyColor = lerp(bodyColor, accent, saturate(baseRing * 0.82f + capBorder * 0.98f + capRim * 0.42f));

        bodyAlpha = saturate(max(baseFill * 0.92f, max(baseRing, max(capLipFill * 0.95f, max(capFill * 0.98f, capBorder)))));
        glowAlpha = (1.0f - smoothstep(0.0f, 15.0f, max(capDist, 0.0f))) * (0.28f + 0.26f * highlight);
    } else {
        // マウス移動：マウス本体が軌道に沿ってスイスイ動く
        float2 mouseCenter = float2(0.0f, 6.0f) + moveOffset * 0.85f;
        float2 mouseHalf = float2(21.0f, 29.0f);
        float2 lp = position - mouseCenter;

        float bodyDist = RoundedBoxDistance(lp, mouseHalf, 16.5f);
        float bodyFill = 1.0f - smoothstep(-0.5f, 1.0f, bodyDist);
        float bodyBorder = 1.0f - smoothstep(0.0f, 1.3f, abs(bodyDist + 1.3f) - (1.7f + highlight * 0.5f));
        float splitY = -3.0f;
        float hLine = SegmentDistance(lp, float2(-mouseHalf.x + 2.5f, splitY), float2(mouseHalf.x - 2.5f, splitY)) - 0.9f;
        float vLine = SegmentDistance(lp, float2(0.0f, -mouseHalf.y + 2.5f), float2(0.0f, splitY)) - 0.9f;
        float seamMask = ReticleStrokeMask(min(hLine, vLine)) * bodyFill;
        float wheelDist = RoundedBoxDistance(lp - float2(0.0f, -13.5f), float2(4.0f, 7.2f), 2.8f);
        float wheelFill = 1.0f - smoothstep(-0.5f, 1.0f, wheelDist);

        float3 baseBg = lerp(float3(0.026f, 0.064f, 0.120f), accent * 0.42f, highlight * 0.30f)
            + sheen * float3(0.45f, 0.75f, 1.0f);
        bodyColor = baseBg;
        bodyColor = lerp(bodyColor, float3(0.32f, 0.50f, 0.68f), seamMask * 0.90f);
        bodyColor = lerp(bodyColor, lerp(accent, float3(1.0f, 1.0f, 1.0f), 0.35f), wheelFill * 0.90f);
        bodyColor = lerp(bodyColor, accent, bodyBorder * 0.98f);
        bodyAlpha = saturate(max(bodyFill * 0.94f, bodyBorder));
        glowAlpha = (1.0f - smoothstep(0.0f, 14.0f, max(bodyDist, 0.0f))) * (0.26f + 0.24f * highlight);
    }

    // 上下左右の4方向矢印（現在の移動方向側が特に明るく光る）
    float2 arrowCenter = float2(0.0f, 6.0f);
    float arrowOffset = 46.5f;
    float pulse = 2.5f * sin(t * 7.0f);

    float dRight = RightChevronDistance(position - (arrowCenter + float2(arrowOffset + max(orbit.x, 0.0f) * 4.0f + pulse * 0.5f, 0.0f)), 9.5f, 7.5f) - 2.4f;
    float dLeft  = LeftChevronDistance(position - (arrowCenter + float2(-arrowOffset + min(orbit.x, 0.0f) * 4.0f - pulse * 0.5f, 0.0f)), 9.5f, 7.5f) - 2.4f;
    float dUp    = UpChevronDistance(position - (arrowCenter + float2(0.0f, -arrowOffset + min(orbit.y, 0.0f) * 4.0f - pulse * 0.5f)), 9.5f, 7.5f) - 2.4f;
    float dDown  = DownChevronDistance(position - (arrowCenter + float2(0.0f, arrowOffset + max(orbit.y, 0.0f) * 4.0f + pulse * 0.5f)), 9.5f, 7.5f) - 2.4f;

    float arrowDist = min(min(dRight, dLeft), min(dUp, dDown));
    float arrowFill = 1.0f - smoothstep(-0.2f, 1.0f, arrowDist);
    float arrowInk = (1.0f - smoothstep(2.2f, 3.6f, arrowDist)) * 0.96f;

    // 進行方向の矢印を強調
    float dirBoost = 0.0f;
    if (dRight == arrowDist) { dirBoost = saturate(orbit.x); }
    else if (dLeft == arrowDist) { dirBoost = saturate(-orbit.x); }
    else if (dUp == arrowDist) { dirBoost = saturate(-orbit.y * 1.4f); }
    else { dirBoost = saturate(orbit.y * 1.4f); }

    float3 inkColor = float3(0.015f, 0.035f, 0.075f);
    float3 arrowCol = lerp(accent, float3(1.0f, 1.0f, 1.0f), 0.22f + dirBoost * 0.55f);
    float arrowAlpha = saturate(max(arrowFill, arrowInk));
    float3 arrowFinal = lerp(inkColor, arrowCol, arrowFill / max(arrowAlpha, 0.0001f));

    float3 shadowBase = float3(0.015f, 0.035f, 0.070f);
    float bgAlpha = saturate(softShadow + glowAlpha);
    float3 combinedCol = lerp(shadowBase, accent, glowAlpha / max(bgAlpha, 0.0001f));
    combinedCol = lerp(combinedCol, bodyColor, bodyAlpha / max(bodyAlpha + bgAlpha * (1.0f - bodyAlpha), 0.0001f));
    float combinedAlpha = saturate(bodyAlpha + bgAlpha * (1.0f - bodyAlpha));
    combinedCol = lerp(combinedCol, arrowFinal, arrowAlpha);
    combinedAlpha = saturate(max(combinedAlpha, arrowAlpha)) * gMaterial.color.a;
    return float4(combinedCol, combinedAlpha);
}

float4 main(SpriteVertexOutput input) : SV_Target0
{
    float2 position = (input.texcoord - 0.5f) * gEffect.spriteSize;

    if (gEffect.strength < 0.5f) {
        return RenderShieldTimingRing(position, gEffect.spriteSize);
    }
    if (gEffect.strength < 1.5f) {
        return RenderHomingProgressRing(position, gEffect.spriteSize);
    }
    if (gEffect.strength < 2.5f) {
        return RenderKeycapPrompt(position, gEffect.spriteSize);
    }
    if (gEffect.strength < 3.5f) {
        return RenderTargetGuide(position, gEffect.spriteSize);
    }
    if (gEffect.strength < 4.5f) {
        return RenderWeaponSwitchPlate(position, gEffect.spriteSize);
    }
    return RenderAimMoveGuide(position, gEffect.spriteSize);
}
