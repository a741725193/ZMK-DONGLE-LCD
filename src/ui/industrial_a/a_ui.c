#include "a_ui.h"
#include "a_colors.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <fonts.h>

#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/keymap.h>
#include <zmk/hid.h>
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/wpm.h>

#include <zmk/events/layer_state_changed.h>
#include <zmk/events/wpm_state_changed.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_central_status_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/keycode_state_changed.h>

#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
#include <zmk/events/hid_indicators_changed.h>
#include <dt-bindings/zmk/hid_indicators.h>
#include <zmk/hid_indicators.h>
#endif

#ifndef CONFIG_ZMK_DONGLE_LCD_USER_NAME
#define CONFIG_ZMK_DONGLE_LCD_USER_NAME ""
#endif
#ifndef CONFIG_ZMK_KEYBOARD_NAME
#define CONFIG_ZMK_KEYBOARD_NAME ""
#endif

static lv_obj_t *a_layer_label;
static lv_obj_t *a_wpm_label;
static lv_obj_t *a_badge_label;
static lv_obj_t *a_rune;
static lv_obj_t *a_ble_dot;
static lv_obj_t *a_bt_tile[5];
static lv_obj_t *a_bt_label[5];
static lv_obj_t *a_bat_num[2];
static lv_obj_t *a_bat_seg[2][8];
static lv_obj_t *a_mod_key[5];
static lv_obj_t *a_mod_label[5];

static uint8_t a_bat_level[2];
static bool a_bat_connected[2];
static enum zmk_transport a_transport = ZMK_TRANSPORT_USB;
static uint8_t a_profile;

static const char *a_mod_names[5] = {"W", "A", "C", "S", "L"};

static lv_obj_t *a_box(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color, int radius) {
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(obj, radius, LV_PART_MAIN);
    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(obj, 0, LV_PART_MAIN);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return obj;
}

static lv_obj_t *a_label(lv_obj_t *parent, int x, int y, int w, const lv_font_t *font,
                         uint32_t color, lv_text_align_t align, const char *text) {
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_width(obj, w);
    lv_obj_set_style_text_font(obj, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_text_align(obj, align, LV_PART_MAIN);
    lv_label_set_long_mode(obj, LV_LABEL_LONG_DOT);
    lv_label_set_text(obj, text);
    return obj;
}

static void a_fit_brand(lv_obj_t *label, const char *text) {
    lv_point_t size;
    const lv_font_t *font = &FG_Medium_26;

    lv_text_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    if (size.x > 98) {
        font = &FG_Medium_20;
    }

    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_height(label, font->line_height);
    lv_obj_set_y(label, (50 - font->line_height) / 2);
    lv_label_set_text(label, text);
}

static void a_eye(lv_obj_t *parent, int x) {
    lv_obj_t *rim = a_box(parent, x, 12, 26, 26, A_COLOR_INK, 6);
    lv_obj_t *iris = a_box(rim, 4, 4, 18, 18, A_COLOR_GOLD, LV_RADIUS_CIRCLE);
    lv_obj_t *pupil = a_box(iris, 5, 5, 8, 8, A_COLOR_INK, LV_RADIUS_CIRCLE);
    a_box(pupil, 2, 0, 3, 3, A_COLOR_GOLD, LV_RADIUS_CIRCLE);
}

static void a_battery_card(lv_obj_t *parent, int hand, int y) {
    lv_obj_t *card = a_box(parent, 14, y, 212, 34, A_COLOR_PAPER, 9);
    a_label(card, 8, 4, 14, &FG_Medium_20, A_COLOR_INK, LV_TEXT_ALIGN_CENTER, hand ? "R" : "L");

    lv_obj_t *track = a_box(card, 26, 6, 140, 20, A_COLOR_INK, 3);
    for (int i = 0; i < 8; i++) {
        a_bat_seg[hand][i] = a_box(track, 3 + i * 17, 3, 15, 14, A_COLOR_OFF, 1);
    }

    a_bat_num[hand] = a_label(card, 166, 2, 40, &FG_Medium_21, A_COLOR_INK,
                              LV_TEXT_ALIGN_RIGHT, "--");
}

static void a_battery_render(int hand) {
    char buf[8];
    bool valid = a_bat_connected[hand] && a_bat_level[hand] > 0 && a_bat_level[hand] <= 100;

    if (valid) {
        snprintf(buf, sizeof(buf), "%u", (unsigned)a_bat_level[hand]);
    } else {
        snprintf(buf, sizeof(buf), "--");
    }
    lv_label_set_text(a_bat_num[hand], buf);

    uint32_t fill = (a_bat_level[hand] < 20) ? A_COLOR_AMBER : A_COLOR_GREEN;
    for (int i = 0; i < 8; i++) {
        bool on = valid && (a_bat_level[hand] * 8 > i * 100);
        lv_obj_set_style_bg_color(a_bat_seg[hand][i],
                                  lv_color_hex(on ? fill : A_COLOR_OFF), LV_PART_MAIN);
    }
}

static void a_output_render(void) {
    bool ble = (a_transport == ZMK_TRANSPORT_BLE);

    if (ble) {
        lv_obj_add_flag(a_badge_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(a_rune, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_remove_flag(a_badge_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(a_rune, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(a_badge_label,
                          a_transport == ZMK_TRANSPORT_USB ? "USB" : "OFF");
    }

    lv_obj_set_style_bg_color(a_ble_dot,
                              lv_color_hex(ble ? A_COLOR_GREEN : A_COLOR_AMBER),
                              LV_PART_MAIN);

    for (int i = 0; i < 5; i++) {
        bool current = (i == a_profile);
        bool live = current && ble;
        uint32_t bg = live ? A_COLOR_GOLD : (current ? A_COLOR_BORDER : A_COLOR_BODY);
        uint32_t fg = live ? A_COLOR_INK : (current ? A_COLOR_TEXT : A_COLOR_MUTED);

        lv_obj_set_style_bg_color(a_bt_tile[i], lv_color_hex(bg), LV_PART_MAIN);
        lv_obj_set_style_text_color(a_bt_label[i], lv_color_hex(fg), LV_PART_MAIN);
    }
}

/* ---------------------------------------------------------------- */
/* Layer                                                             */
/* ---------------------------------------------------------------- */

struct a_layer_state {
    uint8_t index;
};

static void a_layer_update_cb(struct a_layer_state state) {
    const char *name = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(state.index));
    char buf[32];
    size_t n = 0;

    if (name != NULL && name[0] != '\0') {
        for (; name[n] != '\0' && n < sizeof(buf) - 1; n++) {
            buf[n] = (char)toupper((unsigned char)name[n]);
        }
    } else {
        snprintf(buf, sizeof(buf), "LAYER %u", (unsigned)state.index);
        n = strlen(buf);
    }
    buf[n] = '\0';
    lv_label_set_text(a_layer_label, buf);
}

static struct a_layer_state a_layer_get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    return (struct a_layer_state){.index = zmk_keymap_highest_layer_active()};
}

ZMK_DISPLAY_WIDGET_LISTENER(a_layer_listener, struct a_layer_state, a_layer_update_cb,
                            a_layer_get_state)
ZMK_SUBSCRIPTION(a_layer_listener, zmk_layer_state_changed);

/* ---------------------------------------------------------------- */
/* WPM                                                               */
/* ---------------------------------------------------------------- */

struct a_wpm_state {
    uint8_t wpm;
};

static void a_wpm_update_cb(struct a_wpm_state state) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%u", (unsigned)state.wpm);
    lv_label_set_text(a_wpm_label, buf);
}

static struct a_wpm_state a_wpm_get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    return (struct a_wpm_state){.wpm = zmk_wpm_get_state()};
}

ZMK_DISPLAY_WIDGET_LISTENER(a_wpm_listener, struct a_wpm_state, a_wpm_update_cb, a_wpm_get_state)
ZMK_SUBSCRIPTION(a_wpm_listener, zmk_wpm_state_changed);

/* ---------------------------------------------------------------- */
/* Battery                                                           */
/* ---------------------------------------------------------------- */

struct a_bat_level_state {
    uint8_t source;
    uint8_t level;
};

static void a_bat_level_update_cb(struct a_bat_level_state state) {
    if (state.source >= 2) {
        return;
    }
    a_bat_level[state.source] = state.level;
    a_bat_connected[state.source] = true;
    a_battery_render(state.source);
}

static struct a_bat_level_state a_bat_level_get_state(const zmk_event_t *eh) {
    if (eh == NULL) {
        return (struct a_bat_level_state){.source = 0, .level = 0};
    }

    const struct zmk_peripheral_battery_state_changed *ev =
        as_zmk_peripheral_battery_state_changed(eh);
    if (ev == NULL) {
        return (struct a_bat_level_state){.source = 0, .level = 0};
    }

    return (struct a_bat_level_state){.source = ev->source, .level = ev->state_of_charge};
}

ZMK_DISPLAY_WIDGET_LISTENER(a_bat_level_listener, struct a_bat_level_state,
                            a_bat_level_update_cb, a_bat_level_get_state)
ZMK_SUBSCRIPTION(a_bat_level_listener, zmk_peripheral_battery_state_changed);

struct a_bat_conn_state {
    uint8_t source;
    bool connected;
};

static void a_bat_conn_update_cb(struct a_bat_conn_state state) {
    if (state.source >= 2) {
        return;
    }
    a_bat_connected[state.source] = state.connected;
    a_battery_render(state.source);
}

static struct a_bat_conn_state a_bat_conn_get_state(const zmk_event_t *eh) {
    if (eh == NULL) {
        return (struct a_bat_conn_state){.source = 0, .connected = false};
    }

    const struct zmk_split_central_status_changed *ev =
        as_zmk_split_central_status_changed(eh);
    if (ev == NULL) {
        return (struct a_bat_conn_state){.source = 0, .connected = false};
    }

    return (struct a_bat_conn_state){.source = ev->slot, .connected = ev->connected};
}

ZMK_DISPLAY_WIDGET_LISTENER(a_bat_conn_listener, struct a_bat_conn_state,
                            a_bat_conn_update_cb, a_bat_conn_get_state)
ZMK_SUBSCRIPTION(a_bat_conn_listener, zmk_split_central_status_changed);

/* ---------------------------------------------------------------- */
/* Output / BLE profile                                              */
/* ---------------------------------------------------------------- */

struct a_transport_state {
    enum zmk_transport transport;
};

static void a_transport_update_cb(struct a_transport_state state) {
    a_transport = state.transport;
    a_output_render();
}

static struct a_transport_state a_transport_get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    struct zmk_endpoint_instance selected = zmk_endpoint_get_selected();
    return (struct a_transport_state){.transport = selected.transport};
}

ZMK_DISPLAY_WIDGET_LISTENER(a_transport_listener, struct a_transport_state,
                            a_transport_update_cb, a_transport_get_state)
ZMK_SUBSCRIPTION(a_transport_listener, zmk_endpoint_changed);

struct a_profile_state {
    uint8_t index;
};

static void a_profile_update_cb(struct a_profile_state state) {
    a_profile = state.index;
    a_output_render();
}

static struct a_profile_state a_profile_get_state(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    int index = zmk_ble_active_profile_index();
    if (index < 0 || index >= 5) {
        index = 0;
    }
    return (struct a_profile_state){.index = (uint8_t)index};
}

ZMK_DISPLAY_WIDGET_LISTENER(a_profile_listener, struct a_profile_state,
                            a_profile_update_cb, a_profile_get_state)
ZMK_SUBSCRIPTION(a_profile_listener, zmk_ble_active_profile_changed);

/* ---------------------------------------------------------------- */
/* Modifiers + Caps                                                  */
/* ---------------------------------------------------------------- */

struct a_input_state {
    uint8_t mods;
    bool caps;
};

#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
static bool a_caps_active;
#endif

static void a_input_update_cb(struct a_input_state state) {
    bool on[5] = {
        (state.mods & 0x88) != 0,
        (state.mods & 0x44) != 0,
        (state.mods & 0x11) != 0,
        (state.mods & 0x22) != 0,
        state.caps,
    };

    for (int i = 0; i < 5; i++) {
        lv_obj_set_style_bg_color(a_mod_key[i],
                                  lv_color_hex(on[i] ? A_COLOR_ACTIVE_BG : A_COLOR_GOLD),
                                  LV_PART_MAIN);
        lv_obj_set_style_text_color(a_mod_label[i],
                                    lv_color_hex(on[i] ? A_COLOR_ACTIVE_FG : A_COLOR_INK),
                                    LV_PART_MAIN);
    }
}

static struct a_input_state a_input_get_state(const zmk_event_t *eh) {
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
    if (eh != NULL) {
        const struct zmk_hid_indicators_changed *ev = as_zmk_hid_indicators_changed(eh);
        if (ev != NULL) {
            a_caps_active = (ev->indicators & HID_INDICATOR_CAPS_LOCK) != 0;
        }
    }
#endif

    return (struct a_input_state){
        .mods = (uint8_t)zmk_hid_get_explicit_mods(),
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
        .caps = a_caps_active,
#else
        .caps = false,
#endif
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(a_input_listener, struct a_input_state, a_input_update_cb,
                            a_input_get_state)
ZMK_SUBSCRIPTION(a_input_listener, zmk_keycode_state_changed);
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
ZMK_SUBSCRIPTION(a_input_listener, zmk_hid_indicators_changed);
#endif

/* ---------------------------------------------------------------- */
/* Screen                                                            */
/* ---------------------------------------------------------------- */

lv_obj_t *a_ui_create(lv_obj_t *screen) {
    lv_obj_set_style_bg_color(screen, lv_color_hex(A_COLOR_BODY), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    a_box(screen, 0, 0, 240, 50, A_COLOR_GOLD, 0);
    a_eye(screen, 14);
    a_eye(screen, 46);

    const char *brand = CONFIG_ZMK_DONGLE_LCD_USER_NAME;
    if (brand[0] == '\0') {
        brand = CONFIG_ZMK_KEYBOARD_NAME;
    }
    if (brand[0] != '\0') {
        lv_obj_t *brand_label =
            a_label(screen, 78, 9, 98, &FG_Medium_26, A_COLOR_INK,
                    LV_TEXT_ALIGN_CENTER, brand);
        a_fit_brand(brand_label, brand);
    }

    lv_obj_t *badge = a_box(screen, 182, 10, 46, 28, A_COLOR_GOLD, 4);
    lv_obj_set_style_border_width(badge, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(badge, lv_color_hex(A_COLOR_INK), LV_PART_MAIN);

    a_badge_label = a_label(badge, 0, 0, 46, &FG_Medium_20, A_COLOR_INK,
                            LV_TEXT_ALIGN_CENTER, "USB");
    lv_obj_center(a_badge_label);

    static lv_point_precise_t rune_points[] = {
        {7, 6}, {13, 14}, {10, 17}, {10, 3}, {13, 7}, {7, 14},
    };
    a_rune = lv_line_create(badge);
    lv_obj_set_pos(a_rune, 13, 4);
    lv_obj_set_size(a_rune, 20, 20);
    lv_obj_set_style_line_color(a_rune, lv_color_hex(A_COLOR_INK), LV_PART_MAIN);
    lv_obj_set_style_line_width(a_rune, 2, LV_PART_MAIN);
    lv_obj_set_style_line_rounded(a_rune, true, LV_PART_MAIN);
    lv_line_set_points(a_rune, rune_points, 6);
    lv_obj_add_flag(a_rune, LV_OBJ_FLAG_HIDDEN);

    a_box(screen, 0, 45, 240, 6, A_COLOR_INK, 0);
    for (int i = 0; i < 9; i++) {
        a_box(screen, 2 + i * 26, 45, 20, 6, A_COLOR_GOLD, 0);
    }

    a_layer_label = a_label(screen, 16, 70, 110, &FG_Medium_26, A_COLOR_LAYER,
                            LV_TEXT_ALIGN_LEFT, "BASE");
    a_wpm_label = a_label(screen, 120, 70, 64, &FG_Medium_26, A_COLOR_GREEN,
                          LV_TEXT_ALIGN_RIGHT, "0");
    a_label(screen, 188, 81, 46, &FG_Medium_20, A_COLOR_GOLD, LV_TEXT_ALIGN_LEFT, "WPM");

    a_ble_dot = a_box(screen, 20, 118, 16, 16, A_COLOR_GREEN, LV_RADIUS_CIRCLE);

    for (int i = 0; i < 5; i++) {
        lv_obj_t *tile = a_box(screen, 50 + i * 32, 113, 26, 26, A_COLOR_BODY, 4);
        a_bt_tile[i] = tile;
        char text[2] = {(char)('0' + i), '\0'};
        lv_obj_t *label = a_label(tile, 0, 0, 26, &FG_Medium_20, A_COLOR_MUTED,
                                  LV_TEXT_ALIGN_CENTER, text);
        lv_obj_center(label);
        a_bt_label[i] = label;
    }

    a_battery_card(screen, 0, 146);
    a_battery_card(screen, 1, 184);

    lv_obj_t *footer = a_box(screen, 10, 224, 220, 48, A_COLOR_PANEL, 10);
    lv_obj_set_style_border_width(footer, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(footer, lv_color_hex(A_COLOR_BORDER), LV_PART_MAIN);

    for (int i = 0; i < 5; i++) {
        lv_obj_t *key = a_box(footer, 4 + i * 42, 5, 40, 38, A_COLOR_GOLD, 6);
        a_mod_key[i] = key;
        lv_obj_t *label = a_label(key, 0, 0, 40, &FG_Medium_20, A_COLOR_INK,
                                  LV_TEXT_ALIGN_CENTER, a_mod_names[i]);
        lv_obj_center(label);
        a_mod_label[i] = label;
    }

    /* Initial state before the listeners run. */
    struct zmk_endpoint_instance selected = zmk_endpoint_get_selected();
    a_transport = selected.transport;
    int profile = zmk_ble_active_profile_index();
    a_profile = (profile >= 0 && profile < 5) ? (uint8_t)profile : 0;
    a_output_render();
    a_battery_render(0);
    a_battery_render(1);

    a_layer_listener_init();
    a_wpm_listener_init();
    a_bat_level_listener_init();
    a_bat_conn_listener_init();
    a_transport_listener_init();
    a_profile_listener_init();
    a_input_listener_init();

    return screen;
}
