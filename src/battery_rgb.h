/*
 * ZMK-DONGLE-LCD - battery / connection RGB control
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include <zephyr/sys/util.h>

/**
 * Suspend or resume the battery / connection RGB rendering.
 *
 * While suspended the LED chain is written to black and the blink / breathe
 * timers are stopped. Resuming schedules a fresh render with the current
 * battery and connection state.
 *
 * Used by the display idle module so the indicator follows the LCD: screen
 * off means RGB off, and the next key / trackball / touchpad activity brings
 * both back.
 */
#if IS_ENABLED(CONFIG_ZMK_BATTERY_RGB)
void zmk_battery_rgb_set_suspended(bool suspended);
#else
static inline void zmk_battery_rgb_set_suspended(bool suspended) {
    ARG_UNUSED(suspended);
}
#endif
