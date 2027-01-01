/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Call these only from the display thread. */
void cat_layer(uint8_t layer);
void cat_locks(uint8_t indicators);
void cat_position(uint8_t position, bool pressed);
/* usage: keyboard-page HID usage */
void cat_key(uint8_t usage, bool shift, bool pressed);
