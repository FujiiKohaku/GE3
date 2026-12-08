// ポーズ画面の状態ごとに、選択操作と決定・キャンセル時の動作を分ける。
#include "BasePauseState.h"

namespace {
// Named tuning values; keep literals and their types unchanged.
constexpr float kGetDisplayDisplayRowsOffset = 0.5f;
constexpr float kPauseRowWidth = 392.0f;
constexpr float kPauseRowHeight = 44.0f;
constexpr float kPauseHorizontalCenter = 640.0f;
constexpr float kRowDetailHeight = 28.0f;
constexpr float kRowDetailRightInset = 12.0f;
constexpr float kAdjustmentWidth = 25.0f;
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
        if (context.selection >= 0 && context.selection < 4 && context.menuActions[context.selection]) {
            context.menuActions[context.selection]();
        }
    }
    // 表示を返す。
    PauseDisplay GetDisplay(const PauseDisplayInput& input) const override {
        PauseDisplay display { "PAUSE MENU", { "ゲーム再開", "リトライ", "設定", "タイトルに戻る" },
            "↑↓ 選択  /  ENTER 決定", { "TAB", "R", "S / ENTER", "T" } };
        if (input.gamepad) {
            display.hint = "十字キー上下 選択  /  A 決定";
            display.rowDetails = { "A / B / START", "A", "A", "A" };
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
    int GetRowCount() const override { return kShowGraphicsSettings ? 4 : 3; }
    // 入力を処理する。
    void HandleInput(PauseStateContext& context, const PauseStateInput& input) const override {
        Navigate(context, input);
        if (input.left) AdjustSensitivity(context, -0.1f);
        if (input.right) AdjustSensitivity(context, 0.1f);
        if (input.back) context.changeState(PauseViewState::Menu, 2);
        else if (input.confirm) Activate(context);
    }
    // ポーズの設定の状態を有効にする。
    void Activate(PauseStateContext& context) const override {
        if (context.selection == 0) context.changeState(PauseViewState::Controller, 0);
        if (context.selection == 1) context.togglePitch();
        if (kShowGraphicsSettings && context.selection == 3) context.changeState(PauseViewState::Graphics, 0);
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
        PauseDisplay display { "設定", { "コントローラー", "上下操作", "マウス感度" },
            "↑↓ 選択 / ←→ 感度 / ENTER 決定 / ESC 戻る\nC マウス操作切替",
            { "ENTER", "通常", std::to_string(static_cast<int>(input.mouseSensitivity * 100.0f + 0.5f)) + "%" } };
        if (input.gamepad) {
            display.hint = "十字キー 選択・感度 / A 決定 / B 戻る";
            display.rowDetails[0] = "A";
        }
        if (kShowGraphicsSettings) {
            display.rows[3] = "映像設定";
            display.rowDetails[3] = input.gamepad ? "A" : "ENTER";
        }
        if (input.invertedPitch) { display.rowDetails[1] = "反転"; }
        display.hint += "\nGIF録画: " + std::to_string(input.gifRecordingSeconds) + "秒（5 / 10 / 15 / 30秒）";
        display.hint += "\nF7 短く / F8 長く / F9 録画・停止";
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
        if (input.left) AdjustSensitivity(context, -0.1f);
        if (input.right) AdjustSensitivity(context, 0.1f);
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
        PauseDisplay display { "コントローラー設定", {}, "↑↓ / 十字キー: 選択　←→: 変更\nENTER / A: 決定　ESC / B: 戻る" };
        std::string pitchLabel = "通常";
        if (input.invertedPitch) { pitchLabel = "反転"; }
        display.rows = { "照準感度", "上下操作", "戻る" };
        display.rowDetails = { std::to_string(static_cast<int>(input.padSensitivity * 100.0f + 0.5f)) + "%",
            pitchLabel, "ENTER / ESC" };
        if (input.gamepad) { display.rowDetails[2] = "A / B"; }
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

// メニューか設定かに応じて、共有のポーズ状態オブジェクトを返す。
const BasePauseState& GetPauseState(PauseViewState state)
{
    static const PauseMenuState menu;
    static const PauseSettingsState settings;
    static const PauseCameraState camera;
    static const PauseGraphicsState graphics;
    static const PauseControllerState controller;
    if (state == PauseViewState::Controller) return controller;
    if (state == PauseViewState::Graphics) return graphics;
    if (state == PauseViewState::Camera) return camera;
    return state == PauseViewState::Settings ? static_cast<const BasePauseState&>(settings) : static_cast<const BasePauseState&>(menu);
}

// ポーズ行矩形を返す。
PauseButtonRect GetPauseRowRect(PauseViewState page, int row) {
    constexpr float kRowCenters[] = { 258.0f, 320.0f, 382.0f, 444.0f };
    float centerY = kRowCenters[row];
    if (page == PauseViewState::Menu && row == 3) { centerY = 478.0f; }
    return { kPauseHorizontalCenter - kPauseRowWidth * 0.5f,
        centerY - kPauseRowHeight * 0.5f, kPauseRowWidth, kPauseRowHeight };
}
// ポーズ詳細矩形を返す。
PauseButtonRect GetPauseDetailRect(PauseViewState page, int row) {
    const auto rect = GetPauseRowRect(page, row);
    float detailWidth = 176.0f;
    if (page == PauseViewState::Menu) { detailWidth = 116.0f; }
    return { rect.x + rect.width - kRowDetailRightInset - detailWidth,
        rect.y + (rect.height - kRowDetailHeight) * 0.5f, detailWidth, kRowDetailHeight };
}
// ポーズ調整矩形を返す。
PauseButtonRect GetPauseAdjustmentRect(int row, int direction) {
    const auto detail = GetPauseDetailRect(PauseViewState::Settings, row);
    float x = detail.x;
    if (direction > 0) { x += detail.width - kAdjustmentWidth; }
    return { x, detail.y, kAdjustmentWidth, detail.height };
}
// カーソル位置にあるポーズメニューの行や調整ボタンを探す。
PauseMouseHit HitTestPauseButtons(const BasePauseState& page, float x, float y) {
    for (int row = 0; row < page.GetRowCount(); ++row) {
        if (page.HasSensitivityControls(row)) {
            for (int direction : {-1, 1}) {
                if (GetPauseAdjustmentRect(row, direction).Contains(x, y)) return {row, direction};
            }
        }
        if (GetPauseRowRect(page.GetType(), row).Contains(x, y)) return {row, 0};
    }
    return {};
}
