#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <lvgl.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>

#include "modifier_symbols.h"

/* Index of auto_shift_layer in cornix.keymap. */
#define AUTO_SHIFT_LAYER 4

struct autoshift_state {
    bool on;
};

/* Mirrors the private struct in dongle_display's widgets/modifiers.c. */
struct modifier_symbol {
    uint8_t modifier;
    const lv_img_dsc_t *symbol_dsc;
    lv_obj_t *symbol;
    lv_obj_t *selection_line;
    bool is_active;
};
extern struct modifier_symbol ms_shift;
extern struct modifier_symbol ms_alt;
extern struct modifier_symbol ms_win;
extern struct modifier_symbol ms_control;
/* dongle_display shows these from left to right, then Shift. They get the order of
 * the keys instead: Ctrl, Win, Alt. */
#define FIRST ms_win
#define SECOND ms_alt
#define THIRD ms_control
LV_IMG_DECLARE(control_icon);
LV_IMG_DECLARE(opt_icon);
LV_IMG_DECLARE(cmd_icon);
LV_IMG_DECLARE(win_icon);
LV_IMG_DECLARE(alternate_icon);
LV_IMG_DECLARE(super_icon);

static lv_obj_t *box;
static lv_point_precise_t corners[5];

/* A frame around the shift symbol of the modifiers widget. */
static void autoshift_update(struct autoshift_state state) {
    if (box == NULL) {
        if (!state.on || ms_shift.symbol == NULL) {
            return;
        }
        lv_area_t area;
        lv_obj_update_layout(ms_shift.symbol);
        lv_obj_get_coords(ms_shift.symbol, &area);
        const int32_t x1 = area.x1 - 1, y1 = area.y1 - 1, x2 = area.x2 + 1, y2 = area.y2 + 1;
        corners[0] = (lv_point_precise_t){x1, y1};
        corners[1] = (lv_point_precise_t){x2, y1};
        corners[2] = (lv_point_precise_t){x2, y2};
        corners[3] = (lv_point_precise_t){x1, y2};
        corners[4] = corners[0];
        box = lv_line_create(lv_layer_top());
        lv_line_set_points(box, corners, ARRAY_SIZE(corners));
        lv_obj_set_style_line_width(box, 1, 0);
        lv_obj_set_style_line_color(box, lv_color_black(), 0);
    }
    if (state.on) {
        lv_obj_remove_flag(box, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(box, LV_OBJ_FLAG_HIDDEN);
    }
}

static struct autoshift_state autoshift_get_state(const zmk_event_t *eh) {
    return (struct autoshift_state){.on = zmk_keymap_layer_active(AUTO_SHIFT_LAYER)};
}

ZMK_DISPLAY_WIDGET_LISTENER(autoshift_icon, struct autoshift_state, autoshift_update,
                            autoshift_get_state)
ZMK_SUBSCRIPTION(autoshift_icon, zmk_layer_state_changed);

void modifier_symbols_set(enum cornix_os os) {
    static enum cornix_os shown = OS_LINUX;
    if (os == shown || SECOND.symbol == NULL || THIRD.symbol == NULL) {
        return;
    }
    shown = os;
    lv_image_set_src(SECOND.symbol, os == OS_MAC       ? &cmd_icon
                                    : os == OS_WINDOWS ? &win_icon
                                                       : &super_icon);
    lv_image_set_src(THIRD.symbol, os == OS_MAC ? &opt_icon : &alternate_icon);
}

/* Runs before the screen is built. Starts with the Linux symbols instead of the word
 * ALT and the Windows logo. */
static int modifier_symbols_init(void) {
    const uint8_t win = ms_win.modifier, alt = ms_alt.modifier, control = ms_control.modifier;
    FIRST.modifier = control;
    FIRST.symbol_dsc = &control_icon;
    SECOND.modifier = win;
    SECOND.symbol_dsc = &super_icon;
    THIRD.modifier = alt;
    THIRD.symbol_dsc = &alternate_icon;
    return 0;
}

SYS_INIT(modifier_symbols_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

// Match the dongle_display widget ABI. Refresh on the display thread even
// when no HID event is sent (lazy press, unused tap, or sticky timeout).
#include <zmk/hid.h>
struct modifiers_state { uint8_t modifiers; };
extern void modifiers_update_cb(struct modifiers_state state);
extern uint8_t cornix_pending_mods(void) __attribute__((weak));

void modifier_symbols_refresh(void) {
    if (!cornix_pending_mods || !ms_shift.symbol) return;
    uint8_t mods = zmk_hid_get_explicit_mods() | cornix_pending_mods();
    modifiers_update_cb((struct modifiers_state){.modifiers = mods});
}
