#include "App/Scene/Gameplay/Pause/BasePauseState.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main()
{
    int selection = 0;
    int resumes = 0, retries = 0, titles = 0, pitches = 0, toggles = 0;
    float pad = 1.0f, mouse = 1.0f;
    const BasePauseState* state = &GetPauseState(PauseViewState::Menu);
    PauseStateContext context { selection };
    context.changeState = [&](PauseViewState next, int selected) {
        state->Exit(context);
        state = &GetPauseState(next);
        state->Enter(context);
        selection = selected;
    };
    context.menuActions = {
        [&]() { ++resumes; }, [&]() { ++retries; },
        [&]() { context.changeState(PauseViewState::Settings, 0); }, [&]() { ++titles; }
    };
    context.adjustPad = [&](float amount) { pad += amount; };
    context.adjustMouse = [&](float amount) { mouse += amount; };
    context.togglePitch = [&]() { ++pitches; };
    context.toggleControl = [&]() { ++toggles; };
    state->Enter(context);
    PauseStateInput input;
    input.up = true; state->HandleInput(context, input); assert(selection == 3);
    input = {}; input.down = true; state->HandleInput(context, input); assert(selection == 0);
    state->AdjustSensitivity(context, 0.1f); assert(pad == 1.0f && mouse == 1.0f);
    input = {}; input.back = true; state->HandleInput(context, input); assert(resumes == 1);
    input = {}; input.retry = true; state->HandleInput(context, input); assert(retries == 1);
    input = {}; input.title = true; state->HandleInput(context, input); assert(titles == 1);
    input = {}; input.settings = true; state->HandleInput(context, input);
    assert(state->GetType() == PauseViewState::Settings && selection == 0);
    input = {}; input.confirm = true; state->HandleInput(context, input);
    assert(state->GetType() == PauseViewState::Controller && selection == 0);
    assert(state->GetRowCount() == 3);
    input = {}; input.up = true; state->HandleInput(context, input); assert(selection == 2);
    input = {}; input.down = true; state->HandleInput(context, input); assert(selection == 0);
    input = {}; input.right = true; state->HandleInput(context, input);
    assert(std::abs(pad - 1.1f) < 0.0001f);
    const auto controllerDisplay = state->GetDisplay({true, false, pad, mouse});
    assert(controllerDisplay.rows[0] == "照準感度" && controllerDisplay.rowDetails[0] == "110%");
    assert(controllerDisplay.rows[2] == "戻る" && controllerDisplay.rows[3].empty());
    selection = 1; input = {}; input.confirm = true; state->HandleInput(context, input);
    assert(pitches == 1);
    selection = 2; state->HandleInput(context, input);
    assert(state->GetType() == PauseViewState::Settings && selection == 0);
    selection = 2; input = {}; input.left = true; state->HandleInput(context, input);
    assert(std::abs(mouse - 0.9f) < 0.0001f);
    selection = 1; input = {}; input.confirm = true; state->HandleInput(context, input);
    assert(pitches == 2);
    state->HandleControlToggle(context, true); assert(toggles == 1);
    assert(!state->HasSensitivityControls(0) && state->HasSensitivityControls(2) && !state->HasSensitivityControls(1));
    const auto settingsDisplay = state->GetDisplay({true, true, pad, mouse});
    assert(settingsDisplay.title == "設定" && settingsDisplay.rows[0] == "コントローラー" &&
        settingsDisplay.rows[1] == "上下操作" && settingsDisplay.rows[2] == "マウス感度");
    assert(state->GetRowCount() == 3 && settingsDisplay.rows[3].empty() && settingsDisplay.rowDetails[3].empty());
    assert(settingsDisplay.rowDetails[0] == "A" && settingsDisplay.rowDetails[1] == "反転" &&
        settingsDisplay.rowDetails[2] == "90%");
    input = {}; input.back = true; state->HandleInput(context, input);
    assert(state->GetType() == PauseViewState::Menu && selection == 2);
    state->HandleControlToggle(context, true); assert(toggles == 1);
    state->Activate(context); assert(state->GetType() == PauseViewState::Settings && selection == 0);
    input = {}; input.up = true; state->HandleInput(context, input); assert(selection == 2);
    input = {}; input.down = true; state->HandleInput(context, input); assert(selection == 0);
    selection = 3; state->Activate(context);
    assert(state->GetType() == PauseViewState::Settings);
    input = {}; input.back = true; state->HandleInput(context, input);
    assert(state->GetType() == PauseViewState::Menu && selection == 2);
    const auto menuDisplay = state->GetDisplay({false, false, 1.0f, 1.0f});
    assert(menuDisplay.title == "PAUSE MENU" && menuDisplay.rows[2] == "設定" && menuDisplay.rowDetails[2] == "S / ENTER");
    const auto gamepadDisplay = state->GetDisplay({true, false, 1.0f, 1.0f});
    assert(gamepadDisplay.rows == menuDisplay.rows && gamepadDisplay.rowDetails[0] == "A / B / START");
    context.changeState(PauseViewState::Menu, 0); // ポーズ開始・切断時はメニュー先頭へ戻す。
    assert(selection == 0);
    // Pick visible buttons and reject gaps, outside coordinates and hidden +/- controls.
    const auto& menu = GetPauseState(PauseViewState::Menu);
    const auto& settings = GetPauseState(PauseViewState::Settings);
    const auto& camera = GetPauseState(PauseViewState::Camera);
    const auto& graphics = GetPauseState(PauseViewState::Graphics);
    const auto& controller = GetPauseState(PauseViewState::Controller);
    const float menuRowWidth = GetPauseRowRect(PauseViewState::Menu, 0).width;
    for (int row = 0; row < 4; ++row) {
        const auto rect = GetPauseRowRect(PauseViewState::Menu, row);
        const float centerY = rect.y + rect.height * 0.5f;
        assert(rect.width == menuRowWidth);
        assert(HitTestPauseButtons(menu, rect.x, centerY).row == row);
        assert(HitTestPauseButtons(menu, rect.x + rect.width - 1.0f, centerY).row == row);
        assert(HitTestPauseButtons(menu, rect.x + rect.width, centerY).row == -1);
    }
    assert(HitTestPauseButtons(menu, 640, 429).row == -1);
    assert(HitTestPauseButtons(menu, -1, 258).row == -1);
    for (const auto* page : { &settings, &camera, &graphics, &controller }) {
        for (int row = 0; row < page->GetRowCount(); ++row) {
            const auto rect = GetPauseRowRect(page->GetType(), row);
            assert(rect.width == menuRowWidth);
            assert(HitTestPauseButtons(*page, rect.x, rect.y).row == row);
            for (int direction : { -1, 1 }) {
                const auto adjustment = GetPauseAdjustmentRect(row, direction);
                const auto hit = HitTestPauseButtons(*page, adjustment.x + adjustment.width * 0.5f,
                    adjustment.y + adjustment.height * 0.5f);
                assert(hit.row == row);
                if (page->HasSensitivityControls(row)) {
                    assert(hit.adjustment == direction);
                } else {
                    assert(hit.adjustment == 0);
                }
            }
        }
    }
    const auto removedRow = GetPauseRowRect(PauseViewState::Controller, controller.GetRowCount());
    assert(HitTestPauseButtons(controller, removedRow.x, removedRow.y).row == -1);
    const auto graphicsRow = GetPauseRowRect(PauseViewState::Settings, 3);
    assert(HitTestPauseButtons(settings, graphicsRow.x, graphicsRow.y).row == -1);
    std::cout << "PauseState tests passed (including mouse picking and button boundaries)\n";
}
