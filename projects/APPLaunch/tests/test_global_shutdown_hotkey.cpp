/*
 * SPDX-FileCopyrightText: 2026 Irak4t0n
 *
 * SPDX-License-Identifier: MIT
 */

#include "../main/ui/model/global_shutdown_hotkey.hpp"

#include "input_keys.h"

#include <cassert>

static const GlobalShutdownHotkeyResult IGNORED = GlobalShutdownHotkeyResult::IGNORED;
static const GlobalShutdownHotkeyResult ARMED = GlobalShutdownHotkeyResult::ARMED;
static const GlobalShutdownHotkeyResult CONFIRMED = GlobalShutdownHotkeyResult::CONFIRMED;

/* Fresh Ctrl+Backspace press at time t. */
static GlobalShutdownHotkeyInput ctrl_backspace(uint32_t now_ms)
{
    return {KEY_BACKSPACE, true, true, false, false, now_ms};
}

int main()
{
    GlobalShutdownHotkey gate;

    /* First tap arms, the second tap inside the window confirms, and
     * confirming leaves the gate disarmed so the next tap starts again. */
    assert(gate.handle(ctrl_backspace(1000)) == ARMED);
    assert(gate.handle(ctrl_backspace(1200)) == CONFIRMED);
    assert(gate.handle(ctrl_backspace(1300)) == ARMED);

    /* Window expiry re-arms instead of confirming (inclusive boundary). */
    assert(gate.handle(ctrl_backspace(1300 + GlobalShutdownHotkey::kDoubleTapWindowMs)) ==
           CONFIRMED);
    assert(gate.handle(ctrl_backspace(5000)) == ARMED);
    assert(gate.handle(ctrl_backspace(5000 + GlobalShutdownHotkey::kDoubleTapWindowMs + 1)) ==
           ARMED);

    /* Bare Backspace never arms or confirms, and disarms a pending tap. */
    assert(gate.handle({KEY_BACKSPACE, true, false, false, false, 6000}) == IGNORED);
    assert(gate.handle(ctrl_backspace(6100)) == ARMED);
    assert(gate.handle({KEY_BACKSPACE, true, false, false, false, 6150}) == IGNORED);
    assert(gate.handle(ctrl_backspace(6200)) == ARMED);

    /* Extra modifiers are a different gesture: ignored and disarming. */
    assert(gate.handle({KEY_BACKSPACE, true, true, true, false, 7000}) == IGNORED);
    assert(gate.handle(ctrl_backspace(7050)) == ARMED);
    assert(gate.handle({KEY_BACKSPACE, true, true, false, true, 7100}) == IGNORED);
    assert(gate.handle(ctrl_backspace(7150)) == ARMED);

    /* A fresh press of any other key disarms the pending tap. */
    assert(gate.handle({KEY_A, true, false, false, false, 8000}) == IGNORED);
    assert(gate.handle(ctrl_backspace(8100)) == ARMED);
    assert(gate.handle({KEY_Z, true, false, false, false, 8150}) == IGNORED);
    assert(gate.handle(ctrl_backspace(8200)) == ARMED);

    /* Bare modifier presses stay neutral: the backend delivers the Ctrl
     * press of the second tap before the modified Backspace press. */
    assert(gate.handle(ctrl_backspace(9800)) == ARMED);
    assert(gate.handle({KEY_LEFTCTRL, true, true, false, false, 9850}) == IGNORED);
    assert(gate.handle({KEY_LEFTSHIFT, true, false, false, false, 9860}) == IGNORED);
    assert(gate.handle(ctrl_backspace(9900)) == CONFIRMED);

    /* Releases and repeats are state-neutral for the gesture itself and
     * never count as the disarming "other key". */
    assert(gate.handle(ctrl_backspace(10000)) == ARMED);
    assert(gate.handle({KEY_BACKSPACE, false, true, false, false, 10010}) == IGNORED);
    assert(gate.handle({KEY_BACKSPACE, false, true, false, false, 10020}) == IGNORED);
    {
        GlobalShutdownHotkeyInput repeated = ctrl_backspace(10030);
        repeated.pressed = false; /* KBD_KEY_REPEATED arrives as not-pressed */
        assert(gate.handle(repeated) == IGNORED);
    }
    assert(gate.handle(ctrl_backspace(10100)) == CONFIRMED);

    /* The shared accessor keeps one gate for all consumers. */
    assert(&global_shutdown_hotkey() == &global_shutdown_hotkey());
}
