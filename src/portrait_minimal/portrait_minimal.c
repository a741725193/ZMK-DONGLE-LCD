/* SPDX-License-Identifier: MIT
 *
 * Minimal portrait bring-up screen.
 *
 * This deliberately avoids custom fonts, formatting libraries, event
 * listeners and replacing the module's status screen. It proves:
 *   - the panel is in native 240x280 orientation;
 *   - LVGL can create and draw a few objects at boot;
 *   - the full 280px height is usable;
 *   - one label can be updated from a slow LVGL timer.
 *
 * The Prospector module keeps building and updating its own screen. We hide
 * its children from an LVGL timer instead of replacing
 * zmk_display_status_screen(), because replacing that function also skipped
 * module-side widget initialisation (the dongle then died about a second
 * after boot).
 *
 * Expected result:
 *   top-left  = red
 *   top-right = green
 *   bottom-left = blue
 *   bottom-right = yellow
 *   centre text = the current keymap layer name (Base by default)
 *
 * Step 2 reads the layer name exactly once, at takeover.
 *
 * Step 3 adds one slow LVGL timer that updates only the layer label when the
 * active layer changes. It still uses no event listener and no formatting
 * library in the display thread.
 */
#include <ctype.h>
#include <lvgl.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>

#include <zmk/keymap.h>

LV_FONT_DECLARE(lv_font_montserrat_20);

#define TAKEOVER_DELAY_MS 300
#define LAYER_REFRESH_MS  1000

static lv_obj_t *layer_value_label;
static uint8_t last_layer = 0xFF;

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

static void set_layer_text(uint8_t layer)
{
    if (layer_value_label == NULL) {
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

    lv_label_set_text(layer_value_label, name);
}

static void layer_refresh_cb(lv_timer_t *timer)
{
    (void)timer;

    uint8_t layer = (uint8_t)zmk_keymap_highest_layer_active();

    if (layer == last_layer) {
        return;
    }

    last_layer = layer;
    set_layer_text(layer);
}

static void takeover_cb(lv_timer_t *timer)
{
    lv_obj_t *screen = lv_screen_active();

    /* ZMK creates the status screen asynchronously. If it is not there yet,
     * keep the timer running and try again on the next period. An empty
     * active screen is LVGL's default screen, not the Prospector one. */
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

    /* Four corners: red must be top-left on a correctly oriented panel. */
    mk_box(screen, 0, 0, 40, 40, 0xE03030);       /* top-left: red */
    mk_box(screen, 200, 0, 40, 40, 0x30C060);     /* top-right: green */
    mk_box(screen, 0, 240, 40, 40, 0x3060E0);     /* bottom-left: blue */
    mk_box(screen, 200, 240, 40, 40, 0xE0C030);   /* bottom-right: yellow */

    mk_label(screen, 0, 82, 240, 0x9AA08B, "LAYER");
    layer_value_label = mk_label(screen, 10, 108, 220, 0xFFFFFF, "BASE");

    /* Read once at takeover, then let the slow timer follow layer changes. */
    last_layer = (uint8_t)zmk_keymap_highest_layer_active();
    set_layer_text(last_layer);
    lv_timer_create(layer_refresh_cb, LAYER_REFRESH_MS, NULL);

    mk_label(screen, 0, 148, 240, 0x707070, "240 x 280");
}

static int display_takeover_init(void)
{
    lv_timer_create(takeover_cb, TAKEOVER_DELAY_MS, NULL);
    return 0;
}

SYS_INIT(display_takeover_init, APPLICATION, 95);
