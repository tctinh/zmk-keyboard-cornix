/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Call these only from the display thread. */
void cat_layer(uint8_t layer);
/* Lock lights from the computer. Bit 4, the otherwise unused Kana light, means
 * Vietnamese input is on: see tools/cornix-lang. */
void cat_locks(uint8_t indicators);
/* CPU temperature in degrees Celsius, or 0 to hide the thermometer. */
void cat_temperature(int celsius);
/* A half needs charging. */
void cat_sleepy(bool now);
/* Name of the system in use, for the screen of the control desk on SYS. */
void cat_os(const char *name);
void cat_position(uint8_t position, bool pressed);
void cat_click(void);
void cat_scroll(bool up);
/* usage: keyboard-page HID usage, mods: HID modifier bits that go with it */
void cat_key(uint8_t usage, uint8_t mods, bool pressed);
/* Name of a command that is sent, such as COPY. At most 8 letters. */
void cat_command(const char *name);
