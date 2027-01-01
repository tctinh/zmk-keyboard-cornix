/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* These are saved, so they must keep their numbers. */
enum cornix_os { OS_UNKNOWN, OS_MAC, OS_WINDOWS, OS_LINUX };

/* The system of the computer being typed on, a Mac when that is not known. */
enum cornix_os cornix_os_current(void);

/* The computer on USB was recognised. */
void cornix_os_detected(enum cornix_os os);

/* Implemented by the screen: the system may be another one now. */
void cornix_os_changed(void);

/* The command (CMD_...) whose key is being sent right now, or 0. */
uint32_t cornix_os_command(void);
