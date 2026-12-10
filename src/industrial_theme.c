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
LV_FONT_DECLARE(FG_Medium_20);
LV_FONT_DECLARE(DINish_Medium_24);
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

/* The live state listener is started from display_takeover_cb(). */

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
 * Do NOT replace zmk_display_status_screen(): the Prospector module's screen
 * function also initialises module state, and replacing it made the firmware
 * fault about a second after boot (keys and Studio died with it).
 *
 * Instead let the module build its screen, then take it over from the LVGL
 * thread: hide its children and build our UI on top of the same screen.
 */
static lv_obj_t *diag_box(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color,
                          int radius) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}

static void display_takeover_cb(lv_timer_t *timer) {
    lv_timer_delete(timer);

    const int level = CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL;
    if (level == 0) {
        return;
    }

    lv_obj_t *screen = lv_screen_active();
    if (screen == NULL) {
        return;
    }

    const bool hide_module = (level >= 2 && level != 45 && level != 46);
    /* 5 = full UI without rotation, 12/13 = box probes, 20..25 = staged, no rotation. */
    const bool rotate = (level == 3 || level == 4 || (level >= 6 && level <= 11));
    const bool full_ui = (level >= 4 && level <= 11) || (level >= 20 && level <= 32) ||
                         level == 48 || level == 49 || level == 68 || level == 69 ||
                         (level >= 70 && level <= 75);
    const int stage = (level >= 20 && level <= 25) ? (level - 14) : level;

    if (rotate) {
        lv_display_t *disp = lv_display_get_default();
        if (disp != NULL) {
            lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_90);
        }
    }

    if (hide_module) {
        uint32_t children = lv_obj_get_child_count(screen);
        for (uint32_t i = 0; i < children; i++) {
            lv_obj_add_flag(lv_obj_get_child(screen, i), LV_OBJ_FLAG_HIDDEN);
        }
        lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    }

    if (level == 12 || level == 13) {
        /* Plain opaque box probe: 12 = full size, 13 = small. */
        lv_obj_t *probe = lv_obj_create(screen);
        lv_obj_set_pos(probe, 10, 10);
        lv_obj_set_size(probe, level == 12 ? 240 : 40, level == 12 ? 280 : 40);
        lv_obj_set_style_bg_color(probe, lv_color_hex(0x7A2A2A), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(probe, LV_OPA_COVER, LV_PART_MAIN);
        return;
    }

    if (level == 34 || level == 35) {
        /* 3 plain objects: root + bar + square.
         * 34 = square nested in root, 35 = square as a sibling on the screen. */
        lv_obj_t *root = lv_obj_create(screen);
        lv_obj_set_pos(root, 0, 0);
        lv_obj_set_size(root, 240, 280);
        lv_obj_set_style_bg_color(root, lv_color_hex(0x2C2F24), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);

        lv_obj_t *bar = lv_obj_create(root);
        lv_obj_set_pos(bar, 0, 0);
        lv_obj_set_size(bar, 240, 50);
        lv_obj_set_style_bg_color(bar, lv_color_hex(0xFFCA13), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);

        lv_obj_t *sq = lv_obj_create(level == 34 ? root : screen);
        lv_obj_set_pos(sq, 14, 12);
        lv_obj_set_size(sq, 26, 26);
        lv_obj_set_style_bg_color(sq, lv_color_hex(0x24261C), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(sq, LV_OPA_COVER, LV_PART_MAIN);
        return;
    }

    if (level == 66 || level == 67) {
        /* Module's own fonts: 66 = FG_Medium_20, 67 = DINish_Medium_24. */
        lv_obj_t *scr = lv_screen_active();
        if (scr == NULL) {
            return;
        }
        const lv_font_t *f = (level == 66) ? &FG_Medium_20 : &DINish_Medium_24;
        for (int i = 0; i < 20; i++) {
            lv_obj_t *l = lv_label_create(scr);
            lv_label_set_text(l, "AB12");
            lv_obj_set_style_text_font(l, f, 0);
            lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_pos(l, (i % 4) * 60, 10 + (i / 4) * 26);
        }
        return;
    }

    if (level == 65) {
        /* 20 labels with the generated 12px font (font_a12). */
        LV_FONT_DECLARE(font_a12);
        lv_obj_t *scr = lv_screen_active();
        if (scr == NULL) {
            return;
        }
        for (int i = 0; i < 20; i++) {
            lv_obj_t *l = lv_label_create(scr);
            lv_label_set_text(l, "AB12");
            lv_obj_set_style_text_font(l, &font_a12, 0);
            lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_pos(l, (i % 4) * 60, 10 + (i / 4) * 26);
        }
        return;
    }

    if (level >= 62 && level <= 64) {
        /* 62 = one Montserrat 14, 63 = one Montserrat 16,
         * 64 = one Montserrat 20 (control). */
        LV_FONT_DECLARE(lv_font_montserrat_14);
        LV_FONT_DECLARE(lv_font_montserrat_16);
        LV_FONT_DECLARE(lv_font_montserrat_20);
        lv_obj_t *scr = lv_screen_active();
        if (scr == NULL) {
            return;
        }
        const lv_font_t *f = (level == 62)   ? &lv_font_montserrat_14
                             : (level == 63) ? &lv_font_montserrat_16
                                             : &lv_font_montserrat_20;
        for (int i = 0; i < 20; i++) {
            lv_obj_t *l = lv_label_create(scr);
            lv_label_set_text(l, "AB12");
            lv_obj_set_style_text_font(l, f, 0);
            lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_pos(l, (i % 4) * 60, 10 + (i / 4) * 30);
        }
        return;
    }

    if (level >= 59 && level <= 61) {
        /* 59 = one Montserrat 12 label, 60 = one Montserrat 10 label,
         * 61 = 20 Montserrat 24 labels. */
        LV_FONT_DECLARE(lv_font_montserrat_24);
        LV_FONT_DECLARE(lv_font_montserrat_12);
        LV_FONT_DECLARE(lv_font_montserrat_10);
        lv_obj_t *scr = lv_screen_active();
        if (scr == NULL) {
            return;
        }
        const lv_font_t *f = (level == 59)   ? &lv_font_montserrat_12
                             : (level == 60) ? &lv_font_montserrat_10
                                             : &lv_font_montserrat_24;
        int count = (level == 61) ? 20 : 1;
        for (int i = 0; i < count; i++) {
            lv_obj_t *l = lv_label_create(scr);
            lv_label_set_text(l, "AB12");
            lv_obj_set_style_text_font(l, f, 0);
            lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_pos(l, 10 + (i % 4) * 60, 10 + (i / 4) * 30);
        }
        return;
    }

    if (level == 56 || level == 57 || level == 58) {
        /* 56 = 20 labels all Montserrat 20, 57 = all Montserrat 12,
         * 58 = all Montserrat 10. */
        LV_FONT_DECLARE(lv_font_montserrat_20);
        LV_FONT_DECLARE(lv_font_montserrat_12);
        LV_FONT_DECLARE(lv_font_montserrat_10);
        lv_obj_t *scr = lv_screen_active();
        if (scr == NULL) {
            return;
        }
        const lv_font_t *f = (level == 56)   ? &lv_font_montserrat_20
                             : (level == 57) ? &lv_font_montserrat_12
                                             : &lv_font_montserrat_10;
        for (int i = 0; i < 20; i++) {
            lv_obj_t *l = lv_label_create(scr);
            lv_label_set_text(l, "AB12");
            lv_obj_set_style_text_font(l, f, 0);
            lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
            lv_obj_set_pos(l, (i % 4) * 60, 10 + (i / 4) * 28);
        }
        return;
    }

    if (level >= 50 && level <= 55) {
        /* Font/label stress: 50 = 20 labels Montserrat, 51 = 20 default,
         * 52 = 5 Montserrat, 53 = 10 Montserrat, 54 = 20 Montserrat (big
         * stacks), 55 = 20 default with white text so it is visible. */
        LV_FONT_DECLARE(lv_font_montserrat_20);
        LV_FONT_DECLARE(lv_font_montserrat_12);
        lv_obj_t *scr = lv_screen_active();
        if (scr == NULL) {
            return;
        }
        int count = (level == 52) ? 5 : (level == 53) ? 10 : 20;
        bool use_font = (level != 51 && level != 55);
        for (int i = 0; i < count; i++) {
            lv_obj_t *l = lv_label_create(scr);
            lv_label_set_text(l, "AB12");
            if (use_font) {
                lv_obj_set_style_text_font(l, (i & 1) ? &lv_font_montserrat_12
                                                      : &lv_font_montserrat_20, 0);
            }
            if (level == 55) {
                lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), 0);
            }
            lv_obj_set_pos(l, (i % 4) * 60, 10 + (i / 4) * 28);
        }
        return;
    }

    if (level == 47) {
        /* Full A UI plus a diagnostic readout of the LVGL heap and object
         * count, drawn once so it can be read on the frozen screen. */
        lv_obj_t *scr = lv_screen_active();
        if (scr == NULL) {
            return;
        }
        portrait_ui_create(scr);
        lv_mem_monitor_t mon;
        lv_mem_monitor(&mon);
        lv_obj_t *lbl = lv_label_create(scr);
        lv_label_set_text_fmt(lbl, "MEM %uK OBJ %u", (unsigned)(mon.free_size / 1024u),
                              (unsigned)lv_obj_get_child_count(scr));
        lv_obj_set_style_text_color(lbl, lv_color_hex(0xFF66FF), 0);
        lv_obj_set_pos(lbl, 2, 262);
        return;
    }

    if (level == 45 || level == 46) {
        /* 45 = full A UI on the module screen WITHOUT hiding its children,
         * 46 = same with rotation. The opaque root just covers them. */
        lv_obj_t *scr = lv_screen_active();
        if (scr == NULL) {
            return;
        }
        if (level == 46) {
            lv_display_t *disp = lv_display_get_default();
            if (disp != NULL) {
                lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_90);
            }
        }
        portrait_ui_create(scr);
        return;
    }

    if (level == 43 || level == 44) {
        /* Build the A UI on a brand new screen and load it, leaving the
         * module's own screen untouched (it just becomes inactive). */
        lv_obj_t *scr = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(scr, lv_color_black(), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
        if (level == 44) {
            lv_display_t *disp = lv_display_get_default();
            if (disp != NULL) {
                lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_90);
            }
        }
        portrait_ui_create(scr);
        lv_screen_load(scr);
        return;
    }

    if (level == 41 || level == 42) {
        /* mk_box replica: 41 = rim + iris, 42 = one full eye (4 levels). */
        lv_obj_t *root = diag_box(screen, 0, 0, 240, 280, 0x2C2F24, 0);
        diag_box(root, 0, 0, 240, 50, 0xFFCA13, 0);
        lv_obj_t *rim = diag_box(root, 14, 12, 26, 26, 0x24261C, 6);
        lv_obj_t *iris = diag_box(rim, 4, 4, 18, 18, 0xFFCA13, LV_RADIUS_CIRCLE);
        if (level == 42) {
            lv_obj_t *pupil = diag_box(iris, 5, 5, 8, 8, 0x24261C, LV_RADIUS_CIRCLE);
            diag_box(pupil, 2, 0, 3, 3, 0xFFCA13, LV_RADIUS_CIRCLE);
        }
        return;
    }

    if (level >= 38 && level <= 40) {
        /* 38 = 8 flat rounded boxes, 39 = one 4-level nested eye,
         * 40 = two full eyes (exactly like a_eye). */
        lv_obj_t *root = lv_obj_create(screen);
        lv_obj_set_pos(root, 0, 0);
        lv_obj_set_size(root, 240, 280);
        lv_obj_set_style_bg_color(root, lv_color_hex(0x2C2F24), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);

        lv_obj_t *bar = lv_obj_create(root);
        lv_obj_set_pos(bar, 0, 0);
        lv_obj_set_size(bar, 240, 50);
        lv_obj_set_style_bg_color(bar, lv_color_hex(0xFFCA13), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);

        if (level == 38) {
            for (int i = 0; i < 8; i++) {
                lv_obj_t *o = lv_obj_create(root);
                lv_obj_set_pos(o, 14 + i * 28, 12);
                lv_obj_set_size(o, 24, 24);
                lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
                lv_obj_set_style_bg_color(o, lv_color_hex(0x24261C), LV_PART_MAIN);
                lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
            }
        } else {
            int eyes = (level == 40) ? 2 : 1;
            for (int e = 0; e < eyes; e++) {
                int x = 14 + e * 32;
                lv_obj_t *rim = lv_obj_create(root);
                lv_obj_set_pos(rim, x, 12);
                lv_obj_set_size(rim, 26, 26);
                lv_obj_set_style_radius(rim, 6, 0);
                lv_obj_set_style_bg_color(rim, lv_color_hex(0x24261C), LV_PART_MAIN);
                lv_obj_set_style_bg_opa(rim, LV_OPA_COVER, LV_PART_MAIN);

                lv_obj_t *iris = lv_obj_create(rim);
                lv_obj_set_pos(iris, 4, 4);
                lv_obj_set_size(iris, 18, 18);
                lv_obj_set_style_radius(iris, LV_RADIUS_CIRCLE, 0);
                lv_obj_set_style_bg_color(iris, lv_color_hex(0xFFCA13), LV_PART_MAIN);
                lv_obj_set_style_bg_opa(iris, LV_OPA_COVER, LV_PART_MAIN);

                lv_obj_t *pupil = lv_obj_create(iris);
                lv_obj_set_pos(pupil, 5, 5);
                lv_obj_set_size(pupil, 8, 8);
                lv_obj_set_style_radius(pupil, LV_RADIUS_CIRCLE, 0);
                lv_obj_set_style_bg_color(pupil, lv_color_hex(0x24261C), LV_PART_MAIN);
                lv_obj_set_style_bg_opa(pupil, LV_OPA_COVER, LV_PART_MAIN);

                lv_obj_t *glint = lv_obj_create(pupil);
                lv_obj_set_pos(glint, 2, 0);
                lv_obj_set_size(glint, 3, 3);
                lv_obj_set_style_radius(glint, LV_RADIUS_CIRCLE, 0);
                lv_obj_set_style_bg_color(glint, lv_color_hex(0xFFCA13), LV_PART_MAIN);
                lv_obj_set_style_bg_opa(glint, LV_OPA_COVER, LV_PART_MAIN);
            }
        }
        return;
    }

    if (level == 36 || level == 37) {
        /* 36 = plain object with LV_RADIUS_CIRCLE, 37 = same after
         * lv_obj_remove_style_all(). Isolates the radius + style reset combo. */
        lv_obj_t *root = lv_obj_create(screen);
        lv_obj_set_pos(root, 0, 0);
        lv_obj_set_size(root, 240, 280);
        lv_obj_set_style_bg_color(root, lv_color_hex(0x2C2F24), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(root, LV_OPA_COVER, LV_PART_MAIN);

        lv_obj_t *c = lv_obj_create(root);
        lv_obj_set_pos(c, 14, 12);
        lv_obj_set_size(c, 26, 26);
        if (level == 37) {
            lv_obj_remove_style_all(c);
        }
        lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(c, lv_color_hex(0x24261C), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(c, LV_OPA_COVER, LV_PART_MAIN);
        return;
    }

    if (level == 14 || level == 15) {
        /* 14 = mk_box()'s exact sequence, 15 = the same without
         * lv_obj_remove_style_all(). Isolates that one call. */
        lv_obj_t *probe = lv_obj_create(screen);
        lv_obj_set_pos(probe, 0, 0);
        lv_obj_set_size(probe, 240, 280);
        if (level == 14) {
            lv_obj_remove_style_all(probe);
            lv_obj_set_style_radius(probe, 0, 0);
            lv_obj_remove_flag(probe, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
        }
        lv_obj_set_style_bg_color(probe, lv_color_hex(0x2C2F24), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(probe, LV_OPA_COVER, LV_PART_MAIN);
        return;
    }

    if (full_ui) {
        if (stage >= 6) {
            portrait_ui_set_stage(stage);
        }
        portrait_ui_create(screen);
    } else {
        lv_obj_t *probe = lv_label_create(screen);
        lv_obj_set_style_text_color(probe, lv_color_hex(0xFFCA13), LV_PART_MAIN);
        lv_label_set_text(probe, "TEST LCD");
        lv_obj_set_pos(probe, 10, 10);
    }
}

static int display_takeover_init(void) {
    lv_timer_create(display_takeover_cb, FIRST_REFRESH_MS, NULL);
    return 0;
}

SYS_INIT(display_takeover_init, APPLICATION, 95);
