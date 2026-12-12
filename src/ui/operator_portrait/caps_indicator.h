#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>

struct zmk_widget_caps_indicator {
    sys_snode_t node;
    lv_obj_t *obj;
    lv_obj_t *lock_shackle;
    lv_obj_t *lock_body;
    lv_obj_t *label;
};

int zmk_widget_caps_indicator_init(struct zmk_widget_caps_indicator *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_caps_indicator_obj(struct zmk_widget_caps_indicator *widget);
