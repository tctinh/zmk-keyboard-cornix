/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>

/* Show Super and Alt the way a Mac writes them, or the way Linux does. Call it only
 * from the display thread. */
void modifier_symbols_set(bool mac);
