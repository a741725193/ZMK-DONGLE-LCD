/*
 * Minimal compatibility header for the ported layout renderers.
 *
 * The original file lives in the kbladewht hardware module. ZMK-DONGLE-LCD
 * only needs the subset of the layout enum/data consumed by the themes that
 * are ported here; keep the field names/types compatible.
 */
#pragma once

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PROSPECTOR_LAYOUT_CLASSIC = 0,
    PROSPECTOR_LAYOUT_FIELD,
    PROSPECTOR_LAYOUT_OPERATOR,
    PROSPECTOR_LAYOUT_RADII,
    PROSPECTOR_LAYOUT_YADS2,
    PROSPECTOR_LAYOUT_INDUSTRIAL,
} prospector_layout_t;

struct prospector_keyboard_data {
    uint8_t active_layer;
    char current_layer_name[8];
    uint8_t modifier_flags;
    uint8_t wpm_value;
    uint8_t battery_level;
    uint8_t peripheral_battery[3];
    uint8_t profile_slot;
    uint8_t connection_count;
    uint8_t indicator_flags;
    bool ble_connected;
    bool ble_bonded;
    bool usb_connected;

    char keyboard_name[24];
    uint8_t layer_count;
    char layer_names[10][8];
    int8_t peripheral_rssi[3];

    bool has_dynamic_data;
    bool has_static_data;
};

#ifdef __cplusplus
}
#endif
