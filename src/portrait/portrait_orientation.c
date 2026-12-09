/* SPDX-License-Identifier: MIT
 *
 * The external prospector_adapter module rotates the native 240x280 ST7789 to
 * 280x240 landscape from its own SYS_INIT (APPLICATION, 60). To get a 240x280
 * portrait UI we override that module's `disp_set_orientation()` symbol with
 * the app's definition (the build already links with
 * -Wl,--allow-multiple-definition). The module's SYS_INIT still calls it, so
 * the orientation is applied at the same point as before, just to NORMAL
 * instead of ROTATED_270.
 */
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>

/* Diagnostic: 1 = keep the module's ROTATED_270 orientation. */
#define DIAG_NO_ORIENTATION 0

int disp_set_orientation(void) {
    const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
    if (!device_is_ready(display)) {
        return -EIO;
    }
#if DIAG_NO_ORIENTATION
    return display_set_orientation(display, DISPLAY_ORIENTATION_ROTATED_270);
#elif defined(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_180)
    return display_set_orientation(display, DISPLAY_ORIENTATION_ROTATED_180);
#else
    return display_set_orientation(display, DISPLAY_ORIENTATION_NORMAL);
#endif
}
