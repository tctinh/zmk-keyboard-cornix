/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>
#include <string.h>

#include "cornix_os.h"

/*
 * Every system asks a new USB device for its texts in its own way, which shows in the
 * lengths it asks for. The rules come from QMK's OS detection (quantum/os_detection.c),
 * and were found by trying many computers.
 */
struct os_guess {
    uint8_t count, len_02, len_04, len_ff;
    enum cornix_os os;
};

static inline void os_guess_reset(struct os_guess *g) { memset(g, 0, sizeof(*g)); }

/* setup: the 8 bytes of a USB setup packet */
static inline void os_guess_request(struct os_guess *g, const uint8_t setup[8]) {
    const uint16_t len = setup[6] | setup[7] << 8;

    if (setup[0] != 0x80 || setup[1] != 6 || setup[3] != 3 || g->count == UINT8_MAX) {
        return; /* not a question for a text */
    }
    if (setup[2] == 0xee) {
        g->os = OS_WINDOWS; /* only Windows asks for Microsoft's own text */
        g->count = UINT8_MAX;
        return;
    }
    g->count++;
    g->len_02 += len == 0x02;
    g->len_04 += len == 0x04;
    g->len_ff += len == 0xff;
    if (g->count < 3) {
        return;
    }
    if (g->len_ff >= 2 && g->len_04 >= 1 && g->len_02 < 2) {
        g->os = OS_WINDOWS;
    } else if (g->count == g->len_ff) {
        g->os = OS_LINUX;
    } else if (g->count >= 5 && len == 0xff && g->len_02 >= 2) {
        g->os = OS_MAC;
    } else if (g->count == 4 && g->len_ff == 0 && g->len_02 == 2) {
        g->os = OS_MAC; /* iPad and iPhone */
    }
}
