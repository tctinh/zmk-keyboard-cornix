/*
 * SPDX-License-Identifier: MIT
 *
 * Passes ZMK events to the cat scenes. Events arrive on other threads, so they
 * are queued here and handled on the display thread, where LVGL may be used.
 */
#include <stdlib.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/init.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>

#include <zmk/display.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/hid_indicators_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/hid_indicators.h>
#include <zmk/keymap.h>

#include "cat_scenes.h"
#include "cornix_os.h"
#include "modifier_symbols.h"

/* The otherwise unused Compose light: the computer is a Mac. See tools/cornix-lang. */
#define MAC BIT(3)

enum cat_event_type { CAT_LAYER, CAT_LOCKS, CAT_POSITION, CAT_KEY, CAT_CLICK, CAT_SCROLL };

struct cat_event {
    uint8_t type;
    uint8_t code;
    uint8_t mods;
    bool pressed;
};

K_MSGQ_DEFINE(cat_events, sizeof(struct cat_event), 32, 1);

static atomic_t cpu_temperature; /* of the computer on USB, 0 when not known */

/* For a keymap without the Mac switch. */
bool __weak cornix_os_is_mac(void) { return false; }

#define BATTERY_LOW 20
static uint8_t batteries[2]; /* percent, 0 when not known */

static bool battery_low(void) {
    for (int i = 0; i < ARRAY_SIZE(batteries); i++) {
        if (batteries[i] && batteries[i] < BATTERY_LOW) {
            return true;
        }
    }
    return false;
}

static void cat_work_cb(struct k_work *work) {
    struct cat_event e;
    while (k_msgq_get(&cat_events, &e, K_NO_WAIT) == 0) {
        switch (e.type) {
        case CAT_LAYER:
            cat_layer(e.code);
            break;
        case CAT_LOCKS:
            cat_locks(e.code);
            break;
        case CAT_POSITION:
            cat_position(e.code, e.pressed);
            break;
        case CAT_KEY:
            cat_key(e.code, e.mods, e.pressed);
            break;
        case CAT_CLICK:
            cat_click();
            break;
        case CAT_SCROLL:
            cat_scroll(e.pressed);
            break;
        }
    }
    /* Ends on the right scene even if a burst of keys overflowed the queue. */
    cat_layer(zmk_keymap_highest_layer_active());
    /* Lights set before the screen was ready did not raise an event here. */
    const zmk_hid_indicators_t lights = zmk_hid_indicators_get_current_profile();
    cat_locks(lights);
    modifier_symbols_set(lights & MAC || cornix_os_is_mac());
    cat_sleepy(battery_low());
    /* It would be the wrong computer's while typing over Bluetooth. */
    cat_temperature(zmk_endpoint_get_selected().transport == ZMK_TRANSPORT_USB
                        ? atomic_get(&cpu_temperature)
                        : 0);
}

K_WORK_DEFINE(cat_work, cat_work_cb);

static void cat_send(const struct cat_event *e) {
    k_msgq_put(&cat_events, e, K_NO_WAIT);
    k_work_submit_to_queue(zmk_display_work_q(), &cat_work);
}

/* Mouse buttons and scrolling only show up as input events. */
static void cat_input(struct input_event *event, void *user_data) {
    if (event->type == INPUT_EV_KEY && event->value && event->code >= INPUT_BTN_0 &&
        event->code <= INPUT_BTN_2 && zmk_display_is_initialized()) {
        cat_send(&(struct cat_event){.type = CAT_CLICK});
    } else if (event->type == INPUT_EV_REL && event->code == INPUT_REL_WHEEL && event->value &&
               zmk_display_is_initialized()) {
        /* Scrolling reports many times a second; the animation needs far fewer. */
        static uint32_t last;
        const uint32_t now = k_uptime_get_32();
        if (now - last >= 50) {
            last = now;
            cat_send(&(struct cat_event){.type = CAT_SCROLL, .pressed = event->value > 0});
        }
    }
}

INPUT_CALLBACK_DEFINE(NULL, cat_input, NULL);

static int cat_listener(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *key = as_zmk_keycode_state_changed(eh);
    const struct zmk_position_state_changed *pos = as_zmk_position_state_changed(eh);
    const struct zmk_hid_indicators_changed *ind = as_zmk_hid_indicators_changed(eh);
    const struct zmk_peripheral_battery_state_changed *battery =
        as_zmk_peripheral_battery_state_changed(eh);
    struct cat_event e = {0};

    if (battery) { /* kept even while the screen is still starting */
        if (battery->source < ARRAY_SIZE(batteries)) {
            batteries[battery->source] = battery->state_of_charge;
        }
        if (zmk_display_is_initialized()) {
            k_work_submit_to_queue(zmk_display_work_q(), &cat_work);
        }
        return ZMK_EV_EVENT_BUBBLE;
    }
    if (!zmk_display_is_initialized()) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    if (key) {
        if (key->usage_page != HID_USAGE_KEY || key->keycode > UINT8_MAX) {
            return ZMK_EV_EVENT_BUBBLE;
        }
        e = (struct cat_event){.type = CAT_KEY,
                               .code = key->keycode,
                               .mods = key->implicit_modifiers | key->explicit_modifiers,
                               .pressed = key->state};
    } else if (pos) {
        e = (struct cat_event){
            .type = CAT_POSITION, .code = pos->position, .pressed = pos->state};
    } else if (ind) {
        e = (struct cat_event){.type = CAT_LOCKS, .code = ind->indicators};
    } else {
        e = (struct cat_event){.type = CAT_LAYER, .code = zmk_keymap_highest_layer_active()};
    }
    cat_send(&e);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(dongle_cat, cat_listener);
ZMK_SUBSCRIPTION(dongle_cat, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(dongle_cat, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(dongle_cat, zmk_keycode_state_changed);
ZMK_SUBSCRIPTION(dongle_cat, zmk_position_state_changed);
ZMK_SUBSCRIPTION(dongle_cat, zmk_hid_indicators_changed);
ZMK_SUBSCRIPTION(dongle_cat, zmk_peripheral_battery_state_changed);

/* ---- CPU temperature, over the USB serial port that ZMK Studio would use ---- */

#if DT_HAS_CHOSEN(zmk_studio_rpc_uart) && !IS_ENABLED(CONFIG_ZMK_STUDIO)

#define TEMPERATURE_EXPIRES K_SECONDS(30)

static void set_temperature(int celsius) {
    if (atomic_set(&cpu_temperature, celsius) != celsius && zmk_display_is_initialized()) {
        k_work_submit_to_queue(zmk_display_work_q(), &cat_work);
    }
}

static void temperature_expired(struct k_work *work) { set_temperature(0); }

static K_WORK_DELAYABLE_DEFINE(temperature_expiry, temperature_expired);

/* Lines look like "cpu 56". Anything else is ignored. */
static void serial_char(char c) {
    static char line[12];
    static uint8_t length;

    if (c != '\n') {
        if (length < sizeof(line)) { /* a line that fills the buffer is too long */
            line[length++] = c;
        }
        return;
    }
    if (length < sizeof(line)) {
        line[length] = 0;
        const int celsius = strncmp(line, "cpu ", 4) ? 0 : atoi(line + 4);
        if (celsius > 0 && celsius < 150) {
            set_temperature(celsius);
            k_work_reschedule(&temperature_expiry, TEMPERATURE_EXPIRES);
        }
    }
    length = 0;
}

static void serial_cb(const struct device *dev, void *user_data) {
    uint8_t data[16];
    int count;

    while (uart_irq_update(dev) && uart_irq_rx_ready(dev) &&
           (count = uart_fifo_read(dev, data, sizeof(data))) > 0) {
        for (int i = 0; i < count; i++) {
            serial_char(data[i]);
        }
    }
}

static int serial_init(void) {
    const struct device *const dev = DEVICE_DT_GET(DT_CHOSEN(zmk_studio_rpc_uart));
    if (!device_is_ready(dev)) {
        return -ENODEV;
    }
    uart_irq_callback_user_data_set(dev, serial_cb, NULL);
    uart_irq_rx_enable(dev);
    return 0;
}

SYS_INIT(serial_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

#endif
