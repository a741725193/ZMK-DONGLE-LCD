/* SPDX-License-Identifier: MIT
 *
 * Second CDC ACM link for PC stats. Parsing happens in the UART ISR: a frame
 * is 8..72 bytes at 1-2 Hz, so no extra thread or stack is needed. The UI polls
 * the latest state from the LVGL thread.
 */
#include "hud_link.h"

#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#if IS_ENABLED(CONFIG_ZMK_USB)
#include <zmk/usb.h>
#endif

#if IS_ENABLED(CONFIG_ZMK_HUD_LINK)

#if !DT_HAS_CHOSEN(zmk_hud_uart)
#error "CONFIG_ZMK_HUD_LINK requires chosen { zmk,hud-uart = &...; }"
#endif

#define HUD_MAGIC 0xA5
#define HUD_VERSION 1
#define HUD_MSG_STATE 0x01
#define HUD_MSG_HELLO 0x02
#define HUD_MAX_PAYLOAD 64
#define HUD_FRAME_MAX (6 + HUD_MAX_PAYLOAD + 2)
#define HUD_STATE_PAYLOAD_SIZE 37

static const struct device *const hud_uart = DEVICE_DT_GET(DT_CHOSEN(zmk_hud_uart));

static struct zmk_hud_pc_state hud_state;
static struct k_spinlock hud_lock;

static uint8_t rx_frame[HUD_FRAME_MAX];
static uint16_t rx_len;
static uint16_t rx_need;
static uint16_t rx_payload_len;

static uint16_t crc16(const uint8_t *data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void reset_parser(void) {
    rx_len = 0;
    rx_need = 0;
    rx_payload_len = 0;
}

static void handle_state(const uint8_t *p, uint16_t len) {
    if (len < HUD_STATE_PAYLOAD_SIZE) {
        return;
    }

    struct zmk_hud_pc_state next = {0};
    next.flags = p[0];
    next.cpu_pct = p[1];
    next.cpu_temp_c = (int8_t)p[2];
    next.gpu_pct = p[3];
    next.gpu_temp_c = (int8_t)p[4];
    next.mem_pct = p[5];
    next.mem_used_mb = read_le32(&p[7]);
    next.mem_total_mb = read_le32(&p[11]);
    next.token_total = read_le32(&p[15]);
    next.token_input = read_le32(&p[19]);
    next.token_output = read_le32(&p[23]);
    next.token_cache = read_le32(&p[27]);
    next.token_cost_cent = read_le32(&p[31]);
    next.token_sources = p[35];
    next.token_mode = p[36];
    next.last_rx_ms = k_uptime_get_32();
    next.linked = true;

    k_spinlock_key_t key = k_spin_lock(&hud_lock);
    hud_state = next;
    k_spin_unlock(&hud_lock, key);
}

static void feed_byte(uint8_t b) {
    if (rx_len == 0 && b != HUD_MAGIC) {
        return;
    }

    if (rx_len >= sizeof(rx_frame)) {
        reset_parser();
        return;
    }

    rx_frame[rx_len++] = b;

    if (rx_len == 6) {
        rx_payload_len = (uint16_t)rx_frame[4] | ((uint16_t)rx_frame[5] << 8);
        if (rx_payload_len > HUD_MAX_PAYLOAD) {
            reset_parser();
            return;
        }
        rx_need = (uint16_t)(6 + rx_payload_len + 2);
    }

    if (rx_need == 0 || rx_len != rx_need) {
        return;
    }

    uint16_t expected = (uint16_t)rx_frame[6 + rx_payload_len] |
                        ((uint16_t)rx_frame[7 + rx_payload_len] << 8);
    uint16_t actual = crc16(&rx_frame[1], (size_t)(5 + rx_payload_len));
    if (rx_frame[1] == HUD_VERSION && expected == actual) {
        if (rx_frame[2] == HUD_MSG_STATE) {
            handle_state(&rx_frame[6], rx_payload_len);
        }
        /* HUD_MSG_HELLO from the host is currently unused. */
    }

    reset_parser();
}

static void hud_uart_isr(const struct device *dev, void *user_data) {
    ARG_UNUSED(user_data);

    if (!uart_irq_update(dev)) {
        return;
    }

    while (uart_irq_rx_ready(dev)) {
        uint8_t buffer[32];
        int read = uart_fifo_read(dev, buffer, sizeof(buffer));
        if (read <= 0) {
            break;
        }

        for (int i = 0; i < read; i++) {
            feed_byte(buffer[i]);
        }
    }
}

static void build_frame(uint8_t type, const uint8_t *payload, uint16_t len, uint8_t *out,
                        uint16_t *out_len) {
    out[0] = HUD_MAGIC;
    out[1] = HUD_VERSION;
    out[2] = type;
    out[3] = 0;
    out[4] = (uint8_t)(len & 0xFF);
    out[5] = (uint8_t)(len >> 8);
    if (len > 0) {
        memcpy(&out[6], payload, len);
    }
    uint16_t crc = crc16(&out[1], (size_t)(5 + len));
    out[6 + len] = (uint8_t)(crc & 0xFF);
    out[7 + len] = (uint8_t)(crc >> 8);
    *out_len = (uint16_t)(6 + len + 2);
}

static void hello_work_handler(struct k_work *work) {
    ARG_UNUSED(work);

#if IS_ENABLED(CONFIG_ZMK_USB)
    if (zmk_usb_get_conn_state() != ZMK_USB_CONN_HID) {
        return;
    }
#endif

    static const uint8_t payload[4] = {HUD_VERSION, 1, 0, 0};
    uint8_t frame[6 + sizeof(payload) + 2];
    uint16_t len = 0;
    build_frame(HUD_MSG_HELLO, payload, sizeof(payload), frame, &len);

    /* Non-blocking: drop the HELLO if the CDC TX ring is full. */
    for (uint16_t i = 0; i < len; i++) {
        if (uart_fifo_fill(hud_uart, &frame[i], 1) != 1) {
            break;
        }
    }
}

K_WORK_DEFINE(hud_hello_work, hello_work_handler);

static void hello_timer_handler(struct k_timer *timer) {
    ARG_UNUSED(timer);
    k_work_submit(&hud_hello_work);
}

K_TIMER_DEFINE(hud_hello_timer, hello_timer_handler, NULL);

static int hud_link_init(void) {
    if (!device_is_ready(hud_uart)) {
        return -ENODEV;
    }

    reset_parser();
    uart_irq_callback_user_data_set(hud_uart, hud_uart_isr, NULL);
    uart_irq_rx_enable(hud_uart);
    k_timer_start(&hud_hello_timer, K_MSEC(500),
                  K_MSEC(CONFIG_ZMK_HUD_LINK_HELLO_INTERVAL_MS));
    return 0;
}

SYS_INIT(hud_link_init, APPLICATION, 95);

bool zmk_hud_link_get(struct zmk_hud_pc_state *out) {
    if (out == NULL) {
        return false;
    }

    k_spinlock_key_t key = k_spin_lock(&hud_lock);
    *out = hud_state;
    k_spin_unlock(&hud_lock, key);

    uint32_t age = k_uptime_get_32() - out->last_rx_ms;
    out->linked = out->last_rx_ms != 0 && age <= CONFIG_ZMK_HUD_LINK_TIMEOUT_MS;
    return out->last_rx_ms != 0;
}

#else /* CONFIG_ZMK_HUD_LINK */

bool zmk_hud_link_get(struct zmk_hud_pc_state *out) {
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
    }
    return false;
}

#endif
