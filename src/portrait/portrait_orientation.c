/* SPDX-License-Identifier: MIT
 *
 * The external prospector_adapter module rotates the native 240x280 ST7789 to
 * 280x240 landscape from its own SYS_INIT (APPLICATION, 60). Re-apply the
 * native orientation afterwards so the 240x280 portrait UI lines up with the
 * panel.
 *
 * Done with a later SYS_INIT rather than by overriding the module's
 * disp_set_orientation() symbol: overriding relied on link order with
 * -Wl,--allow-multiple-definition, which silently picks whichever object the
 * linker sees first.
 */
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/init.h>

static int dongle_portrait_orientation_init(void) {
#if defined(CONFIG_ZMK_DONGLE_LCD_SKIP_ORIENTATION)
    return 0;
#else
    const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
    if (!device_is_ready(display)) {
        return -EIO;
    }
#if defined(CONFIG_ZMK_DONGLE_LCD_PORTRAIT_180)
    return display_set_orientation(display, DISPLAY_ORIENTATION_ROTATED_180);
#else
    return display_set_orientation(display, DISPLAY_ORIENTATION_NORMAL);
#endif
#endif
}

/* Priority must sit between the module's rotate (APPLICATION, 60) and ZMK's
 * own display init (APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY = 90):
 * ZMK reads display_get_capabilities() once when it creates the LVGL display,
 * and the driver swaps width/height for 90/270. Turning the panel back to
 * NORMAL after that point leaves LVGL drawing 280x240 into a 240x280 panel,
 * which shows up as a garbled screen. */
SYS_INIT(dongle_portrait_orientation_init, APPLICATION, 80);
