/*
 * ZMK-DONGLE-LCD - INDUSTRIAL status-screen theme
 *
 * Keeps tokyo2006/prospector-zmk-module's ST7789 driver, board overlays,
 * backlight and battery RGB indicator, but replaces only the display status
 * screen component. The dashboard is built from fonts/widgets already used by
 * the stock OPERATOR screen; the generated industrial fonts and triangle
 * artwork were removed after they crashed this target at first draw.
 */
#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/keymap.h>
#include <zmk/hid.h>
#include <zmk/ble.h>
#include <zmk/usb.h>
#include <zmk/wpm.h>

#include <zmk/events/layer_state_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_central_status_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/wpm_state_changed.h>

#include "calibration_grid.h"
#include "industrial_lite.h"

#define FIRST_REFRESH_MS 300

struct theme_state {
    uint8_t layer;
    uint8_t wpm;
    uint8_t battery_level[2];
    bool battery_valid[2];
    uint8_t modifiers;
    uint8_t profile;
    bool usb_connected;
    bool ble_connected;
};

static uint8_t battery_level[2];
static bool battery_connected[2];
static uint8_t active_profile;
static bool theme_ready;
static bool live_reads_allowed;

static uint8_t clamp_profile(int index) {
    if (index < 0 || index >= ZMK_BLE_PROFILE_COUNT) {
        return 0;
    }
    return (uint8_t)index;
}

static struct theme_state theme_get_state(const zmk_event_t *eh) {
    bool initializing = (eh == NULL) && !live_reads_allowed;

    if (!initializing) {
        const struct zmk_peripheral_battery_state_changed *battery =
            as_zmk_peripheral_battery_state_changed(eh);
        if (battery != NULL && battery->source < ARRAY_SIZE(battery_level)) {
            battery_level[battery->source] = battery->state_of_charge;
            battery_connected[battery->source] = true;
        }

        const struct zmk_split_central_status_changed *split =
            as_zmk_split_central_status_changed(eh);
        if (split != NULL && split->slot < ARRAY_SIZE(battery_connected)) {
            battery_connected[split->slot] = split->connected;
        }

        const struct zmk_ble_active_profile_changed *profile =
            as_zmk_ble_active_profile_changed(eh);
        if (profile != NULL) {
            active_profile = clamp_profile(profile->index);
        }
    }

    struct theme_state state = {0};
    state.profile = active_profile;

    if (!initializing) {
        state.layer = (uint8_t)zmk_keymap_highest_layer_active();
        state.modifiers = (uint8_t)zmk_hid_get_explicit_mods();
        state.usb_connected = zmk_usb_is_powered();
        state.ble_connected = zmk_ble_profile_is_connected(active_profile);
#if IS_ENABLED(CONFIG_ZMK_WPM)
        int wpm = zmk_wpm_get_state();
        state.wpm = (wpm > 0 && wpm < 256) ? (uint8_t)wpm : 0;
#endif
    }

    for (int i = 0; i < (int)ARRAY_SIZE(battery_level); i++) {
        state.battery_level[i] = battery_level[i];
        state.battery_valid[i] =
            battery_connected[i] && battery_level[i] > 0 && battery_level[i] <= 100;
    }

    return state;
}

static void theme_update(struct theme_state state) {
    if (!theme_ready) {
        return;
    }

    char layer_name[32];
    const char *live_name =
        zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(state.layer));
    if (live_name != NULL && live_name[0] != '\0') {
        snprintf(layer_name, sizeof(layer_name), "%s", live_name);
    } else {
        snprintf(layer_name, sizeof(layer_name), "L%u", state.layer);
    }

    industrial_lite_update(state.layer, layer_name, state.battery_level[0],
                           state.battery_valid[0], state.battery_level[1],
                           state.battery_valid[1], state.wpm, state.modifiers,
                           state.usb_connected, state.profile,
                           state.ble_connected);
}

ZMK_DISPLAY_WIDGET_LISTENER(theme_listener, struct theme_state, theme_update,
                            theme_get_state)
ZMK_SUBSCRIPTION(theme_listener, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_keycode_state_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_peripheral_battery_state_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_split_central_status_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_WPM)
ZMK_SUBSCRIPTION(theme_listener, zmk_wpm_state_changed);
#endif

/*
 * Delay the first live read by a few display frames. Reading USB/BLE/HID
 * state from zmk_display_status_screen() was the common factor in the early
 * bring-up failures; doing it from the LVGL thread shortly after boot is safe
 * and still gives the user live layer/battery/WPM data without pressing a key.
 */
static void first_refresh_cb(lv_timer_t *timer) {
    lv_timer_delete(timer);
    live_reads_allowed = true;
    theme_listener_init();
}

#ifndef CONFIG_ZMK_DONGLE_LCD_LEFT_CORNER_R
#define CONFIG_ZMK_DONGLE_LCD_LEFT_CORNER_R 60
#endif

#define CORNER_R CONFIG_ZMK_DONGLE_LCD_LEFT_CORNER_R
#define CORNER_R_MAX 80

static uint8_t corner_mask_buf[2][CORNER_R_MAX * CORNER_R_MAX];

static void paint_left_corner(lv_obj_t *screen, uint8_t *buf, int y, bool bottom) {
    const int r = CORNER_R;
    if (r < 1 || r > CORNER_R_MAX) {
        return;
    }

    lv_obj_t *canvas = lv_canvas_create(screen);
    lv_obj_set_style_bg_opa(canvas, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(canvas, 0, 0);
    lv_obj_set_style_pad_all(canvas, 0, 0);
    lv_obj_clear_flag(canvas, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_canvas_set_buffer(canvas, buf, r, r, LV_COLOR_FORMAT_A8);
    lv_obj_set_pos(canvas, 0, y);
    lv_canvas_fill_bg(canvas, lv_color_black(), LV_OPA_TRANSP);

    for (int yy = 0; yy < r; yy++) {
        float rem = bottom ? (float)yy : (float)(r - yy);
        int boundary = r - (int)(sqrtf((float)(r * r) - rem * rem) + 0.5f);
        if (boundary < 0) {
            boundary = 0;
        } else if (boundary > r) {
            boundary = r;
        }
        for (int x = 0; x < boundary; x++) {
            lv_canvas_set_px(canvas, x, yy, lv_color_black(), LV_OPA_COVER);
        }
    }
    lv_obj_invalidate(canvas);
}

static void create_left_corner_masks(lv_obj_t *screen) {
    paint_left_corner(screen, corner_mask_buf[0], 0, false);
    paint_left_corner(screen, corner_mask_buf[1], 240 - CORNER_R, true);
}

/*
 * ZMK asks the display layer for zmk_display_status_screen(). This strong
 * definition is linked from the app, ahead of the Prospector module's own
 * status screen object. The build target still passes
 * -Wl,--allow-multiple-definition because the shield's screen object remains
 * in its static library.
 */
lv_obj_t *zmk_display_status_screen(void) {
#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_CALIBRATION_GRID)
    return calibration_grid_create();
#endif

    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    industrial_lite_create(screen);
    create_left_corner_masks(screen);
    theme_ready = true;

    lv_timer_create(first_refresh_cb, FIRST_REFRESH_MS, NULL);

    return screen;
}
