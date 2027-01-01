/*
 * SPDX-License-Identifier: MIT
 *
 * Shows the input language on the two RGB lights of a Cornix half: red for
 * Vietnamese, blue for US. To save the battery it only flashes, when the language
 * changes and when typing starts again after a break, and the lights have no
 * power in between.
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

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define STRIP DT_NODELABEL(lang_strip)
#define LEDS DT_PROP(STRIP, chain_length)
#define VIETNAMESE BIT(4) /* the Kana light, set by tools/cornix-lang */
#define BRIGHTNESS 24     /* of 255 */
#define SETTLE_MS 50      /* power on until the lights accept a colour */
#define CHANGE_MS 1200
#define REMINDER_MS 500

static const struct device *const strip = DEVICE_DT_GET(STRIP);
static const struct gpio_dt_spec power = GPIO_DT_SPEC_GET(DT_NODELABEL(lang_power), control_gpios);

static enum { UNKNOWN, US, VI } language;
static enum { OFF, STARTING, LIT } phase;
static int show_ms;

static void light_cb(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(light_work, light_cb);

static void light_cb(struct k_work *work) {
    struct led_rgb colors[LEDS] = {0};

    if (phase == STARTING) {
        for (int i = 0; i < LEDS; i++) {
            colors[i].r = language == VI ? BRIGHTNESS : 0;
            colors[i].b = language == US ? BRIGHTNESS : 0;
        }
        if (led_strip_update_rgb(strip, colors, LEDS) < 0) {
            LOG_WRN("Could not set the language light");
        }
        phase = LIT;
        k_work_reschedule(&light_work, K_MSEC(show_ms));
    } else if (phase == LIT) {
        led_strip_update_rgb(strip, colors, LEDS);
        gpio_pin_set_dt(&power, 0);
        phase = OFF;
    }
}

static void flash(int ms) {
    if (language == UNKNOWN || !device_is_ready(strip)) {
        return;
    }
    gpio_pin_set_dt(&power, 1);
    /* Already lit: the colour can change at once. */
    const int wait = phase == LIT ? 0 : SETTLE_MS;
    show_ms = ms;
    phase = STARTING;
    k_work_reschedule(&light_work, K_MSEC(wait));
}

static int lang_light_listener(const zmk_event_t *eh) {
    const struct zmk_hid_indicators_changed *lights = as_zmk_hid_indicators_changed(eh);
    const struct zmk_activity_state_changed *activity = as_zmk_activity_state_changed(eh);

    if (lights) {
        const int now = lights->indicators & VIETNAMESE ? VI : US;
        if (now != language) {
            language = now;
            flash(CHANGE_MS);
        }
    } else if (activity && activity->state == ZMK_ACTIVITY_ACTIVE) {
        flash(REMINDER_MS);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(lang_light, lang_light_listener);
ZMK_SUBSCRIPTION(lang_light, zmk_hid_indicators_changed);
ZMK_SUBSCRIPTION(lang_light, zmk_activity_state_changed);

static int lang_light_init(void) { return gpio_pin_configure_dt(&power, GPIO_OUTPUT_INACTIVE); }

SYS_INIT(lang_light_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
