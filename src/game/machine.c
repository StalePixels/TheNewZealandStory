/* The interrupt, time, keys and the pages in the lower half. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "game/game.h"
#include "game/fast.h"
#include "rules/rules.h"
#include "spooge.h"

volatile uint8_t frames;
uint8_t step_part;
uint16_t late;
volatile uint8_t queue_in, queue_out;
uint8_t queue_most = 3;
volatile uint8_t want_tune = 0xFF, want_effect = 0xFF;

static uint8_t vectors[63];             /* 32-byte aligned, inside this */
static uint8_t tick_part, had;          /* the sprites of the last picture */
static uint8_t shape_2;                 /* the shape that the second chip has */
static uint8_t tm_x9, tm_x, tm_y;
static uint8_t playing;                 /* pictures come from the queue */

#define PANEL_SCROLL    32              /* line 176 is line 208 of the tilemap */

/* Slot 0 has the page of the data. */
static void sound_out(void)
{
    uint8_t n;

    if (want_tune != 0xFF) {
        if (want_tune == 0xFE)
            music_stop();
        else
            music_start(want_tune);
        want_tune = 0xFF;
    }
    if (want_effect != 0xFF) {
        effect_start(want_effect);
        want_effect = 0xFF;
        shape_2 = 0xFF;
    }
    sound_tick();
    z80_outp(0xFFFD, 0xFF);             /* the first chip, left and right */
    for (n = 0; n < 11; ++n) {
        z80_outp(0xFFFD, n);
        z80_outp(0xBFFD, chip_1[n]);
    }
    z80_outp(0xFFFD, 0xFE);
    for (n = 0; n < 13; ++n) {
        z80_outp(0xFFFD, n);
        z80_outp(0xBFFD, chip_2[n]);
    }
    if (shape_2) {                      /* a write starts the shape again */
        shape_2 = 0;
        z80_outp(0xFFFD, 13);
        z80_outp(0xBFFD, chip_2[13]);
    }
}

static void picture_out(void)
{
    frame_t *f;
    uint8_t n;

    if (queue_in != queue_out) {
        f = (frame_t *)AT(0x4000) + queue_out;
        ZXN_WRITE_REG(0x16, f->l2_x);
        ZXN_WRITE_REG(0x71, f->l2_x9);
        ZXN_WRITE_REG(0x17, f->l2_y);
        tm_x9 = f->tm_x9;
        tm_x = f->tm_x;
        tm_y = f->tm_y;
        n = f->count;
        z80_outp(0x303B, 0);
        sprites_out(f->sprites, n);
        if (n < had)
            sprites_off(had - n);
        had = n;
        queue_out = (queue_out + 1) & (QUEUE - 1);
    } else if (playing)
        ++late;
    /* The copper changes these for the panel. */
    ZXN_WRITE_REG(0x2F, tm_x9);
    ZXN_WRITE_REG(0x30, tm_x);
    ZXN_WRITE_REG(0x31, tm_y);
}

static void frame_over(void)
{
    uint8_t s;

    ++frames;
    if (playing)
        picture_out();
    if (step_part == 5) {
        tick_part += 5;
        if (tick_part < 6)
            return;
        tick_part -= 6;
    }
    s = sp_mmu_slot_get(0);
    ZXN_WRITE_MMU0(DATA_SOUND);
    sound_out();
    ZXN_WRITE_MMU0(s);
}

void machine_on(void)
{
    uint8_t s = sp_mmu_slot_get(0);

    ZXN_WRITE_MMU0(DATA_SOUND);
    sound_first();
    music_stop();
    ZXN_WRITE_MMU0(s);
    chip_2[7] = 0x3F;
    step_part = sp_video_is_60hz() ? 5 : 6;
    ZXN_WRITE_REG(0x08, ZXN_READ_REG(0x08) | 0x42);     /* three sound chips, no waits */
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_over);
}

void wait_frame(void)
{
    uint8_t f = frames;

    while (f == frames)
        ;
}

void wait_steps(uint8_t n)
{
    uint16_t parts = (uint16_t)n * 6;

    while (parts >= step_part) {
        wait_frame();
        parts -= step_part;
    }
}

/* --- pictures --------------------------------------------------------------*/

frame_t *queue_next(void)
{
    uint8_t n;

    while ((uint8_t)((queue_in - queue_out) & (QUEUE - 1)) >= queue_most)
        ;
    n = queue_in;
    return (frame_t *)AT(0x4000) + n;
}

void queue_push(void)
{
    queue_in = (queue_in + 1) & (QUEUE - 1);
    playing = 1;
}

void queue_wait(void)
{
    while (queue_in != queue_out)
        ;
    playing = 0;
}

/* --- pages -----------------------------------------------------------------*/

void memory_play(void)
{
    ZXN_WRITE_MMU2(PAGE_QUEUE);
    ZXN_WRITE_MMU3(PAGE_LEVEL);
}

void memory_card(void)
{
    intrinsic_di();
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
    ZXN_WRITE_MMU2(10);
    ZXN_WRITE_MMU3(11);
}

/* --- keys ------------------------------------------------------------------*/

uint8_t key_codes[5], stick_codes[5];
static const uint8_t rows[8] = { 0x7F, 0xBF, 0xDF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFE };

uint8_t key_row(uint8_t high)
{
    return ~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F;
}

static uint8_t joystick(void)
{
    uint8_t v = z80_inp(0x001F);

    return v & 0xC0 ? 0 : v & 0x1F;     /* 0xFF: there is none */
}

uint8_t key_down(uint8_t code)
{
    uint8_t v = code & 0x40 ? joystick() : key_row(rows[code >> 3]);

    return v >> (code & 7) & 1;
}

uint8_t key_any(void)
{
    uint8_t n, v, code;

    for (n = 0; n < 9; ++n) {
        v = n == 8 ? joystick() : key_row(rows[n]);
        for (code = n << 3; v; v >>= 1, ++code)
            if (v & 1)
                return code;
    }
    return KEY_NONE;
}

uint8_t stick(void)
{
    uint8_t n, r = 0, v = joystick();

    for (n = 0; n < 5; ++n) {
        r <<= 1;
        if (key_down(key_codes[n]) || key_down(stick_codes[n]))
            r |= 1;
    }
    /* A joystick on its own port has the same order. */
    return r | (v & 0x1C) | (v & 1 ? 2 : 0) | (v & 2 ? 1 : 0);
}

void key_wait(void)
{
    while (key_any() != KEY_NONE)
        ;
    while (key_any() == KEY_NONE)
        ;
}
