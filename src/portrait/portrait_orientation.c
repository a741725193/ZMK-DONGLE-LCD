/* SPDX-License-Identifier: MIT
 *
 * The external prospector_adapter module rotates the native 240x280 ST7789 to
 * 280x240 landscape from its own SYS_INIT (APPLICATION, 60) by calling
 * disp_set_orientation(). We provide that symbol ourselves, so the module's
 * init applies the panel's native orientation instead.
 *
 * Changing the orientation later does not work: the driver keeps the flush
 * address window of the previous orientation, which shears the image
 * diagonally. The orientation has to be correct the first and only time.
 */
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>

int disp_set_orientation(void) {
    const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
    if (!device_is_ready(display)) {
        return -EIO;
    }
#if defined(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_180)
    return display_set_orientation(display, DISPLAY_ORIENTATION_ROTATED_180);
#else
    return display_set_orientation(display, DISPLAY_ORIENTATION_NORMAL);
#endif
}
