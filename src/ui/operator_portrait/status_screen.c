#include <lvgl.h>

#include "modifier_indicator.h"
#include "wpm_meter.h"
#include "layer_display.h"
#include "battery_circles.h"
#include "output.h"
#include "caps_indicator.h"
#include "layout_dims.h"
#include "display_colors.h"
#include "decorations.h"

#include <fonts.h>

static struct zmk_widget_modifier_indicator modifier_indicator_widget;
static struct zmk_widget_wpm_meter wpm_meter_widget;
static struct zmk_widget_layer_display layer_display_widget;
static struct zmk_widget_battery_circles battery_circles_widget;
static struct zmk_widget_output output_widget;
static struct zmk_widget_caps_indicator caps_indicator_widget;

lv_obj_t *zmk_display_status_screen() {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_hex(DISPLAY_COLOR_BG), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, 255, LV_PART_MAIN);

    theme_decor_init();

    /* Hazard tape at the outer edges. The side pieces sit beside the battery
     * row, where the layout leaves empty margins. */
    theme_hazard_strip_create(screen, 0, 0, OPERATOR_SCREEN_WIDTH, 6);
    theme_hazard_strip_create(screen, 0, OPERATOR_SCREEN_HEIGHT - 4, OPERATOR_SCREEN_WIDTH, 4);
    theme_hazard_strip_create(screen, 0, 114, 6, 62);
    theme_hazard_strip_create(screen, OPERATOR_SCREEN_WIDTH - 6, 114, 6, 62);

    zmk_widget_modifier_indicator_init(&modifier_indicator_widget, screen);
    lv_obj_set_pos(zmk_widget_modifier_indicator_obj(&modifier_indicator_widget), 5, 252);

    zmk_widget_wpm_meter_init(&wpm_meter_widget, screen);
    lv_obj_set_size(zmk_widget_wpm_meter_obj(&wpm_meter_widget), OPERATOR_CONTENT_WIDTH, OPERATOR_WPM_HEIGHT);
    lv_obj_set_pos(zmk_widget_wpm_meter_obj(&wpm_meter_widget), 10, 8);

    zmk_widget_layer_display_init(&layer_display_widget, screen);
    lv_obj_set_size(zmk_widget_layer_display_obj(&layer_display_widget), OPERATOR_CONTENT_WIDTH, 6);
    lv_obj_set_pos(zmk_widget_layer_display_obj(&layer_display_widget), 10, OPERATOR_LAYER_Y);

    zmk_widget_battery_circles_init(&battery_circles_widget, screen);
    lv_obj_set_pos(zmk_widget_battery_circles_obj(&battery_circles_widget), 54, OPERATOR_BOTTOM_Y);

    zmk_widget_output_init(&output_widget, screen);
    lv_obj_set_pos(zmk_widget_output_obj(&output_widget), OPERATOR_OUTPUT_X, 182);

    zmk_widget_caps_indicator_init(&caps_indicator_widget, screen);
    lv_obj_set_size(zmk_widget_caps_indicator_obj(&caps_indicator_widget), 84, 60);
    lv_obj_set_pos(zmk_widget_caps_indicator_obj(&caps_indicator_widget), 148, 182);

    return screen;
}
