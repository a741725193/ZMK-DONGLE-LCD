/* SPDX-License-Identifier: MIT
 *
 * INDUSTRIAL-style dashboard using only fonts and LVGL objects already proven
 * on ZMK-DONGLE-LCD's stock Prospector screens. It keeps the industrial
 * composition (gold header, eyes, batteries, keycaps) but does not use the
 * generated industrial fonts or triangle artwork that crashed on this target.
 */
#include "industrial_lite.h"
#include "fonts_carrefinho.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define INK    0x0D1310
#define GOLD   0xFFCA13
#define PAPER  0xF3EFE3
#define GREEN  0x43DF44
#define AMBER  0xFFAE22
#define MUTED  0x777C76
#define PANEL  0x1B2420

#ifndef CONFIG_ZMK_DONGLE_LCD_LEFT_MASK_PX
#define CONFIG_ZMK_DONGLE_LCD_LEFT_MASK_PX 24
#endif

#define LEFT_MASK   CONFIG_ZMK_DONGLE_LCD_LEFT_MASK_PX
#define CONTENT_W   (280 - LEFT_MASK)
#define BRAND_X     88
#define BRAND_W     (CONTENT_W - 154)
#define BADGE_X     (CONTENT_W - 62)
#define BAT_W       ((CONTENT_W - 24) / 2)
#define BAT_RX      (CONTENT_W - 8 - BAT_W)
#define FOOTER_W    (CONTENT_W - 28)
#define KEY_W       ((FOOTER_W - 36) / 4)
#define CAUTION_GAP ((CONTENT_W - 22) / 9)

#ifndef CONFIG_ZMK_KEYBOARD_NAME
#define CONFIG_ZMK_KEYBOARD_NAME "CORNE"
#endif

static lv_obj_t *brand_label;
static lv_obj_t *layer_label;
static lv_obj_t *wpm_label;
static lv_obj_t *output_label;
static lv_obj_t *battery_num[2];
static lv_obj_t *battery_seg[2][8];
static lv_obj_t *mod_key[4];
static lv_obj_t *mod_sym[4];

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h,
                     uint32_t color, int radius) {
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

static lv_obj_t *text(lv_obj_t *parent, int x, int y, int w,
                      const lv_font_t *font, uint32_t color, const char *value) {
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_width(o, w);
    lv_obj_set_style_text_font(o, font, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(o, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(o, LV_LABEL_LONG_DOT);
    lv_label_set_text(o, value);
    return o;
}

static void eye(lv_obj_t *parent, int x) {
    lv_obj_t *rim = box(parent, x, 15, 30, 30, INK, 7);
    lv_obj_t *iris = box(rim, 4, 4, 22, 22, GOLD, LV_RADIUS_CIRCLE);
    lv_obj_t *pupil = box(iris, 5, 5, 14, 14, INK, LV_RADIUS_CIRCLE);
    box(pupil, 8, 1, 5, 5, GOLD, LV_RADIUS_CIRCLE);
}

static void battery_card(lv_obj_t *root, int hand, int x) {
    lv_obj_t *card = box(root, x, 151, BAT_W, 42, PAPER, 9);
    lv_obj_t *track = box(card, 7, 9, 60, 24, INK, 3);
    for (int i = 0; i < 8; i++) {
        battery_seg[hand][i] = box(track, 3 + i * 7, 3, 6, 18, 0xB1B4AC, 0);
    }
    box(card, 67, 16, 3, 10, INK, 1);
    battery_num[hand] = text(card, 69, 4, BAT_W - 72, &FR_Medium_32, INK, "--");
}

static void fit_brand(const char *brand) {
    const lv_font_t *font = &FG_Medium_26;
    lv_point_t size;

    lv_text_get_size(&size, brand, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    if (size.x > BRAND_W) {
        font = &FG_Medium_20;
    }

    lv_obj_set_style_text_font(brand_label, font, 0);
    lv_obj_set_height(brand_label, font->line_height);
    lv_obj_set_y(brand_label, 16 + (28 - font->line_height) / 2);
    lv_label_set_text(brand_label, brand);
}

static void fit_layer(const char *name) {
    const lv_font_t *font = &DINishExpanded_Light_36;
    lv_point_t size;

    lv_text_get_size(&size, name, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    if (size.x > CONTENT_W - 28) {
        font = &FG_Medium_26;
    }

    lv_obj_set_style_text_font(layer_label, font, 0);
    lv_obj_set_height(layer_label, font->line_height);
    lv_obj_set_y(layer_label, 56 + (58 - font->line_height) / 2);
    lv_label_set_text(layer_label, name);
}

lv_obj_t *industrial_lite_create(lv_obj_t *parent) {
    /* The left strip stays pure black (the screen background); the content
     * area starts after the mask and is 280 - LEFT_MASK px wide. */
    lv_obj_t *root = box(parent, LEFT_MASK, 0, CONTENT_W, 240, INK, 0);

    box(root, 0, 0, CONTENT_W, 55, GOLD, 0);
    eye(root, 16);
    eye(root, 52);

    const char *brand = CONFIG_ZMK_KEYBOARD_NAME;
    if (brand[0] == '\0') {
        brand = "CORNE";
    }
    brand_label = text(root, BRAND_X, 16, BRAND_W, &FG_Medium_26, INK, brand);
    fit_brand(brand);

    lv_obj_t *badge = box(root, BADGE_X, 15, 54, 30, GOLD, 6);
    lv_obj_set_style_border_width(badge, 3, 0);
    lv_obj_set_style_border_color(badge, lv_color_hex(INK), 0);
    output_label = text(badge, 3, 5, 48, &FG_Medium_20, INK, "USB");

    /* Caution strip: gold tabs on an ink band (no triangle drawing). */
    box(root, 0, 47, CONTENT_W, 8, INK, 0);
    for (int i = 0; i < 10; i++) {
        box(root, 2 + i * CAUTION_GAP, 47, 20, 8, GOLD, 0);
    }

    layer_label = text(root, 14, 58, CONTENT_W - 28,
                       &DINishExpanded_Light_36, PAPER, "BASE");
    lv_obj_set_style_text_align(layer_label, LV_TEXT_ALIGN_CENTER, 0);

    wpm_label = text(root, 64, 116, 72, &FR_Medium_32, GOLD, "0");
    lv_obj_set_style_text_align(wpm_label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_t *unit = text(root, 138, 123, 60, &FG_Medium_20, PAPER, "WPM");
    lv_obj_set_style_text_align(unit, LV_TEXT_ALIGN_LEFT, 0);

    battery_card(root, 0, 8);
    battery_card(root, 1, BAT_RX);
    box(root, CONTENT_W / 2 - 1, 154, 2, 36, 0x354039, 1);

    lv_obj_t *footer = box(root, 14, 197, FOOTER_W, 37, PANEL, 10);
    lv_obj_set_style_border_width(footer, 2, 0);
    lv_obj_set_style_border_color(footer, lv_color_hex(0x3C4640), 0);

    static const char *tags[] = {"CMD", "OPT", "CTRL", "SHIFT"};
    for (int i = 0; i < 4; i++) {
        mod_key[i] = box(footer, 12 + i * (KEY_W + 4), 0, KEY_W, 33, PANEL, 5);
        mod_sym[i] = text(mod_key[i], 0, 0, KEY_W, &FG_Medium_20, MUTED,
                          tags[i]);
        lv_obj_set_style_text_letter_space(mod_sym[i], -1, 0);
    }

    /* Gold corner ticks. */
    for (int i = 0; i < 3; i++) {
        box(root, 12 + i * 19, 128, 16, 10, GOLD, 0);
        box(root, CONTENT_W - 70 + i * 19, 128, 16, 10, GOLD, 0);
    }

    return root;
}

void industrial_lite_update(uint8_t layer, const char *name,
                            uint8_t battery_left, bool left_valid,
                            uint8_t battery_right, bool right_valid,
                            uint8_t wpm, uint8_t modifier_flags,
                            bool usb_connected, uint8_t profile,
                            bool ble_connected) {
    if (layer_label == NULL) {
        return;
    }
    (void)layer;
    (void)profile;

    char upper[32];
    size_t n = 0;
    if (name == NULL || name[0] == '\0') {
        name = "BASE";
    }
    for (; name[n] != '\0' && n < sizeof(upper) - 1; n++) {
        upper[n] = (char)toupper((unsigned char)name[n]);
    }
    upper[n] = '\0';
    fit_layer(upper);

    lv_label_set_text_fmt(wpm_label, "%u", wpm);

    if (usb_connected) {
        lv_label_set_text_static(output_label, "USB");
    } else if (ble_connected) {
        lv_label_set_text_static(output_label, "BLE");
    } else {
        lv_label_set_text_static(output_label, "OFF");
    }

    uint8_t levels[2] = {battery_left, battery_right};
    bool valid[2] = {left_valid, right_valid};
    for (int hand = 0; hand < 2; hand++) {
        bool ok = valid[hand] && levels[hand] > 0 && levels[hand] <= 100;
        if (ok) {
            lv_label_set_text_fmt(battery_num[hand], "%u", levels[hand]);
        } else {
            lv_label_set_text_static(battery_num[hand], "--");
        }
        lv_obj_set_style_text_font(battery_num[hand],
                                   levels[hand] >= 100 ? &FG_Medium_20
                                                       : &FR_Medium_32,
                                   0);
        lv_obj_set_style_text_color(battery_num[hand], lv_color_hex(INK), 0);

        uint32_t fill = levels[hand] < 20 ? AMBER : GREEN;
        for (int i = 0; i < 8; i++) {
            bool on = ok && levels[hand] * 8 > i * 100;
            lv_obj_set_style_bg_color(battery_seg[hand][i],
                                      lv_color_hex(on ? fill : 0xB1B4AC), 0);
        }
    }

    static const uint8_t masks[] = {0x88, 0x44, 0x11, 0x22};
    for (int i = 0; i < 4; i++) {
        bool active = (modifier_flags & masks[i]) != 0;
        lv_obj_set_style_bg_color(mod_key[i],
                                  lv_color_hex(active ? GOLD : PANEL), 0);
        lv_obj_set_style_text_color(mod_sym[i],
                                    lv_color_hex(active ? INK : MUTED), 0);
    }
}
