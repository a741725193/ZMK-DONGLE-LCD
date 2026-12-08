/* SPDX-License-Identifier: MIT
 * Safe INDUSTRIAL-style dashboard built only from fonts/widgets already used
 * by ZMK-DONGLE-LCD's stock Prospector screens.
 */
#pragma once

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

lv_obj_t *industrial_lite_create(lv_obj_t *parent);
void industrial_lite_update(uint8_t layer, const char *name,
                            uint8_t battery_left, bool left_valid,
                            uint8_t battery_right, bool right_valid,
                            uint8_t wpm, uint8_t modifier_flags,
                            bool usb_connected, uint8_t profile,
                            bool ble_connected);
