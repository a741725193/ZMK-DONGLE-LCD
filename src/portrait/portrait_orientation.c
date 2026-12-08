/* SPDX-License-Identifier: MIT
 *
 * The external prospector_adapter module forces a 90/270 degree rotation at
 * SYS_INIT(APPLICATION, 60), which turns the native 240x280 ST7789 panel into
 * a 280x240 landscape display. For the portrait UI we set the orientation back
 * to normal after that init (priority 61), so LVGL sees the native 240x280
 * resolution.
 */
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/init.h>

static int portrait_orientation_init(void) {
    const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
    if (!device_is_ready(display)) {
        return -ENODEV;
    }
#ifdef CONFIG_ZMK_DONGLE_LCD_PORTRAIT_180
    return display_set_orientation(display, DISPLAY_ORIENTATION_ROTATED_180);
#else
    return display_set_orientation(display, DISPLAY_ORIENTATION_NORMAL);
#endif
}

SYS_INIT(portrait_orientation_init, APPLICATION, 61);
