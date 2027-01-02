/* SPDX-License-Identifier: MIT */
#pragma once
#include "cornix_os.h"

/* Show Super and Alt the way this system writes them. Call it only from the display
 * thread. */
void modifier_symbols_set(enum cornix_os os);
void modifier_symbols_refresh(void);
