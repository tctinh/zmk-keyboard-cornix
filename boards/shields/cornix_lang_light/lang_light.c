/*
 * SPDX-License-Identifier: MIT
 *
 * The two RGB lights of a Cornix half, for what goes wrong unnoticed:
 *
 *   red, blue  the input language is Vietnamese or US: when it changes, and when
 *              typing starts again after a break
 *   green      right half, every 3 seconds: mouse mode is on
 *   white      left half, every 3 seconds: Caps Lock is on
 *   purple     three blinks: this half lost the dongle
 *
 * To save the battery the lights only flash, and have no power in between.
 */
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/activity.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/hid_indicators_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define STRIP DT_NODELABEL(lang_strip)
#define LEDS DT_PROP(STRIP, chain_length)
#define CAPS_LOCK BIT(1)
#define VIETNAMESE BIT(4) /* the Kana light, set by tools/cornix-lang */
#define MOUSE_MODE BIT(5) /* added by the dongle, see lang_sync.c */
/* The mode that each half shows. */
#define MODE (IS_ENABLED(CONFIG_BOARD_CORNIX_RIGHT) ? MOUSE_MODE : CAPS_LOCK)

#define BRIGHTNESS 24 /* of 255 */
#define SETTLE_MS 50  /* power on until the lights accept a colour */
#define GAP_MS 200    /* dark between two flashes */
#define CHANGE_MS 1200
#define REMINDER_MS 500
#define BLINK_MS 150
#define PULSE_MS 120
#define PULSE_EVERY_MS 3000
#define PULSE_REST_MS (5 * 60 * 1000) /* without typing on this half */
#define LOST_BLINKS 3

static const struct device *const strip = DEVICE_DT_GET(STRIP);
static const struct gpio_dt_spec power = GPIO_DT_SPEC_GET(DT_NODELABEL(lang_power), control_gpios);

static enum { UNKNOWN, US, VI } language;
static enum { OFF, STARTING, LIT } phase;
static struct led_rgb color;
static int show_ms;

/* What is waiting to be shown, the most urgent first. */
static int lost_blinks;
static int language_ms;
static bool mode_on;
static int64_t next_pulse, rest_at;

static bool connected;

static void light_cb(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(light_work, light_cb);

static void paint(struct led_rgb c) {
    struct led_rgb colors[LEDS];
    for (int i = 0; i < LEDS; i++) {
        colors[i] = c;
    }
    if (led_strip_update_rgb(strip, colors, LEDS) < 0) {
        LOG_WRN("Could not set the lights");
    }
}

/* Takes the next flash. When there is none yet, comes back in time for the pulse. */
static bool pick(void) {
    const int64_t now = k_uptime_get();

    if (lost_blinks) {
        lost_blinks--;
        color = (struct led_rgb){.r = BRIGHTNESS, .b = BRIGHTNESS};
        show_ms = BLINK_MS;
        return true;
    }
    if (language_ms) {
        color = language == VI ? (struct led_rgb){.r = BRIGHTNESS}
                               : (struct led_rgb){.b = BRIGHTNESS};
        show_ms = language_ms;
        language_ms = 0;
        return true;
    }
    if (!mode_on || (zmk_activity_get_state() != ZMK_ACTIVITY_ACTIVE && now >= rest_at)) {
        return false;
    }
    if (now < next_pulse) {
        k_work_reschedule(&light_work, K_MSEC(next_pulse - now));
        return false;
    }
    next_pulse = now + PULSE_EVERY_MS;
    color = MODE == MOUSE_MODE
                ? (struct led_rgb){.g = BRIGHTNESS}
                : (struct led_rgb){.r = BRIGHTNESS, .g = BRIGHTNESS, .b = BRIGHTNESS};
    show_ms = PULSE_MS;
    return true;
}

static void light_cb(struct k_work *work) {
    switch (phase) {
    case OFF:
        if (pick()) {
            gpio_pin_set_dt(&power, 1);
            phase = STARTING;
            k_work_reschedule(&light_work, K_MSEC(SETTLE_MS));
        }
        break;
    case STARTING:
        paint(color);
        phase = LIT;
        k_work_reschedule(&light_work, K_MSEC(show_ms));
        break;
    case LIT:
        paint((struct led_rgb){0});
        gpio_pin_set_dt(&power, 0);
        phase = OFF;
        k_work_reschedule(&light_work, K_MSEC(GAP_MS));
        break;
    }
}

/* Something is waiting. A flash that is on now finishes first, and then looks again. */
static void wake(void) {
    if (phase == OFF && device_is_ready(strip)) {
        k_work_reschedule(&light_work, K_NO_WAIT);
    }
}

static int lang_light_listener(const zmk_event_t *eh) {
    const struct zmk_hid_indicators_changed *lights = as_zmk_hid_indicators_changed(eh);
    const struct zmk_activity_state_changed *activity = as_zmk_activity_state_changed(eh);
    const struct zmk_split_peripheral_status_changed *link =
        as_zmk_split_peripheral_status_changed(eh);

    if (lights) {
        const int now = lights->indicators & VIETNAMESE ? VI : US;
        const bool mode = lights->indicators & MODE;
        if (now != language) {
            language = now;
            language_ms = CHANGE_MS;
        }
        if (mode && !mode_on) {
            next_pulse = 0;
            rest_at = k_uptime_get() + PULSE_REST_MS;
        }
        mode_on = mode;
    } else if (activity) {
        rest_at = k_uptime_get() + PULSE_REST_MS;
        if (activity->state == ZMK_ACTIVITY_ACTIVE) {
            if (!connected) {
                lost_blinks = LOST_BLINKS;
            } else if (language != UNKNOWN) {
                language_ms = REMINDER_MS;
            }
        }
    } else if (link) {
        if (connected && !link->connected) {
            lost_blinks = LOST_BLINKS;
            mode_on = false; /* the dongle tells again */
            language_ms = 0;
        } else if (link->connected) {
            lost_blinks = 0;
        }
        connected = link->connected;
    }
    wake();
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(lang_light, lang_light_listener);
ZMK_SUBSCRIPTION(lang_light, zmk_hid_indicators_changed);
ZMK_SUBSCRIPTION(lang_light, zmk_activity_state_changed);
ZMK_SUBSCRIPTION(lang_light, zmk_split_peripheral_status_changed);

static int lang_light_init(void) { return gpio_pin_configure_dt(&power, GPIO_OUTPUT_INACTIVE); }

SYS_INIT(lang_light_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
