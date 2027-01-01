/*
 * SPDX-License-Identifier: MIT
 *
 * Number mode: a tap of the right NUM key locks NUM on, and this turns it off again
 * once the number is done. A layer key that is held down does not lock its layer,
 * so holding NUM is left alone.
 */
#include <zephyr/kernel.h>

#include <dt-bindings/zmk/hid_usage.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <dt-bindings/zmk/modifiers.h>

#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>

#define FIRST_KEY K_MSEC(1500) /* to start the number */
#define NEXT_KEY K_SECONDS(5)  /* to go on with it */

/* NUM and its copy for auto shift and mouse mode, as in cornix.keymap. */
static const uint8_t layers[] = {1, 6};

static bool on;
static bool typed; /* there is a digit already */

static bool locked(void) {
    for (int i = 0; i < ARRAY_SIZE(layers); i++) {
        if (zmk_keymap_layer_locked(layers[i])) {
            return true;
        }
    }
    return false;
}

static void stop(struct k_work *work) {
    for (int i = 0; i < ARRAY_SIZE(layers); i++) {
        if (zmk_keymap_layer_locked(layers[i])) {
            zmk_keymap_layer_deactivate(layers[i], true);
        }
    }
}

static K_WORK_DELAYABLE_DEFINE(stop_work, stop);

static bool part_of_number(const struct zmk_keycode_state_changed *key) {
    const bool shift =
        (key->implicit_modifiers | key->explicit_modifiers) & (MOD_LSFT | MOD_RSFT);

    if (key->usage_page != HID_USAGE_KEY) {
        return false;
    }
    if (key->keycode >= HID_USAGE_KEY_KEYBOARD_1_AND_EXCLAMATION &&
        key->keycode <= HID_USAGE_KEY_KEYBOARD_0_AND_RIGHT_PARENTHESIS && !shift) {
        typed = true;
        return true;
    }
    switch (key->keycode) {
    case HID_USAGE_KEY_KEYBOARD_DELETE_BACKSPACE:
        return true;
    case HID_USAGE_KEY_KEYBOARD_MINUS_AND_UNDERSCORE:
    case HID_USAGE_KEY_KEYBOARD_EQUAL_AND_PLUS:
        return typed; /* 1+2=3, but a lone = is just a symbol */
    case HID_USAGE_KEY_KEYBOARD_COMMA_AND_LESS_THAN:
    case HID_USAGE_KEY_KEYBOARD_PERIOD_AND_GREATER_THAN:
    case HID_USAGE_KEY_KEYBOARD_SLASH_AND_QUESTION_MARK:
        return typed && !shift;
    case HID_USAGE_KEY_KEYBOARD_8_AND_ASTERISK:
        return typed; /* with Shift, or it would have been a digit */
    }
    return false;
}

static int number_mode_listener(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *key = as_zmk_keycode_state_changed(eh);

    if (!key) { /* a layer changed */
        const bool now = locked();
        if (now && !on) {
            typed = false;
            k_work_reschedule(&stop_work, FIRST_KEY);
        } else if (!now) {
            k_work_cancel_delayable(&stop_work);
        }
        on = now;
    } else if (on && key->state && !is_mod(key->usage_page, key->keycode)) {
        if (part_of_number(key)) {
            k_work_reschedule(&stop_work, NEXT_KEY);
        } else {
            stop(NULL);
        }
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(number_mode, number_mode_listener);
ZMK_SUBSCRIPTION(number_mode, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(number_mode, zmk_keycode_state_changed);
