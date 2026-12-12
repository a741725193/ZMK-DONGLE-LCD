/*
 * ZMK-DONGLE-LCD - idle display blanking
 *
 * The dongle is the split central and has no local keys. Keep an independent
 * idle timer and reset it from every kind of input the keyboard can produce:
 *   - ZMK position events (split keyboard keys, including layer keys)
 *   - Zephyr input events (trackball, touchpad, pointer buttons)
 *   - ZMK sensor events (encoder)
 *
 * After CONFIG_ZMK_DONGLE_LCD_IDLE_TIMEOUT_MS without activity the panel is
 * blanked (ST7789 DISP_OFF) and the backlight is turned off. The next activity
 * turns the panel and the backlight back on.
 *
 * display_blanking_on() sends DISP_OFF, so the static image is not left driven
 * for hours, which also reduces the risk of LCD image sticking. The blank /
 * unblank work runs on the ZMK display work queue so it is serialized with
 * the LVGL flush path on the same SPI bus.
 */
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/drivers/led.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>

#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/sensor_event.h>

#include "battery_rgb.h"

static const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
static const struct device *pwm_leds = DEVICE_DT_GET_ONE(pwm_leds);
#define DISP_BL DT_NODE_CHILD_IDX(DT_NODELABEL(disp_bl))

#ifndef CONFIG_PROSPECTOR_FIXED_BRIGHTNESS
#define CONFIG_PROSPECTOR_FIXED_BRIGHTNESS 100
#endif

static atomic_t screen_off;

static void idle_work_cb(struct k_work *work);
static void blank_work_cb(struct k_work *work);
static void wake_work_cb(struct k_work *work);

K_WORK_DELAYABLE_DEFINE(idle_work, idle_work_cb);
K_WORK_DEFINE(blank_work, blank_work_cb);
K_WORK_DEFINE(wake_work, wake_work_cb);

static void submit_to_display_queue(struct k_work *work) {
    struct k_work_q *queue = zmk_display_work_q();

    if (queue != NULL) {
        k_work_submit_to_queue(queue, work);
    } else {
        k_work_submit(work);
    }
}

static void idle_work_cb(struct k_work *work) {
    ARG_UNUSED(work);

    if (!atomic_cas(&screen_off, 0, 1)) {
        return;
    }

    submit_to_display_queue(&blank_work);
}

static void blank_work_cb(struct k_work *work) {
    ARG_UNUSED(work);

    if (!atomic_get(&screen_off)) {
        return;
    }

    if (device_is_ready(pwm_leds)) {
        led_set_brightness(pwm_leds, DISP_BL, 0);
    }
    if (device_is_ready(display)) {
        display_blanking_on(display);
    }

    /* The RGB indicator follows the screen: off while the panel is blanked. */
    zmk_battery_rgb_set_suspended(true);
}

static void wake_work_cb(struct k_work *work) {
    ARG_UNUSED(work);

    if (!atomic_get(&screen_off)) {
        return;
    }

    atomic_clear(&screen_off);

    if (device_is_ready(display)) {
        display_blanking_off(display);
    }
    if (device_is_ready(pwm_leds)) {
        led_set_brightness(pwm_leds, DISP_BL,
                           CONFIG_PROSPECTOR_FIXED_BRIGHTNESS);
    }

    /* Bring the RGB indicator back with the screen. */
    zmk_battery_rgb_set_suspended(false);
}

static void note_activity(void) {
    k_work_reschedule(&idle_work,
                      K_MSEC(CONFIG_ZMK_DONGLE_LCD_IDLE_TIMEOUT_MS));

    if (atomic_get(&screen_off)) {
        submit_to_display_queue(&wake_work);
    }
}

static void input_activity_cb(struct input_event *ev, void *user_data) {
    ARG_UNUSED(ev);
    ARG_UNUSED(user_data);
    note_activity();
}

INPUT_CALLBACK_DEFINE(NULL, input_activity_cb, NULL);

static int position_activity_cb(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    note_activity();
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(display_idle_position, position_activity_cb);
ZMK_SUBSCRIPTION(display_idle_position, zmk_position_state_changed);

static int sensor_activity_cb(const zmk_event_t *eh) {
    ARG_UNUSED(eh);
    note_activity();
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(display_idle_sensor, sensor_activity_cb);
ZMK_SUBSCRIPTION(display_idle_sensor, zmk_sensor_event);

static int display_idle_init(void) {
    atomic_clear(&screen_off);
    k_work_reschedule(&idle_work,
                      K_MSEC(CONFIG_ZMK_DONGLE_LCD_IDLE_TIMEOUT_MS));
    return 0;
}

SYS_INIT(display_idle_init, APPLICATION, 99);
