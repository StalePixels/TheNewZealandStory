/* All that moves: hardware sprites. The pictures are 4-bit patterns in
 * PAGE_PATTERNS, and the memory of the sprites holds those of the last passes. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "rules/rules.h"
#include "game/fast.h"
#include "spooge.h"
#include "view/inside.h"

#define PICTURES    161         /* 1 to 140, then 5 for each boss */
#define FIRST_BOSS  20          /* the sprites 20 to 24 are the boss's */
#define LAST_BOSS   42          /* and none from there to here */
#define PATTERNS    512
#define SLOTS       122         /* the last 6 have the words */
#define NO_SLOT     0xFF
#define CLEAR       3           /* the transparent value: the low half of 0xE3 */
#define WORD_ROW    0xB0        /* the colours of the words */

/* A picture: its first pattern, tiles across and down, pixels across, colours. */
static struct { uint16_t first; uint8_t across, down, wide, colours; } pics[PICTURES];
static uint16_t patterns;               /* how many there are */
static uint8_t slot_of[PATTERNS];
static uint16_t pattern_in[SLOTS];
static uint8_t used[SLOTS];             /* the pass that needs it */
static uint8_t passes, hand;
static uint8_t boss;

static drawn_t is[THINGS], was[THINGS];

/* --- at the start ----------------------------------------------------------*/

static uint8_t block[128];

/* 16 x 16 pixels, or what there is of them, to a pattern. Returns the row of the
 * palette. */
static uint8_t pack(const uint8_t *from, uint8_t wide, uint8_t w, uint8_t h)
{
    uint8_t *to = block, x, v, colours = 0, *p;

    memset(block, CLEAR * 0x11, sizeof block);
    if (w > 16)
        w = 16;
    if (h > 16)
        h = 16;
    for (; h; --h, from += wide, to += 8)
        for (x = 0; x < w; ++x) {
            v = from[x];
            if (v == PIC_TRANSPARENT)
                continue;
            colours = v & 0xF0;
            p = to + (x >> 1);
            if (x & 1)
                *p = (*p & 0xF0) | (v & 15);
            else
                *p = (*p & 0x0F) | (uint8_t)(v << 4);
        }
    return colours;
}

/* The pictures of a group become patterns. Picture n of `pics` is the PIC_ first. */
static void pack_picture(uint8_t n, uint16_t first, uint8_t parts)
{
    uint8_t part, x, y, c;
    uint16_t at;

    pics[n].first = patterns;
    pics[n].down = 0;
    for (part = 0; part < parts; ++part) {
        pic_get(first + part, &spare_pic);
        pics[n].wide = (uint8_t)spare_pic.w;
        pics[n].across = (uint8_t)((spare_pic.w + 15) >> 4);
        for (y = 0; y < (uint8_t)spare_pic.h; y += 16) {
            ++pics[n].down;
            for (x = 0; x < (uint8_t)spare_pic.w; x += 16) {
                ZXN_WRITE_MMU0(spare_pic.page);
                ZXN_WRITE_MMU1(spare_pic.page + 1);
                at = spare_pic.off + spare_pic.w * y + x;
                c = pack(AT(at), (uint8_t)spare_pic.w, (uint8_t)spare_pic.w - x, (uint8_t)spare_pic.h - y);
                if (c)
                    pics[n].colours = c;
                ZXN_WRITE_MMU0(PAGE_PATTERNS + (uint8_t)(patterns >> 6));
                memcpy(AT(((uint16_t)(uint8_t)patterns & 63) << 7), block, 128);
                ++patterns;
            }
        }
    }
}

void things_pack(uint8_t n)
{
    static const uint16_t firsts[5] = { PICS_THINGS, PICS_BOSS1, PICS_BOSS2, PICS_BOSS3, PICS_BOSS4 };
    uint16_t pic = firsts[n];
    uint8_t i, parts;
    const uint8_t *s;

    if (!n) {
        patterns = 0;
        for (i = 1; i < 140; ++i)
            pack_picture(i, pic++, 1);
        return;
    }
    /* sprite_table has the boss's sprites. */
    for (i = 0, s = sprite_table + 6 * (FIRST_BOSS - 1); i < 5; ++i, s += 6) {
        if (!s[2] || !s[3])
            continue;
        parts = (uint16_t)s[2] * s[3] > 1024 ? 2 : 1;
        pack_picture(141 + 5 * (n - 1) + i, pic, parts);
        pic += parts;
    }
}

/* --- the cache -------------------------------------------------------------*/

void things_first(void)
{
    uint8_t n;

    memset(slot_of, NO_SLOT, sizeof slot_of);
    for (n = 0; n < SLOTS; ++n) {
        pattern_in[n] = PATTERNS;
        used[n] = passes - 100;
    }
}

void things_boss(uint8_t n)
{
    boss = n;
}

void things_none(void)
{
    memset(is, 0, sizeof is);
    memset(was, 0, sizeof was);
}

static void upload(uint8_t slot, const uint8_t *from)
{
    intrinsic_di();                     /* the interrupt uses the port too */
    z80_outp(0x303B, (slot >> 1) | (slot & 1 ? 0x80 : 0));
    pattern_out(from);
    intrinsic_ei();
}

/* The slot of a pattern. One that the last two passes used stays. */
static uint8_t slot_for(uint16_t pattern)
{
    uint8_t s = slot_of[pattern], n;

    if (s != NO_SLOT) {
        used[s] = passes;
        return s;
    }
    for (n = SLOTS; n; --n) {
        s = hand;
        if (++hand == SLOTS)
            hand = 0;
        if ((uint8_t)(passes - used[s]) > 2)
            break;
    }
    if (!n)
        return NO_SLOT;
    if (pattern_in[s] != PATTERNS)
        slot_of[pattern_in[s]] = NO_SLOT;
    pattern_in[s] = pattern;
    slot_of[pattern] = s;
    used[s] = passes;
    ZXN_WRITE_MMU0(PAGE_PATTERNS + (uint8_t)(pattern >> 6));
    upload(s, AT(((uint16_t)(uint8_t)pattern & 63) << 7));
    return s;
}

/* --- a pass, and the pictures on the way to it -----------------------------*/

static uint8_t pic_of(uint8_t n)
{
    if (boss && n >= FIRST_BOSS && n <= LAST_BOSS)
        return n < FIRST_BOSS + 5 ? 141 + 5 * (boss - 1) + n - FIRST_BOSS : 0;
    return n;
}

void things_pass(void)
{
    uint8_t n, k;
    uint16_t p;
    int16_t d;

    ++passes;
    memcpy(was, is, sizeof is);
    memcpy(is, drawn, sizeof is);
    for (n = 0; n < THINGS; ++n) {
        is[n].picture = pic_of(is[n].picture);
        if (!is[n].picture)
            continue;
        /* A new thing, or one in another place, does not move to its place. */
        d = is[n].x - was[n].x;
        k = !was[n].picture || was[n].act != is[n].act || d > 32 || d < -32;
        d = is[n].y - was[n].y;
        if (k || d > 40 || d < -40) {
            was[n].x = is[n].x;
            was[n].y = is[n].y;
        }
        for (p = pics[is[n].picture].first, k = pics[is[n].picture].across * pics[is[n].picture].down; k; --k)
            slot_for(p++);
    }
}

static uint8_t *out;
static uint8_t left_over;

static void put(int16_t x, int16_t y, uint8_t slot, uint8_t flags)
{
    if (x <= LEFT - 16 || x >= LEFT + WIDE || y <= TOP - 16 || y >= TOP + HIGH || !left_over || slot == NO_SLOT)
        return;
    --left_over;
    *out++ = (uint8_t)x;
    *out++ = (uint8_t)y;
    *out++ = flags | (uint8_t)(x >> 8);
    *out++ = 0xC0 | slot >> 1;
    *out++ = 0x80 | (slot & 1) << 6;
}

static uint8_t words, words_x, words_y;

void things_draw(frame_t *f, uint8_t part)
{
    const drawn_t *d = is, *o = was;
    uint8_t n, i, j, flags;
    uint16_t p;
    int16_t x, y, at;

    out = f->sprites;
    left_over = SPRITES;
    for (i = 0; i < words; ++i)
        put(LEFT + words_x + (i << 4), TOP + words_y, SLOTS + i, WORD_ROW);
    for (n = THINGS; n; --n, ++d, ++o) {
        if (!d->picture)
            continue;
        x = o->x + (d->x - o->x) * part / 24 - camera_now_x + LEFT;
        y = o->y + (d->y - o->y) * part / 24 - camera_now_y + TOP;
        p = pics[d->picture].first;
        flags = pics[d->picture].colours | (d->left ? 0x08 : 0);
        for (j = pics[d->picture].down; j; --j, y += 16) {
            /* The first tile of a mirror picture is at its right edge. */
            at = d->left ? x + pics[d->picture].wide - 16 : x;
            for (i = pics[d->picture].across; i; --i, ++p) {
                put(at, y, slot_of[p], flags);
                at += d->left ? -16 : 16;
            }
        }
    }
    f->count = SPRITES - left_over;
}

/* --- words over the game ---------------------------------------------------*/

static void dot(uint8_t x, uint8_t y, uint8_t v)
{
    uint8_t *to = block + ((uint16_t)y << 3) + (x >> 1);

    if (x < 16)
        *to = x & 1 ? (*to & 0xF0) | v : (*to & 0x0F) | (uint8_t)(v << 4);
}

/* A letter at x, with a dark edge at its right and below it. */
static void letter_put(const uint8_t *g, uint8_t x)
{
    uint8_t edge, r, b, k;

    for (edge = 2; edge; --edge)
        for (r = 0; r < 8; ++r)
            for (b = g[r], k = x; b; b <<= 1, ++k) {
                if (!(b & 0x80))
                    continue;
                if (edge == 1)
                    dot(k, r, 4 + r);
                else {
                    dot(k + 1, r, 1);
                    dot(k, r + 1, 1);
                    dot(k + 1, r + 1, 1);
                }
            }
}

/* A text of the original, as sprites of two letters. text_at is 0 for none. */
void words_set(void)
{
    uint16_t a = text_at;
    uint8_t c, n;

    words = 0;
    if (!a)
        return;
    words_x = text_byte(a) << 3;
    words_y = text_byte(a + 1) << 3;
    a += 4;                             /* the place, then a colour */
    for (n = 0; n < 12; ++n, ++a) {
        c = text_byte(a);
        if (!(n & 1)) {
            memset(block, CLEAR * 0x11, sizeof block);
            if (c < 0x20 || c == 0xFF)
                break;
        }
        if (c < 0x20 || c == 0xFF)
            break;
        letter_put(letter(c), n & 1 ? 8 : 0);
        if (n & 1) {
            upload(SLOTS + words, block);
            ++words;
        }
    }
    if (n & 1) {
        upload(SLOTS + words, block);
        ++words;
    }
}
