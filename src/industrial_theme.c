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
#include <zephyr/init.h>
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

static uint8_t battery_level[2];
static bool battery_connected[2];
static uint8_t active_profile;
static bool theme_ready;
static bool live_reads_allowed;

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME)
/* State published by the ZMK event thread, rendered by the LVGL timer. */
static struct portrait_state pending_state;
static char pending_layer_name[32];
static volatile bool pending_valid;
#endif

static uint8_t clamp_profile(int index) {
    if (index < 0 || index >= ZMK_BLE_PROFILE_COUNT) {
        return 0;
    }
    return (uint8_t)index;
}

static struct theme_state theme_get_state(const zmk_event_t *eh) {
#if CONFIG_ZMK_DONGLE_LCD_STATE_MODE == 1
    /* Diagnostic: never touch a ZMK API. */
    ARG_UNUSED(eh);
    struct theme_state blank = {0};
    return blank;
#else
    bool initializing = (eh == NULL) && !live_reads_allowed;

    /* ZMK's as_<event>() helpers dereference the event pointer without a NULL
     * check, so only parse events when we actually have one. The first update
     * after the screen takeover passes NULL and used to hard-fault here. */
    if (eh != NULL) {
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
#if CONFIG_ZMK_DONGLE_LCD_STATE_MODE == 0 || CONFIG_ZMK_DONGLE_LCD_STATE_MODE == 3
        state.layer = (uint8_t)zmk_keymap_highest_layer_active();
        state.modifiers = (uint8_t)zmk_hid_get_explicit_mods();
#endif
        state.usb_connected = zmk_usb_is_powered();
        state.ble_connected = zmk_ble_profile_is_connected(active_profile);
#if CONFIG_ZMK_DONGLE_LCD_STATE_MODE == 0 || CONFIG_ZMK_DONGLE_LCD_STATE_MODE == 4
#if IS_ENABLED(CONFIG_ZMK_BLE)
        uint8_t mask = 0;
        for (int i = 0; i < ZMK_BLE_PROFILE_COUNT && i < 8; i++) {
            if (!zmk_ble_profile_is_open((uint8_t)i)) {
                mask |= (uint8_t)(1u << i);
            }
        }
        state.ble_configured_mask = mask;
#endif
#endif
#if CONFIG_ZMK_DONGLE_LCD_STATE_MODE == 0 || CONFIG_ZMK_DONGLE_LCD_STATE_MODE == 5
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
        state.caps_lock =
            (zmk_hid_indicators_get_current_profile() & HID_INDICATOR_CAPS_LOCK) != 0;
#endif
#if IS_ENABLED(CONFIG_ZMK_WPM)
        int wpm = zmk_wpm_get_state();
        state.wpm = (wpm > 0 && wpm < 256) ? (uint8_t)wpm : 0;
#endif
#endif
    }

    for (int i = 0; i < (int)ARRAY_SIZE(battery_level); i++) {
        state.battery_level[i] = battery_level[i];
        state.battery_valid[i] =
            battery_connected[i] && battery_level[i] > 0 && battery_level[i] <= 100;
    }

    return state;
#endif /* CONFIG_ZMK_DONGLE_LCD_STATE_MODE != 1 */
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
        size_t i = 0;
        for (; live_name[i] != '\0' && i < sizeof(layer_name) - 1; i++) {
            layer_name[i] = live_name[i];
        }
        layer_name[i] = '\0';
    } else {
        /* No snprintf on this build: the double-precision printf variant
         * overflows the display thread stack. */
        char num[5];
        unsigned v = state.layer;
        int n = 0;
        if (v == 0) {
            num[n++] = '0';
        } else {
            char rev[4];
            int r = 0;
            while (v > 0 && r < (int)sizeof(rev)) {
                rev[r++] = (char)('0' + (int)(v % 10u));
                v /= 10u;
            }
            while (r > 0) {
                num[n++] = rev[--r];
            }
        }
        num[n] = '\0';
        layer_name[0] = 'L';
        size_t i = 0;
        while (num[i] != '\0' && i + 1 < sizeof(layer_name)) {
            layer_name[i + 1] = num[i];
            i++;
        }
        layer_name[i + 1] = '\0';
    }

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME)
    /* This runs on the ZMK event thread. LVGL is built with LV_USE_OS=0 here,
     * so touching the widget tree from this thread races the display thread
     * and hard-faults. Publish the state and let the LVGL timer render it. */
    size_t i = 0;
    for (; layer_name[i] != '\0' && i + 1 < sizeof(pending_layer_name); i++) {
        pending_layer_name[i] = layer_name[i];
    }
    pending_layer_name[i] = '\0';

    pending_state.layer_name = pending_layer_name;
    pending_state.bat_l = state.battery_level[0];
    pending_state.bat_r = state.battery_level[1];
    pending_state.l_valid = state.battery_valid[0];
    pending_state.r_valid = state.battery_valid[1];
    pending_state.wpm = state.wpm;
    pending_state.mods = state.modifiers;
    pending_state.usb = state.usb_connected;
    pending_state.ble = state.ble_connected;
    pending_state.caps = state.caps_lock;
    pending_state.profile = state.profile;
    pending_state.ble_configured_mask = state.ble_configured_mask;
    pending_valid = true;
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

/* The live state listener is started from display_takeover_cb(). */

/*
 * Do NOT replace zmk_display_status_screen(): the Prospector module's screen
 * function also initialises module state, and replacing it made the firmware
 * fault about a second after boot (keys and Studio died with it).
 *
 * Instead let the module build its screen, then take it over from the LVGL
 * thread: hide its children and build our UI on top of the same screen.
 *
 * Font rule for this target: LVGL's built-in faces below 20px, generated
 * fonts and the module's DINishCondensed_SemiBold_20 all fault on the first
 * draw. Only Montserrat 20 and the module's FG faces are safe, so the A
 * layout only ever selects those.
 */
#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME)
/* Renders the published state from the LVGL thread. */
static void theme_apply_cb(lv_timer_t *timer) {
    ARG_UNUSED(timer);
    if (!pending_valid) {
        return;
    }
    pending_valid = false;
    portrait_ui_update(&pending_state);
}
#endif

static void display_takeover_cb(lv_timer_t *timer) {
    lv_timer_delete(timer);

    lv_obj_t *screen = lv_screen_active();
    if (screen == NULL) {
        return;
    }

    uint32_t children = lv_obj_get_child_count(screen);
    for (uint32_t i = 0; i < children; i++) {
        lv_obj_add_flag(lv_obj_get_child(screen, i), LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    portrait_ui_create(screen);

    /* Start feeding the widget tree. theme_update() ignores everything until
     * theme_ready is set, which used to leave the whole UI frozen on its
     * placeholder values (layer "BASE", batteries "--", BLE row static).
     * Updates are rendered by a timer on the LVGL thread, never from the ZMK
     * event thread. */
#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_LIVE_UPDATE)
    live_reads_allowed = true;
    theme_ready = true;
    theme_update(theme_get_state(NULL));
    lv_timer_create(theme_apply_cb, 60, NULL);
#endif
}

static int display_takeover_init(void) {
    lv_timer_create(display_takeover_cb, FIRST_REFRESH_MS, NULL);
    return 0;
}

SYS_INIT(display_takeover_init, APPLICATION, 95);
