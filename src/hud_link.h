/* SPDX-License-Identifier: MIT
 *
 * PC HUD link: second USB CDC ACM port on the dongle.
 *
 * The host sends 37-byte state frames; the dongle sends a HELLO frame every
 * CONFIG_ZMK_HUD_LINK_HELLO_INTERVAL_MS so the PC can find the right COM port
 * without writing to the ZMK Studio port.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* flags, mirrored by the C# host */
#define ZMK_HUD_PC_CPU_TEMP_VALID (1u << 0)
#define ZMK_HUD_PC_GPU_TEMP_VALID (1u << 1)
#define ZMK_HUD_PC_GPU_VALID (1u << 2)
#define ZMK_HUD_PC_MEM_VALID (1u << 3)
#define ZMK_HUD_PC_TOKEN_VALID (1u << 4)
#define ZMK_HUD_PC_CPU_VALID (1u << 5)

/* token_mode byte */
#define ZMK_HUD_COST_UNKNOWN 0
#define ZMK_HUD_COST_ACTUAL 1
#define ZMK_HUD_COST_ESTIMATED 2
#define ZMK_HUD_COST_PARTIAL 3
#define ZMK_HUD_COST_SUBSCRIPTION 4

struct zmk_hud_pc_state {
    uint8_t flags;
    uint8_t cpu_pct;
    int8_t cpu_temp_c;
    uint8_t gpu_pct;
    int8_t gpu_temp_c;
    uint8_t mem_pct;
    uint32_t mem_used_mb;
    uint32_t mem_total_mb;
    uint32_t token_total;
    uint32_t token_input;
    uint32_t token_output;
    uint32_t token_cache;
    uint32_t token_cost_cent;
    uint8_t token_sources;
    uint8_t token_mode;
    uint32_t last_rx_ms;
    bool linked;
};

/* Returns true after the first valid host frame. `out->linked` is true only
 * while the newest frame is younger than CONFIG_ZMK_HUD_LINK_TIMEOUT_MS. */
bool zmk_hud_link_get(struct zmk_hud_pc_state *out);
