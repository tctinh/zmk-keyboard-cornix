/*
 * SPDX-License-Identifier: MIT
 *
 * See dts/bindings/behaviors/zmk,behavior-cornix-os-key.yaml.
 */
#define DT_DRV_COMPAT zmk_behavior_cornix_os_key

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/settings/settings.h>

#include <drivers/behavior.h>

#include <dt-bindings/zmk/keys.h>

#include <zmk/behavior.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/keys.h>

#include "cornix_os.h"

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

/* Saved, so these must keep their meaning: bit 0 is USB, bit 1 the first profile. */
static uint32_t macs;

static uint32_t this_computer(void) {
    const struct zmk_endpoint_instance to = zmk_endpoint_get_selected();
    switch (to.transport) {
    case ZMK_TRANSPORT_USB:
        return BIT(0);
    case ZMK_TRANSPORT_BLE:
        return BIT(1 + to.ble.profile_index);
    default:
        return 0;
    }
}

bool cornix_os_is_mac(void) { return macs & this_computer(); }

#if IS_ENABLED(CONFIG_SETTINGS)

static int load(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg) {
    if (!settings_name_steq(name, "macs", NULL)) {
        return -ENOENT;
    }
    if (len != sizeof(macs)) {
        return -EINVAL;
    }
    const int ret = read_cb(cb_arg, &macs, sizeof(macs));
    return ret < 0 ? ret : 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(cornix_os, "cornix_os", NULL, load, NULL, NULL);

static void save(struct k_work *work) { settings_save_one("cornix_os/macs", &macs, sizeof(macs)); }

static K_WORK_DELAYABLE_DEFINE(save_work, save);

#endif

/* Shortcuts that are more than another modifier on a Mac. */
static const struct {
    uint32_t key;
    uint32_t mac;
} mac_keys[] = {
    {LG(E), LG(LA(SPACE))},          /* files: a Finder window */
    {LG(LS(S)), LG(LS(N4))},         /* screenshot of an area */
    {LA(F4), LG(Q)},                 /* close: quits the app */
    {LC(LS(ESC)), LG(LA(ESC))},      /* task manager: Force Quit */
    {LG(ESC), LG(LA(ESC))},
    {LG(D), F11},                    /* show the desktop */
    {LG(L), LC(LG(Q))},              /* lock */
    {LG(DOT), LC(LG(SPACE))},        /* emoji */
    {LG(N1), LC(N1)}, /* workspaces */
    {LG(N2), LC(N2)},
    {LG(N3), LC(N3)},
    {LG(N4), LC(N4)},
    {LG(N5), LC(N5)},
};

static uint32_t for_this_computer(uint32_t key) {
    if (!cornix_os_is_mac()) {
        return key;
    }
    for (int i = 0; i < ARRAY_SIZE(mac_keys); i++) {
        if (mac_keys[i].key == key) {
            return mac_keys[i].mac;
        }
    }
    if (STRIP_MODS(key) == ZMK_HID_USAGE(HID_USAGE_KEY, HID_USAGE_KEY_KEYBOARD_LEFTALT)) {
        return ZMK_HID_USAGE(HID_USAGE_KEY, HID_USAGE_KEY_KEYBOARD_LEFT_GUI);
    }
    if (!(SELECT_MODS(key) & MOD_LCTL)) {
        return key;
    }
    const uint32_t mods = (SELECT_MODS(key) & ~MOD_LCTL) | MOD_LGUI;
    return APPLY_MODS(mods, STRIP_MODS(key));
}

static int on_pressed(struct zmk_behavior_binding *binding,
                      struct zmk_behavior_binding_event event) {
    if (!binding->param1) {
        macs ^= this_computer();
#if IS_ENABLED(CONFIG_SETTINGS)
        k_work_reschedule(&save_work, K_SECONDS(2));
#endif
        return ZMK_BEHAVIOR_OPAQUE;
    }
    return raise_zmk_keycode_state_changed_from_encoded(for_this_computer(binding->param1), true,
                                                        event.timestamp);
}

static int on_released(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    if (!binding->param1) {
        return ZMK_BEHAVIOR_OPAQUE;
    }
    return raise_zmk_keycode_state_changed_from_encoded(for_this_computer(binding->param1), false,
                                                        event.timestamp);
}

static const struct behavior_driver_api os_key_driver_api = {
    .binding_pressed = on_pressed,
    .binding_released = on_released,
};

#define OS_KEY_INST(n)                                                                             \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &os_key_driver_api);

DT_INST_FOREACH_STATUS_OKAY(OS_KEY_INST)

#endif
