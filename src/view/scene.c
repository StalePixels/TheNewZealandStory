/* The layers, their palettes, and the scenery behind the map. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "copper/copper.h"
#include "rules/rules.h"
#include "spooge.h"
#include "view/inside.h"

/* A page of a scenery: 1 byte with its rows, then from 16 on the map of 40 x rows
 * tiles of 2 bytes, 128 colours of 2 bytes, and the tiles. tools/art/scenery.py
 * writes them. */
#define SCENE_MAP       16
#define SCENE_COLOURS   256

static const uint16_t split[] = {
    /* The line before the panel, in the blanking: line 144 of the 192. */
    SP_COPPER_WAIT(143, 40),
    SP_COPPER_MOVE(0x2F, 0),
    SP_COPPER_MOVE(0x30, 0),
    SP_COPPER_MOVE(0x31, 32),
    SP_COPPER_HALT
};

void palette_9(uint8_t select, uint8_t first, const uint8_t *from, uint8_t n)
{
    ZXN_WRITE_REG(0x43, select);
    ZXN_WRITE_REG(0x40, first);
    do {
        ZXN_WRITE_REG(0x44, *from++);
        ZXN_WRITE_REG(0x44, *from++);
    } while (--n);
}

static void clip(uint8_t reg, uint8_t index, uint8_t x1, uint8_t x2, uint8_t y1, uint8_t y2)
{
    ZXN_WRITE_REG(0x1C, index);
    ZXN_WRITE_REG(reg, x1);
    ZXN_WRITE_REG(reg, x2);
    ZXN_WRITE_REG(reg, y1);
    ZXN_WRITE_REG(reg, y2);
}

void layers_first(void)
{
    clip(0x1B, 0x08, 0, 159, 0, 255);
    clip(0x19, 0x02, LEFT / 2, (uint8_t)((LEFT + WIDE) / 2 - 1), TOP, (uint8_t)(TOP + HIGH - 1));
    ZXN_NEXTREG(0x4B, 0xE3);
    ZXN_NEXTREG(0x4C, 0);
    ZXN_NEXTREG(0x14, 0xE3);
    ZXN_NEXTREG(0x4A, 0);
    ZXN_NEXTREG(0x6E, 0x00);            /* the map at 0x0000 of bank 5 */
    ZXN_NEXTREG(0x6F, 0x20);            /* its tiles at 0x2000 */
    ZXN_NEXTREG(0x68, 0x80);            /* no ULA */
    ZXN_WRITE_REG(0x12, PAGE_L2 / 2);
    sp_copper_mode(SP_COPPER_STOP);
    sp_copper_load(0, split, sizeof split / 2);
}

/* Everything off but the letters. */
void layers_text(void)
{
    sp_copper_mode(SP_COPPER_STOP);
    ZXN_NEXTREG(0x69, 0x00);
    ZXN_NEXTREG(0x15, 0x00);
    ZXN_NEXTREG(0x2F, 0);
    ZXN_NEXTREG(0x30, 0);
    ZXN_NEXTREG(0x31, 0);
    clip(0x1B, 0x08, 0, 159, 0, 255);
    ZXN_NEXTREG(0x6B, 0x80);
}

static uint8_t *scene_page(uint8_t n)
{
    ZXN_WRITE_MMU1(PAGE_SCENERY + n);
    return AT(WIN_FROM);
}

/* The scenery of a set of tiles, behind the map. */
void scenery(void)
{
    uint8_t *p = scene_page(tile_set()), rows = p[0];
    uint16_t map = (uint16_t)rows * 80;

    ZXN_WRITE_MMU0(PAGE_MAP);
    memcpy(AT(WIN_TO), p + SCENE_MAP, map);
    p += SCENE_MAP + map;
    palette_9(PAL_TILES, 0, p, 128);
    p += SCENE_COLOURS;
    ZXN_WRITE_MMU0(PAGE_DEFS);
    memcpy(AT(WIN_TO), p, TILE_ICONS * 32);
}

/* The scenery of the title, on Layer 2, with the letters over it. */
void scenery_title(void)
{
    uint8_t *p = scene_page(6), *m, *t, *to, rows = p[0], x, y, r, c, v, f;
    uint16_t map = (uint16_t)rows * 80;

    palette_9(PAL_L2, 0, p + SCENE_MAP + map, 128);
    m = p + SCENE_MAP;
    for (y = 0; y < rows; ++y)
        for (x = 0; x < 40; ++x, m += 2) {
            t = p + SCENE_MAP + map + SCENE_COLOURS + ((uint16_t)m[0] << 5);
            f = m[1];
            ZXN_WRITE_MMU0(PAGE_L2 + (x >> 2));
            for (r = 0; r < 8; ++r)
                for (c = 0; c < 4; ++c) {
                    v = t[((uint8_t)(f & 4 ? 7 - r : r) << 2) + (f & 8 ? 3 - c : c)];
                    if (f & 8)
                        v = v << 4 | v >> 4;
                    to = AT(((uint16_t)(x & 3) << 11) + ((uint16_t)(c << 1) << 8) + (uint8_t)((y << 3) + r));
                    *to = (f & 0xF0) | v >> 4;
                    to[256] = (f & 0xF0) | (v & 15);
                }
        }
}

void layers_play(void)
{
    clip(0x18, 0x01, LEFT / 2, (uint8_t)((LEFT + WIDE) / 2 - 1), TOP, (uint8_t)(TOP + HIGH - 1));
    clip(0x1B, 0x08, LEFT / 2, (uint8_t)((LEFT + WIDE) / 2 - 1), TOP, (uint8_t)(TOP + 191));
    ZXN_NEXTREG(0x70, 0x10);
    ZXN_NEXTREG(0x43, 0x00);
    ZXN_NEXTREG(0x15, 0x63);            /* sprites, Layer 2, tilemap; sprite 0 on top */
    ZXN_NEXTREG(0x69, 0x80);
    ZXN_NEXTREG(0x6B, 0x80);
    sp_copper_mode(SP_COPPER_FRAME);
}

/* The letters over a Layer 2 of the whole display. */
void layers_title(void)
{
    ZXN_NEXTREG(0x16, 0);
    ZXN_NEXTREG(0x71, 0);
    ZXN_NEXTREG(0x17, 0);
    clip(0x18, 0x01, 0, 159, 0, 255);
    ZXN_NEXTREG(0x70, 0x10);
    ZXN_NEXTREG(0x43, 0x00);
    ZXN_NEXTREG(0x15, 0x08);            /* sprites, tilemap, Layer 2 */
    ZXN_NEXTREG(0x69, 0x80);
}

/* The palettes that the start kept: 512 bytes for each set of tiles, 512 for the
 * things, 128 for each boss. */
void palettes_play(void)
{
    ZXN_WRITE_MMU1(PAGE_COLOURS);
    palette_9(PAL_L2, 0, AT(WIN_FROM + ((uint16_t)tile_set() << 9)), 0);
    ZXN_WRITE_MMU1(PAGE_COLOURS);
    palette_9(PAL_SPRITES, 0, AT(WIN_FROM + 6 * 512), 192);
}

void palette_boss(uint8_t n)
{
    ZXN_WRITE_MMU1(PAGE_COLOURS);
    if (n)
        palette_9(PAL_SPRITES, 192, AT(WIN_FROM + 7 * 512 + ((uint16_t)(n - 1) << 7)), 64);
    else
        palette_9(PAL_SPRITES, 192, AT(WIN_FROM + 6 * 512 + 384), 64);
}

/* --- the last picture ------------------------------------------------------*/

/* The original's picture is packed: how many bytes repeat, which ones, and then
 * the bytes. After one that repeats comes how many times. In PAGE_LAST it has
 * the form of the Spectrum's screen. */
static uint8_t repeats[32];

static void unpack(void)
{
    uint8_t *p = AT(WIN_FROM), *to = AT(WIN_TO), n, v;
    uint16_t left = 6912;

    ZXN_WRITE_MMU1(PAGE_ENDING);
    ZXN_WRITE_MMU0(PAGE_LAST);
    memset(repeats, 0, sizeof repeats);
    for (n = *p++; n; --n, ++p)
        repeats[*p >> 3] |= 1 << (*p & 7);
    while (left) {
        v = *p++;
        n = repeats[v >> 3] >> (v & 7) & 1 ? *p++ : 1;
        do {
            *to++ = v;
            --left;
        } while (--n && left);
    }
}

/* The two kiwis: what the ground does not reach from outside gets their colour. */
#define FILL_X      80          /* the box around them, in the picture */
#define FILL_Y      64
#define FILL_WIDE   88
#define FILL_HIGH   48
#define FILL_COLOUR 33          /* 4 shades (tools/art/ending.py) */
#define GROUND      1           /* 8 bands */

static uint8_t *dot(uint8_t x, uint8_t y)
{
    uint16_t v = (uint16_t)x + FILL_X + LEFT;

    ZXN_WRITE_MMU0(PAGE_L2 + (uint8_t)(v >> 5));
    return AT(((v & 31) << 8) + (uint8_t)(y + FILL_Y + TOP));
}

static void kiwis_fill(void)
{
    static uint8_t ground[FILL_HIGH][FILL_WIDE / 8];
    uint8_t x, y, more, v, bit;

    memset(ground, 0, sizeof ground);
    do {                                /* it spreads to all sides until it stops */
        more = 0;
        for (y = 0; y < FILL_HIGH; ++y)
            for (x = 0; x < FILL_WIDE; ++x) {
                bit = 0x80 >> (x & 7);
                if (ground[y][x >> 3] & bit)
                    continue;
                v = *dot(x, y);
                if (v < GROUND || v >= GROUND + 8)
                    continue;
                if (!x || !y || x == FILL_WIDE - 1 || y == FILL_HIGH - 1
                    || ground[y][(x - 1) >> 3] & (0x80 >> ((x - 1) & 7)) || ground[y][(x + 1) >> 3] & (0x80 >> ((x + 1) & 7))
                    || ground[y - 1][x >> 3] & bit || ground[y + 1][x >> 3] & bit) {
                    ground[y][x >> 3] |= bit;
                    more = 1;
                }
            }
    } while (more);
    for (y = 0; y < FILL_HIGH; ++y)
        for (x = 0; x < FILL_WIDE; ++x) {
            v = *dot(x, y);
            if (v >= GROUND && v < GROUND + 8 && !(ground[y][x >> 3] & (0x80 >> (x & 7))))
                *dot(x, y) = FILL_COLOUR + y / 12;
        }
}

/* 256 x 192 in the middle of the display. Each cell has two of our colours for
 * its ink and its paper (tools/art/ending.py), after the title's scenery. */
void ending_draw(void)
{
    uint8_t x, y, bits, k, ink, paper, *to, *from;
    const uint8_t *cells;

    unpack();
    cells = scene_page(7);
    palette_9(PAL_L2, 0, cells + 1536, 0);
    for (y = 0; y < 192; ++y)
        for (x = 0; x < 32; ++x) {
            ZXN_WRITE_MMU0(PAGE_LAST);
            from = AT(((uint16_t)((y & 0xC0) | (y & 7) << 3 | (y >> 3 & 7)) << 5) + x);
            bits = *from;
            k = 0;
            ink = cells[(((uint16_t)(y >> 3) << 5) + x) << 1];
            paper = cells[((((uint16_t)(y >> 3) << 5) + x) << 1) + 1];
            ZXN_WRITE_MMU0(PAGE_L2 + ((x + 4) >> 2));
            to = AT(((uint16_t)(x & 3) << 11) + (uint8_t)(y + 32));
            for (; k < 8; ++k, to += 256, bits <<= 1)
                *to = bits & 0x80 ? ink + (y >> 1 & 3) : paper;
        }
    kiwis_fill();
}

void layer_clear(uint8_t v)
{
    uint8_t n;

    for (n = 0; n < 10; ++n) {
        ZXN_WRITE_MMU0(PAGE_L2 + n);
        memset(AT(WIN_TO), v, 0x2000);
    }
}
