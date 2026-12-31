#include <zephyr/kernel.h>
#include <lvgl.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>

/* Index of auto_shift_layer in cornix.keymap. */
#define AUTO_SHIFT_LAYER 4

struct autoshift_state {
    bool on;
};

static lv_obj_t *icon;
static const lv_point_precise_t arrow[] = {{6, 0},  {12, 6}, {9, 6}, {9, 11},
                                           {3, 11}, {3, 6},  {0, 6}, {6, 0}};

static void autoshift_update(struct autoshift_state state) {
    if (icon == NULL) {
        /* Top layer of the display, so the stock status screen stays untouched. */
        icon = lv_line_create(lv_layer_top());
        lv_line_set_points(icon, arrow, ARRAY_SIZE(arrow));
        lv_obj_set_style_line_width(icon, 1, 0);
        lv_obj_set_style_line_color(icon, lv_color_black(), 0);
        lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 2);
    }
    if (state.on) {
        lv_obj_remove_flag(icon, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(icon, LV_OBJ_FLAG_HIDDEN);
    }
}

static struct autoshift_state autoshift_get_state(const zmk_event_t *eh) {
    return (struct autoshift_state){.on = zmk_keymap_layer_active(AUTO_SHIFT_LAYER)};
}

ZMK_DISPLAY_WIDGET_LISTENER(autoshift_icon, struct autoshift_state, autoshift_update,
                            autoshift_get_state)
ZMK_SUBSCRIPTION(autoshift_icon, zmk_layer_state_changed);
