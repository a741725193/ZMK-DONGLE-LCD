/*
 * ZMK-DONGLE-LCD - portrait Operator status screen
 *
 * SPDX-License-Identifier: MIT
 *
 * The module ships a single UI: the Operator layout reflowed for the panel's
 * native 240x280 orientation. There is no theme/layout choice here; the
 * status screen is compiled directly.
 */
#include <lvgl.h>
#include <zephyr/sys/util.h>

#include <zmk/ble.h>

#include "../ui/operator_portrait/status_screen.c"

/*
 * The UI draws CONFIG_ZMK_DONGLE_LCD_PROFILE_COUNT slots. Keep the derived
 * ZMK profile count in sync: BT_MAX_PAIRED must be profile count plus the
 * number of split halves.
 */
BUILD_ASSERT(ZMK_BLE_PROFILE_COUNT == CONFIG_ZMK_DONGLE_LCD_PROFILE_COUNT,
             "BT_MAX_PAIRED must be ZMK_DONGLE_LCD_PROFILE_COUNT + split peripherals");
