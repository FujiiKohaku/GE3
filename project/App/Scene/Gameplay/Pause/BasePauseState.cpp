// ポーズ画面の状態ごとに、選択操作と決定・キャンセル時の動作を分ける。
#include "BasePauseState.h"
#include <algorithm>

namespace {
// Named tuning values; keep literals and their types unchanged.
constexpr float kGetDisplayDisplayRowsOffset = 0.5f;
constexpr float kSettingAdjustStep = 0.1f;
constexpr float kPercentScale = 100.0f;
constexpr bool kShowGraphicsSettings = false;
}

// 上下入力で選択位置を移動し、決定・キャンセルを現在のポーズ状態へ渡す。
void BasePauseState::Navigate(PauseStateContext& context, const PauseStateInput& input) const
{
    const int rowCount = GetRowCount();
    if (input.up) context.selection = (context.selection + rowCount - 1) % rowCount;
    if (input.down) context.selection = (context.selection + 1) % rowCount;
}

// ポーズのメニュー項目を表示し、続行・再挑戦・設定などの決定を処理する。
class PauseMenuState final : public BasePauseState {
public:
    // 種類を返す。
    PauseViewState GetType() const override { return PauseViewState::Menu; }
    // 行の数を返す。
    int GetRowCount() const override { return 5; }
    // 入力を処理する。
    void HandleInput(PauseStateContext& context, const PauseStateInput& input) const override {
        Navigate(context, input);
        if (input.back) { context.selection = 0; Activate(context); }
        else if (input.confirm) Activate(context);
        else if (input.settings) { context.selection = 2; Activate(context); }
        else if (input.retry) { context.selection = 1; Activate(context); }
        else if (input.title) { context.selection = 3; Activate(context); }
    }
    // ポーズメニューの状態を有効にする。
    void Activate(PauseStateContext& context) const override {
        if (context.selection == 4 && context.exitGame) {
            context.exitGame();
            return;
        }
        if (context.selection >= 0 && context.selection < 4 && context.menuActions[context.selection]) {
            context.menuActions[context.selection]();
        }
    }
    // 表示を返す。
    PauseDisplay GetDisplay(const PauseDisplayInput& input) const override {
        PauseDisplay display { "PAUSE MENU", { "ゲーム再開", "リトライ", "設定", "タイトルに戻る", "ゲームを終了する" },
            "↑↓ 選択  /  ENTER 決定", {} };
        if (input.gamepad) {
            display.hint = "十字キー上下 選択  /  A 決定";
        }
        return display;
    }
};

// ポーズ中の感度調整・上下反転などの設定操作を処理する。
class PauseSettingsState final : public BasePauseState {
public:
    // 種類を返す。
    PauseViewState GetType() const override { return PauseViewState::Settings; }
    // 行の数を返す。
    int GetRowCount() const override { return 5; }
    // 入力を処理する。
    void HandleInput(PauseStateContext& context, const PauseStateInput& input) const override {
        Navigate(context, input);
        if (input.left) AdjustSensitivity(context, -kSettingAdjustStep);
        if (input.right) AdjustSensitivity(context, kSettingAdjustStep);
        if (input.back) {
            if (context.menuActions[2]) {
                context.changeState(PauseViewState::Menu, 2);
            } else if (context.menuActions[0]) {
                context.menuActions[0]();
            }
        } else if (input.confirm) {
            Activate(context);
        }
    }
    // ポーズの設定の状態を有効にする。
    void Activate(PauseStateContext& context) const override {
        if (context.selection == 0) context.changeState(PauseViewState::Controller, 0);
        if (context.selection == 1) context.togglePitch();
        if (context.selection == 3) context.changeState(PauseViewState::Audio, 0);
        if (context.selection == 4 && context.exitGame) context.exitGame();
    }
    // 感度を調整する。
    void AdjustSensitivity(PauseStateContext& context, float amount) const override {
        if (context.selection == 2) context.adjustMouse(amount);
    }
    // 感度操作があるかを返す。
    bool HasSensitivityControls(int row) const override { return row == 2; }
    // 操作切り替えを処理する。
    void HandleControlToggle(PauseStateContext& context, bool triggered) const override {
        if (triggered) context.toggleControl();
    }
    // 表示を返す。
    PauseDisplay GetDisplay(const PauseDisplayInput& input) const override {
        PauseDisplay display { "設定", { "コントローラー", "上下操作", "マウス感度", "音量", "ゲームを終了する" },
            "↑↓ 選択 / ←→ 調整 / ENTER 決定 / TAB 再開",
            { "", "通常", std::to_string(static_cast<int>(input.mouseSensitivity * kPercentScale + kGetDisplayDisplayRowsOffset)) + "%", "", "" } };
        if (input.gamepad) {
            display.hint = "十字キー 選択・調整 / A 決定 / B 再開";
        }
        if (input.invertedPitch) { display.rowDetails[1] = "反転"; }
        if (!input.gamepad) {
            display.hint += "\nC マウス操作切替";
        }
        return display;
    }
};

class PauseControllerState final : public BasePauseState {
public:
    // 種類を返す。
    PauseViewState GetType() const override { return PauseViewState::Controller; }
    // 行の数を返す。
    int GetRowCount() const override { return 3; }
    // 入力を処理する。
    void HandleInput(PauseStateContext& context, const PauseStateInput& input) const override {
        Navigate(context, input);
        if (input.left) AdjustSensitivity(context, -kSettingAdjustStep);
        if (input.right) AdjustSensitivity(context, kSettingAdjustStep);
        if (input.back) context.changeState(PauseViewState::Settings, 0);
        else if (input.confirm) Activate(context);
    }
    // ポーズコントローラーの状態を有効にする。
    void Activate(PauseStateContext& context) const override {
        if (context.selection == 1) context.togglePitch();
        if (context.selection == 2) context.changeState(PauseViewState::Settings, 0);
    }
    // 感度を調整する。
    void AdjustSensitivity(PauseStateContext& context, float amount) const override {
        if (context.selection == 0) context.adjustPad(amount);
    }
    // 感度操作があるかを返す。
    bool HasSensitivityControls(int row) const override { return row == 0; }
    // 表示を返す。
    PauseDisplay GetDisplay(const PauseDisplayInput& input) const override {
        PauseDisplay display { "コントローラー設定", {}, "↑↓ 選択 / ←→ 変更 / ENTER 決定・戻る\nTAB 設定を閉じる" };
        if (input.gamepad) {
            display.hint = "十字キー 選択・変更 / A 決定 / B 戻る";
        }
        std::string pitchLabel = "通常";
        if (input.invertedPitch) { pitchLabel = "反転"; }
        display.rows = { "照準感度", "上下操作", "戻る" };
        display.rowDetails = { std::to_string(static_cast<int>(input.padSensitivity * kPercentScale + kGetDisplayDisplayRowsOffset)) + "%",
            pitchLabel, "" };
        return display;
    }
};

// Camera settings use the same four-row UI in Debug and Release.
class PauseCameraState final : public BasePauseState {
public:
    // 種類を返す。
    PauseViewState GetType() const override { return PauseViewState::Camera; }
    // 入力を処理する。
    void HandleInput(PauseStateContext& context, const PauseStateInput& input) const override {
        Navigate(context, input);
        if (input.left) AdjustSensitivity(context, -1.0f);
        if (input.right) AdjustSensitivity(context, 1.0f);
        if (input.back) context.changeState(PauseViewState::Graphics, 2);
        else if (input.confirm) Activate(context);
    }
    // ポーズカメラの状態を有効にする。
    void Activate(PauseStateContext& context) const override {
        if (context.selection == 0) context.cycleCameraPreset(1);
        if (context.selection == 3) context.changeState(PauseViewState::Graphics, 2);
    }
    // 感度を調整する。
    void AdjustSensitivity(PauseStateContext& context, float amount) const override {
        const int direction = amount < 0 ? -1 : 1;
        if (context.selection == 0) context.cycleCameraPreset(direction);
        if (context.selection == 1) context.adjustCameraDistance(float(direction));
        if (context.selection == 2) context.adjustCameraFov(float(direction));
    }
    // 感度操作があるかを返す。
    bool HasSensitivityControls(int row) const override { return row >= 0 && row <= 2; }
    // 表示を返す。
    PauseDisplay GetDisplay(const PauseDisplayInput& input) const override {
        PauseDisplay display { "カメラ設定", {}, input.gamepad ?
            "十字キー上下: 選択 / 左右: 変更\nA: プリセット切替 / B: 戻る" :
            "↑↓: 選択 / ←→: 変更\nENTER: プリセット切替 / ESC: 戻る" };
        display.hint += "\n距離: 18～60 / 縦画角: 20～60度";
        display.hint += input.cameraSaveSucceeded ? "\n自動保存・再開すると比較できます" : "\n保存失敗（今回のプレイには反映済み）";
        display.rows = { "プリセット", "距離", "縦画角", "戻る" };
        display.rowDetails = { input.cameraPreset,
            std::to_string(int(input.cameraDistance + kGetDisplayDisplayRowsOffset)),
            std::to_string(int(input.cameraFovDegrees + kGetDisplayDisplayRowsOffset)) + "度", "ENTER / ESC" };
        if (input.gamepad) { display.rowDetails[3] = "A / B"; }
        return display;
    }
};

class PauseGraphicsState final : public BasePauseState {
public:
    // 種類を返す。
    PauseViewState GetType() const override { return PauseViewState::Graphics; }
    // 入力を処理する。
    void HandleInput(PauseStateContext& context, const PauseStateInput& input) const override {
        Navigate(context, input);
        if (input.left) AdjustSensitivity(context, -1);
        if (input.right) AdjustSensitivity(context, 1);
        if (input.back) context.changeState(PauseViewState::Settings, kShowGraphicsSettings ? 3 : 2);
        else if (input.confirm) Activate(context);
    }
    // ポーズGraphicsの状態を有効にする。
    void Activate(PauseStateContext& context) const override {
        if (context.selection < 2) AdjustSensitivity(context, 1);
        if (context.selection == 2) context.changeState(PauseViewState::Camera, 0);
        if (context.selection == 3) context.changeState(PauseViewState::Settings, kShowGraphicsSettings ? 3 : 2);
    }
    // 感度を調整する。
    void AdjustSensitivity(PauseStateContext& context, float amount) const override {
        const int direction = amount < 0 ? -1 : 1;
        if (context.selection == 0 && context.cycleAntiAliasing) context.cycleAntiAliasing(direction);
        if (context.selection == 1 && context.cycleRenderQuality) context.cycleRenderQuality(direction);
    }
    // 感度操作があるかを返す。
    bool HasSensitivityControls(int row) const override { return row == 0 || row == 1; }
    // 表示を返す。
    PauseDisplay GetDisplay(const PauseDisplayInput& input) const override {
        PauseDisplay display { "映像設定", {}, input.gamepad ?
            "十字キー上下: 選択 / 左右: 変更\nA: 決定・切替 / B: 戻る" :
            "↑↓: 選択 / ←→: 変更\nENTER: 決定・切替 / ESC: 戻る" };
        display.rows = { "アンチエイリアス", "描画品質", "カメラ設定", "戻る" };
        display.rowDetails = { input.antiAliasing, input.renderQuality, "ENTER", "ENTER / ESC" };
        if (input.gamepad) {
            display.rowDetails[2] = "A";
            display.rowDetails[3] = "A / B";
        }
        display.hint += "\n" + input.dlaaStatus + "\n変更は即時反映・今回の起動中に保持";
        return display;
    }
};

class PauseAudioState final : public BasePauseState {
public:
    // 種類を返す。
    PauseViewState GetType() const override { return PauseViewState::Audio; }
    // 行の数を返す。
    int GetRowCount() const override { return 3; }
    // 入力を処理する。
    void HandleInput(PauseStateContext& context, const PauseStateInput& input) const override {
        Navigate(context, input);
        if (input.left) AdjustSensitivity(context, -kSettingAdjustStep);
        if (input.right) AdjustSensitivity(context, kSettingAdjustStep);
        if (input.back) {
            context.changeState(PauseViewState::Settings, 3);
        } else if (input.confirm) {
            Activate(context);
        }
    }
    // 音量設定の決定を処理する。
    void Activate(PauseStateContext& context) const override {
        if (context.selection == 2) {
            context.changeState(PauseViewState::Settings, 3);
        }
    }
    // BGM・SE音量を調整する。
    void AdjustSensitivity(PauseStateContext& context, float amount) const override {
        if (context.selection == 0 && context.adjustBgm) {
            context.adjustBgm(amount);
        }
        if (context.selection == 1 && context.adjustSe) {
            context.adjustSe(amount);
        }
    }
    // ゲージと±ボタンがあるかを返す。
    bool HasSensitivityControls(int row) const override { return row == 0 || row == 1; }
    // 表示を返す。
    PauseDisplay GetDisplay(const PauseDisplayInput& input) const override {
        PauseDisplay display { "音量設定", {}, "↑↓ 選択 / ←→ 変更 / ENTER 決定・戻る\nTAB 設定を閉じる" };
        if (input.gamepad) {
            display.hint = "十字キー 選択・変更 / A 決定 / B 戻る";
        }
        display.rows = { "BGM音量", "SE音量", "戻る" };
        display.rowDetails = {
            std::to_string(static_cast<int>(input.bgmVolume * kPercentScale + kGetDisplayDisplayRowsOffset)) + "%",
            std::to_string(static_cast<int>(input.seVolume * kPercentScale + kGetDisplayDisplayRowsOffset)) + "%",
            ""
        };
        return display;
    }
};

// メニューか設定かに応じて、共有のポーズ状態オブジェクトを返す。
const BasePauseState& GetPauseState(PauseViewState state)
{
    static const PauseMenuState menu;
    static const PauseSettingsState settings;
    static const PauseCameraState camera;
    static const PauseGraphicsState graphics;
    static const PauseControllerState controller;
    static const PauseAudioState audio;
    if (state == PauseViewState::Audio) return audio;
    if (state == PauseViewState::Controller) return controller;
    if (state == PauseViewState::Graphics) return graphics;
    if (state == PauseViewState::Camera) return camera;
    if (state == PauseViewState::Settings) return settings;
    return menu;
}

float CalculatePauseAlignedX(float yPixels, const PauseMenuRowLayout& layout)
{
    constexpr float kCenterSlashSlope = 0.287554f;
    return kPauseSlashCenterPixels.x + (yPixels - kPauseSlashCenterPixels.y) * kCenterSlashSlope +
        layout.rowOffsetFromSlashPixels;
}

// ポーズ行矩形を返す。中央の斜めライン（傾き0.28rad）に連動させる。
PauseButtonRect GetPauseRowRect(PauseViewState, int row, const PauseMenuRowLayout& layout)
{
    const int lastRowIndex = static_cast<int>(layout.rowCentersYPixels.size()) - 1;
    const int clampedRow = std::clamp(row, 0, lastRowIndex);
    const float centerY = layout.rowCentersYPixels[clampedRow];
    return { CalculatePauseAlignedX(centerY, layout), centerY - layout.rowHeightPixels * 0.5f,
        layout.rowWidthPixels, layout.rowHeightPixels };
}
// ポーズ詳細矩形を返す。
PauseButtonRect GetPauseDetailRect(PauseViewState page, int row, const PauseMenuRowLayout& layout)
{
    const auto rect = GetPauseRowRect(page, row, layout);
    return { rect.x + rect.width - layout.detailRightInsetPixels - layout.detailWidthPixels,
        rect.y + (rect.height - layout.detailHeightPixels) * 0.5f, layout.detailWidthPixels, layout.detailHeightPixels };
}
// ポーズ調整矩形を返す。
PauseButtonRect GetPauseAdjustmentRect(int row, int direction, const PauseMenuRowLayout& layout)
{
    const auto detail = GetPauseDetailRect(PauseViewState::Settings, row, layout);
    float x = detail.x;
    if (direction > 0) { x += detail.width - layout.adjustmentButtonWidthPixels; }
    return { x, detail.y, layout.adjustmentButtonWidthPixels, detail.height };
}
// カーソル位置にあるポーズメニューの行や調整ボタンを探す。
PauseMouseHit HitTestPauseButtons(const BasePauseState& page, float x, float y, const PauseMenuRowLayout& layout)
{
    for (int row = 0; row < page.GetRowCount(); ++row) {
        if (page.HasSensitivityControls(row)) {
            for (int direction : {-1, 1}) {
                if (GetPauseAdjustmentRect(row, direction, layout).Contains(x, y)) return {row, direction};
            }
        }
        if (GetPauseRowRect(page.GetType(), row, layout).Contains(x, y)) return {row, 0};
    }
    return {};
}
