/*
 * SPDX-License-Identifier: MIT
 *
 * ZMK tells the halves about the lock lights only when they change. A half that
 * connects later, or wakes up, would not know the language. Its battery report is
 * the sign that it is there, so repeat the lights then.
 */
#include <zephyr/kernel.h>

#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/hid_indicators.h>
#include <zmk/split/central.h>

static void lang_sync_cb(struct k_work *work) {
    zmk_split_central_update_hid_indicator(zmk_hid_indicators_get_current_profile());
}

static K_WORK_DELAYABLE_DEFINE(lang_sync_work, lang_sync_cb);

static int lang_sync_listener(const zmk_event_t *eh) {
    /* Leave time for the connection to finish setting up. */
    k_work_reschedule(&lang_sync_work, K_MSEC(1500));
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(lang_sync, lang_sync_listener);
ZMK_SUBSCRIPTION(lang_sync, zmk_peripheral_battery_state_changed);
