/*
 * SPDX-License-Identifier: MIT
 *
 * Cat animations for the dongle screen, one per layer. They replace the bongo
 * cat while NUM, FUNC, SYM or MOUSE is active. On BASE they appear for a moment:
 * the wizard for shortcuts and held modifiers, the rocket for the arrow keys and
 * the leap for clicks. Backspace, Enter, Esc, Tab and Space each have a short act.
 *
 * Everything is drawn into a small 8-bit mask that LVGL shows in the strip
 * between the status icons and the modifier icons.
 */
#include <lvgl.h>
#include <string.h>

#include "cat_scenes.h"

/* Strip of the 128x64 screen that the scenes may use. */
#define STRIP_Y 19
#define STRIP_W 128
#define STRIP_H 34
#define FRAME_MS 80
#define HELD_MIN 3  /* a quick tap of a modifier shows nothing */
#define HELD_MAX 60 /* about five seconds */

/* Screen position of the bongo cat artwork. */
#define CAT_X 78
#define CAT_Y 31

enum scene { SCENE_NONE, SCENE_NUM, SCENE_FUNC, SCENE_SYM, SCENE_MOUSE, SCENE_CHARGE, SCENE_ACT, SCENE_LEAVE };
enum { CTRL = 0x11, SHIFT = 0x22, ALT = 0x44, GUI = 0x88 };
enum { UP = 1, LEFT = 2, DOWN = 4, RIGHT = 8 };

LV_IMG_DECLARE(bongo_cat_left1);
LV_IMG_DECLARE(bongo_cat_left2);
LV_IMG_DECLARE(bongo_cat_right2);
LV_IMG_DECLARE(bongo_cat_both1);
LV_IMG_DECLARE(bongo_cat_both2);
LV_IMG_DECLARE(bongo_cat_none);

/* Sprites: '#' is drawn, 'o' hides what is behind it, '.' is see-through. */
static const char *const mouse_a[] = {
    ".....###..........", "....#ooo#.........", "....#ooo####......", "..##o#o#oooo##....",
    ".#oo#o##oooooo#..#", "#oooooooooooooo##.", ".###oooooooooo#...", "....##########....",
    ".....##...##......", NULL};
static const char *const mouse_b[] = {
    ".....###..........", "....#ooo#........#", "....#ooo####....#.", "..##o#o#oooo##..#.",
    ".#oo#o##oooooo##..", "#ooooooooooooo#...", ".###oooooooooo#...", "....##########....",
    "....##.....##.....", NULL};
static const char *const sit[] = {
    "..#......#......", ".#o#....#o#.....", ".#oo####oo#.....", "#oooooooooo#....",
    "#oo#oooo#oo#....", "#oo#oooo#oo#....", "#oooo##oooo#....", ".#oooooooo#.....",
    "..##oooo####....", "..#oooooooo##...", ".#ooooooooooo#..", ".#oooooooooooo#.",
    ".#oo#oo#ooooooo#", ".#oo#oo#ooooooo#", ".#oo#oo#ooooooo#", "..##.##.########", NULL};
static const char *const tail_a[] = {".....##.", "....#oo#", "...#oo#.", "...#oo#.",
                                     "..#oo#..", "##oo#...", "oooo#...", "####....", NULL};
static const char *const tail_b[] = {"........", "......##", ".....#oo", "....#oo#",
                                     "..##oo#.", "##oooo#.", "ooooo#..", "#####...", NULL};
static const char *const stalk[] = {
    "..#......#........................", ".#o#....#o#.......................",
    ".#oo####oo#..............##.......", "#oooooooooo##############oo#......",
    "#oo#oooo#ooooooooooooooooooo#.....", "#oo#oooo#oooooooooooooooooooo#....",
    "#oooo##ooooooooooooooooooooooo####", ".#oooooooo###ooooo#####oooo###ooo#",
    "..########..#####.....#####..####.", NULL};
static const char *const pounce[] = {
    ".............................###", ".............................#o#",
    "..#......#..................#oo#", ".#o#....#o##################oo#.",
    ".#oo####oooooooooooooooooooo##..", "#ooooooooooooooooooooooooooo#...",
    "#o##oo##oooooooooooooooooooo#...", "#oooooooooooooooooooooo###oo#...",
    "#oo####oooooo##########..#oo#...", ".#oooooooo###.............#oo#..",
    ".#oo####oo#................###..", "#oo#...#oo#.....................",
    "###.....###.....................", NULL};
static const char *const hat[] = {
    ".....##.............", "....####............", "....#####...........",
    ".....#####..........", ".....##o###.........", ".....#oo####........",
    "....###o#####.......", "....##########......", "....######o####.....",
    "...######ooo####....", "..########o######...", "ooooooooooooooooooo.",
    "####################", ".ooo################", ".......ooo##########", NULL};
static const char *const glasses[] = {
    "ooooooooooooooo", "o#####ooooooooo", "o#ooo#oo#####oo", "o#o#o####ooo#oo",
    "o#ooo#oo#o#o#oo", "o#####oo#ooo#oo", "oooooooo#####oo", NULL};
/* Cat on a rocket, flying right. */
static const char *const rocket[] = {
    "..........#......#........", ".........#o#....#o#.......", ".........#oo####oo#.......",
    "........#oooooooooo#......", "........#ooo#ooo#oo#......", "..###...#ooo#ooo#oo#......",
    "..#oo#..#ooooo##ooo#......", "..#ooo#..#oooooooo#.......", "..#oooo##############.....",
    "...#ooooooooooooooooo##...", "..##ooooo###ooo###ooo###..", "..##oooo#ooo#o#ooo#oo####.",
    "..##ooooo###ooo###ooo###..", "...#ooooooooooooooooo##...", "..#oooo##############.....",
    "..#ooo#...................", "..####....................", NULL};
static const char *const flame_a[] = {"....##", "..##o#", "##ooo#", "..##o#", "....##", NULL};
static const char *const flame_b[] = {"......", "...###", ".##oo#", "...###", "......", NULL};
static const char *const star_a[] = {"..#..", "..#..", "#####", "..#..", "..#..", NULL};
static const char *const star_b[] = {"#...#", ".#.#.", "..#..", ".#.#.", "#...#", NULL};

static uint8_t mask[STRIP_W * STRIP_H];
static const lv_image_dsc_t mask_image = {
    .header.magic = LV_IMAGE_HEADER_MAGIC,
    .header.cf = LV_COLOR_FORMAT_A8,
    .header.w = STRIP_W,
    .header.h = STRIP_H,
    .header.stride = STRIP_W,
    .data_size = sizeof(mask),
    .data = mask,
};
static lv_obj_t *strip;
static lv_obj_t *bongo;
static lv_timer_t *timer;

static enum scene scene;
static enum scene layer_scene; /* what the layer asks for; SCENE_NONE on BASE */
static uint8_t mods;           /* modifiers held down */
static bool mods_used;         /* typed with since they were pressed */
static uint8_t held;           /* frames the modifiers have been held */
static uint8_t linger;         /* frames until a visitor leaves BASE */
static uint8_t puff;           /* frames left of the change-over sparkle */
static uint8_t locks;
static uint32_t tick;

static struct {
    int x, y;
    uint8_t dir;
    bool right, slow;
    uint8_t attack; /* frames left of the leap */
    uint8_t hop;    /* frames left of the hop */
    uint8_t scroll; /* frames until the paper is put away */
    bool scroll_up;
    uint8_t paper; /* how far the text has rolled */
} hunt = {.x = 44, .y = 34};
static struct {
    char text[9];
    uint8_t age; /* frames since the key */
} spell;
static struct {
    char text[5];
    uint8_t press;
    bool paw;
} calc;
static struct {
    int x, y;
    uint8_t dir;
    bool left;
    const char *label;
    uint8_t show;
} fly = {.x = 88, .y = 25};

static struct {
    uint8_t usage; /* the key being acted out */
    uint8_t age;
    bool back, down, paw;
} act;

/* ---- drawing, in screen coordinates ---- */

static void dot(int x, int y, bool on) {
    /* Stay clear of the modifier icons and the auto shift box. */
    if (x < 0 || x >= STRIP_W || y < STRIP_Y || y >= STRIP_Y + STRIP_H || (y >= 46 && x < 62)) {
        return;
    }
    mask[(y - STRIP_Y) * STRIP_W + x] = on ? 0xff : 0;
}

static void sprite(const char *const *rows, int x, int y, bool flip) {
    const int w = strlen(rows[0]);
    for (int j = 0; rows[j]; j++) {
        for (int i = 0; i < w; i++) {
            const char c = rows[j][flip ? w - 1 - i : i];
            if (c != '.') {
                dot(x + i, y + j, c == '#');
            }
        }
    }
}

/* Draws the 1-bit cat pictures that come with the dongle display. */
static void bongo_picture(const lv_image_dsc_t *img) {
    const int w = img->header.w, stride = (w + 7) / 8;
    const uint8_t *px = img->data + 8; /* skip the two palette colours */
    for (int y = 0; y < img->header.h; y++) {
        for (int x = 0; x < w; x++) {
            if (px[y * stride + x / 8] >> (7 - x % 8) & 1) {
                dot(CAT_X + x, CAT_Y + y, true);
            }
        }
    }
}

static void line(int x0, int y0, int x1, int y1) {
    const int dx = x1 - x0, dy = y1 - y0;
    const int n = LV_MAX(LV_MAX(LV_ABS(dx), LV_ABS(dy)), 1);
    for (int i = 0; i <= n; i++) {
        dot(x0 + (dx * i * 2 + (dx < 0 ? -n : n)) / (2 * n),
            y0 + (dy * i * 2 + (dy < 0 ? -n : n)) / (2 * n), true);
    }
}

static void box(int x0, int y0, int x1, int y1, bool fill) {
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            if (fill || x == x0 || x == x1 || y == y0 || y == y1) {
                dot(x, y, true);
            }
        }
    }
}

/* Text in the screen's own 8x8 font, enlarged k times. */
static void text(const char *s, int x, int y, int k) {
    const lv_font_fmt_txt_dsc_t *font = lv_font_unscii_8.dsc;
    for (; *s; s++, x += 9 * k) {
        if (*s < ' ' || *s > '~') {
            continue;
        }
        const lv_font_fmt_txt_glyph_dsc_t *g = &font->glyph_dsc[*s - ' ' + 1];
        const uint8_t *bits = &font->glyph_bitmap[g->bitmap_index];
        for (int n = 0; n < g->box_w * g->box_h; n++) {
            if (bits[n / 8] >> (7 - n % 8) & 1) {
                const int px = x + (g->ofs_x + n % g->box_w) * k;
                const int py = y + (9 - g->ofs_y - g->box_h + n / g->box_w) * k;
                box(px, py, px + k - 1, py + k - 1, true);
            }
        }
    }
}

/* First free column next to the Caps/Num/Scroll Lock label, if it is shown. */
static int left_edge(void) {
    const int n = (locks & 1) + (locks >> 1 & 1) + (locks >> 2 & 1);
    return n ? (n + 3) * 9 + 1 : 3;
}

/* ---- scenes ---- */

#define ATTACK_FRAMES 9
#define LEAP_FRAMES 5

/* Scrolling: the cat reads a paper scroll that rolls along. */
static void draw_paper(void) {
    static const uint8_t ends[] = {78, 70, 76, 62, 80, 73};
    const int x = 42;
    for (int i = 0; i < 6; i++) {
        const int y = 24 + (i * 4 + hunt.paper) % 24;
        if (y > 25 && y < 41) {
            line(x + 5, y, ends[i], y);
        }
    }
    line(x + 1, 24, x + 1, 41);
    line(x + 42, 24, x + 42, 41);
    for (int i = 0; i < 2; i++) {
        const int y = i ? 42 : 20;
        box(x - 2, y, x + 45, y + 3, false);
        box(x - 4, y + 1, x - 3, y + 2, true);
        box(x + 46, y + 1, x + 47, y + 2, true);
    }
    for (int i = 0; i < 5; i++) { /* arrow beside the paper */
        const int y = hunt.scroll_up ? 25 + i : 33 - i;
        line(30 - i, y, 30 + i, y);
    }
    sprite(tick / 2 % 2 ? tail_a : tail_b, 110, 42, false);
    sprite(sit, 97, 35, false);
}

static void draw_hunt(void) {
    static const int8_t arc[LEAP_FRAMES] = {0, 8, 12, 8, 0};
    static const int8_t rays[8][2] = {{12, 0}, {8, 7},   {0, 10}, {-8, 7},
                                      {-12, 0}, {-8, -7}, {0, -10}, {8, -7}};
    const int leap = ATTACK_FRAMES - hunt.attack;

    if (hunt.attack && leap < LEAP_FRAMES) {
        sprite(pounce, 90 + (hunt.x - 96) * leap / (LEAP_FRAMES - 1), 33 - arc[leap], false);
        return;
    }
    if (hunt.scroll && !hunt.attack) {
        draw_paper();
        return;
    }
    sprite(hunt.dir && tick % 2 ? mouse_b : mouse_a, hunt.x, hunt.y, hunt.right);
    if (hunt.slow) {
        sprite(stalk, 90 + tick / 4 % 2, 42, false);
        return;
    }
    if (hunt.attack) {
        for (int i = 0; i < 8; i++) {
            const int x = hunt.x + 8 + rays[i][0], y = hunt.y + 4 + rays[i][1];
            line(x, y, x + rays[i][0] / 3, y + rays[i][1] / 3);
        }
    }
    const int up = hunt.hop == 2 ? 6 : hunt.hop ? 3 : 0;
    sprite(tick / 5 % 2 ? tail_a : tail_b, 110, 42 - up, false);
    sprite(sit, 97, 35 - up, false);
}

static void step_hunt(void) {
    const int step = hunt.slow ? 1 : 4;
    if (hunt.hop) {
        hunt.hop--;
    }
    if (hunt.scroll) {
        hunt.scroll--;
        hunt.paper = (hunt.paper + (hunt.scroll_up ? 2 : 22)) % 24;
    }
    if (hunt.attack) {
        hunt.attack--;
        return;
    }
    hunt.x += (!!(hunt.dir & RIGHT) - !!(hunt.dir & LEFT)) * step;
    hunt.y += (!!(hunt.dir & DOWN) - !!(hunt.dir & UP)) * (hunt.slow ? 1 : 3);
    if (hunt.dir & (LEFT | RIGHT)) {
        hunt.right = hunt.dir & RIGHT;
    }
    hunt.x = LV_CLAMP(left_edge(), hunt.x, 72);
    hunt.y = LV_CLAMP(20, hunt.y, 36);
}

#define SPELL_FRAMES 22

static void draw_wizard(bool cast, int *tx, int *ty) {
    *tx = cast ? 76 : 72;
    *ty = cast ? 28 : 40;
    bongo_picture(cast ? &bongo_cat_left1 : &bongo_cat_both1);
    sprite(hat, 98, 20, false);
    for (int i = 0; i < 2; i++) {
        line(91, 46 + i, *tx + (cast ? 3 : 4), *ty + (cast ? 4 : 2) + i);
    }
    sprite(tick % 2 && cast ? star_b : star_a, *tx, *ty, false);
}

static void draw_spell(void) {
    const int n = strlen(spell.text);
    int tx, ty;

    draw_wizard(n && spell.age < 3, &tx, &ty);
    if (!n) {
        return;
    }
    if (n > 1) {
        const int k = left_edge() + n * 18 <= 75 ? 2 : 1;
        if (spell.age) {
            text(spell.text, left_edge(), k == 2 ? 23 : 26, k);
        }
    } else if (spell.age == 1) {
        text(spell.text, 60, 26, 1);
    } else if (spell.age == 2) {
        text(spell.text, 48, 23, 2);
    } else if (spell.age > 2) {
        text(spell.text, LV_MAX(26, left_edge()), 19, 3);
    }
    if (spell.age < 6) {
        static const int8_t sparks[6][2] = {{9, 2}, {4, 8}, {-5, 7}, {-9, -1}, {-3, -7}, {6, -6}};
        for (int i = tick % 2; i < 6; i += 2) {
            dot(tx + 2 + sparks[i][0], ty + 2 + sparks[i][1], true);
        }
    }
}

/* Modifiers held: the wand gathers one circling spark per modifier. */
static void draw_charge(void) {
    static const int8_t ring[8][2] = {{9, 0}, {6, 6}, {0, 8}, {-6, 6},
                                      {-9, 0}, {-6, -6}, {0, -8}, {6, -6}};
    static const struct {
        uint8_t mask;
        char name[4];
    } names[] = {{CTRL, "CTL"}, {SHIFT, "SFT"}, {ALT, "ALT"}, {GUI, "WIN"}};
    int tx, ty, n = 0;

    draw_wizard(true, &tx, &ty);
    for (int i = 0; i < 4; i++) {
        if (!(mods & names[i].mask)) {
            continue;
        }
        const int8_t *at = ring[(tick + n * 2) % 8];
        box(tx + 2 + at[0], ty + 2 + at[1], tx + 3 + at[0], ty + 3 + at[1], true);
        /* Two columns; above the lock label there is room for just two rows of text. */
        text(names[i].name, n % 2 ? 37 : 3, n < 2 ? 19 : 27, 1);
        n++;
    }
}

/* Backspace: paws bat letters off the desk. */
static void draw_swat(void) {
    bongo_picture((act.age / 2 + act.paw) % 2 ? &bongo_cat_left2 : &bongo_cat_right2);
    for (int i = 0; i < 3; i++) {
        /* One tile after another; the later ones only while the key is held. */
        const int f = act.age - i * 3;
        if (f < 0 || (i && !act.down)) {
            continue;
        }
        const int k = f % 9, x = 68 - k * 8, y = 34 - k * (8 - k) * 3 / 4;
        box(x, y, x + 10, y + 10, false);
        line(x + 3, y + 3, x + 7, y + 7);
        line(x + 7, y + 3, x + 3, y + 7);
    }
}

/* Enter: both paws slam the desk. */
static void draw_slam(void) {
    const int x = LV_MAX(30, left_edge()), drop = act.age < 2 ? 4 - act.age * 2 : 0;
    bongo_picture(act.age < 1 ? &bongo_cat_none : &bongo_cat_both2);
    for (int i = 0; i < 3; i++) {
        line(x + 4, 36 + i - drop, x + 30, 36 + i - drop);
        line(x + 28 + i, 24 - drop, x + 28 + i, 36 - drop);
    }
    for (int i = 0; i < 8; i++) {
        line(x + i, 37 - i - drop, x + i, 37 + i - drop);
    }
    if (act.age > 0 && act.age < 4) {
        const int d = act.age * 2;
        line(84 - d, 51, 80 - d, 49);
        line(78 - d, 42, 74 - d, 39);
        line(112 + d, 30 - d, 115 + d, 27 - d);
        line(92 - d, 32 - d, 89 - d, 29 - d);
    }
}

/* The cat moved down behind the desk, or up off it. */
static void shifted_cat(int dy) {
    const lv_image_dsc_t *img = &bongo_cat_none;
    const int stride = (img->header.w + 7) / 8;
    for (int y = 0; y < img->header.h; y++) {
        for (int x = 0; x < img->header.w; x++) {
            /* The desk edge runs from the top left to the bottom right. */
            const bool above = y + dy < 12 + x * 9 / 49;
            const bool cat = y < 12 + x * 9 / 49;
            if (above && cat && img->data[8 + y * stride + x / 8] >> (7 - x % 8) & 1) {
                dot(CAT_X + x, CAT_Y + y + dy, true);
            }
        }
    }
    line(CAT_X, CAT_Y + 12, CAT_X + 49, CAT_Y + 21);
}

/* Space: a small hop on the spot. */
static void draw_hop(void) {
    static const int8_t height[] = {-3, -6, -3};
    const int dy = height[LV_MIN(act.age, sizeof(height) - 1)];
    shifted_cat(dy);
    line(CAT_X + 11, CAT_Y + 14 + dy, CAT_X + 41, CAT_Y + 19 + dy); /* belly */
}

/* Esc: the cat drops behind the desk and peeks out again. */
static void draw_duck(void) {
    static const int8_t depth[] = {4, 9, 16, 16, 9, 9, 4, 4, 4, 2};
    shifted_cat(depth[LV_MIN(act.age, sizeof(depth) - 1)]);
    if (act.age > 1 && act.age < 6) {
        text("!", 98, 20, 1);
    }
}

/* Tab: the cat dashes across. */
static void draw_dash(void) {
    const int x = act.back ? 110 - act.age * 22 : -14 + act.age * 22;
    for (int i = 0; i < 3; i++) {
        const int tail = act.back ? x + 36 + i * 3 : x - 16 - i * 3;
        line(tail, 27 + i * 4, tail + 12, 27 + i * 4);
    }
    sprite(pounce, x, 25 + act.age % 2 * 2, !act.back);
}

static void draw_act(void) {
    switch (act.usage) {
    case 0x28:
        draw_slam();
        break;
    case 0x29:
        draw_duck();
        break;
    case 0x2a:
        draw_swat();
        break;
    case 0x2b:
        draw_dash();
        break;
    case 0x2c:
        draw_hop();
        break;
    }
}

/* Sparkle around the cat while one scene takes over from another. */
static void draw_puff(void) {
    static const int8_t rays[8][2] = {{10, 0}, {7, 5}, {0, 7}, {-7, 5},
                                      {-10, 0}, {-7, -5}, {0, -7}, {7, -5}};
    const int k = 4 - puff;
    for (int i = 0; i < 8; i++) {
        const int x = 104 + rays[i][0] * k * 4 / 5, y = 38 + rays[i][1] * k * 4 / 5;
        if (puff > 1) {
            sprite(star_a, x - 2, y - 2, false);
        } else {
            dot(x, y, true);
        }
    }
}

static void draw_calc(void) {
    const bool low = left_edge() > 3; /* a lock label needs the bottom left */
    const int bottom = low ? 35 : 45;
    const int n = strlen(calc.text);

    line(5, 19, 74, 19);
    line(5, bottom, 74, bottom);
    line(4, 20, 4, bottom - 1);
    line(75, 20, 75, bottom - 1);
    if (n) {
        text(calc.text, 6 + (4 - n) * 17, low ? 18 : 19, 2);
    } else {
        text("0", 6 + 3 * 17, low ? 18 : 19, 2);
    }
    if (!low) {
        line(5, 38, 74, 38);
        for (int i = 0; i < 7; i++) {
            const bool down = calc.press && i == (n ? calc.text[n - 1] : 0) % 7;
            box(8 + i * 9, 40, 14 + i * 9, 43, down);
        }
    }
    bongo_picture(!calc.press ? &bongo_cat_both1
                  : calc.paw  ? &bongo_cat_left2
                              : &bongo_cat_right2);
    sprite(glasses, CAT_X + 17, CAT_Y + 7, false);
}

static void draw_fly(void) {
    /* Stars stream past against the direction of flight. */
    static const uint8_t stars[10][2] = {{5, 3},   {19, 17}, {33, 8},  {46, 22}, {58, 1},
                                         {71, 14}, {84, 25}, {97, 6},  {110, 19}, {122, 11}};
    static int sx, sy;
    const int dx = !!(fly.dir & RIGHT) - !!(fly.dir & LEFT);
    const int dy = !!(fly.dir & DOWN) - !!(fly.dir & UP);
    static uint32_t last;
    if (last != tick) {
        last = tick;
        sx = (sx + 128 - dx * 6 + (dx || dy ? 0 : fly.left ? 1 : -1)) % 128;
        sy = (sy + 27 - dy * 3) % 27;
    }
    for (int i = 0; i < 10; i++) {
        const int x = (stars[i][0] + sx) % 128, y = STRIP_Y + (stars[i][1] + sy) % 27;
        if (x < left_edge() && left_edge() > 3 && y > 34) {
            continue;
        }
        dot(x, y, true);
        for (int k = 1; k < 5 && (dx || dy); k++) {
            if (dx) {
                dot(x + dx * k, y, true);
            } else if (k < 3) {
                dot(x, y + dy * k, true);
            }
        }
    }
    sprite(fly.dir || tick % 2 ? (tick % 2 ? flame_a : flame_b) : flame_b,
           fly.left ? fly.x + 24 : fly.x - 4, fly.y + 9, fly.left);
    sprite(rocket, fly.x, fly.y, fly.left);
    if (scene == SCENE_FUNC && fly.show && fly.label) {
        const int k = strlen(fly.label) < 4 ? 2 : 1;
        const int w = strlen(fly.label) * 9 * k;
        for (int y = 20; y < 36; y++) {
            for (int x = 2; x < 4 + w; x++) {
                dot(x, y, false);
            }
        }
        text(fly.label, 3, k == 2 ? 18 : 22, k);
    }
}

static void step_fly(void) {
    /* Drift towards the side being flown to, and back home when idle. */
    const int tx = fly.dir & LEFT ? 62 : fly.dir & RIGHT ? 98 : 84;
    const int ty = fly.dir & UP ? 19 : fly.dir & DOWN ? 34 : 26;
    fly.x += LV_CLAMP(-4, tx - fly.x, 4);
    fly.y += LV_CLAMP(-3, ty - fly.y, 3);
    if (fly.show) {
        fly.show--;
    }
}

static void render(void) {
    memset(mask, 0, sizeof(mask));
    switch (scene) {
    case SCENE_NUM:
        draw_calc();
        break;
    case SCENE_FUNC:
        draw_fly();
        break;
    case SCENE_SYM:
        draw_spell();
        break;
    case SCENE_MOUSE:
        draw_hunt();
        break;
    case SCENE_CHARGE:
        draw_charge();
        break;
    case SCENE_ACT:
        draw_act();
        break;
    case SCENE_LEAVE:
        bongo_picture(&bongo_cat_both1);
        break;
    default:
        return;
    }
    if (puff) {
        draw_puff();
    }
    lv_obj_invalidate(strip);
}

static void show(enum scene next) {
    if (next == scene) {
        return;
    }
    scene = next;
    puff = 3;
    if (scene == SCENE_NONE) {
        lv_obj_add_flag(strip, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(bongo, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(bongo, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(strip, LV_OBJ_FLAG_HIDDEN);
        render();
    }
}

/* BASE only: brings another cat on stage for a number of frames. */
static void visit(enum scene next, uint8_t frames) {
    linger = frames;
    show(next);
    lv_timer_resume(timer);
}

static void step_base(void) {
    if (scene == SCENE_LEAVE) {
        if (!puff) {
            show(SCENE_NONE);
        }
    } else if (scene == SCENE_CHARGE) {
        if (!mods || mods_used || held > HELD_MAX) {
            show(SCENE_LEAVE);
        }
    } else if (scene == SCENE_ACT) {
        act.age++;
        if (act.down && act.usage == 0x2a) {
            act.age = act.age < 15 ? act.age : 6; /* keep swatting */
        } else if (linger) {
            linger--;
        } else {
            show(SCENE_NONE);
        }
    } else if (scene != SCENE_NONE) {
        if (scene == SCENE_FUNC && fly.dir) {
            linger = 10;
        } else if (linger) {
            linger--;
        } else {
            show(SCENE_LEAVE);
        }
    }
    if (mods && !mods_used && held <= HELD_MAX) {
        if (++held > HELD_MIN && (scene == SCENE_NONE || scene == SCENE_LEAVE)) {
            visit(SCENE_CHARGE, 0);
        }
    } else if (scene == SCENE_NONE) {
        lv_timer_pause(timer); /* nothing moves on BASE */
    }
}

static void on_frame(lv_timer_t *t) {
    tick++;
    step_hunt();
    step_fly();
    if (spell.text[0] && ++spell.age > SPELL_FRAMES) {
        spell.text[0] = 0;
    }
    if (calc.press) {
        calc.press--;
    }
    if (puff) {
        puff--;
    }
    if (layer_scene == SCENE_NONE) {
        step_base();
    }
    render();
}

/* ---- input ---- */

static bool create(void) {
    lv_obj_t *screen = lv_screen_active();
    if (strip) {
        return true;
    }
    for (uint32_t i = 0; screen && i < lv_obj_get_child_count(screen); i++) {
        lv_obj_t *child = lv_obj_get_child(screen, i);
        if (lv_obj_check_type(child, &lv_animimg_class)) {
            bongo = child;
            break;
        }
    }
    if (!bongo) {
        return false; /* the status screen is not up yet */
    }
    strip = lv_image_create(screen);
    lv_image_set_src(strip, &mask_image);
    lv_obj_set_style_image_recolor(strip, lv_color_black(), 0);
    lv_obj_set_style_image_recolor_opa(strip, LV_OPA_COVER, 0);
    lv_obj_set_pos(strip, 0, STRIP_Y);
    timer = lv_timer_create(on_frame, FRAME_MS, NULL);
    return true;
}

/* Layer numbers from cornix.keymap, including the auto shift copies. */
static enum scene scene_for(uint8_t layer) {
    switch (layer) {
    case 1:
    case 7:
    case 8:
        return SCENE_NUM;
    case 2:
    case 9:
        return SCENE_FUNC;
    case 3:
    case 10:
        return SCENE_SYM;
    case 5:
    case 6:
        return SCENE_MOUSE;
    default:
        return SCENE_NONE;
    }
}

void cat_layer(uint8_t layer) {
    const enum scene next = scene_for(layer);
    hunt.slow = layer == 6;
    if (next == layer_scene || !create()) {
        return;
    }
    layer_scene = next;
    hunt.dir = fly.dir = 0;
    hunt.attack = hunt.hop = hunt.scroll = 0;
    fly.show = calc.press = 0;
    spell.text[0] = 0;
    memset(calc.text, 0, sizeof(calc.text));
    show(next == SCENE_NONE ? SCENE_LEAVE : next);
    lv_timer_resume(timer);
}

void cat_locks(uint8_t indicators) { locks = indicators & 7; }

static void hold(uint8_t *dir, uint8_t bit, bool pressed) {
    *dir = pressed ? *dir | bit : *dir & ~bit;
}

void cat_click(void) {
    if (layer_scene != SCENE_NONE || !create() || hunt.attack) {
        return;
    }
    hunt.attack = ATTACK_FRAMES;
    visit(SCENE_MOUSE, ATTACK_FRAMES + 3);
}

/* MOUSE layer only, so that the knob leaves the bongo cat alone on BASE. */
void cat_scroll(bool up) {
    if (layer_scene == SCENE_MOUSE) {
        hunt.scroll_up = up;
        hunt.scroll = 7;
    }
}

/* Key positions of the MOUSE layer. */
void cat_position(uint8_t position, bool pressed) {
    if (layer_scene != SCENE_MOUSE) {
        return;
    }
    switch (position) {
    case 2:
        hold(&hunt.dir, UP, pressed);
        break;
    case 13:
        hold(&hunt.dir, LEFT, pressed);
        break;
    case 14:
        hold(&hunt.dir, DOWN, pressed);
        break;
    case 15:
        hold(&hunt.dir, RIGHT, pressed);
        break;
    case 18:
    case 19:
    case 20:
        if (pressed && !hunt.attack) {
            hunt.attack = ATTACK_FRAMES;
        }
        break;
    }
}

/* US layout, HID usages 0x1E to 0x38. */
static char to_char(uint8_t usage, bool shift) {
    static const char plain[] = "1234567890\0\0\0\0 -=[]\\#;'`,./";
    static const char shifted[] = "!@#$%^&*()\0\0\0\0 _+{}|~:\"~<>?";
    if (usage >= 0x1e && usage <= 0x38) {
        return (shift ? shifted : plain)[usage - 0x1e];
    }
    return 0;
}

static void calc_key(uint8_t usage, char c) {
    const size_t n = strlen(calc.text);
    if (usage == 0x2a) { /* Backspace */
        if (n) {
            calc.text[n - 1] = 0;
        }
    } else if (usage == 0x28 || usage == 0x2b || c == ' ') { /* Enter, Tab, Space */
        memset(calc.text, 0, sizeof(calc.text));
    } else if (c) {
        if (n == 4) {
            memmove(calc.text, calc.text + 1, 3);
            calc.text[3] = c;
        } else {
            calc.text[n] = c;
        }
    } else {
        return;
    }
    calc.press = 3;
    calc.paw = !calc.paw;
    render();
}

static void fly_key(uint8_t usage, bool pressed) {
    static const char *const f_keys[] = {"F1", "F2", "F3", "F4",  "F5",  "F6",
                                         "F7", "F8", "F9", "F10", "F11", "F12"};
    const char *label = NULL;
    switch (usage) {
    case 0x4f:
        hold(&fly.dir, RIGHT, pressed);
        break;
    case 0x50:
        hold(&fly.dir, LEFT, pressed);
        break;
    case 0x51:
        hold(&fly.dir, DOWN, pressed);
        break;
    case 0x52:
        hold(&fly.dir, UP, pressed);
        break;
    case 0x4a:
        label = "HOME";
        break;
    case 0x4b:
        label = "PGUP";
        break;
    case 0x4d:
        label = "END";
        break;
    case 0x4e:
        label = "PGDN";
        break;
    default:
        if (usage >= 0x3a && usage <= 0x45) {
            label = f_keys[usage - 0x3a];
        }
    }
    if (pressed && (usage == 0x4f || usage == 0x50)) {
        fly.left = usage == 0x50;
    }
    if (pressed && label) {
        fly.label = label;
        fly.show = 14;
        render();
    }
}

/* Short name for a shortcut, such as COPY, or C+K when it has none. */
static void shortcut_name(uint8_t usage, uint8_t with, char *out) {
    static const struct {
        uint8_t usage, mask; /* mask: any of these modifiers will do */
        char name[9];
    } names[] = {
        {0x04, CTRL | GUI, "ALL"},  {0x06, CTRL | GUI, "COPY"},   {0x19, CTRL | GUI, "PASTE"},
        {0x1b, CTRL | GUI, "CUT"},  {0x16, CTRL | GUI, "SAVE"},   {0x09, CTRL | GUI, "FIND"},
        {0x1a, CTRL | GUI, "CLOSE"}, {0x15, CTRL | GUI, "RELOAD"}, {0x2c, CTRL, "LANG"},
        {0x17, CTRL, "NEW TAB"},    {0x17, GUI, "TERM"},          {0x0f, GUI, "LOCK"},
        {0x3d, ALT, "QUIT"},        {0x2b, ALT | GUI, "SWITCH"},
    };
    const bool shift = with & SHIFT;
    size_t n = 0;

    if (usage == 0x4c) {
        strcpy(out, "DEL");
        return;
    }
    if (usage == 0x28 && !(with & ~SHIFT)) {
        strcpy(out, "ENTER");
        return;
    }
    if (usage == 0x2a) {
        strcpy(out, "DEL WORD");
        return;
    }
    if (usage == 0x2b && with & CTRL) {
        strcpy(out, shift ? "< TAB" : "TAB >");
        return;
    }
    if (usage == 0x1d && with & (CTRL | GUI)) {
        strcpy(out, shift ? "REDO" : "UNDO");
        return;
    }
    if (usage == 0x16 && shift && with & GUI) {
        strcpy(out, "SNIP");
        return;
    }
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (names[i].usage == usage && with & names[i].mask && !(with & ~(names[i].mask | SHIFT))) {
            strcpy(out, names[i].name);
            return;
        }
    }
    if (with & CTRL) {
        out[n++] = 'C';
    }
    if (with & SHIFT) {
        out[n++] = 'S';
    }
    if (with & ALT) {
        out[n++] = 'A';
    }
    if (with & GUI) {
        out[n++] = 'W';
    }
    const char c = usage >= 0x04 && usage <= 0x1d ? 'A' + usage - 0x04 : to_char(usage, false);
    if (c && c != ' ') {
        out[n++] = '+';
        out[n++] = c;
    }
    out[n] = 0;
    if (usage == 0x28 || usage == 0x29) {
        strcpy(out + n, usage == 0x28 ? "+ENT" : "+ESC");
    }
}

static void base_key(uint8_t usage, uint8_t with, bool pressed) {
    if (usage >= 0x4f && usage <= 0x52) {
        fly_key(usage, pressed);
        if (pressed) {
            mods_used = true;
            visit(SCENE_FUNC, 10);
        }
        return;
    }
    if (!pressed) {
        if (usage == act.usage) {
            act.down = false;
        }
        return;
    }
    if (with & ~SHIFT || usage == 0x4c || (usage == 0x28 && with)) {
        shortcut_name(usage, with, spell.text);
        spell.age = 0;
        held = 0; /* still holding, as in Alt+Tab, Tab: charge again afterwards */
        visit(SCENE_SYM, 13);
        render();
        return;
    }
    mods_used = true;
    if (usage >= 0x28 && usage <= 0x2c) { /* Enter, Esc, Backspace, Tab, Space */
        static const uint8_t frames[] = {6, 9, 6, 6, 2};
        act.usage = usage;
        act.age = 0;
        act.back = with & SHIFT;
        act.down = true;
        act.paw = !act.paw;
        hunt.attack = 0;
        fly.dir = 0;
        visit(SCENE_ACT, frames[usage - 0x28]);
        puff = 0; /* too short for the change-over sparkle */
        render();
        return;
    }
    /* Plain typing: straight back to the bongo cat. */
    if (scene == SCENE_ACT) {
        if (act.usage != 0x2c) { /* a hop is short enough to finish */
            show(SCENE_NONE);
        }
        return;
    }
    if (scene != SCENE_NONE && scene != SCENE_LEAVE) {
        hunt.attack = 0;
        fly.dir = 0;
        show(SCENE_LEAVE);
    }
}

void cat_key(uint8_t usage, uint8_t with, bool pressed) {
    if (usage >= 0xe0 && usage <= 0xe7) {
        const uint8_t bits = with | 1 << (usage - 0xe0);
        mods = pressed ? mods | bits : mods & ~bits;
        if (pressed) {
            mods_used = false;
            held = 0;
            if (layer_scene == SCENE_NONE && create()) {
                lv_timer_resume(timer);
            }
        }
        return;
    }
    if (!create()) {
        return;
    }

    const char c = to_char(usage, (with | mods) & SHIFT);
    switch (layer_scene) {
    case SCENE_NONE:
        base_key(usage, with | mods, pressed);
        break;
    case SCENE_FUNC:
        fly_key(usage, pressed);
        break;
    case SCENE_NUM:
        if (pressed) {
            calc_key(usage, c);
        }
        break;
    case SCENE_SYM:
        if (pressed && c && c != ' ') {
            /* While typing fast, skip the flight so every symbol gets shown. */
            spell.age = spell.text[0] && spell.age < 8 ? 3 : 0;
            spell.text[0] = c;
            spell.text[1] = 0;
            render();
        }
        break;
    case SCENE_MOUSE:
        if (pressed && usage == 0x2c) {
            hunt.hop = 3;
        } else if (pressed && (usage == 0x4b || usage == 0x4e)) {
            cat_scroll(usage == 0x4b);
        }
        break;
    default:
        break;
    }
}
