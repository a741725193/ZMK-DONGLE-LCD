/*
 * ZMK-DONGLE-LCD - FIELD theme proof of concept
 *
 * Keeps tokyo2006/prospector-zmk-module's ST7789 driver, board overlays,
 * backlight and battery RGB indicator, but replaces only the display status
 * screen component. The FIELD renderer is ported from
 * S7venYoung/zmk-prospector (display-themes/src/field_layout.c).
 *
 * This adapter is intentionally small: it turns the central's ZMK events
 * (layer, HID modifiers, split battery/connection, output, WPM) into the
 * arguments expected by field_layout_update().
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

#include "field_layout.h"
#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_POC_INDUSTRIAL)
#include "industrial_layout.h"
#endif

#if !IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_POC_MINIMAL)
struct field_poc_state {
    uint8_t layer;
    uint8_t wpm;
    uint8_t battery_level[2];
    bool battery_valid[2];
    uint8_t modifiers;
    uint8_t profile;
    bool usb_connected;
    bool ble_connected;
    bool ble_bonded;
};

static uint8_t battery_level[2];
static bool battery_connected[2];
static uint8_t active_profile;
static bool field_ready;

static uint8_t clamp_profile(int index) {
    if (index < 0 || index >= ZMK_BLE_PROFILE_COUNT) {
        return 0;
    }
    return (uint8_t)index;
}

static struct field_poc_state field_poc_get_state(const zmk_event_t *eh) {
    bool initializing = (eh == NULL);

    if (!initializing) {
        const struct zmk_peripheral_battery_state_changed *battery =
            as_zmk_peripheral_battery_state_changed(eh);
        if (battery != NULL && battery->source < ARRAY_SIZE(battery_level)) {
            battery_level[battery->source] = battery->state_of_charge;
            /* A reported level means this half is reachable; a later
             * split-status event can still mark it disconnected. */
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

    struct field_poc_state state = {0};
    state.profile = active_profile;

    /* Do not call live USB/BLE/HID/keymap APIs during display initialization.
     * The first render uses safe defaults; subsequent events refresh them. */
    if (!initializing) {
        state.layer = (uint8_t)zmk_keymap_highest_layer_active();
        state.modifiers = (uint8_t)zmk_hid_get_explicit_mods();
        state.usb_connected = zmk_usb_is_powered();
        state.ble_connected = zmk_ble_profile_is_connected(active_profile);
        state.ble_bonded = !zmk_ble_profile_is_open(active_profile);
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

static void field_poc_update(struct field_poc_state state) {
    if (!field_ready) {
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

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_POC_INDUSTRIAL)
    struct prospector_keyboard_data data = {0};
    data.active_layer = state.layer;
    data.wpm_value = state.wpm;
    data.battery_level = state.battery_valid[0] ? state.battery_level[0] : 0;
    data.peripheral_battery[0] =
        state.battery_valid[1] ? state.battery_level[1] : 0;
    data.modifier_flags = state.modifiers;
    data.usb_connected = state.usb_connected;
    data.ble_connected = state.ble_connected;
    data.ble_bonded = state.ble_bonded;
    data.profile_slot = state.profile;
    data.has_dynamic_data = true;
    industrial_layout_update(&data, layer_name);
#else
    field_layout_update(state.layer, layer_name, state.battery_level[0],
                        state.battery_valid[0], state.battery_level[1],
                        state.battery_valid[1], state.wpm, state.modifiers,
                        state.usb_connected, state.profile, state.ble_connected,
                        state.ble_bonded);
#endif
}

ZMK_DISPLAY_WIDGET_LISTENER(field_poc_listener, struct field_poc_state, field_poc_update,
                            field_poc_get_state)
ZMK_SUBSCRIPTION(field_poc_listener, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(field_poc_listener, zmk_keycode_state_changed);
ZMK_SUBSCRIPTION(field_poc_listener, zmk_peripheral_battery_state_changed);
ZMK_SUBSCRIPTION(field_poc_listener, zmk_split_central_status_changed);
ZMK_SUBSCRIPTION(field_poc_listener, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(field_poc_listener, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_WPM)
ZMK_SUBSCRIPTION(field_poc_listener, zmk_wpm_state_changed);
#endif
#endif /* !CONFIG_ZMK_DONGLE_LCD_POC_MINIMAL */

/*
 * Replace the status-screen component directly.
 *
 * The app object is linked before the Prospector module's static library, so
 * this strong definition satisfies ZMK's zmk_display_status_screen() reference
 * and the module's custom_status_screen.o is not pulled in. This is more
 * reliable than --wrap on the final Zephyr link, which did not redirect the
 * call in CI.
 */
lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_POC_MINIMAL)
    /* Diagnostic: no FIELD renderer, no ZMK state, no event listeners. */
    lv_obj_t *line1 = lv_label_create(screen);
    lv_label_set_text(line1, "SCREEN REPLACEMENT OK");
    lv_obj_set_style_text_color(line1, lv_color_hex(0xFFCA13), LV_PART_MAIN);
    lv_obj_align(line1, LV_ALIGN_CENTER, 0, -12);

    lv_obj_t *line2 = lv_label_create(screen);
    lv_label_set_text(line2, "MINIMAL POC");
    lv_obj_set_style_text_color(line2, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(line2, LV_ALIGN_CENTER, 0, 12);
#elif IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_POC_INDUSTRIAL)
    industrial_layout_create(screen);
    field_ready = true;
    /* Do not run the state listener during display initialization. The
     * renderer's own create path already shows BASE/0/--; the first ZMK event
     * after boot performs the live update. Calling listener_init() here is
     * the common factor between the two firmware builds that failed to boot. */
#else
    field_layout_create(screen);
    field_ready = true;
    /* See the INDUSTRIAL branch above: defer the first state update to a real
     * ZMK event instead of running it inside zmk_display_status_screen(). */
#endif

#if !IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_POC_MINIMAL)
    (void)field_poc_listener_init;
#endif

    return screen;
}
