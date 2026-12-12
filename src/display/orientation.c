/*
 * ZMK-DONGLE-LCD - native 240x280 panel orientation
 *
 * SPDX-License-Identifier: MIT
 *
 * ZMK calls disp_set_orientation() before LVGL creates the display. The panel
 * is used at its native 240x280 orientation, so this must be set on the first
 * call: changing it later leaves LVGL drawing landscape-sized areas into a
 * portrait panel.
 */
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>

int disp_set_orientation(void)
{
    const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

    if (!device_is_ready(display)) {
        return -EIO;
    }

    return display_set_orientation(display, DISPLAY_ORIENTATION_NORMAL);
}
