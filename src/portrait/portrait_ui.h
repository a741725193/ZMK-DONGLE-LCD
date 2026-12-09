/* SPDX-License-Identifier: MIT
 *
 * Portrait 240x280 UI for the dongle LCD.
 *
 * The concrete style is chosen at compile time with
 * CONFIG_ZMK_DONGLE_LCD_PORTRAIT_STYLE (0..5) so only one renderer is linked.
 */
#pragma once

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

struct portrait_state {
    const char *layer_name;
    uint8_t bat_l;
    uint8_t bat_r;
    bool l_valid;
    bool r_valid;
    uint8_t wpm;
    uint8_t mods; /* ZMK explicit modifier bits (GUI/ALT/CTRL/SHIFT) */
    bool usb;
    bool ble;
    bool caps; /* HID caps-lock indicator */
    uint8_t profile;             /* active BLE host profile index */
    uint8_t ble_configured_mask; /* bit i = profile i has a bond */
};

lv_obj_t *portrait_ui_create(lv_obj_t *parent);
void portrait_ui_update(const struct portrait_state *s);

/* Diagnostic: build only the first N parts of the A layout (99 = all). */
void portrait_ui_set_stage(int stage);

/* "custom brand > keyboard name > nothing" */
const char *portrait_brand_text(void);
