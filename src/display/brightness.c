/*
 * ZMK-DONGLE-LCD - ST7789 backlight brightness
 *
 * SPDX-License-Identifier: MIT
 *
 * The dongle uses a fixed brightness from Kconfig. There is no ambient light
 * sensor and no touch UI on this board, so the ALS / idle backlight logic from
 * the Prospector module is intentionally not vendored. Idle blanking is
 * handled by src/display_idle.c.
 */
#include <zephyr/device.h>
#include <zephyr/drivers/led.h>
#include <zephyr/kernel.h>

#include "brightness.h"

static const struct device *pwm_leds_dev = DEVICE_DT_GET_ONE(pwm_leds);
#define DISP_BL DT_NODE_CHILD_IDX(DT_NODELABEL(disp_bl))

static uint8_t current_brightness = CONFIG_ZMK_DONGLE_LCD_BRIGHTNESS;

bool prospector_brightness_get_auto(void) { return false; }

uint8_t prospector_brightness_get_manual(void) { return current_brightness; }

void prospector_brightness_set_manual(uint8_t level) {
    if (level < 1) {
        level = 1;
    } else if (level > 100) {
        level = 100;
    }

    current_brightness = level;

    if (device_is_ready(pwm_leds_dev)) {
        led_set_brightness(pwm_leds_dev, DISP_BL, current_brightness);
    }
}

void prospector_brightness_set_auto(bool enabled) { ARG_UNUSED(enabled); }

static int init_fixed_brightness(void) {
    current_brightness = CONFIG_ZMK_DONGLE_LCD_BRIGHTNESS;

    if (!device_is_ready(pwm_leds_dev)) {
        return -ENODEV;
    }

    led_set_brightness(pwm_leds_dev, DISP_BL, current_brightness);

    return 0;
}

SYS_INIT(init_fixed_brightness, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
