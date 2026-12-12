#include "decorations.h"

#include "draw/lv_draw_triangle.h"

#include "display_colors.h"

#define HAZARD_TILE_SIZE 8
#define HAZARD_TILE_STRIDE (HAZARD_TILE_SIZE * 2)

static uint16_t hazard_pixels[HAZARD_TILE_SIZE * HAZARD_TILE_SIZE];
static bool hazard_ready;

static const lv_image_dsc_t hazard_image = {
    .header =
        {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_RGB565,
            .w = HAZARD_TILE_SIZE,
            .h = HAZARD_TILE_SIZE,
            .stride = HAZARD_TILE_STRIDE,
        },
    .data_size = sizeof(hazard_pixels),
    .data = (const uint8_t *)hazard_pixels,
};

void theme_decor_init(void) {
    if (hazard_ready) {
        return;
    }

    uint16_t gold = lv_color_to_u16(lv_color_hex(DISPLAY_COLOR_HAZARD_GOLD));
    uint16_t ink = lv_color_to_u16(lv_color_hex(DISPLAY_COLOR_HAZARD_INK));

    for (int y = 0; y < HAZARD_TILE_SIZE; y++) {
        for (int x = 0; x < HAZARD_TILE_SIZE; x++) {
            hazard_pixels[y * HAZARD_TILE_SIZE + x] =
                (((x + y) & (HAZARD_TILE_SIZE - 1)) < HAZARD_TILE_SIZE / 2) ? gold : ink;
        }
    }

    hazard_ready = true;
}

lv_obj_t *theme_hazard_strip_create(lv_obj_t *parent, int x, int y, int width, int height) {
    theme_decor_init();

    lv_obj_t *strip = lv_obj_create(parent);
    lv_obj_remove_style_all(strip);
    lv_obj_set_pos(strip, x, y);
    lv_obj_set_size(strip, width, height);
    lv_obj_set_style_bg_color(strip, lv_color_hex(DISPLAY_COLOR_HAZARD_INK), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(strip, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_image_src(strip, &hazard_image, LV_PART_MAIN);
    lv_obj_set_style_bg_image_tiled(strip, true, LV_PART_MAIN);
    lv_obj_remove_flag(strip, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    return strip;
}

static void fill_rect(lv_layer_t *layer, const lv_area_t *area, lv_color_t color) {
    if (area->x2 < area->x1 || area->y2 < area->y1) {
        return;
    }

    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = color;
    dsc.bg_opa = LV_OPA_COVER;
    lv_draw_rect(layer, &dsc, area);
}

static void fill_tri(lv_layer_t *layer, lv_point_precise_t p0, lv_point_precise_t p1,
                     lv_point_precise_t p2, lv_color_t color) {
    lv_draw_triangle_dsc_t dsc;
    lv_draw_triangle_dsc_init(&dsc);
    dsc.bg_color = color;
    dsc.bg_opa = LV_OPA_COVER;
    dsc.p[0] = p0;
    dsc.p[1] = p1;
    dsc.p[2] = p2;
    lv_draw_triangle(layer, &dsc);
}

static void draw_chamfer_shape(lv_layer_t *layer, const lv_area_t *area, theme_corner_t corner,
                               int cut, lv_color_t color) {
    int32_t width = lv_area_get_width(area);
    int32_t height = lv_area_get_height(area);
    if (cut <= 0 || width <= 0 || height <= 0) {
        fill_rect(layer, area, color);
        return;
    }
    if (cut > width / 2) {
        cut = width / 2;
    }
    if (cut > height / 2) {
        cut = height / 2;
    }

    int32_t x1 = area->x1;
    int32_t y1 = area->y1;
    int32_t x2 = area->x2;
    int32_t y2 = area->y2;

    switch (corner) {
    case THEME_CORNER_TOP_LEFT: {
        lv_area_t bottom = {x1, y1 + cut, x2, y2};
        lv_area_t right = {x1 + cut, y1, x2, y1 + cut};
        fill_rect(layer, &bottom, color);
        fill_rect(layer, &right, color);
        fill_tri(layer, (lv_point_precise_t){x1, y1 + cut}, (lv_point_precise_t){x1 + cut, y1 + cut},
                 (lv_point_precise_t){x1 + cut, y1}, color);
        break;
    }
    case THEME_CORNER_TOP_RIGHT: {
        lv_area_t bottom = {x1, y1 + cut, x2, y2};
        lv_area_t left = {x1, y1, x2 - cut, y1 + cut};
        fill_rect(layer, &bottom, color);
        fill_rect(layer, &left, color);
        fill_tri(layer, (lv_point_precise_t){x2 - cut, y1 + cut}, (lv_point_precise_t){x2 - cut, y1},
                 (lv_point_precise_t){x2, y1 + cut}, color);
        break;
    }
    case THEME_CORNER_BOTTOM_LEFT: {
        lv_area_t top = {x1, y1, x2, y2 - cut};
        lv_area_t right = {x1 + cut, y2 - cut, x2, y2};
        fill_rect(layer, &top, color);
        fill_rect(layer, &right, color);
        fill_tri(layer, (lv_point_precise_t){x1 + cut, y2 - cut}, (lv_point_precise_t){x1, y2 - cut},
                 (lv_point_precise_t){x1 + cut, y2}, color);
        break;
    }
    case THEME_CORNER_BOTTOM_RIGHT:
    default: {
        lv_area_t top = {x1, y1, x2, y2 - cut};
        lv_area_t left = {x1, y2 - cut, x2 - cut, y2};
        fill_rect(layer, &top, color);
        fill_rect(layer, &left, color);
        fill_tri(layer, (lv_point_precise_t){x2 - cut, y2 - cut}, (lv_point_precise_t){x2 - cut, y2},
                 (lv_point_precise_t){x2, y2 - cut}, color);
        break;
    }
    }
}

static void plate_draw_cb(lv_event_t *event) {
    lv_obj_t *obj = lv_event_get_target(event);
    const theme_plate_cfg_t *cfg = lv_event_get_user_data(event);
    lv_layer_t *layer = lv_event_get_layer(event);

    lv_area_t area;
    lv_obj_get_coords(obj, &area);

    if (cfg->border_width > 0) {
        draw_chamfer_shape(layer, &area, cfg->corner, cfg->cut, lv_color_hex(cfg->border));

        int32_t inset = cfg->border_width;
        lv_area_t inner = {area.x1 + inset, area.y1 + inset, area.x2 - inset, area.y2 - inset};
        draw_chamfer_shape(layer, &inner, cfg->corner, cfg->cut - inset,
                           lv_color_hex(cfg->fill));
    } else {
        draw_chamfer_shape(layer, &area, cfg->corner, cfg->cut, lv_color_hex(cfg->fill));
    }
}

lv_obj_t *theme_plate_create(lv_obj_t *parent, const theme_plate_cfg_t *cfg, int x, int y,
                             int width, int height) {
    lv_obj_t *plate = lv_obj_create(parent);
    lv_obj_remove_style_all(plate);
    lv_obj_set_pos(plate, x, y);
    lv_obj_set_size(plate, width, height);
    lv_obj_remove_flag(plate, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(plate, plate_draw_cb, LV_EVENT_DRAW_MAIN, (void *)cfg);
    return plate;
}

static void chamfer_draw_cb(lv_event_t *event) {
    lv_obj_t *obj = lv_event_get_target(event);
    uintptr_t packed = (uintptr_t)lv_event_get_user_data(event);
    int size = (int)(packed & 0xff);
    theme_corner_t corner = (theme_corner_t)(packed >> 8);

    lv_area_t area;
    lv_obj_get_coords(obj, &area);

    lv_draw_triangle_dsc_t dsc;
    lv_draw_triangle_dsc_init(&dsc);
    dsc.bg_color = lv_color_hex(DISPLAY_COLOR_BG);
    dsc.bg_opa = LV_OPA_COVER;

    int32_t x1 = area.x1;
    int32_t y1 = area.y1;
    int32_t x2 = area.x2;
    int32_t y2 = area.y2;

    switch (corner) {
    case THEME_CORNER_TOP_LEFT:
        dsc.p[0] = (lv_point_precise_t){x1, y1};
        dsc.p[1] = (lv_point_precise_t){x1 + size, y1};
        dsc.p[2] = (lv_point_precise_t){x1, y1 + size};
        break;
    case THEME_CORNER_TOP_RIGHT:
        dsc.p[0] = (lv_point_precise_t){x2, y1};
        dsc.p[1] = (lv_point_precise_t){x2 - size, y1};
        dsc.p[2] = (lv_point_precise_t){x2, y1 + size};
        break;
    case THEME_CORNER_BOTTOM_LEFT:
        dsc.p[0] = (lv_point_precise_t){x1, y2};
        dsc.p[1] = (lv_point_precise_t){x1 + size, y2};
        dsc.p[2] = (lv_point_precise_t){x1, y2 - size};
        break;
    case THEME_CORNER_BOTTOM_RIGHT:
    default:
        dsc.p[0] = (lv_point_precise_t){x2, y2};
        dsc.p[1] = (lv_point_precise_t){x2 - size, y2};
        dsc.p[2] = (lv_point_precise_t){x2, y2 - size};
        break;
    }

    lv_draw_triangle(lv_event_get_layer(event), &dsc);
}

void theme_chamfer_add(lv_obj_t *obj, theme_corner_t corner, int size) {
    if (obj == NULL || size <= 0) {
        return;
    }

    uintptr_t packed = ((uintptr_t)corner << 8) | (uintptr_t)(size & 0xff);
    lv_obj_add_event_cb(obj, chamfer_draw_cb, LV_EVENT_DRAW_POST, (void *)packed);
}
