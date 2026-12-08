/* SPDX-License-Identifier: MIT
 *
 * Full-panel calibration grid. The grid is centred at the active-area centre
 * (140,120) on the 280x240 landscape canvas. Mirrored line pairs share a hue,
 * so a photo can show whether the panel/bezel is symmetric and which line is
 * which coordinate.
 */
#include "calibration_grid.h"

#include <lvgl.h>
#include <stdint.h>

#define GRID_W 280
#define GRID_H 240
#define GRID_STEP 10
#define CENTER_X 140
#define CENTER_Y 120

static lv_color_t hue_color(uint16_t hue) {
    return lv_color_hsv_to_rgb(hue % 360, 100, 100);
}

static void line(lv_layer_t *layer, int x1, int y1, int x2, int y2,
                 lv_color_t color, int width) {
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.color = color;
    d.width = width;
    d.opa = LV_OPA_COVER;
    d.p1 = (lv_point_precise_t){x1, y1};
    d.p2 = (lv_point_precise_t){x2, y2};
    lv_draw_line(layer, &d);
}

static void grid_draw(lv_event_t *event) {
    lv_layer_t *layer = lv_event_get_layer(event);

    /* Vertical lines: 29 lines, centre white, mirrored pairs share a hue. */
    for (int i = 0; i <= GRID_W / GRID_STEP; i++) {
        int x = i * GRID_STEP;
        lv_color_t color;
        if (i == GRID_W / GRID_STEP / 2) {
            color = lv_color_white();
        } else {
            int pair = (i < GRID_W / GRID_STEP / 2) ? i
                                                    : (GRID_W / GRID_STEP - i);
            color = hue_color((uint16_t)(pair * 360 / (GRID_W / GRID_STEP / 2)));
        }
        line(layer, x, 0, x, GRID_H - 1, color, 1);
    }

    /* Horizontal lines: 25 lines, same mirror-colour rule. */
    for (int i = 0; i <= GRID_H / GRID_STEP; i++) {
        int y = i * GRID_STEP;
        lv_color_t color;
        if (i == GRID_H / GRID_STEP / 2) {
            color = lv_color_white();
        } else {
            int pair = (i < GRID_H / GRID_STEP / 2) ? i
                                                    : (GRID_H / GRID_STEP - i);
            color = hue_color((uint16_t)(30 + pair * 360 / (GRID_H / GRID_STEP / 2)));
        }
        line(layer, 0, y, GRID_W - 1, y, color, 1);
    }

    /* Emphasise the physical centre and the outer border. */
    line(layer, CENTER_X, 0, CENTER_X, GRID_H - 1, lv_color_white(), 3);
    line(layer, 0, CENTER_Y, GRID_W - 1, CENTER_Y, lv_color_white(), 3);
    line(layer, 1, 1, GRID_W - 2, 1, lv_color_white(), 1);
    line(layer, 1, GRID_H - 2, GRID_W - 2, GRID_H - 2, lv_color_white(), 1);
    line(layer, 1, 1, 1, GRID_H - 2, lv_color_white(), 1);
    line(layer, GRID_W - 2, 1, GRID_W - 2, GRID_H - 2, lv_color_white(), 1);

    /* Centre origin: gold ring + white dot. */
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.center = (lv_point_t){CENTER_X, CENTER_Y};
    arc.radius = 9;
    arc.start_angle = 0;
    arc.end_angle = 360;
    arc.color = lv_color_hex(0xFFCA13);
    arc.width = 2;
    arc.opa = LV_OPA_COVER;
    lv_draw_arc(layer, &arc);

    lv_draw_rect_dsc_t dot;
    lv_draw_rect_dsc_init(&dot);
    dot.bg_color = lv_color_white();
    dot.bg_opa = LV_OPA_COVER;
    dot.radius = LV_RADIUS_CIRCLE;
    lv_area_t area = {CENTER_X - 4, CENTER_Y - 4, CENTER_X + 4, CENTER_Y + 4};
    lv_draw_rect(layer, &dot, &area);
}

lv_obj_t *calibration_grid_create(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *root = lv_obj_create(screen);
    lv_obj_remove_style_all(root);
    lv_obj_set_pos(root, 0, 0);
    lv_obj_set_size(root, GRID_W, GRID_H);
    lv_obj_set_style_bg_color(root, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(root, 0, 0);
    lv_obj_set_style_pad_all(root, 0, 0);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(root, grid_draw, LV_EVENT_DRAW_MAIN, NULL);

    return screen;
}
