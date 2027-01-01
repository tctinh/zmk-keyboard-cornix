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

#include <dt-bindings/cornix/commands.h>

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

enum cat_event_type { CAT_LAYER, CAT_LOCKS, CAT_POSITION, CAT_KEY, CAT_CLICK, CAT_SCROLL, CAT_COMMAND };

struct cat_event {
    uint8_t type;
    uint8_t code;
    uint8_t mods;
    bool pressed;
};

K_MSGQ_DEFINE(cat_events, sizeof(struct cat_event), 32, 1);

static atomic_t cpu_temperature; /* of the computer on USB, 0 when not known */
static atomic_t serial_vietnamese; /* the same computer's language */

#define KANA_LIGHT BIT(4) /* Vietnamese, as in lang_light.c */

/* The lights of the computer in use. Windows may refuse to set the Kana light, so the
 * language can come over the serial port too. */
uint8_t cornix_add_serial_language(uint8_t lights) {
    const bool usb = zmk_endpoint_get_selected().transport == ZMK_TRANSPORT_USB;
    return usb && atomic_get(&serial_vietnamese) ? lights | KANA_LIGHT : lights;
}

/* For a keymap without commands. */
enum cornix_os __weak cornix_os_current(void) { return OS_LINUX; }
uint32_t __weak cornix_os_command(void) { return 0; }

static const char *const command_names[CMD_COUNT] = {
    [CMD_COPY] = "COPY",         [CMD_PASTE] = "PASTE",      [CMD_CUT] = "CUT",
    [CMD_UNDO] = "UNDO",         [CMD_REDO] = "REDO",        [CMD_SELECT_ALL] = "ALL",
    [CMD_COPY_TERM] = "COPY",    [CMD_PASTE_TERM] = "PASTE", [CMD_CLOSE_TAB] = "CLOSE",
    [CMD_ZOOM_IN] = "ZOOM +",    [CMD_ZOOM_OUT] = "ZOOM -",  [CMD_SHOT_AREA] = "SNIP",
    [CMD_SHOT_ALL] = "PRINT",    [CMD_CLOSE_WINDOW] = "QUIT", [CMD_LOCK] = "LOCK",
    [CMD_FILES] = "FILES",       [CMD_TASKS] = "TASKS",      [CMD_RENAME] = "RENAME",
    [CMD_LANGUAGE] = "LANG",     [CMD_TERMINAL] = "TERM",    [CMD_DESK_1] = "DESK 1",
    [CMD_DESK_2] = "DESK 2",     [CMD_DESK_3] = "DESK 3",    [CMD_DESK_4] = "DESK 4",
    [CMD_DESK_PREV] = "< DESK",  [CMD_DESK_NEXT] = "DESK >", [CMD_OVERVIEW] = "VIEW",
    [CMD_APP_1] = "APP 1",       [CMD_APP_2] = "APP 2",      [CMD_APP_3] = "APP 3",
    [CMD_APP_4] = "APP 4",       [CMD_APP_5] = "APP 5",      [CMD_APP_6] = "APP 6",
    [CMD_APP_7] = "APP 7",       [CMD_APP_8] = "APP 8"};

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
    static const char *const names[] = {
        [OS_UNKNOWN] = "", [OS_MAC] = "MAC", [OS_WINDOWS] = "WIN", [OS_LINUX] = "LINUX"};
    const enum cornix_os os = cornix_os_current();
    struct cat_event e;

    cat_os(names[os]);
    modifier_symbols_set(os);
    while (k_msgq_get(&cat_events, &e, K_NO_WAIT) == 0) {
        switch (e.type) {
        case CAT_LAYER:
            cat_layer(e.code);
            break;
        case CAT_LOCKS:
            cat_locks(cornix_add_serial_language(e.code));
            break;
        case CAT_POSITION:
            cat_position(e.code, e.pressed);
            break;
        case CAT_KEY:
            cat_key(e.code, e.mods, e.pressed);
            break;
        case CAT_COMMAND:
            cat_command(command_names[e.code]);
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
    cat_locks(cornix_add_serial_language(zmk_hid_indicators_get_current_profile()));
    cat_sleepy(battery_low());
    /* It would be the wrong computer's while typing over Bluetooth. */
    cat_temperature(zmk_endpoint_get_selected().transport == ZMK_TRANSPORT_USB
                        ? atomic_get(&cpu_temperature)
                        : 0);
}

K_WORK_DEFINE(cat_work, cat_work_cb);

void cornix_os_changed(void) {
    if (zmk_display_is_initialized()) {
        k_work_submit_to_queue(zmk_display_work_q(), &cat_work);
    }
}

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
        const uint32_t cmd = cornix_os_command();
        if (cmd == CMD_LINE_START || cmd == CMD_LINE_END) { /* not an arrow key on a Mac */
            e.code = cmd == CMD_LINE_START ? HID_USAGE_KEY_KEYBOARD_HOME : HID_USAGE_KEY_KEYBOARD_END;
            e.mods = 0;
        } else if (cmd && command_names[cmd]) {
            if (!key->state) {
                return ZMK_EV_EVENT_BUBBLE;
            }
            e = (struct cat_event){.type = CAT_COMMAND, .code = cmd};
        }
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

/* ---- CPU temperature and language, over the USB serial port that ZMK Studio would use ---- */

#if DT_HAS_CHOSEN(zmk_studio_rpc_uart) && !IS_ENABLED(CONFIG_ZMK_STUDIO)

#define SERIAL_EXPIRES K_SECONDS(30)

static void set_temperature(int celsius) {
    if (atomic_set(&cpu_temperature, celsius) != celsius && zmk_display_is_initialized()) {
        k_work_submit_to_queue(zmk_display_work_q(), &cat_work);
    }
}

static void temperature_expired(struct k_work *work) { set_temperature(0); }

static K_WORK_DELAYABLE_DEFINE(temperature_expiry, temperature_expired);

void __weak cornix_language_changed(void) {} /* lang_sync.c tells the halves */

static void set_language(bool vietnamese) {
    if (atomic_set(&serial_vietnamese, vietnamese) != vietnamese) {
        cornix_language_changed();
        if (zmk_display_is_initialized()) {
            k_work_submit_to_queue(zmk_display_work_q(), &cat_work);
        }
    }
}

static void language_expired(struct k_work *work) { set_language(false); }

static K_WORK_DELAYABLE_DEFINE(language_expiry, language_expired);

/* Lines look like "cpu 56", "lang vi" or "lang us". Anything else is ignored. */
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
            k_work_reschedule(&temperature_expiry, SERIAL_EXPIRES);
        } else if (strcmp(line, "lang vi") == 0) {
            set_language(true);
            k_work_reschedule(&language_expiry, SERIAL_EXPIRES);
        } else if (strcmp(line, "lang us") == 0) {
            set_language(false);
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
