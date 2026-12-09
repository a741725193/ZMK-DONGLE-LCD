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
#include <zmk/events/hid_indicators_changed.h>
#include <dt-bindings/zmk/hid_indicators.h>
#include <zmk/hid_indicators.h>

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME)
#include "portrait/portrait_ui.h"
#endif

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
    uint8_t ble_configured_mask;
    bool caps_lock;
};

/* Diagnostic: 1 = skip lv_display_set_resolution (bisecting a boot hang). */
#define DIAG_NO_SET_RESOLUTION 1
/* Diagnostic: 1 = never register the ZMK display listener. */
#define DIAG_NO_LISTENER 1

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
#if IS_ENABLED(CONFIG_ZMK_BLE)
        uint8_t mask = 0;
        for (int i = 0; i < ZMK_BLE_PROFILE_COUNT && i < 8; i++) {
            if (!zmk_ble_profile_is_open((uint8_t)i)) {
                mask |= (uint8_t)(1u << i);
            }
        }
        state.ble_configured_mask = mask;
#endif
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
        state.caps_lock =
            (zmk_hid_indicators_get_current_profile() & HID_INDICATOR_CAPS_LOCK) != 0;
#endif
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
#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_DIAG) || \
    IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_DIAG_BOTTOM)
    return;
#endif
#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_STATIC)
    return;
#endif

    char layer_name[32];
    const char *live_name =
        zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(state.layer));
    if (live_name != NULL && live_name[0] != '\0') {
        snprintf(layer_name, sizeof(layer_name), "%s", live_name);
    } else {
        snprintf(layer_name, sizeof(layer_name), "L%u", state.layer);
    }

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME)
    struct portrait_state ps = {
        .layer_name = layer_name,
        .bat_l = state.battery_level[0],
        .bat_r = state.battery_level[1],
        .l_valid = state.battery_valid[0],
        .r_valid = state.battery_valid[1],
        .wpm = state.wpm,
        .mods = state.modifiers,
        .usb = state.usb_connected,
        .ble = state.ble_connected,
        .caps = state.caps_lock,
        .profile = state.profile,
        .ble_configured_mask = state.ble_configured_mask,
    };
    portrait_ui_update(&ps);
#else
    industrial_lite_update(state.layer, layer_name, state.battery_level[0],
                           state.battery_valid[0], state.battery_level[1],
                           state.battery_valid[1], state.wpm, state.modifiers,
                           state.usb_connected, state.profile,
                           state.ble_connected);
#endif
}

ZMK_DISPLAY_WIDGET_LISTENER(theme_listener, struct theme_state, theme_update,
                            theme_get_state)
ZMK_SUBSCRIPTION(theme_listener, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_keycode_state_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_peripheral_battery_state_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_split_central_status_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(theme_listener, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
ZMK_SUBSCRIPTION(theme_listener, zmk_hid_indicators_changed);
#endif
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

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_DIAG) || \
    IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_DIAG_BOTTOM)
LV_FONT_DECLARE(lv_font_montserrat_20);
LV_FONT_DECLARE(lv_font_montserrat_12);

static void portrait_diag_screen(lv_obj_t *screen) {
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x8FE3C8), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_t *title = lv_label_create(screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x0C3A2C), 0);
    lv_label_set_text(title, "PORTRAIT");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -22);
    lv_obj_t *sub = lv_label_create(screen);
    lv_obj_set_style_text_font(sub, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(sub, lv_color_hex(0x0C3A2C), 0);
    lv_label_set_text(sub, "240 x 280");
    lv_obj_align(sub, LV_ALIGN_CENTER, 0, 22);
}

static void portrait_diag_bottom(lv_obj_t *screen) {
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x8FE3C8), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t *top = lv_obj_create(screen);
    lv_obj_remove_style_all(top);
    lv_obj_set_pos(top, 0, 0);
    lv_obj_set_size(top, 240, 240);
    lv_obj_set_style_bg_color(top, lv_color_hex(0x2E7D32), 0);
    lv_obj_set_style_bg_opa(top, LV_OPA_COVER, 0);

    lv_obj_t *bot = lv_obj_create(screen);
    lv_obj_remove_style_all(bot);
    lv_obj_set_pos(bot, 0, 240);
    lv_obj_set_size(bot, 240, 40);
    lv_obj_set_style_bg_color(bot, lv_color_hex(0xD32F2F), 0);
    lv_obj_set_style_bg_opa(bot, LV_OPA_COVER, 0);

    lv_obj_t *t = lv_label_create(screen);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(t, lv_color_white(), 0);
    lv_label_set_text(t, "TOP 240");
    lv_obj_set_pos(t, 76, 108);

    lv_obj_t *b = lv_label_create(screen);
    lv_obj_set_style_text_font(b, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(b, lv_color_white(), 0);
    lv_label_set_text(b, "BOTTOM 40");
    lv_obj_set_pos(b, 82, 248);
}
#endif

/*
 * ZMK asks the display layer for zmk_display_status_screen(). This strong
 * definition is linked from the app, ahead of the Prospector module's own
 * status screen object. The build target still passes
 * -Wl,--allow-multiple-definition because the shield's screen object remains
 * in its static library.
 */
lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME) && !DIAG_NO_SET_RESOLUTION
    /* The display driver may have cached 280x240 capabilities before the
     * orientation was changed back to NORMAL. Force the LVGL display to the
     * native portrait resolution before any widget is created, otherwise
     * flushes of the 280px-tall layout can overrun the panel window. */
    lv_display_t *disp = lv_display_get_default();
    if (disp != NULL) {
        lv_display_set_resolution(disp, 240, 280);
    }
#endif

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_DIAG_BOTTOM)
    portrait_diag_bottom(screen);
#elif IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_DIAG)
    portrait_diag_screen(screen);
#elif IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME)
    portrait_ui_create(screen);
#else
    industrial_lite_create(screen);
#endif
    theme_ready = true;

#if !DIAG_NO_LISTENER
    lv_timer_create(first_refresh_cb, FIRST_REFRESH_MS, NULL);
#endif

    return screen;
}
