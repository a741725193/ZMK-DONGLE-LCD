/*
 * ZMK-DONGLE-LCD - portrait status screen
 *
 * SPDX-License-Identifier: MIT
 *
 * The concrete portrait UI is selected at build time:
 *   OPERATOR = original Operator layout from main
 *   V3       = Morandi + bright yellow
 *   A        = industrial dashboard
 */
#include <lvgl.h>
#include <zephyr/sys/util.h>

#include <zmk/ble.h>

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_UI_THEME_A)
#include "../ui/industrial_a/a_status_screen.c"
#elif IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_UI_THEME_V3)
#include "../ui/operator_v3/status_screen.c"
#else
#include "../ui/operator_portrait/status_screen.c"
#endif

/*
 * The UI draws CONFIG_ZMK_DONGLE_LCD_PROFILE_COUNT slots. Keep the derived
 * ZMK profile count in sync: BT_MAX_PAIRED must be profile count plus the
 * number of split halves.
 */
BUILD_ASSERT(ZMK_BLE_PROFILE_COUNT == CONFIG_ZMK_DONGLE_LCD_PROFILE_COUNT,
             "BT_MAX_PAIRED must be ZMK_DONGLE_LCD_PROFILE_COUNT + split peripherals");
