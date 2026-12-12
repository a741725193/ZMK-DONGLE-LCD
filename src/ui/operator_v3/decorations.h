#pragma once

#include <lvgl.h>

/* Small, theme-only decorations: hazard tape strips and chamfered corners. */

typedef enum {
    THEME_CORNER_TOP_LEFT,
    THEME_CORNER_TOP_RIGHT,
    THEME_CORNER_BOTTOM_LEFT,
    THEME_CORNER_BOTTOM_RIGHT,
} theme_corner_t;

typedef struct {
    uint32_t fill;
    uint32_t border;
    int border_width;
    theme_corner_t corner;
    int cut;
} theme_plate_cfg_t;

/* Fill the tiled hazard image. Safe to call more than once. */
void theme_decor_init(void);

/* A black strip with diagonal gold bands. Position and size are in screen
 * pixels. The caller owns the returned object. */
lv_obj_t *theme_hazard_strip_create(lv_obj_t *parent, int x, int y, int width, int height);

/* A container that paints a chamfered plate behind its children. The config
 * must stay alive for the lifetime of the object. */
lv_obj_t *theme_plate_create(lv_obj_t *parent, const theme_plate_cfg_t *cfg,
                             int x, int y, int width, int height);

/* Cut a triangular notch out of an object's corner. The notch is painted in
 * the screen background colour after the object and its children are drawn.
 * Use this for objects that sit directly on the screen background; use
 * theme_plate_create for plates that overlap the WPM bars. */
void theme_chamfer_add(lv_obj_t *obj, theme_corner_t corner, int size);
