/*
 * SPDX-FileCopyrightText: 2026 Irak4t0n
 *
 * SPDX-License-Identifier: MIT
 */

#include "global_shutdown_hotkey.hpp"

#include "input_keys.h"

#ifndef KEY_RIGHTSHIFT
#define KEY_RIGHTSHIFT 54
#endif

namespace {

/* Bare modifier presses are part of the Ctrl+Backspace gesture itself
 * (the backend delivers the Ctrl press before the modified Backspace),
 * so they must stay neutral instead of disarming the gate. */
bool is_modifier_key(uint32_t key_code)
{
    return key_code == KEY_LEFTCTRL || key_code == KEY_RIGHTCTRL ||
           key_code == KEY_LEFTALT || key_code == KEY_RIGHTALT ||
           key_code == KEY_LEFTSHIFT || key_code == KEY_RIGHTSHIFT ||
           key_code == KEY_CAPSLOCK;
}

} // namespace

GlobalShutdownHotkeyResult GlobalShutdownHotkey::handle(const GlobalShutdownHotkeyInput &input) noexcept
{
    const bool is_hotkey_key = input.key_code == KEY_BACKSPACE;

    if (!input.pressed)
        return GlobalShutdownHotkeyResult::IGNORED;

    if (is_hotkey_key && input.control && !input.alt && !input.shift) {
        if (armed_ &&
            input.now_ms - armed_at_ms_ <= kDoubleTapWindowMs) {
            armed_ = false;
            return GlobalShutdownHotkeyResult::CONFIRMED;
        }
        armed_ = true;
        armed_at_ms_ = input.now_ms;
        return GlobalShutdownHotkeyResult::ARMED;
    }

    /* Any other fresh, non-modifier key means the user has moved on. */
    if (armed_ && !is_modifier_key(input.key_code))
        armed_ = false;
    return GlobalShutdownHotkeyResult::IGNORED;
}

GlobalShutdownHotkey &global_shutdown_hotkey()
{
    static GlobalShutdownHotkey gate;
    return gate;
}
