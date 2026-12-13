/*
 * SPDX-FileCopyrightText: 2026 Irak4t0n
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * Ctrl+Backspace double-tap gate for the device shutdown hotkey.
 *
 * The first fresh Ctrl+Backspace press arms the gate; a second fresh
 * press of the same combo within the window confirms it. Every other
 * fresh key press disarms again, except bare modifier presses, so the
 * backend's own Ctrl press inside the gesture does not defeat the arm.
 * Releases and repeats never change the state.
 */
#pragma once

#include <cstdint>

enum class GlobalShutdownHotkeyResult {
    IGNORED,  /* not part of the shutdown gesture */
    ARMED,    /* first qualifying press: ask for the second tap */
    CONFIRMED /* second qualifying press inside the window */
};

struct GlobalShutdownHotkeyInput {
    uint32_t key_code = 0;
    bool pressed = false; /* only KBD_KEY_PRESSED counts as a fresh press */
    bool control = false;
    bool alt = false;
    bool shift = false;
    uint32_t now_ms = 0;
};

class GlobalShutdownHotkey
{
public:
    static constexpr uint32_t kDoubleTapWindowMs = 1500;

    GlobalShutdownHotkeyResult handle(const GlobalShutdownHotkeyInput &input) noexcept;

private:
    bool armed_ = false;
    uint32_t armed_at_ms_ = 0;
};

/* Single shared gate: the global shortcut dispatcher and the lock screen
 * filter both feed keys through this instance, and only one of them ever
 * sees a given key_item. */
GlobalShutdownHotkey &global_shutdown_hotkey();
