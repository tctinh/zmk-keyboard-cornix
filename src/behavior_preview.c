// SPDX-License-Identifier: MIT
#define DT_DRV_COMPAT zmk_behavior_cornix_preview
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/keys.h>
#include <dt-bindings/zmk/keys.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)
// A non-lazy sticky key owns the preview for exactly the lazy key's lifetime.
// Count overlapping chords independently, including Ctrl+Win and Win+Alt.
static atomic_t counts[8];

uint8_t cornix_pending_mods(void) {
    uint8_t mask = 0;
    for (int i = 0; i < 8; i++) {
        if (atomic_get(&counts[i]) > 0) mask |= BIT(i);
    }
    return mask;
}

static int change(uint32_t key, int delta) {
    const unsigned usage = ZMK_HID_USAGE_ID(key);
    const unsigned first = ZMK_HID_USAGE_ID(LCTRL);
    if (usage < first || usage >= first + 8) return -EINVAL;
    const uint8_t mask = SELECT_MODS(key) | BIT(usage - first);
    for (int i = 0; i < 8; i++) {
        if (mask & BIT(i)) atomic_add(&counts[i], delta);
    }
    return ZMK_BEHAVIOR_OPAQUE;
}

static int press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    return change(binding->param1, 1);
}

static int release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    return change(binding->param1, -1);
}

static const struct behavior_driver_api preview_api = {
    .binding_pressed = press, .binding_released = release,
};
BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &preview_api);
#endif
