/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Call these only from the display thread. */
void cat_layer(uint8_t layer);
void cat_locks(uint8_t indicators);
void cat_position(uint8_t position, bool pressed);
void cat_click(void);
void cat_scroll(bool up);
/* usage: keyboard-page HID usage, mods: HID modifier bits that go with it */
void cat_key(uint8_t usage, uint8_t mods, bool pressed);
