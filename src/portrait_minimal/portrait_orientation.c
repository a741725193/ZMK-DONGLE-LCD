/* SPDX-License-Identifier: MIT
 *
 * Minimal portrait bring-up: force the ST7789 into its native 240x280
 * orientation before LVGL creates the display.
 *
 * The external prospector_adapter module defines the same
 * disp_set_orientation() symbol and calls it from SYS_INIT(APPLICATION, 60).
 * With -Wl,--allow-multiple-definition the app object is linked ahead of the
 * module, so the module's early init applies this definition instead of its
 * ROTATED_270 landscape orientation.
 *
 * Orientation must be correct on the first call. Changing it after LVGL has
 * created a 280x240 display leaves LVGL drawing landscape-sized areas into a
 * portrait panel, which shows up as a sheared/garbled image.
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

#ifdef CONFIG_ZMK_DONGLE_LCD_PORTRAIT_MINIMAL_180
    return display_set_orientation(display, DISPLAY_ORIENTATION_ROTATED_180);
#else
    return display_set_orientation(display, DISPLAY_ORIENTATION_NORMAL);
#endif
}
