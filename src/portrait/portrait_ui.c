/* SPDX-License-Identifier: MIT
 *
 * Six portrait 240x280 layouts for the dongle LCD.
 *
 * Only the style selected by CONFIG_ZMK_DONGLE_LCD_PORTRAIT_STYLE is compiled,
 * which keeps the binary small. The renderers intentionally use only the four
 * fonts already proven on this target (plus the stock LVGL Montserrat 12 for
 * the keycap labels) to avoid the generated-font crash hit during bring-up.
 */
#include "portrait_ui.h"
#include "fonts_carrefinho.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/sys/util.h>

#ifndef CONFIG_ZMK_DONGLE_LCD_BRAND
#define CONFIG_ZMK_DONGLE_LCD_BRAND ""
#endif
#ifndef CONFIG_ZMK_KEYBOARD_NAME
#define CONFIG_ZMK_KEYBOARD_NAME ""
#endif

#define STYLE CONFIG_ZMK_DONGLE_LCD_PORTRAIT_STYLE

LV_FONT_DECLARE(lv_font_montserrat_10);
LV_FONT_DECLARE(lv_font_montserrat_12);
LV_FONT_DECLARE(lv_font_montserrat_20);
LV_FONT_DECLARE(lv_font_montserrat_24);
LV_FONT_DECLARE(lv_font_montserrat_28);

/* Large fonts (M28 and the generated 36/32/26 faces) fault on this portrait
 * build, while Montserrat 20/12 render reliably. Optional M24 keeps the text
 * a little larger for a final visual pass. */
#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_FONT_24)
#define FONT_BIG (&lv_font_montserrat_24)
#define FONT_MED (&lv_font_montserrat_24)
#define FONT_NUM (&lv_font_montserrat_24)
#define FONT_SMALL (&lv_font_montserrat_20)
#else
#define FONT_BIG (&lv_font_montserrat_20)
#define FONT_MED (&lv_font_montserrat_20)
#define FONT_NUM (&lv_font_montserrat_20)
#define FONT_SMALL (&lv_font_montserrat_20)
#endif
#define FONT_TINY (&lv_font_montserrat_12)

/* The LVGL built-in faces below 20px (and generated fonts) fault on this
 * build; the module's own condensed face is safe and narrow enough for the
 * 39px modifier keys. */
LV_FONT_DECLARE(DINishCondensed_SemiBold_20);
LV_FONT_DECLARE(FG_Medium_20);
/* Bisect: 73 = condensed face + LONG_CLIP, 74 = FG_Medium_20 + LONG_DOT. */
#if CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL == 73
#define MOD_FONT (&DINishCondensed_SemiBold_20)
#define MOD_LABEL_CLIP 1
#elif CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL == 74
#define MOD_FONT (&FG_Medium_20)
#define MOD_LABEL_CLIP 0
#else
#define MOD_FONT (&DINishCondensed_SemiBold_20)
#define MOD_LABEL_CLIP 0
#endif

/* ------------------------------------------------------------------ */
/* common helpers                                                     */
/* ------------------------------------------------------------------ */

static lv_obj_t *mk_box(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color,
                        int radius) {
    lv_obj_t *o = lv_obj_create(parent);
    /* Lean creation: lv_obj_create's theme style already has no padding,
     * border, outline or shadow. Only set what we actually need, so each
     * object carries three local style properties instead of eight. */
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}

static lv_obj_t *mk_box_grad(lv_obj_t *parent, int x, int y, int w, int h, uint32_t c1,
                             uint32_t c2, int radius) {
    lv_obj_t *o = mk_box(parent, x, y, w, h, c1, radius);
    lv_obj_set_style_bg_grad_color(o, lv_color_hex(c2), 0);
    lv_obj_set_style_bg_grad_dir(o, LV_GRAD_DIR_VER, 0);
    return o;
}

static lv_obj_t *mk_label(lv_obj_t *parent, int x, int y, int w, const lv_font_t *font,
                          uint32_t color, lv_text_align_t align, const char *txt) {
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_width(o, w);
    lv_obj_set_style_text_font(o, font, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(o, align, 0);
    lv_label_set_long_mode(o, LV_LABEL_LONG_DOT);
    lv_label_set_text(o, txt);
    return o;
}

/* Modifier-row label; the LONG_DOT variant is bisected out at level 73. */
static lv_obj_t *mod_label(lv_obj_t *parent, int w, int h, uint32_t fg, const char *txt) {
#if MOD_LABEL_CLIP
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_set_pos(o, 0, (h - 20) / 2);
    lv_obj_set_width(o, w);
    lv_obj_set_style_text_font(o, MOD_FONT, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(fg), 0);
    lv_obj_set_style_text_align(o, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(o, LV_LABEL_LONG_CLIP);
    lv_label_set_text(o, txt);
    return o;
#else
    return mk_label(parent, 0, (h - 20) / 2, w, MOD_FONT, fg, LV_TEXT_ALIGN_CENTER, txt);
#endif
}

static lv_obj_t *mk_label_simple(lv_obj_t *parent, int x, int y, const lv_font_t *font,
                                 uint32_t color, const char *txt) {
    lv_obj_t *o = lv_label_create(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_style_text_font(o, font, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_label_set_text(o, txt);
    return o;
}

const char *portrait_brand_text(void) {
    if (CONFIG_ZMK_DONGLE_LCD_BRAND[0] != '\0') {
        return CONFIG_ZMK_DONGLE_LCD_BRAND;
    }
    if (CONFIG_ZMK_KEYBOARD_NAME[0] != '\0') {
        return CONFIG_ZMK_KEYBOARD_NAME;
    }
    return NULL;
}

static void set_fit_font(lv_obj_t *lbl, const char *txt, const lv_font_t *big,
                         const lv_font_t *small, int max_w) {
    lv_point_t sz;
    lv_text_get_size(&sz, txt, big, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    const lv_font_t *f = (sz.x <= max_w) ? big : small;
    lv_obj_set_style_text_font(lbl, f, 0);
    lv_obj_set_height(lbl, f->line_height);
    lv_label_set_text(lbl, txt);
}

static void set_layer(lv_obj_t *lbl, const char *name, int max_w) {
    char up[32];
    size_t n = 0;
    if (name == NULL || name[0] == '\0') {
        name = "BASE";
    }
    for (; name[n] != '\0' && n < sizeof(up) - 1; n++) {
        up[n] = (char)toupper((unsigned char)name[n]);
    }
    up[n] = '\0';
    set_fit_font(lbl, up, FONT_BIG, FONT_MED, max_w);
}

static const char *transport_text(const struct portrait_state *s) {
    return s->usb ? "USB" : (s->ble ? "BLE" : "OFF");
}

static void battery_text(char *buf, size_t n, uint8_t level, bool valid) {
    if (valid && level > 0 && level <= 100) {
        snprintf(buf, n, "%u", (unsigned)level);
    } else {
        snprintf(buf, n, "--");
    }
}

static void battery_pct(char *buf, size_t n, uint8_t level, bool valid) {
    if (valid && level > 0 && level <= 100) {
        snprintf(buf, n, "%u%%", (unsigned)level);
    } else {
        snprintf(buf, n, "--");
    }
}

static void set_num_font(lv_obj_t *lbl, uint8_t level, bool valid) {
    lv_obj_set_style_text_font(lbl, (valid && level >= 100) ? FONT_MED : FONT_NUM, 0);
}

/* ------------------------------------------------------------------ */
/* shared modifier row (WIN ALT CTRL SHIFT CAPS)                      */
/* ------------------------------------------------------------------ */

struct mod_widgets {
    lv_obj_t *key[5];
    lv_obj_t *label[5];
    uint32_t on_bg, on_fg, off_bg, off_fg, border;
    int border_w;
    bool off_transparent;
};

static const char *MOD_NAMES[5] = {"WIN", "ALT", "CTRL", "SHIFT", "CAPS"};

static void mods_create(struct mod_widgets *m, lv_obj_t *parent, int x, int y, int total_w,
                        int h, int gap, int radius, uint32_t on_bg, uint32_t on_fg,
                        uint32_t off_bg, uint32_t off_fg, uint32_t border, int bw,
                        bool off_transparent, bool with_labels) {
    int kw = (total_w - gap * 4) / 5;
    for (int i = 0; i < 5; i++) {
        lv_obj_t *k = mk_box(parent, x + i * (kw + gap), y, kw, h, off_bg, radius);
        if (bw > 0) {
            lv_obj_set_style_border_width(k, bw, 0);
            lv_obj_set_style_border_color(k, lv_color_hex(border), 0);
        }
        if (off_transparent) {
            lv_obj_set_style_bg_opa(k, LV_OPA_TRANSP, 0);
        }
        m->key[i] = k;
        m->label[i] = with_labels ? mod_label(k, kw, h, off_fg, MOD_NAMES[i]) : NULL;
    }
    m->on_bg = on_bg;
    m->on_fg = on_fg;
    m->off_bg = off_bg;
    m->off_fg = off_fg;
    m->border = border;
    m->border_w = bw;
    m->off_transparent = off_transparent;
}

static void mods_update(const struct mod_widgets *m, const struct portrait_state *s) {
    bool on[5] = {(s->mods & 0x88) != 0, (s->mods & 0x44) != 0, (s->mods & 0x11) != 0,
                  (s->mods & 0x22) != 0, s->caps};
    for (int i = 0; i < 5; i++) {
        lv_obj_set_style_bg_color(m->key[i], lv_color_hex(on[i] ? m->on_bg : m->off_bg), 0);
        lv_obj_set_style_bg_opa(m->key[i],
                                on[i] ? LV_OPA_COVER
                                      : (m->off_transparent ? LV_OPA_TRANSP : LV_OPA_COVER),
                                0);
        if (m->label[i] != NULL) {
            lv_obj_set_style_text_color(m->label[i], lv_color_hex(on[i] ? m->on_fg : m->off_fg),
                                        0);
        }
        if (m->border_w > 0) {
            lv_obj_set_style_border_color(m->key[i],
                                          lv_color_hex(on[i] ? m->on_bg : m->border), 0);
        }
    }
}

/* ================================================================== */
/* A. INDUSTRIAL PORTRAIT                                             */
/* ================================================================== */
#if STYLE == 0

/* Diagnostic switch: 1 = minimal A update path (bisecting a boot hang). */
#define A_DIAG_MINIMAL 0
/* Diagnostic switch: 1 = no heartbeat timer at all. */
#define A_DIAG_NO_BEAT 1
/* Diagnostic switch: 1 = skip the custom lv_draw_line icon. */
#define A_DIAG_NO_ICON_DRAW 1

#define A_BODY 0x2C2F24
#define A_INK 0x24261C
#define A_GOLD 0xFFCA13
#define A_PAPER 0xD6CFB4
#define A_GREEN 0x6FBF5A
#define A_AMBER 0xE8A23A
#define A_PANEL 0x262A1F
#define A_MUTED 0x9AA08B
#define A_TEXT 0xEDE8D6
#define A_BORDER 0x5A6048
#define A_OFF 0xB7B09A
/* LVGL's built-in small fonts fault on this build; the module's own font is
 * safe and is used for everything that was 12px in the design. */
#define A_TINY (&FG_Medium_20)
#if IS_ENABLED(CONFIG_ZMK_DONGLE_LCD_A_RED_ACTIVE)
#define A_ACTIVE_BG 0x7A2A2A
#define A_ACTIVE_FG 0xF3E4D4
#else
#define A_ACTIVE_BG A_INK
#define A_ACTIVE_FG A_GOLD
#endif

static lv_obj_t *a_out, *a_layer, *a_wpm, *a_badge, *a_rune, *a_beat;
static lv_obj_t *a_bt_icon, *a_bt_tile[5], *a_bt_label[5];
static uint8_t a_bt_icon_state;
static lv_obj_t *a_num[2];
static lv_obj_t *a_seg[2][8];
static struct mod_widgets a_mods;

#if CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL == 48
#define A_SKIP_RUNE 1
#else
#define A_SKIP_RUNE 0
#endif
#if CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL == 49
#define A_SKIP_CARDS 1
#else
#define A_SKIP_CARDS 0
#endif
#if CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL == 68
#define A_SKIP_FOOTER 1
#else
#define A_SKIP_FOOTER 0
#endif
#if CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL == 69
#define A_SKIP_BRAND 1
#else
#define A_SKIP_BRAND 0
#endif
/* Footer bisect: 70 = panel only, 71 = panel + key tiles, 72/99 = full. */
#if CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL == 70
#define A_FOOTER_STAGE 0
#elif CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL == 71
#define A_FOOTER_STAGE 1
#else
#define A_FOOTER_STAGE 2
#endif

/* Diagnostic staging: build only the first N parts of the A layout. */
#if CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL >= 20 && CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL <= 25
#define A_STAGE (CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL - 14)
#elif CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL >= 26 && CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL <= 32
#define A_STAGE CONFIG_ZMK_DONGLE_LCD_DIAG_LEVEL
#else
#define A_STAGE 99
#endif
void portrait_ui_set_stage(int stage) { (void)stage; }

/* Diagnostic heartbeat: proves the UI is still being serviced. */
#if !A_DIAG_NO_BEAT
static void a_beat_cb(lv_timer_t *t) {
    ARG_UNUSED(t);
    if (a_beat == NULL) {
        return;
    }
    static uint8_t n;
    n = (uint8_t)((n + 1) % 10);
    lv_label_set_text_fmt(a_beat, "%d", n);
}
#endif

static lv_point_precise_t a_rune_pts[] = {{7, 6}, {13, 14}, {10, 17}, {10, 3}, {13, 7}, {7, 14}};

static void a_bt_icon_draw(lv_event_t *e) {
#if defined(A_DIAG_NO_ICON_DRAW) && A_DIAG_NO_ICON_DRAW
    ARG_UNUSED(e);
    return;
#endif
    lv_layer_t *layer = lv_event_get_layer(e);
    if (layer == NULL) {
        return;
    }
    lv_obj_t *self = lv_event_get_target(e);
    lv_area_t box;
    lv_obj_get_coords(self, &box);
    const int cx = (box.x1 + box.x2) / 2;
    const int cy = (box.y1 + box.y2) / 2;

    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.base.layer = layer;
    d.base.obj = self;
    d.base.part = LV_PART_MAIN;
    d.color = lv_color_hex(A_TEXT);
    d.width = 2;
    d.opa = LV_OPA_COVER;

    if (a_bt_icon_state == 1) {
        d.p1 = (lv_point_precise_t){cx - 6, cy};
        d.p2 = (lv_point_precise_t){cx - 1, cy + 5};
        lv_draw_line(layer, &d);
        d.p1 = (lv_point_precise_t){cx - 1, cy + 5};
        d.p2 = (lv_point_precise_t){cx + 8, cy - 6};
        lv_draw_line(layer, &d);
    } else if (a_bt_icon_state == 2) {
        d.p1 = (lv_point_precise_t){cx - 6, cy - 6};
        d.p2 = (lv_point_precise_t){cx + 6, cy + 6};
        lv_draw_line(layer, &d);
        d.p1 = (lv_point_precise_t){cx + 6, cy - 6};
        d.p2 = (lv_point_precise_t){cx - 6, cy + 6};
        lv_draw_line(layer, &d);
    } else {
        /* Gear: a 16-sided ring plus eight teeth, all plain lines. */
        static const int8_t ring[16][2] = {
            {8, 0},   {7, 3},   {6, 6},   {3, 7},   {0, 8},   {-3, 7},  {-6, 6},  {-7, 3},
            {-8, 0},  {-7, -3}, {-6, -6}, {-3, -7}, {0, -8},  {3, -7},  {6, -6},  {7, -3},
        };
        for (int i = 0; i < 16; i++) {
            int j = (i + 1) % 16;
            d.p1 = (lv_point_precise_t){cx + ring[i][0], cy + ring[i][1]};
            d.p2 = (lv_point_precise_t){cx + ring[j][0], cy + ring[j][1]};
            lv_draw_line(layer, &d);
        }

        static const int8_t teeth[8][4] = {
            {0, -8, 0, -11},   {6, -6, 8, -8},   {8, 0, 11, 0},   {6, 6, 8, 8},
            {0, 8, 0, 11},     {-6, 6, -8, 8},   {-8, 0, -11, 0}, {-6, -6, -8, -8},
        };
        for (int i = 0; i < 8; i++) {
            d.p1 = (lv_point_precise_t){cx + teeth[i][0], cy + teeth[i][1]};
            d.p2 = (lv_point_precise_t){cx + teeth[i][2], cy + teeth[i][3]};
            lv_draw_line(layer, &d);
        }
    }
}

static void a_eye(lv_obj_t *p, int x) {
    lv_obj_t *rim = mk_box(p, x, 12, 26, 26, A_INK, 6);
    lv_obj_t *iris = mk_box(rim, 4, 4, 18, 18, A_GOLD, LV_RADIUS_CIRCLE);
    lv_obj_t *pupil = mk_box(iris, 5, 5, 8, 8, A_INK, LV_RADIUS_CIRCLE);
    mk_box(pupil, 2, 0, 3, 3, A_GOLD, LV_RADIUS_CIRCLE);
}

static void a_card(lv_obj_t *root, int hand, int y, bool labels) {
    lv_obj_t *card = mk_box(root, 14, y, 212, 34, A_PAPER, 9);
    if (labels) {
        mk_label(card, 8, 7, 14, A_TINY, A_INK, LV_TEXT_ALIGN_CENTER, hand ? "R" : "L");
    }
    lv_obj_t *track = mk_box(card, 26, 6, 140, 20, A_INK, 3);
    for (int i = 0; i < 8; i++) {
        a_seg[hand][i] = mk_box(track, 3 + i * 17, 3, 15, 14, A_OFF, 1);
    }
    a_num[hand] = labels
                      ? mk_label(card, 170, 3, 36, FONT_SMALL, A_INK, LV_TEXT_ALIGN_RIGHT, "--")
                      : NULL;
}

static void a_bat_update(lv_obj_t *seg[8], lv_obj_t *num, uint8_t level, bool valid) {
    char buf[8];
    battery_text(buf, sizeof(buf), level, valid);
    lv_label_set_text(num, buf);
    lv_obj_set_style_text_font(num, FONT_SMALL, 0);
    uint32_t on = (level < 20) ? A_AMBER : A_GREEN;
    for (int i = 0; i < 8; i++) {
        bool lit = valid && (level * 8 > i * 100);
        lv_obj_set_style_bg_color(seg[i], lv_color_hex(lit ? on : A_OFF), 0);
    }
}

static lv_obj_t *create_style(lv_obj_t *parent) {
    lv_obj_t *root = mk_box(parent, 0, 0, 240, 280, A_BODY, 0);
    const int part = CONFIG_ZMK_DONGLE_LCD_PORTRAIT_PART;

    if (part != 1) {
        if (A_STAGE >= 7) {
        mk_box(root, 0, 0, 240, 50, A_GOLD, 0);
        }
        if (A_STAGE >= 26) {
        a_eye(root, 14);
        a_eye(root, 46);
        }
        if (A_STAGE == 32) {
        mk_box(root, 14, 12, 26, 26, A_INK, 0);
        }
        if (A_STAGE >= 27) {
        a_badge = mk_box(root, 182, 10, 46, 28, A_GOLD, 4);
        lv_obj_set_style_border_width(a_badge, 2, 0);
        lv_obj_set_style_border_color(a_badge, lv_color_hex(A_INK), 0);
        }
        if (A_STAGE >= 28 && !A_SKIP_RUNE) {
        a_rune = lv_line_create(a_badge);
        lv_obj_set_pos(a_rune, 13, 4);
        lv_obj_set_size(a_rune, 20, 20);
        lv_obj_set_style_line_color(a_rune, lv_color_hex(A_INK), 0);
        lv_obj_set_style_line_width(a_rune, 2, 0);
        lv_obj_set_style_line_rounded(a_rune, true, 0);
        lv_line_set_points(a_rune, a_rune_pts, 6);
        lv_obj_add_flag(a_rune, LV_OBJ_FLAG_HIDDEN);
        }
        if (A_STAGE >= 29) {
        mk_box(root, 0, 45, 240, 6, A_INK, 0);
        for (int i = 0; i < 9; i++) {
            mk_box(root, 2 + i * 26, 45, 20, 6, A_GOLD, 0);
        }
        }

        if (A_STAGE >= 9) {
        a_bt_icon = mk_box(root, 16, 114, 24, 24, A_BODY, 0);
        lv_obj_set_style_bg_opa(a_bt_icon, LV_OPA_TRANSP, 0);
        lv_obj_add_event_cb(a_bt_icon, a_bt_icon_draw, LV_EVENT_DRAW_MAIN, NULL);

        for (int i = 0; i < 5; i++) {
            a_bt_tile[i] = mk_box(root, 50 + i * 32, 114, 24, 24, A_BODY, 4);
            a_bt_label[i] = mk_label(a_bt_tile[i], 0, 5, 24, A_TINY, A_TEXT,
                                     LV_TEXT_ALIGN_CENTER, "0");
        }
        }

        /* Diagnostic heartbeat: a counter that advances while the UI runs. */
#if !A_DIAG_NO_BEAT
        a_beat = mk_label(root, 220, 54, 16, A_TINY, A_GOLD, LV_TEXT_ALIGN_CENTER, "0");
        lv_timer_create(a_beat_cb, 250, NULL);
#endif

        if (A_STAGE >= 10 && !A_SKIP_CARDS) {
        a_card(root, 0, 146, part != 2);
        a_card(root, 1, 184, part != 2);
        }

        if (A_STAGE >= 11 && !A_SKIP_FOOTER) {
        lv_obj_t *fpanel = mk_box(root, 10, 224, 220, 48, A_PANEL, 10);
        lv_obj_set_style_border_width(fpanel, 1, 0);
        lv_obj_set_style_border_color(fpanel, lv_color_hex(A_BORDER), 0);

        if (A_FOOTER_STAGE >= 1) {
            if (part == 2) {
                for (int i = 0; i < 5; i++) {
                    mk_box(root, 14 + i * 43, 229, 39, 38, A_GOLD, 6);
                }
            } else {
                mods_create(&a_mods, root, 14, 229, 212, 38, 4, 6, A_ACTIVE_BG, A_ACTIVE_FG,
                            A_GOLD, A_INK, 0xD9A80F, 1, false, A_FOOTER_STAGE >= 2);
            }
        }
        }
    } else {
        a_badge = NULL;
    }

    if (part != 2) {
        if (A_STAGE >= 30 && !A_SKIP_BRAND) {
        const char *brand = portrait_brand_text();
        if (brand != NULL) {
            lv_obj_t *b = mk_label(root, 70, 12, 108, FONT_SMALL, A_INK,
                                   LV_TEXT_ALIGN_CENTER, brand);
            set_fit_font(b, brand, FONT_SMALL, A_TINY, 108);
        }
        }
        if (A_STAGE >= 31) {
        if (a_badge != NULL) {
            a_out = mk_label(a_badge, 0, 7, 46, A_TINY, A_INK, LV_TEXT_ALIGN_CENTER,
                             "USB");
        } else {
            a_out = mk_label(root, 180, 17, 44, A_TINY, A_INK, LV_TEXT_ALIGN_RIGHT,
                             "USB");
        }
        }
        if (A_STAGE >= 8) {
        a_layer = mk_label(root, 16, 74, 110, FONT_BIG, A_TEXT,
                           LV_TEXT_ALIGN_LEFT, "BASE");
        a_wpm = mk_label(root, 120, 74, 70, FONT_SMALL, A_GOLD, LV_TEXT_ALIGN_RIGHT, "0");
        mk_label(root, 188, 84, 50, A_TINY, A_TEXT, LV_TEXT_ALIGN_LEFT, "WPM");
        }
    }
    return root;
}

static void update_style(const struct portrait_state *s) {
#if defined(A_DIAG_MINIMAL) && A_DIAG_MINIMAL
    /* Diagnostic level 2: no LVGL access from the ZMK event thread at all. */
    if (A_DIAG_MINIMAL >= 2) {
        ARG_UNUSED(s);
        return;
    }
#endif
    set_layer(a_layer, s->layer_name, 110);
    lv_label_set_text_fmt(a_wpm, "%u", s->wpm);
    lv_obj_set_style_text_font(a_wpm, FONT_SMALL, 0);

#if defined(A_DIAG_MINIMAL) && A_DIAG_MINIMAL
    /* Diagnostic: skip badge / BLE row / battery / mods to bisect the hang. */
    return;
#endif

    bool ble_out = !s->usb && s->ble;
    if (a_out != NULL) {
        if (ble_out) {
            lv_obj_add_flag(a_out, LV_OBJ_FLAG_HIDDEN);
            if (a_rune != NULL) {
                lv_obj_clear_flag(a_rune, LV_OBJ_FLAG_HIDDEN);
            }
        } else {
            lv_obj_clear_flag(a_out, LV_OBJ_FLAG_HIDDEN);
            if (a_rune != NULL) {
                lv_obj_add_flag(a_rune, LV_OBJ_FLAG_HIDDEN);
            }
            lv_label_set_text_static(a_out, s->usb ? "USB" : "OFF");
        }
    }

    if (a_bt_tile[0] != NULL) {
        for (int i = 0; i < 5; i++) {
            bool configured = ((s->ble_configured_mask >> i) & 1u) != 0;
            bool current = (s->profile == i);
            lv_label_set_text_fmt(a_bt_label[i], "%d", i);
            lv_obj_set_style_bg_color(a_bt_tile[i],
                                      lv_color_hex(current ? A_GOLD : A_BODY), 0);
            lv_obj_set_style_bg_opa(a_bt_tile[i], LV_OPA_COVER, 0);
            lv_obj_set_style_text_color(a_bt_label[i],
                                        lv_color_hex(current ? A_INK : A_TEXT), 0);
            lv_obj_set_style_border_width(a_bt_tile[i], configured ? 1 : 0, 0);
            lv_obj_set_style_border_color(a_bt_tile[i], lv_color_hex(A_TEXT), 0);
        }
        bool current_configured = ((s->ble_configured_mask >> s->profile) & 1u) != 0;
        a_bt_icon_state = !current_configured ? 0 : (s->ble ? 1 : 2);
        lv_obj_invalidate(a_bt_icon);
    }

    a_bat_update(a_seg[0], a_num[0], s->bat_l, s->l_valid);
    a_bat_update(a_seg[1], a_num[1], s->bat_r, s->r_valid);
    mods_update(&a_mods, s);
}

/* ================================================================== */
/* B. SOLAR                                                           */
/* ================================================================== */
#elif STYLE == 1

#define B_INK 0x2A1600
#define B_BG1 0xFFD86F
#define B_BG2 0xF29A0E
#define B_TRACK 0xE0A23A
#define B_R 0x7A3B00
#define B_SOFT 0xF7C35A
#define B_LINE 0xB87412

static lv_obj_t *b_out, *b_layer, *b_wpm, *b_num[2], *b_fill[2];
static struct mod_widgets b_mods;

static lv_obj_t *b_track(lv_obj_t *root, int y) {
    return mk_box(root, 16, y, 208, 10, B_TRACK, 5);
}

static lv_obj_t *create_style(lv_obj_t *parent) {
    lv_obj_t *root = mk_box_grad(parent, 0, 0, 240, 280, B_BG1, B_BG2, 0);

    const char *brand = portrait_brand_text();
    if (brand != NULL) {
        lv_obj_t *b = mk_label(root, 16, 10, 120, FONT_MED, B_INK, LV_TEXT_ALIGN_LEFT, brand);
        set_fit_font(b, brand, FONT_MED, FONT_SMALL, 120);
    }
    lv_obj_t *chip = mk_box(root, 186, 12, 42, 22, B_INK, 4);
    b_out = mk_label(chip, 0, 3, 42, FONT_SMALL, B_BG1, LV_TEXT_ALIGN_CENTER, "USB");

    mk_label(root, 16, 48, 208, &lv_font_montserrat_12, 0x8A5A00, LV_TEXT_ALIGN_LEFT,
             "CURRENT LAYER");
    b_layer = mk_label(root, 0, 62, 240, FONT_BIG, B_INK,
                       LV_TEXT_ALIGN_CENTER, "BASE");

    b_wpm = mk_label(root, 60, 112, 80, FONT_NUM, B_INK, LV_TEXT_ALIGN_RIGHT, "0");
    mk_label(root, 144, 124, 50, FONT_SMALL, B_INK, LV_TEXT_ALIGN_LEFT, "WPM");

    mk_label(root, 16, 156, 70, &lv_font_montserrat_12, 0x8A5A00, LV_TEXT_ALIGN_LEFT, "LEFT");
    b_num[0] = mk_label(root, 176, 152, 48, FONT_NUM, B_INK, LV_TEXT_ALIGN_RIGHT, "--");
    lv_obj_t *t0 = b_track(root, 180);
    b_fill[0] = mk_box(t0, 0, 0, 208, 10, B_INK, 0);

    mk_label(root, 16, 196, 70, &lv_font_montserrat_12, 0x8A5A00, LV_TEXT_ALIGN_LEFT, "RIGHT");
    b_num[1] = mk_label(root, 176, 192, 48, FONT_NUM, B_INK, LV_TEXT_ALIGN_RIGHT, "--");
    lv_obj_t *t1 = b_track(root, 220);
    b_fill[1] = mk_box(t1, 0, 0, 208, 10, B_R, 0);

    mods_create(&b_mods, root, 16, 238, 208, 34, 4, 5, B_INK, B_BG1, B_SOFT, B_INK, B_LINE,
                1, true, true);
    return root;
}

static void update_style(const struct portrait_state *s) {
    set_layer(b_layer, s->layer_name, 232);
    lv_label_set_text_fmt(b_wpm, "%u", s->wpm);
    lv_obj_set_style_text_font(b_wpm, (s->wpm >= 100) ? FONT_MED : FONT_NUM, 0);
    lv_label_set_text(b_out, transport_text(s));

    char buf[8];
    battery_text(buf, sizeof(buf), s->bat_l, s->l_valid);
    lv_label_set_text(b_num[0], buf);
    set_num_font(b_num[0], s->bat_l, s->l_valid);
    battery_text(buf, sizeof(buf), s->bat_r, s->r_valid);
    lv_label_set_text(b_num[1], buf);
    set_num_font(b_num[1], s->bat_r, s->r_valid);

    int wl = s->l_valid ? (s->bat_l * 208 / 100) : 0;
    int wr = s->r_valid ? (s->bat_r * 208 / 100) : 0;
    if (wl < 0) wl = 0;
    if (wl > 208) wl = 208;
    if (wr < 0) wr = 0;
    if (wr > 208) wr = 208;
    lv_obj_set_width(b_fill[0], wl);
    lv_obj_set_width(b_fill[1], wr);
    mods_update(&b_mods, s);
}

/* ================================================================== */
/* C. MINT GAUGE                                                      */
/* ================================================================== */
#elif STYLE == 2

#define C_INK 0x0C3A2C
#define C_BG 0x8FE3C8
#define C_GREEN 0x12A46D
#define C_ORANGE 0xFF8A4C
#define C_TRACK 0x6FC9A8
#define C_LIGHT 0xE8FFF7

static lv_obj_t *c_out, *c_layer, *c_wpm, *c_pct[2], *c_fill[2];
static struct mod_widgets c_mods;

static lv_obj_t *create_style(lv_obj_t *parent) {
    lv_obj_t *root = mk_box(parent, 0, 0, 240, 280, C_BG, 0);
    const int part = CONFIG_ZMK_DONGLE_LCD_PORTRAIT_PART;

    if (part == 3) {
        const char *brand = portrait_brand_text();
        if (brand != NULL) {
            mk_label_simple(root, 15, 14, FONT_MED, C_INK, brand);
        }
        mk_label_simple(root, 180, 16, FONT_SMALL, C_INK, "USB");
        mk_label_simple(root, 12, 218, FONT_TINY, C_INK, "--");
        mk_label_simple(root, 198, 218, FONT_TINY, C_INK, "--");
        mk_label_simple(root, 50, 68, FONT_BIG, C_INK, "BASE");
        mk_label_simple(root, 52, 116, FONT_NUM, C_INK, "0");
        mk_label_simple(root, 156, 128, FONT_SMALL, C_INK, "WPM");
        return root;
    }

    if (part == 4) {
        lv_obj_set_style_bg_color(parent, lv_color_hex(C_BG), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, LV_PART_MAIN);
        const char *brand = portrait_brand_text();
        if (brand != NULL) {
            mk_label_simple(parent, 15, 14, FONT_MED, C_INK, brand);
        }
        mk_label_simple(parent, 180, 16, FONT_SMALL, C_INK, "USB");
        mk_label_simple(parent, 12, 218, FONT_TINY, C_INK, "--");
        mk_label_simple(parent, 198, 218, FONT_TINY, C_INK, "--");
        mk_label_simple(parent, 50, 68, FONT_BIG, C_INK, "BASE");
        mk_label_simple(parent, 52, 116, FONT_NUM, C_INK, "0");
        mk_label_simple(parent, 156, 128, FONT_SMALL, C_INK, "WPM");
        return parent;
    }

    if (part != 2) {
        const char *brand = portrait_brand_text();
        if (brand != NULL) {
            lv_obj_t *b = mk_label(root, 15, 12, 120, FONT_MED, C_INK, LV_TEXT_ALIGN_LEFT, brand);
            set_fit_font(b, brand, FONT_MED, FONT_SMALL, 120);
        }
        c_out = mk_label(root, 180, 14, 44, FONT_SMALL, C_INK, LV_TEXT_ALIGN_RIGHT, "USB");
        c_pct[0] = mk_label(root, 12, 214, 30, &lv_font_montserrat_12, C_INK,
                            LV_TEXT_ALIGN_CENTER, "--");
        c_pct[1] = mk_label(root, 198, 214, 30, &lv_font_montserrat_12, C_INK,
                            LV_TEXT_ALIGN_CENTER, "--");
        c_layer = mk_label(root, 50, 104, 140, FONT_BIG, C_INK,
                           LV_TEXT_ALIGN_CENTER, "BASE");
        c_wpm = mk_label(root, 52, 146, 100, FONT_NUM, C_INK, LV_TEXT_ALIGN_RIGHT, "0");
        mk_label(root, 156, 158, 56, FONT_TINY, C_INK, LV_TEXT_ALIGN_LEFT, "WPM");
    }

    if (part != 1) {
        lv_obj_t *tl = mk_box(root, 12, 58, 30, 152, C_TRACK, 8);
        c_fill[0] = mk_box(tl, 0, 0, 30, 152, C_GREEN, 0);
        lv_obj_t *tr = mk_box(root, 198, 58, 30, 152, C_TRACK, 8);
        c_fill[1] = mk_box(tr, 0, 0, 30, 152, C_ORANGE, 0);
        if (part == 2) {
            for (int i = 0; i < 5; i++) {
                mk_box(root, 27 + i * 39, 232, 30, 30, C_LIGHT, 15);
            }
        } else {
            mods_create(&c_mods, root, 27, 232, 186, 30, 9, 15, C_INK, C_BG, C_LIGHT, C_INK,
                        0, 0, false, true);
        }
    }
    return root;
}

static void c_bar(lv_obj_t *fill, int level, bool valid) {
    int h = valid ? (level * 152 / 100) : 0;
    if (h < 0) h = 0;
    if (h > 152) h = 152;
    lv_obj_set_height(fill, h < 1 ? 1 : h);
    lv_obj_set_y(fill, 152 - (h < 1 ? 1 : h));
}

static void update_style(const struct portrait_state *s) {
    set_layer(c_layer, s->layer_name, 140);
    lv_label_set_text_fmt(c_wpm, "%u", s->wpm);
    lv_obj_set_style_text_font(c_wpm, (s->wpm >= 100) ? FONT_MED : FONT_NUM, 0);
    lv_label_set_text(c_out, transport_text(s));

    char buf[8];
    battery_pct(buf, sizeof(buf), s->bat_l, s->l_valid);
    lv_label_set_text(c_pct[0], buf);
    battery_pct(buf, sizeof(buf), s->bat_r, s->r_valid);
    lv_label_set_text(c_pct[1], buf);
    c_bar(c_fill[0], s->bat_l, s->l_valid);
    c_bar(c_fill[1], s->bat_r, s->r_valid);
    mods_update(&c_mods, s);
}

/* ================================================================== */
/* D. CORAL TILES                                                     */
/* ================================================================== */
#elif STYLE == 3

#define D_INK 0x3A1410
#define D_BG 0xFF8E72
#define D_TILE 0xFFB7A5
#define D_LINE 0xC05A44
#define D_MUTED 0x8A4A3E

static lv_obj_t *d_out, *d_layer, *d_wpm, *d_num[2];
static struct mod_widgets d_mods;

static lv_obj_t *create_style(lv_obj_t *parent) {
    lv_obj_t *root = mk_box(parent, 0, 0, 240, 280, D_BG, 0);

    const char *brand = portrait_brand_text();
    if (brand != NULL) {
        lv_obj_t *b = mk_label(root, 16, 10, 120, FONT_MED, D_INK, LV_TEXT_ALIGN_LEFT, brand);
        set_fit_font(b, brand, FONT_MED, FONT_SMALL, 120);
    }
    lv_obj_t *chip = mk_box(root, 186, 12, 42, 22, D_INK, 4);
    d_out = mk_label(chip, 0, 3, 42, FONT_SMALL, D_BG, LV_TEXT_ALIGN_CENTER, "USB");

    lv_obj_t *lt = mk_box(root, 14, 48, 212, 82, D_TILE, 12);
    mk_label(lt, 12, 8, 180, &lv_font_montserrat_12, D_MUTED, LV_TEXT_ALIGN_LEFT, "LAYER");
    d_layer = mk_label(lt, 12, 26, 188, FONT_BIG, D_INK, LV_TEXT_ALIGN_LEFT,
                       "BASE");

    d_wpm = mk_label(root, 0, 136, 190, FONT_NUM, D_INK, LV_TEXT_ALIGN_RIGHT, "0");
    mk_label(root, 196, 148, 44, FONT_SMALL, D_INK, LV_TEXT_ALIGN_LEFT, "WPM");

    lv_obj_t *b0 = mk_box(root, 14, 186, 102, 58, D_TILE, 10);
    mk_label(b0, 10, 8, 80, &lv_font_montserrat_12, D_MUTED, LV_TEXT_ALIGN_LEFT, "LEFT");
    d_num[0] = mk_label(b0, 10, 22, 62, FONT_NUM, D_INK, LV_TEXT_ALIGN_LEFT, "--");
    mk_label(b0, 70, 30, 20, FONT_SMALL, D_INK, LV_TEXT_ALIGN_LEFT, "%");

    lv_obj_t *b1 = mk_box(root, 124, 186, 102, 58, D_TILE, 10);
    mk_label(b1, 10, 8, 80, &lv_font_montserrat_12, D_MUTED, LV_TEXT_ALIGN_LEFT, "RIGHT");
    d_num[1] = mk_label(b1, 10, 22, 62, FONT_NUM, D_INK, LV_TEXT_ALIGN_LEFT, "--");
    mk_label(b1, 70, 30, 20, FONT_SMALL, D_INK, LV_TEXT_ALIGN_LEFT, "%");

    mods_create(&d_mods, root, 14, 250, 212, 34, 4, 5, D_INK, D_BG, D_TILE, D_INK, D_LINE,
                1, true, true);
    return root;
}

static void update_style(const struct portrait_state *s) {
    set_layer(d_layer, s->layer_name, 188);
    lv_label_set_text_fmt(d_wpm, "%u", s->wpm);
    lv_obj_set_style_text_font(d_wpm, (s->wpm >= 100) ? FONT_MED : FONT_NUM, 0);
    lv_label_set_text(d_out, transport_text(s));
    char buf[8];
    battery_text(buf, sizeof(buf), s->bat_l, s->l_valid);
    lv_label_set_text(d_num[0], buf);
    set_num_font(d_num[0], s->bat_l, s->l_valid);
    battery_text(buf, sizeof(buf), s->bat_r, s->r_valid);
    lv_label_set_text(d_num[1], buf);
    set_num_font(d_num[1], s->bat_r, s->r_valid);
    mods_update(&d_mods, s);
}

/* ================================================================== */
/* E. SKY STRIPS                                                      */
/* ================================================================== */
#elif STYLE == 4

#define E_INK 0x0B2A44
#define E_BG 0x8ED4F2
#define E_STRIP 0xBFE9FA
#define E_BLUE 0x0B6FA8
#define E_ORANGE 0xE0642E
#define E_MUTED 0x4A7A96
#define E_TRACK 0xC7E6F6
#define E_LINE 0x5FA8CC

static lv_obj_t *e_out, *e_layer, *e_wpm, *e_num[2], *e_fill[2];
static struct mod_widgets e_mods;

static lv_obj_t *create_style(lv_obj_t *parent) {
    lv_obj_t *root = mk_box(parent, 0, 0, 240, 280, E_BG, 0);

    const char *brand = portrait_brand_text();
    if (brand != NULL) {
        lv_obj_t *b = mk_label(root, 16, 10, 120, FONT_MED, E_INK, LV_TEXT_ALIGN_LEFT, brand);
        set_fit_font(b, brand, FONT_MED, FONT_SMALL, 120);
    }
    lv_obj_t *chip = mk_box(root, 186, 12, 42, 22, E_INK, 4);
    e_out = mk_label(chip, 0, 3, 42, FONT_SMALL, E_BG, LV_TEXT_ALIGN_CENTER, "USB");

    lv_obj_t *ls = mk_box(root, 14, 48, 212, 84, E_STRIP, 12);
    mk_label(ls, 12, 8, 180, &lv_font_montserrat_12, E_MUTED, LV_TEXT_ALIGN_LEFT,
             "CURRENT LAYER");
    e_layer = mk_label(ls, 12, 26, 188, FONT_BIG, E_INK, LV_TEXT_ALIGN_LEFT,
                       "BASE");

    lv_obj_t *ws = mk_box(root, 14, 140, 212, 48, E_STRIP, 12);
    e_wpm = mk_label(ws, 0, 6, 150, FONT_NUM, E_INK, LV_TEXT_ALIGN_RIGHT, "0");
    mk_label(ws, 156, 18, 44, FONT_SMALL, E_MUTED, LV_TEXT_ALIGN_LEFT, "WPM");

    lv_obj_t *b0 = mk_box(root, 14, 196, 102, 50, E_STRIP, 10);
    mk_label(b0, 8, 6, 40, &lv_font_montserrat_12, E_MUTED, LV_TEXT_ALIGN_LEFT, "L");
    e_num[0] = mk_label(b0, 40, 2, 52, FONT_NUM, E_INK, LV_TEXT_ALIGN_RIGHT, "--");
    lv_obj_t *t0 = mk_box(b0, 8, 32, 86, 7, E_TRACK, 4);
    e_fill[0] = mk_box(t0, 0, 0, 86, 7, E_BLUE, 0);

    lv_obj_t *b1 = mk_box(root, 124, 196, 102, 50, E_STRIP, 10);
    mk_label(b1, 8, 6, 40, &lv_font_montserrat_12, E_MUTED, LV_TEXT_ALIGN_LEFT, "R");
    e_num[1] = mk_label(b1, 40, 2, 52, FONT_NUM, E_INK, LV_TEXT_ALIGN_RIGHT, "--");
    lv_obj_t *t1 = mk_box(b1, 8, 32, 86, 7, E_TRACK, 4);
    e_fill[1] = mk_box(t1, 0, 0, 86, 7, E_ORANGE, 0);

    mods_create(&e_mods, root, 14, 252, 212, 34, 4, 5, E_INK, E_BG, E_STRIP, E_INK, E_LINE,
                1, true, true);
    return root;
}

static void update_style(const struct portrait_state *s) {
    set_layer(e_layer, s->layer_name, 188);
    lv_label_set_text_fmt(e_wpm, "%u", s->wpm);
    lv_obj_set_style_text_font(e_wpm, (s->wpm >= 100) ? FONT_MED : FONT_NUM, 0);
    lv_label_set_text(e_out, transport_text(s));
    char buf[8];
    battery_text(buf, sizeof(buf), s->bat_l, s->l_valid);
    lv_label_set_text(e_num[0], buf);
    set_num_font(e_num[0], s->bat_l, s->l_valid);
    battery_text(buf, sizeof(buf), s->bat_r, s->r_valid);
    lv_label_set_text(e_num[1], buf);
    set_num_font(e_num[1], s->bat_r, s->r_valid);
    int wl = s->l_valid ? (s->bat_l * 86 / 100) : 0;
    int wr = s->r_valid ? (s->bat_r * 86 / 100) : 0;
    lv_obj_set_width(e_fill[0], wl < 1 ? 1 : wl);
    lv_obj_set_width(e_fill[1], wr < 1 ? 1 : wr);
    mods_update(&e_mods, s);
}

/* ================================================================== */
/* F. LIME SIGNAL                                                     */
/* ================================================================== */
#elif STYLE == 5

#define F_INK 0x1B2408
#define F_BG 0xD8F25A
#define F_MAG 0xFF3D7F
#define F_TRACK 0xB9D24A
#define F_LINE 0x8FA82E

static lv_obj_t *f_out, *f_layer, *f_wpm, *f_num[2], *f_fill[2];
static struct mod_widgets f_mods;

static lv_obj_t *create_style(lv_obj_t *parent) {
    lv_obj_t *root = mk_box(parent, 0, 0, 240, 280, F_BG, 0);

    const char *brand = portrait_brand_text();
    if (brand != NULL) {
        lv_obj_t *b = mk_label(root, 16, 10, 120, FONT_MED, F_INK, LV_TEXT_ALIGN_LEFT, brand);
        set_fit_font(b, brand, FONT_MED, FONT_SMALL, 120);
    }
    lv_obj_t *chip = mk_box(root, 186, 12, 42, 22, F_INK, 4);
    f_out = mk_label(chip, 0, 3, 42, FONT_SMALL, F_BG, LV_TEXT_ALIGN_CENTER, "USB");

    f_layer = mk_label(root, 0, 52, 240, FONT_BIG, F_INK,
                       LV_TEXT_ALIGN_CENTER, "BASE");
    f_wpm = mk_label(root, 0, 94, 240, FONT_NUM, F_INK, LV_TEXT_ALIGN_CENTER, "0");
    mk_label(root, 0, 130, 240, FONT_SMALL, F_INK, LV_TEXT_ALIGN_CENTER, "WPM");

    mk_label(root, 14, 186, 80, &lv_font_montserrat_12, F_INK, LV_TEXT_ALIGN_LEFT, "L");
    f_num[0] = mk_label(root, 40, 178, 74, FONT_NUM, F_INK, LV_TEXT_ALIGN_RIGHT, "--");
    lv_obj_t *t0 = mk_box(root, 14, 212, 100, 8, F_TRACK, 4);
    f_fill[0] = mk_box(t0, 0, 0, 100, 8, F_INK, 0);

    mk_label(root, 126, 186, 80, &lv_font_montserrat_12, F_INK, LV_TEXT_ALIGN_LEFT, "R");
    f_num[1] = mk_label(root, 152, 178, 74, FONT_NUM, F_INK, LV_TEXT_ALIGN_RIGHT, "--");
    lv_obj_t *t1 = mk_box(root, 126, 212, 100, 8, F_TRACK, 4);
    f_fill[1] = mk_box(t1, 0, 0, 100, 8, F_MAG, 0);

    mods_create(&f_mods, root, 14, 248, 212, 34, 4, 5, F_INK, F_BG, F_TRACK, F_INK, F_LINE,
                1, true, true);
    return root;
}

static void update_style(const struct portrait_state *s) {
    set_layer(f_layer, s->layer_name, 232);
    lv_label_set_text_fmt(f_wpm, "%u", s->wpm);
    lv_obj_set_style_text_font(f_wpm, (s->wpm >= 100) ? FONT_MED : FONT_NUM, 0);
    lv_label_set_text(f_out, transport_text(s));
    char buf[8];
    battery_text(buf, sizeof(buf), s->bat_l, s->l_valid);
    lv_label_set_text(f_num[0], buf);
    set_num_font(f_num[0], s->bat_l, s->l_valid);
    battery_text(buf, sizeof(buf), s->bat_r, s->r_valid);
    lv_label_set_text(f_num[1], buf);
    set_num_font(f_num[1], s->bat_r, s->r_valid);
    int wl = s->l_valid ? (s->bat_l * 100 / 100) : 0;
    int wr = s->r_valid ? (s->bat_r * 100 / 100) : 0;
    lv_obj_set_width(f_fill[0], wl < 1 ? 1 : wl);
    lv_obj_set_width(f_fill[1], wr < 1 ? 1 : wr);
    mods_update(&f_mods, s);
}

#else
#error "Unknown CONFIG_ZMK_DONGLE_LCD_PORTRAIT_STYLE"
#endif

lv_obj_t *portrait_ui_create(lv_obj_t *parent) { return create_style(parent); }

void portrait_ui_update(const struct portrait_state *s) { update_style(s); }
