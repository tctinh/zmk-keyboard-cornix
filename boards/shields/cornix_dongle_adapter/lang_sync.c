/*
 * SPDX-License-Identifier: MIT
 *
 * ZMK tells the halves about the lock lights only when they change. A half that
 * connects later, or wakes up, would not know the language. Its battery report is
 * the sign that it is there, so repeat the lights then.
 *
 * Mouse mode travels along in a bit that computers do not use. The linker sends ZMK's
 * own messages through here as well, so that the bit is in all of them: see
 * CMakeLists.txt.
 */
#include <zephyr/kernel.h>

#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/hid_indicators.h>
#include <zmk/keymap.h>
#include <zmk/split/central.h>

#define MOUSE_LAYER 5        /* as in cornix.keymap */
#define COMPUTER_BITS 0x1f
#define MOUSE_MODE BIT(5) /* as in lang_light.c */

int __real_zmk_split_central_update_hid_indicator(zmk_hid_indicators_t indicators);

static bool mouse_mode;

/* In dongle_cat.c, which needs the screen. */
uint8_t __weak cornix_add_serial_language(uint8_t lights) { return lights; }

int __wrap_zmk_split_central_update_hid_indicator(zmk_hid_indicators_t indicators) {
    const uint8_t lights = cornix_add_serial_language(indicators) & COMPUTER_BITS;
    return __real_zmk_split_central_update_hid_indicator(lights | (mouse_mode ? MOUSE_MODE : 0));
}

static void lang_sync_cb(struct k_work *work) {
    __wrap_zmk_split_central_update_hid_indicator(zmk_hid_indicators_get_current_profile());
}

static K_WORK_DELAYABLE_DEFINE(lang_sync_work, lang_sync_cb);

void cornix_language_changed(void) { k_work_reschedule(&lang_sync_work, K_NO_WAIT); }

static int lang_sync_listener(const zmk_event_t *eh) {
    if (as_zmk_layer_state_changed(eh)) {
        /* Only when it stays on. While a key holds it, a light is of no use. */
        const bool now = zmk_keymap_layer_locked(MOUSE_LAYER);
        if (now != mouse_mode) {
            mouse_mode = now;
            k_work_reschedule(&lang_sync_work, K_NO_WAIT);
        }
        return ZMK_EV_EVENT_BUBBLE;
    }
    /* Leave time for the connection to finish setting up. */
    k_work_reschedule(&lang_sync_work, K_MSEC(1500));
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(lang_sync, lang_sync_listener);
ZMK_SUBSCRIPTION(lang_sync, zmk_peripheral_battery_state_changed);
ZMK_SUBSCRIPTION(lang_sync, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(lang_sync, zmk_endpoint_changed);
