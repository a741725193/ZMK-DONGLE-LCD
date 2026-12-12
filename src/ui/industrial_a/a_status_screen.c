/*
 * ZMK-DONGLE-LCD - A industrial portrait status screen
 *
 * SPDX-License-Identifier: MIT
 */
#include <lvgl.h>

#include "a_ui.h"
#include "a_colors.h"

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_hex(A_COLOR_BODY), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, 255, LV_PART_MAIN);

    a_ui_create(screen);

    return screen;
}
