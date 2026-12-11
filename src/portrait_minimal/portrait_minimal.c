/* SPDX-License-Identifier: MIT
 *
 * Minimal portrait status screen for the dongle LCD.
 *
 * Bring-up history:
 *   step 1: native 240x280 orientation + static four-corner pattern
 *   step 2: current layer name, read once at takeover
 *   step 3: layer name updated by a slow LVGL timer
 *   step 4: WPM, peripheral battery and USB/BLE output
 *   step 5: battery rows show only percentage (or --), no L/R
 *   step 6: modifier keycaps and a compact header layout
 *
 * Rules for this target, learned during bring-up:
 *   - only lv_font_montserrat_20 is used; other faces fault on first draw;
 *   - no lv_label_set_text_fmt() / snprintf() in the display thread;
 *   - ZMK events only cache raw values, never touch LVGL;
 *   - all LVGL writes happen from the 1-second LVGL timer;
 *   - labels/styles are written only when their value actually changes.
 *
 * The Prospector module still builds and updates its own screen. We hide its
 * children instead of replacing zmk_display_status_screen(), because replacing
 * that function also skipped module-side widget initialisation.
 */
#include <ctype.h>
#include <lvgl.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_central_status_changed.h>
#include <zmk/hid.h>
#include <zmk/keymap.h>
#include <zmk/wpm.h>

LV_FONT_DECLARE(lv_font_montserrat_20);

#define TAKEOVER_DELAY_MS 300
#define REFRESH_MS        1000

#ifndef CONFIG_ZMK_KEYBOARD_NAME
#define CONFIG_ZMK_KEYBOARD_NAME "SOFLE"
#endif

static lv_obj_t *layer_value;
static lv_obj_t *wpm_value;
static lv_obj_t *battery_value[2];
static lv_obj_t *output_value;
static lv_obj_t *mod_key[4];
static lv_obj_t *mod_label[4];

static uint8_t last_layer = 0xFF;
static int last_wpm = -1;
static uint8_t last_output = 0xFF;
static uint8_t last_mods = 0xFF;
static uint8_t last_battery[2] = {0xFF, 0xFF};
static uint8_t last_battery_valid[2] = {0xFF, 0xFF};

/* Written by the ZMK event thread, read by the LVGL timer. */
static volatile uint8_t battery_level[2];
static volatile bool battery_connected[2];

static lv_obj_t *mk_box(lv_obj_t *parent, int x, int y, int w, int h,
                        uint32_t color)
{
    lv_obj_t *o = lv_obj_create(parent);

    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, 0, 0);
    lv_obj_set_style_border_width(o, 0, 0);
    lv_obj_set_style_pad_all(o, 0, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    return o;
}

static lv_obj_t *mk_label(lv_obj_t *parent, int x, int y, int w,
                          uint32_t color, const char *text)
{
    lv_obj_t *o = lv_label_create(parent);

    lv_obj_set_pos(o, x, y);
    lv_obj_set_width(o, w);
    lv_obj_set_style_text_font(o, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(o, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(o, LV_LABEL_LONG_DOT);
    lv_label_set_text(o, text);

    return o;
}

/* This build's printf path faults in the display thread. Format integers by
 * hand, exactly like the archived bring-up did. */
static void u_to_str(char *buf, unsigned v)
{
    char tmp[4];
    int n = 0;

    if (v > 999) {
        v = 999;
    }
    if (v == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }

    while (v > 0 && n < (int)sizeof(tmp)) {
        tmp[n++] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    }

    int i = 0;
    while (n > 0) {
        buf[i++] = tmp[--n];
    }
    buf[i] = '\0';
}

static void set_layer_text(uint8_t layer)
{
    if (layer_value == NULL) {
        return;
    }

    const char *live_name =
        zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(layer));
    char name[32];
    size_t n = 0;

    if (live_name != NULL && live_name[0] != '\0') {
        for (; live_name[n] != '\0' && n < sizeof(name) - 1; n++) {
            name[n] = (char)toupper((unsigned char)live_name[n]);
        }
    } else {
        name[n++] = 'B';
        name[n++] = 'A';
        name[n++] = 'S';
        name[n++] = 'E';
    }
    name[n] = '\0';

    lv_label_set_text(layer_value, name);
}

static void set_battery_text(int hand, uint8_t level, bool valid)
{
    if (battery_value[hand] == NULL) {
        return;
    }

    char buf[6];
    char num[4];

    if (valid && level > 0 && level <= 100) {
        u_to_str(num, (unsigned)level);
        size_t i = 0;
        while (num[i] != '\0' && i + 2 < sizeof(buf)) {
            buf[i] = num[i];
            i++;
        }
        buf[i] = '%';
        buf[i + 1] = '\0';
    } else {
        buf[0] = '-';
        buf[1] = '-';
        buf[2] = '\0';
    }

    lv_label_set_text(battery_value[hand], buf);
}

static void set_modifiers(uint8_t mods)
{
    static const uint8_t masks[4] = {0x88, 0x44, 0x11, 0x22};

    for (int i = 0; i < 4; i++) {
        if (mod_key[i] == NULL || mod_label[i] == NULL) {
            continue;
        }

        bool active = (mods & masks[i]) != 0;
        lv_obj_set_style_bg_color(mod_key[i],
                                  lv_color_hex(active ? 0xFFCA13 : 0x262A1F), 0);
        lv_obj_set_style_border_color(mod_key[i],
                                      lv_color_hex(active ? 0xFFCA13 : 0x3C4640), 0);
        lv_obj_set_style_text_color(mod_label[i],
                                    lv_color_hex(active ? 0x101010 : 0x9AA08B), 0);
    }
}

/* Event context only: cache raw split battery values. No LVGL here. */
static int portrait_event_cb(const zmk_event_t *eh)
{
    if (eh == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }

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

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(portrait_battery, portrait_event_cb);
ZMK_SUBSCRIPTION(portrait_battery, zmk_peripheral_battery_state_changed);
ZMK_SUBSCRIPTION(portrait_battery, zmk_split_central_status_changed);

static void refresh_cb(lv_timer_t *timer)
{
    (void)timer;

    uint8_t layer = (uint8_t)zmk_keymap_highest_layer_active();
    if (layer != last_layer) {
        last_layer = layer;
        set_layer_text(layer);
    }

#if IS_ENABLED(CONFIG_ZMK_WPM)
    int wpm = zmk_wpm_get_state();
    if (wpm < 0) {
        wpm = 0;
    }
    if (wpm > 999) {
        wpm = 999;
    }
    if (wpm != last_wpm) {
        char buf[4];
        last_wpm = wpm;
        u_to_str(buf, (unsigned)wpm);
        lv_label_set_text(wpm_value, buf);
    }
#endif

    struct zmk_endpoint_instance endpoint = zmk_endpoint_get_selected();
    uint8_t output = endpoint.transport == ZMK_TRANSPORT_USB
                         ? 1
                         : (endpoint.transport == ZMK_TRANSPORT_BLE ? 2 : 0);
    if (output != last_output) {
        last_output = output;
        lv_label_set_text_static(output_value,
                                 output == 1 ? "USB" : (output == 2 ? "BLE" : "OFF"));
    }

    uint8_t mods = (uint8_t)zmk_hid_get_explicit_mods();
    if (mods != last_mods) {
        last_mods = mods;
        set_modifiers(mods);
    }

    for (int hand = 0; hand < 2; hand++) {
        uint8_t level = battery_level[hand];
        bool valid = battery_connected[hand] && level > 0 && level <= 100;
        uint8_t valid_flag = valid ? 1 : 0;

        if (level != last_battery[hand] || valid_flag != last_battery_valid[hand]) {
            last_battery[hand] = level;
            last_battery_valid[hand] = valid_flag;
            set_battery_text(hand, level, valid);
        }
    }
}

static void takeover_cb(lv_timer_t *timer)
{
    lv_obj_t *screen = lv_screen_active();

    /* ZMK creates the status screen asynchronously. An empty active screen is
     * LVGL's default screen, not the Prospector one. */
    if (screen == NULL || lv_obj_get_child_count(screen) == 0) {
        return;
    }

    lv_timer_delete(timer);

    /* Keep the module's widgets alive but invisible. Deleting them would
     * leave the Prospector widget listeners pointing at freed objects. */
    uint32_t children = lv_obj_get_child_count(screen);
    for (uint32_t i = 0; i < children; i++) {
        lv_obj_add_flag(lv_obj_get_child(screen, i), LV_OBJ_FLAG_HIDDEN);
    }

    lv_obj_set_style_bg_color(screen, lv_color_hex(0x101010), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    /* Header: brand on the left, output badge on the right. */
    mk_box(screen, 0, 0, 240, 40, 0x1B2420);
    mk_label(screen, 10, 9, 170, 0xFFCA13, CONFIG_ZMK_KEYBOARD_NAME);

    lv_obj_t *badge = mk_box(screen, 184, 8, 48, 24, 0x262A1F);
    lv_obj_set_style_radius(badge, 4, 0);
    lv_obj_set_style_border_width(badge, 1, 0);
    lv_obj_set_style_border_color(badge, lv_color_hex(0x3C4640), 0);
    output_value = mk_label(badge, 0, 2, 48, 0xFFCA13, "OFF");

    /* Layer */
    mk_label(screen, 0, 50, 240, 0x777C76, "LAYER");
    layer_value = mk_label(screen, 10, 72, 220, 0xFFFFFF, "BASE");

    /* WPM */
    mk_label(screen, 0, 104, 240, 0x777C76, "WPM");
    wpm_value = mk_label(screen, 0, 126, 240, 0xFFCA13, "0");

    /* Battery: split source order, percentage only. */
    mk_label(screen, 0, 160, 240, 0x777C76, "BATTERY");
    battery_value[0] = mk_label(screen, 20, 180, 200, 0xFFFFFF, "--");
    battery_value[1] = mk_label(screen, 20, 202, 200, 0xFFFFFF, "--");

    /* Modifier keycaps */
    static const char *mod_names[4] = {"WIN", "ALT", "CTRL", "SHFT"};
    for (int i = 0; i < 4; i++) {
        mod_key[i] = mk_box(screen, 10 + i * 56, 232, 52, 32, 0x262A1F);
        lv_obj_set_style_radius(mod_key[i], 5, 0);
        lv_obj_set_style_border_width(mod_key[i], 1, 0);
        lv_obj_set_style_border_color(mod_key[i], lv_color_hex(0x3C4640), 0);
        mod_label[i] = mk_label(mod_key[i], 0, 5, 52, 0x9AA08B, mod_names[i]);
    }

    last_layer = (uint8_t)zmk_keymap_highest_layer_active();
    set_layer_text(last_layer);
    set_modifiers(0);
    last_mods = 0;

    lv_timer_create(refresh_cb, REFRESH_MS, NULL);
}

static int display_takeover_init(void)
{
    lv_timer_create(takeover_cb, TAKEOVER_DELAY_MS, NULL);
    return 0;
}

SYS_INIT(display_takeover_init, APPLICATION, 95);
