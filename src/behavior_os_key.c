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

#include <dt-bindings/cornix/commands.h>
#include <dt-bindings/zmk/keys.h>

#include <zmk/behavior.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/keys.h>

#include "cornix_os.h"

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

/* The default shortcuts of macOS, Windows and KDE Plasma. 0: there is none. */
static const struct {
    uint32_t mac, windows, linux_kde;
} shortcuts[CMD_COUNT] = {
    [CMD_COPY] = {LG(C), LC(C), LC(C)},
    [CMD_PASTE] = {LG(V), LC(V), LC(V)},
    [CMD_CUT] = {LG(X), LC(X), LC(X)},
    [CMD_UNDO] = {LG(Z), LC(Z), LC(Z)},
    [CMD_REDO] = {LG(LS(Z)), LC(Y), LC(LS(Z))},
    [CMD_SELECT_ALL] = {LG(A), LC(A), LC(A)},
    [CMD_COPY_TERM] = {LG(C), LC(LS(C)), LC(LS(C))}, /* in a terminal */
    [CMD_PASTE_TERM] = {LG(V), LC(LS(V)), LC(LS(V))},
    [CMD_CLOSE_TAB] = {LG(W), LC(W), LC(W)},
    [CMD_ZOOM_IN] = {LG(EQUAL), LC(EQUAL), LC(EQUAL)},
    [CMD_ZOOM_OUT] = {LG(MINUS), LC(MINUS), LC(MINUS)},
    [CMD_LINE_START] = {LG(LEFT), HOME, HOME},
    [CMD_LINE_END] = {LG(RIGHT), END, END},
    [CMD_SHOT_AREA] = {LG(LS(N4)), LG(LS(S)), LG(LS(PSCRN))}, /* screenshot */
    [CMD_SHOT_ALL] = {LG(LS(N3)), PSCRN, PSCRN},
    [CMD_CLOSE_WINDOW] = {LG(Q), LA(F4), LA(F4)}, /* a Mac quits the app */
    [CMD_LOCK] = {LC(LG(Q)), LG(L), LG(L)},
    [CMD_FILES] = {LG(LA(SPACE)), LG(E), LG(E)},
    [CMD_TASKS] = {LG(LA(ESC)), LC(LS(ESC)), LG(ESC)}, /* task manager */
    [CMD_RENAME] = {RET, F2, F2}, /* as in Finder */
    [CMD_SWITCH_MOD] = {LGUI, LALT, LALT}, /* held to switch windows with Tab */
    [CMD_LANGUAGE] = {LC(SPACE), LG(SPACE), LC(SPACE)}, /* next input language */
    [CMD_TERMINAL] = {LG(T), LG(T), LC(LA(T))}, /* only KDE has one */
    [CMD_DESK_1] = {LC(N1), 0, LG(F1)}, /* workspaces; Windows has no numbers */
    [CMD_DESK_2] = {LC(N2), 0, LG(F2)},
    [CMD_DESK_3] = {LC(N3), 0, LG(F3)},
    [CMD_DESK_4] = {LC(N4), 0, LG(F4)},
    [CMD_DESK_PREV] = {LC(LEFT), LC(LG(LEFT)), LC(LG(LEFT))},
    [CMD_DESK_NEXT] = {LC(RIGHT), LC(LG(RIGHT)), LC(LG(RIGHT))},
    [CMD_OVERVIEW] = {LC(UP), LG(TAB), LG(W)}, /* all windows */
    [CMD_APP_1] = {LC(LA(LS(A))), LG(N1), LG(N1)}, /* pinned to the taskbar; to be assigned on a Mac */
    [CMD_APP_2] = {LC(LA(LS(S))), LG(N2), LG(N2)},
    [CMD_APP_3] = {LC(LA(LS(D))), LG(N3), LG(N3)},
    [CMD_APP_4] = {LC(LA(LS(G))), LG(N4), LG(N4)},
    [CMD_APP_5] = {LC(LA(LS(Z))), LG(N5), LG(N5)},
    [CMD_APP_6] = {LC(LA(LS(X))), LG(N6), LG(N6)},
    [CMD_APP_7] = {LC(LA(LS(C))), LG(N7), LG(N7)},
    [CMD_APP_8] = {LC(LA(LS(V))), LG(N8), LG(N8)},
};

#define COMPUTERS 9 /* USB, then the Bluetooth profiles */

/* Saved as it is. */
static struct {
    uint8_t os[COMPUTERS];
    uint8_t seen; /* what was last recognised on USB */
} saved;

static uint32_t sent[CMD_COUNT]; /* so that the same key is let go */

static int this_computer(void) {
    const struct zmk_endpoint_instance to = zmk_endpoint_get_selected();
    switch (to.transport) {
    case ZMK_TRANSPORT_USB:
        return 0;
    case ZMK_TRANSPORT_BLE:
        return to.ble.profile_index < COMPUTERS - 1 ? 1 + to.ble.profile_index : -1;
    default:
        return -1;
    }
}

enum cornix_os cornix_os_current(void) {
    const int i = this_computer();
    const uint8_t os = i < 0 ? OS_UNKNOWN : saved.os[i];
    return os == OS_WINDOWS || os == OS_LINUX ? os : OS_MAC;
}

void __weak cornix_os_changed(void) {}

#if IS_ENABLED(CONFIG_SETTINGS)

static int load(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg) {
    if (!settings_name_steq(name, "os", NULL)) {
        return -ENOENT;
    }
    if (len != sizeof(saved)) {
        return -EINVAL;
    }
    const int ret = read_cb(cb_arg, &saved, sizeof(saved));
    return ret < 0 ? ret : 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(cornix_os, "cornix_os", NULL, load, NULL, NULL);

static void save(struct k_work *work) { settings_save_one("cornix_os/os", &saved, sizeof(saved)); }

static K_WORK_DELAYABLE_DEFINE(save_work, save);

#endif

static void changed(void) {
#if IS_ENABLED(CONFIG_SETTINGS)
    k_work_reschedule(&save_work, K_SECONDS(2));
#endif
    cornix_os_changed();
}

/* A choice made with the knob stays until another kind of computer is plugged in. */
void cornix_os_detected(enum cornix_os os) {
    if (os != OS_UNKNOWN && os != saved.seen) {
        saved.seen = saved.os[0] = os;
        changed();
    }
}

static void choose(bool next) {
    const int i = this_computer();
    if (i >= 0) {
        /* Mac, Windows, Linux and around */
        saved.os[i] = OS_MAC + (cornix_os_current() - OS_MAC + (next ? 1 : 2)) % 3;
        changed();
    }
}

static uint32_t sending;

uint32_t cornix_os_command(void) { return sending; }

static int send(uint32_t cmd, bool pressed, int64_t timestamp) {
    sending = cmd;
    const int ret =
        raise_zmk_keycode_state_changed_from_encoded(sent[cmd], pressed, timestamp);
    sending = 0;
    return ret;
}

static int on_pressed(struct zmk_behavior_binding *binding,
                      struct zmk_behavior_binding_event event) {
    const uint32_t cmd = binding->param1;
    if (cmd <= CMD_OS_PREV) {
        choose(cmd == CMD_OS_NEXT);
        return ZMK_BEHAVIOR_OPAQUE;
    }
    if (cmd >= CMD_COUNT) {
        return -EINVAL;
    }
    const enum cornix_os os = cornix_os_current();
    sent[cmd] = os == OS_WINDOWS ? shortcuts[cmd].windows
                : os == OS_LINUX ? shortcuts[cmd].linux_kde
                                 : shortcuts[cmd].mac;
    return sent[cmd] ? send(cmd, true, event.timestamp) : ZMK_BEHAVIOR_OPAQUE;
}

static int on_released(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    const uint32_t cmd = binding->param1;
    if (cmd <= CMD_OS_PREV || cmd >= CMD_COUNT || !sent[cmd]) {
        return ZMK_BEHAVIOR_OPAQUE;
    }
    return send(cmd, false, event.timestamp);
}

static const struct behavior_driver_api os_key_driver_api = {
    .binding_pressed = on_pressed,
    .binding_released = on_released,
};

#define OS_KEY_INST(n)                                                                             \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &os_key_driver_api);

DT_INST_FOREACH_STATUS_OKAY(OS_KEY_INST)

#else

void cornix_os_detected(enum cornix_os os) {}

#endif
