/* The tilemap: the original's letters, its texts, and the panel. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "rules/rules.h"
#include "spooge.h"
#include "view/inside.h"

#define FONT        0x3C00      /* in the tables, from 0xC000: character 0x20 */
#define T_HIGH      0xD13A      /* the two words of the panel */
#define ICON_AIR    0xCF01      /* 8 rows */
#define ICON_LIFE   0xCF09      /* 16 rows */
#define ROW_PAGE    4           /* the first row of the original's 24 on a page */

uint8_t text_page;              /* 1: a page of text. 0: the panel */

void map_put(uint8_t x, uint8_t y, uint8_t tile, uint8_t colour)
{
    uint8_t *p = AT(WIN_TO + (((uint16_t)y * 40 + x) << 1));

    ZXN_WRITE_MMU0(PAGE_MAP);
    p[0] = tile;
    p[1] = colour;
}

void map_clear(uint8_t row, uint8_t rows)
{
    uint8_t x;

    for (; rows; --rows, ++row)
        for (x = 0; x < 40; ++x)
            map_put(x, row, TILE_LETTER, 0x80);
}

uint8_t *letter(uint8_t c)
{
    ZXN_WRITE_MMU1(DATA_TABLES + 1);
    return AT(WIN_FROM + (FONT & 0x1FFF) + ((uint16_t)(c - 0x20) << 3));
}

/* 8 rows of one bit for a pixel become a tile: each row has its shade, and a
 * dark edge is at the right and below. */
static void tile_make(uint8_t tile, const uint8_t *rows)
{
    uint8_t *to = AT(WIN_TO + ((uint16_t)tile << 5));
    uint8_t r, x, bits, dark, v, over = 0;

    ZXN_WRITE_MMU0(PAGE_DEFS);
    for (r = 0; r < 8; ++r) {
        bits = rows[r];
        dark = (over | bits) >> 1 & ~bits;
        dark |= over >> 1;
        dark &= ~bits;
        over = bits;
        for (x = 0; x < 4; ++x) {
            v = bits & 0x80 ? (uint8_t)(r + 1) << 4 : dark & 0x80 ? 0x90 : 0;
            v |= bits & 0x40 ? r + 1 : dark & 0x40 ? 9 : 0;
            bits <<= 2;
            dark <<= 2;
            *to++ = v;
        }
    }
}

/* The colours of a text: 8 shades of an ink of the Spectrum, and a dark edge. */
static void inks(void)
{
    static const uint8_t bright[8] = { 7, 7, 7, 6, 6, 5, 5, 4 }, pale[8] = { 5, 4, 3, 2, 1, 0, 0, 0 };
    uint8_t ink, s, r, g_, b;

    for (ink = 0; ink < 8; ++ink) {
        ZXN_WRITE_REG(0x43, PAL_TILES);
        ZXN_WRITE_REG(0x40, INK(ink));
        for (s = 0; s < 10; ++s) {
            r = g_ = b = 0;
            if (s && s < 9) {
                r = ink & 2 ? bright[s - 1] : pale[s - 1];
                g_ = ink & 4 ? bright[s - 1] : pale[s - 1];
                b = ink & 1 ? bright[s - 1] : pale[s - 1];
            }
            ZXN_WRITE_REG(0x44, (uint8_t)(r << 5 | g_ << 2 | b >> 1));
            ZXN_WRITE_REG(0x44, b & 1);
        }
    }
}

void letters_first(void)
{
    uint8_t c, k, r, rows[8];

    for (c = 0x20; c < 0x60; ++c)
        tile_make(TILE_LETTER + c - 0x20, letter(c));
    tile_make(TILE_ICONS, &TAB(ICON_AIR));
    tile_make((uint8_t)(TILE_ICONS + 1), &TAB(ICON_LIFE));
    tile_make((uint8_t)(TILE_ICONS + 2), &TAB(ICON_LIFE + 8));
    for (k = 0; k < 9; ++k) {           /* a bar of k pixels */
        for (r = 0; r < 8; ++r)
            rows[r] = r > 1 && r < 6 ? (uint8_t)~(0xFFu >> k) : 0;
        tile_make((uint8_t)(TILE_ICONS + 3 + k), rows);
    }
    inks();
}

/* --- texts -----------------------------------------------------------------*/

static uint8_t place_y(uint8_t y)
{
    return text_page ? y + ROW_PAGE : y - 18 + PANEL_ROW;
}

void text_letter(uint8_t c)
{
    map_put(text_x + 4, place_y(text_y), TILE_LETTER + c - 0x20, INK(text_ink));
    ++text_x;
}

static uint16_t address_at(uint16_t at)
{
    return text_byte(at) | (uint16_t)text_byte(at + 1) << 8;
}

#define T_ON    0xE124          /* the state of the music, and the other one 4 bytes later: the original changes the address */

/* Letters and codes: 0 is a new place, 1 and 5 a colour, 8 the address of another
 * text, 0xFF the end. The other codes set what the Next does not need. */
void text_more(uint16_t at)
{
    uint16_t back = 0;
    uint8_t c;

    for (;;) {
        c = text_byte(at++);
        if (c == 0xFF) {
            if (!back)
                return;
            at = back;
            back = 0;
        } else if (c >= 0x20)
            text_letter(c);
        else if (!c) {
            text_x = text_byte(at++);
            text_y = text_byte(at++);
        } else if (c == 7)
            at = address_at(at);
        else if (c == 8) {
            back = at + 2;
            at = address_at(at);
            if (at == T_ON && g.music_off)
                at += 4;
        } else {
            if (c == 1 || c == 5)
                text_ink = text_byte(at) & 7;
            ++at;
        }
    }
}

/* A text starts with its place. */
void text_draw(uint16_t at)
{
    text_x = text_byte(at);
    text_y = text_byte(at + 1);
    text_more(at + 2);
}

/* --- the panel -------------------------------------------------------------*/

static uint8_t lives_shown, air_shown;

static void number(const uint8_t *v, uint8_t row, uint8_t ink)
{
    uint8_t n;

    for (n = 0; n < 8; ++n)
        map_put(15 + n, row, TILE_LETTER + 0x10 + (n & 1 ? v[n >> 1] & 15 : v[n >> 1] >> 4), INK(ink));
}

void panel_all(void)
{
    map_clear(PANEL_ROW, 6);
    text_page = 0;
    text_draw(T_HIGH);
    map_put(30, PANEL_ROW + 3, TILE_ICONS, INK(7));
    g.score_new = 1;
    g.high_new = 1;
    lives_shown = 0xFF;
    air_shown = 0xFF;
}

void panel_new(void)
{
    uint8_t n, v;

    if (g.score_new) {
        g.score_new = 0;
        number(g.score, PANEL_ROW + 5, 5);
    }
    if (g.high_new) {
        g.high_new = 0;
        number(g.high, PANEL_ROW + 3, 4);
    }
    if (g.lives != lives_shown) {
        lives_shown = g.lives;
        for (n = 0; n < 5; ++n) {       /* the one that plays is not there */
            v = n + 1 < g.lives;
            map_put(4 + (n << 1), PANEL_ROW + 2, (uint8_t)(v ? TILE_ICONS + 1 : TILE_LETTER), INK(6));
            map_put(4 + (n << 1), PANEL_ROW + 3, (uint8_t)(v ? TILE_ICONS + 2 : TILE_LETTER), INK(6));
        }
    }
    v = (uint8_t)(g.air >> 3);
    if (v != air_shown) {
        air_shown = v;
        for (n = 0; n < 5; ++n) {
            map_put(31 + n, PANEL_ROW + 3, (uint8_t)(TILE_ICONS + 3 + (v >= 8 ? 8 : v)), INK(n == 0 ? 2 : n == 4 ? 1 : 6));
            v = v >= 8 ? v - 8 : 0;
        }
    }
}
