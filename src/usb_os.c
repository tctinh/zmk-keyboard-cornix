/*
 * SPDX-License-Identifier: MIT
 *
 * Recognises the system of the computer on USB. Zephyr has no hook for the requests it
 * answers itself, so the linker sends two of its calls through here: see CMakeLists.txt.
 */
#include <zephyr/kernel.h>
#include <zephyr/drivers/usb/usb_dc.h>
#include <zephyr/usb/usb_device.h>

#include "os_guess.h"

#define QUIET K_MSEC(1000) /* after the last question */

int __real_usb_dc_ep_read(const uint8_t ep, uint8_t *const data, const uint32_t max_len,
                          uint32_t *const read);
int __real_usb_enable(usb_dc_status_callback status_cb);

static struct os_guess guess;
static bool done; /* for this connection; later questions come from programs */
static usb_dc_status_callback zmk_status;

static void decide(struct k_work *work) {
    if (guess.os != OS_UNKNOWN) {
        done = true;
        cornix_os_detected(guess.os);
    }
}

static K_WORK_DELAYABLE_DEFINE(decide_work, decide);

int __wrap_usb_dc_ep_read(const uint8_t ep, uint8_t *const data, const uint32_t max_len,
                          uint32_t *const read) {
    const int ret = __real_usb_dc_ep_read(ep, data, max_len, read);
    /* Only setup packets are read like this. */
    if (ret == 0 && ep == USB_CONTROL_EP_OUT && data && max_len == 8 && !read && !done) {
        os_guess_request(&guess, data);
        if (guess.os != OS_UNKNOWN) {
            k_work_reschedule(&decide_work, QUIET);
        }
    }
    return ret;
}

static void status(enum usb_dc_status_code code, const uint8_t *param) {
    if (code == USB_DC_RESET || code == USB_DC_DISCONNECTED) {
        k_work_cancel_delayable(&decide_work);
        os_guess_reset(&guess);
        done = false;
    }
    if (zmk_status) {
        zmk_status(code, param);
    }
}

int __wrap_usb_enable(usb_dc_status_callback status_cb) {
    zmk_status = status_cb;
    return __real_usb_enable(status);
}
