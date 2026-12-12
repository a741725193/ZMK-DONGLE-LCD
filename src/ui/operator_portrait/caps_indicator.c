#include "caps_indicator.h"

#include <zmk/display.h>
#include <zmk/event_manager.h>
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
#include <zmk/events/hid_indicators_changed.h>
#include <dt-bindings/zmk/hid_indicators.h>
#include <zmk/hid_indicators.h>
#endif

#include <fonts.h>
#include "display_colors.h"
#include "decorations.h"

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct caps_indicator_state {
    bool caps_lock;
};

#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
static bool caps_lock_active = false;
#endif

static void set_lock_color(struct zmk_widget_caps_indicator *widget,
                           uint32_t bg, uint32_t fg, uint32_t border) {
    lv_obj_set_style_bg_color(widget->obj, lv_color_hex(bg), LV_PART_MAIN);
    lv_obj_set_style_border_color(widget->obj, lv_color_hex(border), LV_PART_MAIN);
    lv_obj_set_style_border_color(widget->lock_shackle, lv_color_hex(fg), LV_PART_MAIN);
    lv_obj_set_style_bg_color(widget->lock_body, lv_color_hex(bg), LV_PART_MAIN);
    lv_obj_set_style_border_color(widget->lock_body, lv_color_hex(fg), LV_PART_MAIN);
    lv_obj_set_style_text_color(widget->label, lv_color_hex(fg), LV_PART_MAIN);
}

static void caps_indicator_update_cb(struct caps_indicator_state state) {
    struct zmk_widget_caps_indicator *widget;

    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        uint32_t bg = state.caps_lock ? DISPLAY_COLOR_CAPS_ACTIVE_BG
                                      : DISPLAY_COLOR_CAPS_INACTIVE_BG;
        uint32_t fg = state.caps_lock ? DISPLAY_COLOR_CAPS_ACTIVE_TEXT
                                      : DISPLAY_COLOR_CAPS_INACTIVE_TEXT;
        uint32_t border = state.caps_lock ? DISPLAY_COLOR_CAPS_ACTIVE_BG
                                          : DISPLAY_COLOR_CAPS_BORDER;

        set_lock_color(widget, bg, fg, border);
    }
}

static struct caps_indicator_state caps_indicator_get_state(const zmk_event_t *eh) {
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
    if (eh != NULL) {
        const struct zmk_hid_indicators_changed *ev = as_zmk_hid_indicators_changed(eh);
        if (ev != NULL) {
            caps_lock_active = (ev->indicators & HID_INDICATOR_CAPS_LOCK) != 0;
        }
    }
#endif

    return (struct caps_indicator_state){
#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
        .caps_lock = caps_lock_active,
#else
        .caps_lock = false,
#endif
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(caps_indicator, struct caps_indicator_state,
                            caps_indicator_update_cb, caps_indicator_get_state)

#if IS_ENABLED(CONFIG_ZMK_HID_INDICATORS)
ZMK_SUBSCRIPTION(caps_indicator, zmk_hid_indicators_changed);
#endif

int zmk_widget_caps_indicator_init(struct zmk_widget_caps_indicator *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, 84, 60);
    lv_obj_set_style_bg_color(widget->obj, lv_color_hex(DISPLAY_COLOR_CAPS_INACTIVE_BG),
                              LV_PART_MAIN);
    lv_obj_set_style_bg_opa(widget->obj, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(widget->obj, 2, LV_PART_MAIN);
    lv_obj_set_style_border_width(widget->obj, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(widget->obj, lv_color_hex(DISPLAY_COLOR_CAPS_BORDER),
                                  LV_PART_MAIN);
    lv_obj_set_style_pad_all(widget->obj, 0, LV_PART_MAIN);
    lv_obj_remove_flag(widget->obj, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    /* Drawn padlock: no font glyphs, so it cannot hit the font fault seen
     * with Symbols_Regular_28 on this target. */
    widget->lock_shackle = lv_obj_create(widget->obj);
    lv_obj_set_size(widget->lock_shackle, 14, 12);
    lv_obj_set_pos(widget->lock_shackle, 33, 1);
    lv_obj_set_style_bg_opa(widget->lock_shackle, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(widget->lock_shackle, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(widget->lock_shackle,
                                  lv_color_hex(DISPLAY_COLOR_CAPS_INACTIVE_TEXT), LV_PART_MAIN);
    lv_obj_set_style_radius(widget->lock_shackle, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_all(widget->lock_shackle, 0, LV_PART_MAIN);
    lv_obj_remove_flag(widget->lock_shackle, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    widget->lock_body = lv_obj_create(widget->obj);
    lv_obj_set_size(widget->lock_body, 22, 14);
    lv_obj_set_pos(widget->lock_body, 29, 11);
    lv_obj_set_style_bg_color(widget->lock_body, lv_color_hex(DISPLAY_COLOR_CAPS_INACTIVE_BG),
                              LV_PART_MAIN);
    lv_obj_set_style_bg_opa(widget->lock_body, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(widget->lock_body, 2, LV_PART_MAIN);
    lv_obj_set_style_border_color(widget->lock_body,
                                  lv_color_hex(DISPLAY_COLOR_CAPS_INACTIVE_TEXT), LV_PART_MAIN);
    lv_obj_set_style_radius(widget->lock_body, 3, LV_PART_MAIN);
    lv_obj_set_style_pad_all(widget->lock_body, 0, LV_PART_MAIN);
    lv_obj_remove_flag(widget->lock_body, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    widget->label = lv_label_create(widget->obj);
    lv_label_set_text(widget->label, "CAPS");
    lv_obj_set_style_text_font(widget->label, &FG_Medium_26, LV_PART_MAIN);
    lv_obj_set_style_text_color(widget->label, lv_color_hex(DISPLAY_COLOR_CAPS_INACTIVE_TEXT),
                                LV_PART_MAIN);
    lv_obj_align(widget->label, LV_ALIGN_BOTTOM_MID, 0, -2);

    theme_chamfer_add(widget->obj, THEME_CORNER_BOTTOM_RIGHT, 7);

    sys_slist_append(&widgets, &widget->node);
    caps_indicator_init();

    return 0;
}

lv_obj_t *zmk_widget_caps_indicator_obj(struct zmk_widget_caps_indicator *widget) {
    return widget->obj;
}
