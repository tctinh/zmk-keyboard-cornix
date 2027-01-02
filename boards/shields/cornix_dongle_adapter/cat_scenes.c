/*
 * SPDX-License-Identifier: MIT
 *
 * Cat animations for the dongle screen, one per layer. They replace the bongo
 * cat while NUM (calculator), FUNC (wizard), SYS (control desk) or MOUSE (hunt) is
 * active. Keys that move the cursor bring the rocket. On BASE they appear for a moment:
 * the wizard for shortcuts and held modifiers, the rocket for the arrow keys and
 * the leap for clicks. Backspace, Enter, Esc, Tab and Space each have a short act.
 *
 * While the computer reports Vietnamese input, every cat wears a non la.
 *
 * Everything is drawn into a small picture that LVGL shows in the strip between
 * the status icons and the modifier icons.
 */
#include <lvgl.h>
#include <string.h>

#include "cat_scenes.h"
#include "modifier_symbols.h"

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

enum scene { SCENE_NONE, SCENE_NUM, SCENE_ROCKET, SCENE_WIZARD, SCENE_DESK, SCENE_MOUSE, SCENE_CHARGE, SCENE_ACT, SCENE_LEAVE };
enum { CTRL = 0x11, SHIFT = 0x22, ALT = 0x44, GUI = 0x88 };
enum { UP = 1, LEFT = 2, DOWN = 4, RIGHT = 8 };

LV_IMG_DECLARE(bongo_cat_left1);
LV_IMG_DECLARE(bongo_cat_left2);
LV_IMG_DECLARE(bongo_cat_right1);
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
static const char *const glasses[] = {
    "ooooooooooooooo", "o#####ooooooooo", "o#ooo#oo#####oo", "o#o#o####ooo#oo",
    "o#ooo#oo#o#o#oo", "o#####oo#ooo#oo", "oooooooo#####oo", NULL};
/* A letter that is being deleted. */
static const char *const crossed[] = {
    "###########", "#ooooooooo#", "#ooooooooo#", "#oo#ooo#oo#", "#ooo#o#ooo#", "#oooo#oooo#",
    "#ooo#o#ooo#", "#oo#ooo#oo#", "#ooooooooo#", "#ooooooooo#", "###########", NULL};
/* Paper plane, flying left. */
static const char *const plane[] = {
    "............###", ".........###oo#", "......###ooo##.", "...###oooo##o#.", "###ooooo##oo#..",
    "..###o##oooo#..", ".....#ooooo#...", ".....#o##oo#...", ".....##..###...", NULL};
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
/* For the bongo cat: ear cups, and the band that joins them. */
static const char *const headset[] = {
    "ooo..................o###o.", "o##o................o#####o", "o##o................##ooo##",
    "o##o................##o#o##", "o##o................##ooo##", "ooo.................o#####o",
    ".....................o###o.", NULL};
static const char *const band[] = {
    ".#####.....", ".#########.", "......#####", ".........##", NULL};
static const char *const monocle[] = {
    "..###..", ".#ooo#.", "#oo##o#", "#o####o", "#oo##o#", ".#ooo#.", "..###..", NULL};
static const char *const star_a[] = {"..#..", "..#..", "#####", "..#..", "..#..", NULL};

static struct {
    uint8_t lum, alpha;
} mask[STRIP_W * STRIP_H];
static const lv_image_dsc_t mask_image = {
    .header.magic = LV_IMAGE_HEADER_MAGIC,
    .header.cf = LV_COLOR_FORMAT_AL88,
    .header.w = STRIP_W,
    .header.h = STRIP_H,
    .header.stride = STRIP_W * 2,
    .data_size = sizeof(mask),
    .data = (const uint8_t *)mask,
};
/* Stars outside the strip. This picture lies behind everything else. */
#define SCREEN_H 64
static uint8_t sky_mask[STRIP_W * SCREEN_H];
static const lv_image_dsc_t sky_image = {
    .header.magic = LV_IMAGE_HEADER_MAGIC,
    .header.cf = LV_COLOR_FORMAT_A8,
    .header.w = STRIP_W,
    .header.h = SCREEN_H,
    .header.stride = STRIP_W,
    .data_size = sizeof(sky_mask),
    .data = sky_mask,
};
static lv_obj_t *sky_layer;
static int temperature;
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
static bool sleepy; /* a half needs charging */
static bool viet; /* Vietnamese input is on */
static const char *os_name = "";
static uint32_t tick;

static struct {
    int x, y;
    uint8_t dir;
    bool right;
    uint8_t attack; /* frames left of the leap */
    uint8_t hop;    /* frames left of the hop */
    uint8_t scroll; /* frames until the cat gets up again */
    bool scroll_up;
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

/* Paper planes and deleted letters in the air, one for each press. */
#define THROWN 8
#define FLIGHT_FRAMES 9
static struct {
    uint8_t usage; /* the key that threw it, 0 when free */
    uint8_t age;
    uint8_t lane; /* lower or higher, so that quick ones do not cover each other */
} thrown[THROWN];

/* ---- drawing, in screen coordinates ---- */

static void dot(int x, int y, bool on) {
    /* Stay clear of the modifier icons and the auto shift box. */
    if (x < 0 || x >= STRIP_W || y < STRIP_Y || y >= STRIP_Y + STRIP_H || (y >= 46 && x < 62)) {
        return;
    }
    mask[(y - STRIP_Y) * STRIP_W + x].lum = on ? 0 : 0xff;
    mask[(y - STRIP_Y) * STRIP_W + x].alpha = 0xff;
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

/*
 * A conical straw hat with its tip at cx, top. It is w wide to each side, h high
 * and turned clockwise by lean / 64.
 */
static void non_la(int cx, int top, int w, int h, int lean) {
    if (!viet) {
        return;
    }
    for (int dy = -w / 2; dy <= h + w / 2; dy++) {
        for (int dx = -w - 4; dx <= w + 4; dx++) {
            /* Where this dot is on the upright hat, in 1/64 pixels. */
            const int u = LV_ABS(dx * 64 + dy * lean), v = dy * 64 - dx * lean;
            const int roof = u * h / w, brim = h * 64 + 64 - 64 * u / (w * 64);
            if (u > w * 64 + 32 || v < roof - 32 || v > brim + 32) {
                continue;
            }
            const bool weave = w > 11 && LV_ABS(v - h * 40) < 32 && (dx + 64) % 3;
            dot(cx + dx, top + dy, v < roof + 72 || v > brim - 32 || weave);
        }
    }
}

/* On the bongo cat, tipped to sit flat between its ears. */
static void bongo_hat(int dy) { non_la(CAT_X + 32, CAT_Y - 5 + dy, 13, 9, 14); }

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

/* ---- stars ---- */

static struct {
    int x, y;   /* how far they have drifted */
    int dx, dy; /* direction they stream against; 0 while just drifting */
    uint8_t rush; /* frames of quicker drift after a key */
} sky;

static void step_stars(int dx, int dy) {
    sky.dx = dx;
    sky.dy = dy;
    if (dx || dy) {
        sky.x = (sky.x + 128 - dx * 6) % 128;
        sky.y = (sky.y + SCREEN_H - dy * (scene == SCENE_ROCKET ? 3 : 2)) % SCREEN_H;
    } else if (sky.rush || tick % 4 == 0) {
        sky.x = (sky.x + 127) % 128;
    }
    if (sky.rush) {
        sky.rush--;
    }
}

/* Whether the bongo cat or its desk is at this spot, or right next to it. */
static bool behind_bongo(int x, int y) {
    static uint8_t top[50]; /* first drawn row of each column */
    const lv_image_dsc_t *img = &bongo_cat_none;
    const int stride = (img->header.w + 7) / 8;
    if (!top[0]) {
        for (int i = 0; i < 50; i++) {
            while (top[i] < img->header.h - 1 &&
                   !(img->data[8 + top[i] * stride + i / 8] >> (7 - i % 8) & 1)) {
                top[i]++;
            }
        }
    }
    return x >= CAT_X && x < CAT_X + 50 && y + 2 >= CAT_Y + top[x - CAT_X];
}

/*
 * The thermometer continues the row of the USB and Bluetooth symbols: 9 x 14 pixels
 * like them, the same 6 pixels further on, with the number where Bluetooth has its
 * profile number and in the same digits.
 */
#define THERMO_X 38
#define THERMO_Y 4
#define NUMBER_X (THERMO_X + 11)

static void sky_rows(const char *const *rows, int count, int x, int y) {
    for (int j = 0; j < count; j++) {
        for (int i = 0; rows[j][i]; i++) {
            if (rows[j][i] == '#') {
                sky_mask[(y + j) * STRIP_W + x + i] = 0xff;
            }
        }
    }
}

static void draw_thermometer(void) {
    static const char *const glass[] = {
        "...###...", "..#...#..", "..#...#..", "..#...##.", "..#...#..", "..#...##.", "..#...#..",
        "..#...##.", "..#...#..", ".#..#..#.", "#.#####.#", "#.#####.#", ".#.###.#.", "..#####.."};
    static const char *const unit[] = {".#...##", "#.#.#..", ".#..#..", "....#..", ".....##"};
    static const char *const digits[10][6] = {
        {".###.", "##.##", "##.##", "##.##", "##.##", ".###."},
        {"..##.", ".###.", ".###.", "..##.", "..##.", "..##."},
        {".###.", "##.##", "...##", "..##.", ".##..", "#####"},
        {".###.", "#..##", "..##.", "...##", "##.##", ".###."},
        {"...#.", "..##.", ".###.", "##.#.", "#####", "...#."},
        {".####", ".#...", ".###.", "...##", "##.##", ".###."},
        {".###.", "##...", "####.", "##.##", "##.##", ".###."},
        {"#####", "...##", "..##.", "..##.", ".##..", ".##.."},
        {".###.", "##.##", ".###.", "##.##", "##.##", ".###."},
        {".###.", "##.##", "##.##", ".####", "...##", ".###."}};

    if (!temperature) {
        return;
    }
    sky_rows(glass, 14, THERMO_X, THERMO_Y);
    /* It fills up between 30 and 90 degrees. */
    const int full = LV_CLAMP(0, (temperature - 30) / 10 + 1, 7);
    for (int i = 0; i < full; i++) {
        sky_mask[(THERMO_Y + 8 - i) * STRIP_W + THERMO_X + 4] = 0xff;
    }
    sky_rows(unit, 5, NUMBER_X, THERMO_Y + 1);
    int x = NUMBER_X;
    for (int place = temperature > 99 ? 100 : 10; place; place /= 10, x += 6) {
        sky_rows(digits[temperature / place % 10], 6, x, THERMO_Y + 7);
    }
}

/* One dot of a star, anywhere on the screen where it does not disturb any text. */
static void star_dot(int x, int y, bool with_bongo) {
    const int edge = left_edge();
    if (x < 0 || x >= STRIP_W || y < 0 || y >= SCREEN_H || (with_bongo && behind_bongo(x, y)) ||
        (y < STRIP_Y && x >= 82) ||                     /* battery levels */
        (temperature && y < THERMO_Y + 15 && x >= THERMO_X - 2 && x < NUMBER_X + 19) ||
        (y >= STRIP_Y + STRIP_H && x >= CAT_X - 1) ||   /* layer name */
        (edge > 3 && x < edge && y > 33 && y < 47)) {   /* lock lights */
        return;
    }
    if (y >= STRIP_Y && y < STRIP_Y + STRIP_H && (y < 46 || x >= 62)) {
        dot(x, y, true);
    } else {
        sky_mask[y * STRIP_W + x] = 0xff;
    }
}

/* Stars all over the screen, some of them twinkling, behind the bongo cat if it is there. */
static void draw_stars(bool with_bongo) {
    memset(sky_mask, 0, sizeof(sky_mask));
    for (int i = 0; i < 34; i++) {
        /* Steps that spread out evenly without looking regular. */
        const int x = (i * 97 + 5 + sky.x) % 128, y = (i * 37 + 9 + sky.y) % SCREEN_H;
        star_dot(x, y, with_bongo);
        for (int k = 1; k < 5 && sky.dx; k++) {
            star_dot(x + sky.dx * k, y, with_bongo);
        }
        for (int k = 1; k < 3 && !sky.dx && sky.dy; k++) {
            star_dot(x, y + sky.dy * k, with_bongo);
        }
        if (!sky.dx && !sky.dy && (tick / 8 + i * 5) % 9 == 0) {
            star_dot(x - 1, y, with_bongo);
            star_dot(x + 1, y, with_bongo);
            star_dot(x, y - 1, with_bongo);
            star_dot(x, y + 1, with_bongo);
        }
    }
    draw_thermometer();
    lv_obj_invalidate(sky_layer);
}

/* ---- scenes ---- */

#define ATTACK_FRAMES 9
#define LEAP_FRAMES 5

/* Scrolling: the cat lies stretched out, and the stars stream up or down. */
static void draw_lounge(void) {
    const int x = 89, y = 42, sway = tick / 5 % 4;

    sprite(stalk, x, y, false);
    /* A lazy tail. */
    line(x + 33, y + 6, x + 36, y + 3);
    line(x + 36, y + 3, x + 36 + (sway == 0 ? -2 : sway == 2 ? 2 : 0), y - 1);
    if (tick / 4 % 10 == 0) { /* blink */
        for (int i = 0; i < 2; i++) {
            dot(x + 3 + i * 5, y + 4, false);
        }
    }
    non_la(x + 6, y - 4, 9, 6, 0);
}

static void draw_hunt(void) {
    static const int8_t arc[LEAP_FRAMES] = {0, 8, 12, 8, 0};
    static const int8_t rays[8][2] = {{12, 0}, {8, 7},   {0, 10}, {-8, 7},
                                      {-12, 0}, {-8, -7}, {0, -10}, {8, -7}};
    const int leap = ATTACK_FRAMES - hunt.attack;

    if (hunt.attack && leap < LEAP_FRAMES) {
        draw_stars(false);
        sprite(pounce, 90 + (hunt.x - 96) * leap / (LEAP_FRAMES - 1), 33 - arc[leap], false);
        non_la(96 + (hunt.x - 96) * leap / (LEAP_FRAMES - 1), 29 - arc[leap], 9, 6, 0);
        return;
    }
    draw_stars(false);
    const bool lounging = hunt.scroll && !hunt.attack;
    /* The cat needs more room lying down. */
    sprite(hunt.dir && tick % 2 ? mouse_b : mouse_a, lounging ? LV_MIN(hunt.x, 65) : hunt.x,
           hunt.y, hunt.right);
    if (lounging) {
        draw_lounge();
        return;
    }
    if (hunt.attack) {
        for (int i = 0; i < 8; i++) {
            const int x = hunt.x + 8 + rays[i][0], y = hunt.y + 4 + rays[i][1];
            line(x, y, x + rays[i][0] / 3, y + rays[i][1] / 3);
        }
    }
    const int up = hunt.hop == 4 ? 2 : hunt.hop == 5 || hunt.hop == 3 ? 1 : 0;
    if (hunt.hop == 1 || hunt.hop == 2) { /* dust from the landing */
        const int d = (2 - hunt.hop) * 2;
        box(93 - d, 44 - d, 94 - d, 45 - d, true);
        dot(90 - d, 46 - d, true);
        box(121 + d, 44 - d, 122 + d, 45 - d, true);
        dot(125 + d, 46 - d, true);
    }
    sprite(tick / 5 % 2 ? tail_a : tail_b, 110, 42 - up, false);
    sprite(sit, 97, 35 - up, false);
    non_la(103, 30 - up, 10, 7, 0);
}

static void step_hunt(void) {
    const int step = 4;
    if (hunt.hop) {
        hunt.hop--;
    }
    if (hunt.scroll) {
        hunt.scroll--;
    }
    if (hunt.attack) {
        hunt.attack--;
        return;
    }
    hunt.x += (!!(hunt.dir & RIGHT) - !!(hunt.dir & LEFT)) * step;
    hunt.y += (!!(hunt.dir & DOWN) - !!(hunt.dir & UP)) * 3;
    if (hunt.dir & (LEFT | RIGHT)) {
        hunt.right = hunt.dir & RIGHT;
    }
    hunt.x = LV_CLAMP(left_edge(), hunt.x, 72);
    hunt.y = LV_CLAMP(20, hunt.y, 36);
}

#define SPELL_FRAMES 22

/* The cat holds its wand up in the raised paw, clear of the desk, and swings it
 * forward to cast. tx, ty is the middle of the star at the tip. */
static void draw_wizard(bool cast, int *tx, int *ty) {
    /* 'o' keeps the stick and the background away from the star. */
    static const char *const star[] = {"...o#o...", "...o#o...", "..oo#oo..", "ooo###ooo", "#########",
                                       "ooo###ooo", "..oo#oo..", "...o#o...", "...o#o...", "...ooo...",
                                       NULL};
    *tx = cast ? 77 : 82;
    *ty = cast ? 32 : 26;
    bongo_picture(&bongo_cat_right1);
    bongo_hat(0);
    sprite(monocle, 103, 40, false);
    dot(111, 45, true); /* its chain */
    dot(113, 46, true);
    dot(115, 45, true);
    line(90, 43, *tx + 1, *ty + 2);
    line(91, 43, cast ? 86 : 88, cast ? 39 : 37); /* thicker where it is held */
    sprite(star, *tx - 4, *ty - 4, false);
    if (tick % 4 < 2) { /* glitter */
        dot(*tx - 3, *ty - 3, true);
        dot(*tx + 3, *ty - 3, true);
        dot(*tx - 3, *ty + 3, true);
        dot(*tx + 3, *ty + 3, true);
    }
}

static void draw_spell(void) {
    const int n = strlen(spell.text);
    int tx, ty;

    draw_stars(true);
    draw_wizard(n && spell.age < 2, &tx, &ty);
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
            dot(tx + sparks[i][0], ty + sparks[i][1], true);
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

    draw_stars(true);
    draw_wizard(false, &tx, &ty);
    for (int i = 0; i < 4; i++) {
        if (!(mods & names[i].mask)) {
            continue;
        }
        const int8_t *at = ring[(tick + n * 2) % 8];
        box(tx + at[0], ty + at[1], tx + 1 + at[0], ty + 1 + at[1], true);
        /* Two columns; above the lock label there is room for just two rows of text. */
        text(names[i].name, n % 2 ? 37 : 3, n < 2 ? 19 : 27, 1);
        n++;
    }
}

static void throw_one(uint8_t usage) {
    static uint8_t count;
    int slot = 0;
    for (int i = 0; i < THROWN; i++) { /* a free one, or else the oldest */
        if (!thrown[i].usage) {
            slot = i;
            break;
        }
        if (thrown[i].age > thrown[slot].age) {
            slot = i;
        }
    }
    thrown[slot].usage = usage;
    thrown[slot].age = 0;
    thrown[slot].lane = count++ % 3;
}

static bool step_thrown(void) {
    bool any = false;
    for (int i = 0; i < THROWN; i++) {
        if (thrown[i].usage) {
            any = true;
            if (++thrown[i].age >= FLIGHT_FRAMES) {
                thrown[i].usage = 0; /* this frame still wipes it off */
            }
        }
    }
    return any;
}

static void thrown_at(int i, int age, int *x, int *y) {
    static const int8_t glide[FLIGHT_FRAMES][2] = {{66, 37}, {57, 33}, {47, 28},
                                                   {36, 24}, {24, 21}, {11, 20},
                                                   {-3, 20}, {-18, 21}, {-33, 22}};
    if (thrown[i].usage == 0x28) {
        *x = glide[age][0];
        *y = glide[age][1];
    } else { /* letters go up and come down again */
        *x = 68 - age * 10;
        *y = 34 - age * (8 - age) * 3 / 4;
    }
    *y += thrown[i].lane * 4;
}

static void draw_thrown(void) {
    int x, y;
    for (int i = 0; i < THROWN; i++) {
        if (!thrown[i].usage) {
            continue;
        }
        for (int age = LV_MAX(thrown[i].age - 3, 0); age < thrown[i].age; age++) { /* trail */
            thrown_at(i, age, &x, &y);
            dot(x + 14, y + 5, true);
            dot(x + 18, y + 7, true);
        }
        thrown_at(i, thrown[i].age, &x, &y);
        if (thrown[i].usage == 0x28) {
            sprite(plane, x, y, false);
        } else {
            sprite(crossed, x, y, false);
        }
    }
}

/* Backspace: the paws take turns swatting letters away. */
static void draw_swat(void) {
    draw_stars(true);
    bongo_picture((act.age / 2 + act.paw) % 2 ? &bongo_cat_left2 : &bongo_cat_right2);
    bongo_hat(0);
    draw_thrown();
}

/* Both paws hit the desk: sparks fly off at once, then dust drifts away. */
static void draw_slam(int age) {
    bongo_picture(age < 2 ? &bongo_cat_both2 : &bongo_cat_both1);
    bongo_hat(0);
    if (age == 0) {
        line(85, 39, 82, 36);
        line(83, 42, 78, 41);
        line(122, 44, 125, 41);
        line(123, 48, 127, 48);
    } else if (age < 3) {
        const int d = age * 3;
        box(83 - d, 40 - d, 85 - d, 42 - d, false);
        box(78 - d, 41 - age, 79 - d, 42 - age, true);
        dot(86 - age, 35 - d, true);
        box(121 + age, 44 - d, 123 + age, 46 - d, false);
        dot(126, 47 - d, true);
    }
}

/* Enter: both paws slam the desk and send off a paper plane. */
static void draw_send(void) {
    draw_stars(true);
    if (act.age < 3) {
        draw_slam(act.age);
    } else {
        bongo_picture(&bongo_cat_none);
        bongo_hat(0);
    }
    draw_thrown();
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
    bongo_hat(LV_MIN(dy, 8)); /* the hat never goes below the desk */
}

/* Space: a small hop on the spot, landing with both paws on the desk. */
static void draw_hop(void) {
    const int dy = act.age ? -2 : -1;
    draw_stars(true);
    if (act.age > 1) {
        draw_slam(act.age - 2);
        return;
    }
    shifted_cat(dy);
    line(CAT_X + 11, CAT_Y + 14 + dy, CAT_X + 41, CAT_Y + 19 + dy); /* belly */
}

/* Esc: the cat drops behind the desk and peeks out again. */
static void draw_duck(void) {
    static const int8_t depth[] = {4, 9, 16, 16, 9, 9, 4, 4, 4, 2};
    draw_stars(true);
    shifted_cat(depth[LV_MIN(act.age, sizeof(depth) - 1)]);
    if (act.age > 1 && act.age < 6) {
        text("!", 98, 20, 1);
    }
}

/* Tab: the cat measures out the gap; Shift+Tab reels it back in. */
static void draw_measure(void) {
    static const uint8_t reach[] = {12, 30, 46, 58, 58, 58, 40, 16};
    const int last = sizeof(reach) - 1, step = LV_MIN(act.age, last);
    const int from = 74, full = reach[act.back ? last - step : step];
    const int end = LV_MAX(from - full, left_edge());

    draw_stars(true);
    bongo_picture(step % 4 < 2 ? &bongo_cat_left2 : &bongo_cat_both1);
    bongo_hat(0);
    box(from, 31, from + 11, 42, false); /* the case */
    box(from + 4, 35, from + 7, 38, false);
    line(end, 37, from, 37); /* the tape */
    line(end, 42, from, 42);
    line(end, 35, end, 44);
    for (int x = from - 4, i = 1; x > end + 1; x -= 4, i++) {
        line(x, 38, x, i % 3 ? 39 : 40);
    }
}

static void draw_act(void) {
    switch (act.usage) {
    case 0x28:
        draw_send();
        break;
    case 0x29:
        draw_duck();
        break;
    case 0x2a:
        draw_swat();
        break;
    case 0x2b:
        draw_measure();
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

    draw_stars(true);
    for (int y = 19; y <= bottom; y++) { /* nothing shines through the calculator */
        for (int x = 4; x <= 75; x++) {
            dot(x, y, false);
        }
    }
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
    bongo_hat(0);
    sprite(glasses, CAT_X + 17, CAT_Y + 7, false);
}

/* SYS: the bongo cat at the control desk, with the system or the last command on its screen. */
static void draw_desk(void) {
    const bool low = left_edge() > 3; /* a lock label needs the bottom left */
    const bool busy = spell.text[0] && spell.age < 8;
    const char *const s = spell.text[0] ? spell.text : os_name;
    const int bottom = low ? 35 : 42, n = strlen(s), k = n < 4 && !low ? 2 : 1;

    draw_stars(true);
    for (int y = 19; y <= bottom; y++) {
        for (int x = 3; x <= 66; x++) {
            dot(x, y, y == 19 || y == bottom || x == 3 || x == 66);
        }
    }
    dot(3, 19, false);
    dot(66, 19, false);
    dot(3, bottom, false);
    dot(66, bottom, false);
    if (!low) {
        box(30, 43, 39, 44, true);
        line(24, 45, 45, 45);
    }
    if (!busy || spell.age > 1) {
        const int height = 8 * k;
        text(s, 35 - (n * 9 - 1) * k / 2, 20 + (bottom - 20 - height) / 2, k);
    }
    if (busy) { /* a line sweeps over the screen */
        const int y = 21 + spell.age * (bottom - 22) / 8;
        if (y < bottom) {
            line(5, y, 64, y);
        }
    }
    /* The control box, with lights that take turns and a lever in the cat's paw. */
    const bool pull = busy && spell.age < 4;
    bongo_picture(pull ? &bongo_cat_left2 : &bongo_cat_right1);
    for (int y = 40; y <= 50; y++) {
        for (int x = 68; x <= 84; x++) {
            dot(x, y, y == 40 || y == 50 || x == 68 || x == 84);
        }
    }
    for (int i = 0; i < 3; i++) {
        const int x = 70 + i * 5;
        box(x, 44, x + 2, 46, busy ? (spell.age + i) % 2 : tick / 6 % 3 == (uint32_t)i);
    }
    if (pull) {
        line(85, 44, 89, 47);
        box(88, 46, 90, 48, true);
    } else {
        line(82, 39, 87, 36);
        line(82, 40, 88, 37);
        box(87, 34, 90, 37, true);
    }
    sprite(headset, 92, 39, false);
    line(114, 45, 111, 46); /* the microphone */
    line(111, 46, 107, 46);
    box(105, 45, 106, 46, true);
    if (!viet) {
        sprite(band, 102, 33, false);
    }
    bongo_hat(0);
}

static void draw_fly(void) {
    draw_stars(false);
    sprite(fly.dir || tick % 2 ? (tick % 2 ? flame_a : flame_b) : flame_b,
           fly.left ? fly.x + 24 : fly.x - 4, fly.y + 9, fly.left);
    sprite(rocket, fly.x, fly.y, fly.left);
    non_la(fly.left ? fly.x + 11 : fly.x + 14, fly.y - 4, 9, 6, 0);
    if (scene == SCENE_ROCKET && fly.show && fly.label) {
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
    const int ty = fly.dir & UP ? (viet ? 23 : 19) : fly.dir & DOWN ? 34 : 26;
    fly.x += LV_CLAMP(-4, tx - fly.x, 4);
    fly.y += LV_CLAMP(-3, ty - fly.y, 3);
    if (fly.show) {
        fly.show--;
    }
}

/* Zs drift up from the cat while a half needs charging. */
static void draw_zs(void) {
    static const char *const z[3][7] = {{"###", ".#.", "###"},
                                        {"####", "..#.", ".#..", "####"},
                                        {"######", "....##", "..##..", "##....", "######"}};
    static const int8_t at[3][2] = {{91, 32}, {83, 26}, {72, 20}};
    const int shown = tick / 8 % 5;
    for (int i = 0; i < 3 && i < shown; i++) {
        sprite(z[i], at[i][0], at[i][1], false);
    }
}

static void render(void) {
    memset(mask, 0, sizeof(mask));
    switch (scene) {
    case SCENE_NUM:
        draw_calc();
        break;
    case SCENE_ROCKET:
        draw_fly();
        break;
    case SCENE_WIZARD:
        draw_spell();
        break;
    case SCENE_DESK:
        draw_desk();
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
        draw_stars(true);
        bongo_picture(&bongo_cat_both1);
        bongo_hat(0);
        break;
    case SCENE_NONE:
        draw_stars(true);
        bongo_hat(0); /* on top of the animated bongo cat */
        if (sleepy) {
            draw_zs();
        }
        draw_thrown(); /* still in the air after typing went on */
        lv_obj_invalidate(strip);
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
        lv_obj_remove_flag(bongo, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(bongo, LV_OBJ_FLAG_HIDDEN);
    }
    render();
}

/* BASE only: brings another cat on stage for a number of frames. */
static void visit(enum scene next, uint8_t frames) {
    linger = frames;
    show(next);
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
            if (act.age % 3 == 0) {
                throw_one(0x2a);
            }
        } else if (linger) {
            linger--;
        } else {
            show(SCENE_NONE);
        }
    } else if (scene != SCENE_NONE) {
        if (scene == SCENE_ROCKET && fly.dir) {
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
    }
}

static void on_frame(lv_timer_t *t) {
    modifier_symbols_refresh();
    tick++;
    step_hunt();
    step_fly();
    const bool flying = step_thrown();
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
    } else if (layer_scene == SCENE_NUM && scene == SCENE_WIZARD && !spell.text[0]) {
        show(SCENE_NUM); /* the spell is over, back to the calculator */
    } else if (layer_scene == SCENE_WIZARD && scene == SCENE_ROCKET && !fly.dir && !fly.show) {
        show(SCENE_WIZARD); /* landed */
    }
    if (scene == SCENE_ROCKET) {
        step_stars(!!(fly.dir & RIGHT) - !!(fly.dir & LEFT), !!(fly.dir & DOWN) - !!(fly.dir & UP));
    } else if (scene == SCENE_MOUSE && hunt.scroll) {
        step_stars(0, hunt.scroll_up ? 1 : -1);
    } else {
        step_stars(0, 0);
        if (scene == SCENE_NONE && !sky.rush && tick % 4 && !flying) {
            return; /* on BASE, redraw only when the stars move */
        }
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
    sky_layer = lv_image_create(screen);
    lv_image_set_src(sky_layer, &sky_image);
    lv_obj_set_style_image_recolor(sky_layer, lv_color_black(), 0);
    lv_obj_set_style_image_recolor_opa(sky_layer, LV_OPA_COVER, 0);
    lv_obj_set_pos(sky_layer, 0, 0);
    lv_obj_move_to_index(sky_layer, 0);
    strip = lv_image_create(screen);
    lv_image_set_src(strip, &mask_image);
    lv_obj_set_pos(strip, 0, STRIP_Y);
    timer = lv_timer_create(on_frame, FRAME_MS, NULL);
    return true;
}

/* Layer numbers from cornix.keymap, including the auto shift copies. */
static enum scene scene_for(uint8_t layer) {
    switch (layer) {
    case 1:
    case 6:
        return SCENE_NUM;
    case 2:
    case 7:
        return SCENE_WIZARD;
    case 3:
    case 8:
        return SCENE_DESK;
    case 5:
        return SCENE_MOUSE;
    default:
        return SCENE_NONE;
    }
}

/* A spell for the wizard, or something to show on the screen of the control desk. */
static void cast(const char *name) {
    memset(spell.text, 0, sizeof(spell.text));
    strncpy(spell.text, name, sizeof(spell.text) - 1);
    spell.age = 0;
}

void cat_layer(uint8_t layer) {
    const enum scene next = scene_for(layer);
    if (!create() || next == layer_scene) {
        return;
    }
    /* After a quick visit, or when the key used up a one-shot layer. */
    const bool casting = (scene == SCENE_WIZARD || scene == SCENE_DESK) && spell.text[0];
    layer_scene = next;
    if (casting && next == SCENE_NONE) {
        linger = 13; /* let the spell finish */
        return;
    }
    hunt.dir = fly.dir = 0;
    hunt.attack = hunt.hop = hunt.scroll = 0;
    fly.show = calc.press = 0;
    spell.text[0] = 0;
    memset(calc.text, 0, sizeof(calc.text));
    show(next == SCENE_NONE ? SCENE_LEAVE : next);
}

void cat_os(const char *name) {
    if (!strcmp(name, os_name)) {
        return;
    }
    os_name = name;
    if (layer_scene == SCENE_DESK && create()) {
        cast(name);
        render();
    }
}

void cat_sleepy(bool now) {
    if (now != sleepy && create()) {
        sleepy = now;
        render();
    }
}

void cat_temperature(int celsius) {
    celsius = LV_CLAMP(0, celsius, 199);
    if (celsius && celsius < 10) {
        celsius = 10; /* two digits wide */
    }
    if (celsius == temperature || !create()) {
        return;
    }
    temperature = celsius;
    render();
}

void cat_locks(uint8_t indicators) {
    const bool now = indicators & 0x10;
    locks = indicators & 7;
    if (now == viet || !create()) {
        return;
    }
    viet = now;
    if (scene == SCENE_NONE) {
        show(SCENE_LEAVE); /* a sparkle as the hat comes on or off */
    } else {
        puff = 3;
        render();
    }
}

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
        hunt.scroll = 10;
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
    case 43:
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

/* Arrow keys, Home, End, Page Up and Page Down. */
static bool moves(uint8_t usage) { return usage >= 0x4a && usage <= 0x52 && usage != 0x4c; }

static void fly_key(uint8_t usage, bool pressed) {
    static const struct {
        uint8_t dir;
        const char *label;
    } keys[] = {{LEFT, "HOME"}, {UP, "PGUP"}, {0, NULL},    {RIGHT, "END"}, {DOWN, "PGDN"},
                {RIGHT, NULL},  {LEFT, NULL}, {DOWN, NULL}, {UP, NULL}};
    const uint8_t dir = keys[usage - 0x4a].dir;

    hold(&fly.dir, dir, pressed);
    if (!pressed) {
        return;
    }
    if (dir & (LEFT | RIGHT)) {
        fly.left = dir == LEFT;
    }
    fly.label = keys[usage - 0x4a].label;
    fly.show = fly.label ? 14 : 0;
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
    if (usage == 0x49 || usage == 0x46) {
        strcpy(out, usage == 0x49 ? "INS" : "PRINT");
        return;
    }
    if (usage == 0x28 && with && !(with & ~SHIFT)) {
        strcpy(out, "NEW LINE");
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

/* FUNC: the wizard casts everything, the rocket does the flying. */
static void func_key(uint8_t usage, uint8_t with, bool pressed) {
    if (moves(usage)) {
        fly_key(usage, pressed);
        if (pressed) {
            spell.text[0] = 0;
            show(SCENE_ROCKET);
        }
    } else if (pressed) {
        char name[9] = "";
        if (usage >= 0x3a && usage <= 0x45 && !with) {
            const int n = usage - 0x3a + 1;
            name[0] = 'F';
            name[1] = n < 10 ? '0' + n : '1';
            name[2] = n < 10 ? 0 : '0' + n - 10;
        } else {
            shortcut_name(usage, with, name);
        }
        cat_command(name);
    }
}

static void base_key(uint8_t usage, uint8_t with, bool pressed) {
    if (moves(usage)) {
        fly_key(usage, pressed);
        if (pressed) {
            mods_used = true;
            visit(SCENE_ROCKET, 10);
        }
        return;
    }
    if (!pressed) {
        if (usage == act.usage) {
            act.down = false;
        }
        return;
    }
    if (with & ~SHIFT || usage == 0x4c) {
        shortcut_name(usage, with, spell.text);
        spell.age = 0;
        held = 0; /* still holding, as in Alt+Tab, Tab: charge again afterwards */
        visit(SCENE_WIZARD, 13);
        render();
        return;
    }
    mods_used = true;
    if (usage >= 0x28 && usage <= 0x2c) { /* Enter, Esc, Backspace, Tab, Space */
        static const uint8_t frames[] = {7, 9, 6, 7, 4};
        act.usage = usage;
        act.age = 0;
        act.back = with & SHIFT;
        act.down = true;
        act.paw = !act.paw;
        if (usage == 0x28 || usage == 0x2a) {
            throw_one(usage);
        }
        hunt.attack = 0;
        fly.dir = 0;
        visit(SCENE_ACT, frames[usage - 0x28]);
        puff = 0; /* too short for the change-over sparkle */
        render();
        return;
    }
    /* Plain typing: straight back to the bongo cat, with the stars picking up speed. */
    sky.rush = 4;
    if (scene == SCENE_ACT) {
        if (act.usage != 0x2c || act.age > 2) { /* let a hop land first */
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

void cat_command(const char *name) {
    if (!*name || layer_scene == SCENE_MOUSE || !create()) {
        return;
    }
    cast(name);
    held = 0;
    if (layer_scene == SCENE_NONE) {
        visit(SCENE_WIZARD, 13);
    } else {
        show(layer_scene == SCENE_DESK ? SCENE_DESK : SCENE_WIZARD);
    }
    render();
}

void cat_key(uint8_t usage, uint8_t with, bool pressed) {
    if (usage >= 0xe0 && usage <= 0xe7) {
        const uint8_t bits = with | 1 << (usage - 0xe0);
        mods = pressed ? mods | bits : mods & ~bits;
        if (pressed) {
            mods_used = false;
            held = 0;
            if (layer_scene == SCENE_NONE && create()) {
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
    case SCENE_WIZARD:
        func_key(usage, with | mods, pressed);
        break;
    case SCENE_NUM:
        if (!pressed) {
            break;
        }
        /* Symbols are spells, unless they are part of a sum. */
        if (c && c != ' ' && (c < '0' || c > '9') && !(calc.text[0] && strchr("+-*/=.,", c))) {
            /* While typing fast, skip the flight so every symbol gets shown. */
            spell.age = spell.text[0] && spell.age < 8 ? 3 : 0;
            spell.text[0] = c;
            spell.text[1] = 0;
            memset(calc.text, 0, sizeof(calc.text));
            show(SCENE_WIZARD);
            puff = 0;
            render();
        } else if (c || usage == 0x28 || usage == 0x2a || usage == 0x2b) {
            spell.text[0] = 0;
            show(SCENE_NUM);
            calc_key(usage, c);
        }
        break;
    case SCENE_MOUSE:
        if (pressed && usage == 0x2c) {
            hunt.hop = 5;
        } else if (pressed && (usage == 0x4b || usage == 0x4e)) {
            cat_scroll(usage == 0x4b);
        }
        break;
    default:
        break;
    }
}
