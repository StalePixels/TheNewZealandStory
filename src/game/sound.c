/* The player of the original's tunes and effects. docs/map.md has their format.
 * The original has one chip, and an effect takes two channels of the tune. Here
 * the effects have the second chip of the Next. */
#include <stdint.h>
#include "game/sound.h"

#ifdef HOST
extern uint8_t sound_data[4096];
#define DATA(a) sound_data[(uint16_t)(a) - 0xC000]
#else
/* The interrupt puts the page of the data at 0x0000. */
#define DATA(a) (*(uint8_t *)((uint16_t)(a) - 0xC000))
#endif
#define DATA16(a) (DATA(a) | (uint16_t)DATA((a) + 1) << 8)

#define TUNES    0xC845         /* 7 bytes: the speed, 3 lists of patterns */
#define EFFECTS  0xC72F         /* addresses of 17 bytes */
#define PERIODS  0xC47A
#define CHORDS   0xC53A
#define SHAPES   0xC559

#define F_ODD    0x01           /* changes at each tick */
#define F_DRUM   0x02
#define F_BEND   0x04
#define F_SLIDE  0x08
#define F_SOUNDS 0x20
#define F_UP     0x80

#define V_ON     0x40
#define V_HALF   0x80
#define V_DOWN   0x20

typedef struct {
    uint8_t flags;
    uint16_t at;                /* in the pattern */
    uint16_t list, next;        /* the patterns, and the place of the next one */
    int16_t bent;
    uint16_t chord, chord_at;   /* notes that follow each other at each tick */
    int8_t bend;
    uint8_t bend_wait;
    uint8_t rate;               /* ticks for a step of the shape */
    uint8_t left, length;       /* of the note, in steps of the tune */
    uint8_t note;
    uint8_t volume;
    uint16_t shape, shape_at;   /* the volumes of a note */
    uint8_t shape_now, shape_wait;
    uint8_t depth, speed, swing, swings;        /* vibrato */
    uint8_t noise;
    uint8_t click;              /* bit 7: one tick of noise at the start of a note */
    uint8_t up;                 /* half tones that the list adds */
    uint8_t again;
    uint16_t again_at;
    uint8_t mask;               /* its bits in the mixer */
} voice_t;

static voice_t voices[3];
static uint8_t speed, beat, mixer, tune_up, noise_note, noise_now;
volatile uint8_t music_on;
uint8_t chip_1[11], chip_2[14];

static uint8_t fx_on, fx_time, fx_step, fx_noise;
static uint16_t fx_a, fx_c;
static uint8_t fx[17];
static uint8_t chaos[4];

void sound_first(void)
{
    uint8_t n;

    voices[0].mask = 0x09;
    voices[1].mask = 0x12;
    voices[2].mask = 0x24;
    for (n = 0; n < 4; ++n)
        chaos[n] = DATA(0xC841 + n);
    for (n = 0; n < 3; ++n)
        voices[n].chord = CHORDS + 5;       /* one note */
    mixer = DATA(0xC42C);
    noise_note = 0;
    music_on = 0;
    fx_on = 0;
}

void music_stop(void)
{
    uint8_t n;

    music_on = 0;
    fx_on = 0;
    for (n = 0; n < 11; ++n)
        chip_1[n] = 0;
    chip_1[7] = 0x3F;
}

void music_start(uint8_t n)
{
    voice_t *v = voices;
    uint16_t a = TUNES + 7 * (uint16_t)n;

    music_on = 0;
    speed = DATA(a++);
    for (n = 3; n; --n, ++v, a += 2) {
        v->up = 0;
        v->again = 0;
        v->left = 1;
        v->flags = 0;
        v->swings = 0;
        v->click = 0;
        v->volume = 0;
        v->chord_at = v->chord;
        v->list = DATA16(a);
        v->at = DATA16(v->list);
        v->next = 2;
    }
    tune_up = 0;
    beat = 1;
    music_on = 1;
}

/* The next pattern of the list: an address, 1 and a number of half tones, 2 and a
 * pattern to repeat, or 0 to start again. */
static uint16_t next_pattern(voice_t *v)
{
    uint16_t a = v->next, to;

    if (v->again) {
        if (--v->again)
            return v->again_at;
        a += 2;
    }
    v->up = 0;
    for (;;) {
        to = DATA16(v->list + a);
        if (!to) {
            a = 2;
            to = DATA16(v->list);
            break;
        }
        if (to == 1) {
            v->up = DATA(v->list + a + 2);
            a += 3;
        } else if (to == 2) {
            v->again = DATA(v->list + a + 2);
            to = DATA16(v->list + a + 3);
            v->again_at = to;
            a += 3;
            break;
        } else {
            a += 2;
            break;
        }
    }
    v->next = a;
    return to;
}

static void mix(voice_t *v, uint8_t bits)
{
    mixer = (mixer & ~v->mask) | (bits & v->mask);
}

/* The next note of a voice, with the commands before it. */
static void voice_step(voice_t *v)
{
    uint16_t a;
    uint8_t c;

    if (--v->left) {
        if (v->flags & F_SLIDE) {
            if (v->flags & F_UP)
                ++v->note;
            else
                --v->note;
        }
        return;
    }
    v->flags = 0;
    a = v->at;
    for (;;) {
        c = DATA(a++);
        if (!(c & 0x80)) {
            v->note = c + v->up;
            if (v->noise)
                noise_note = v->note;
            v->chord_at = v->chord;
            v->shape_at = v->shape;
            v->shape_now = v->volume = DATA(v->shape);
            v->shape_wait = v->rate;
            v->flags |= F_SOUNDS;
            break;
        }
        if (c >= 0xE0)
            v->length = c - 0xDF;
        else if (c >= 0xD0) {
            v->shape = DATA16(SHAPES + 2 * (c - 0xD0));
            v->rate = DATA(v->shape - 1);
        } else if (c >= 0xB8) {
            c -= 0xB8;
            v->chord = v->chord_at = CHORDS + c + DATA(CHORDS + c);
        } else if (c >= 0xB0)
            speed = c - 0xAF;
        else if (c == 0x80) {           /* silence */
            v->volume = 0;
            v->flags &= ~F_SOUNDS;
            break;
        } else if (c == 0x8F) {         /* the note goes on */
            v->flags &= ~F_SOUNDS;
            break;
        } else
            switch (c) {
            case 0x81: v->swings = 0; break;
            case 0x82: v->swings = V_ON; break;
            case 0x83: v->swings = V_ON | V_HALF; break;
            case 0x84:
                v->bent = 0;
                v->bend = (int8_t)DATA(a++);
                v->flags |= F_BEND;
                v->bend_wait = DATA(a++);
                break;
            case 0x85: v->flags |= F_SLIDE; break;
            case 0x86: v->flags |= F_SLIDE | F_UP; break;
            case 0x87: a = next_pattern(v); break;
            case 0x88:
                v->speed = DATA(a++);
                v->depth = v->swing = DATA(a++);
                break;
            case 0x89: tune_up = DATA(a++); break;
            case 0x8A: mix(v, 0x38); v->noise = 0; break;
            case 0x8B: mix(v, 0x07); v->noise = 1; break;
            case 0x8C: mix(v, 0x00); v->noise = 1; break;
            case 0x8D: v->flags |= F_DRUM; break;
            case 0x8E: music_stop(); return;
            case 0x90: v->click = 0xFF; break;
            case 0x91: v->click = 0; break;
            }
    }
    v->left = v->length;
    v->at = a;
    if (v->click && !fx_on)
        v->click = 0xFF;
}

/* The period and the volume of a voice at this tick. */
static uint8_t voice_tick(voice_t *v, uint8_t *to)
{
    uint8_t n, c, d, bits;
    uint16_t p;
    int16_t s;

    if (v->flags & F_SOUNDS) {
        if (!v->shape_wait--) {
            v->shape_wait = v->rate;
            c = DATA(v->shape_at + 1);
            if (!(c & 0x80)) {
                ++v->shape_at;
                v->shape_now = c;
            }
        }
        v->volume = v->shape_now;
    }
    c = DATA(v->chord_at++);
    if (c & 0x80) {
        v->chord_at = v->chord;
        c &= 0x7F;
    }
    n = (uint8_t)(tune_up + v->note + c) << 1;
    p = DATA16(PERIODS + n);
    if (v->swings & V_ON) {
        c = v->swing;
        d = v->depth << 1;
        if (!(v->swings & V_HALF) || !(v->flags & F_ODD)) {
            if (v->swings & V_DOWN) {
                c += v->speed;
                if (c >= d) {
                    v->swings &= ~V_DOWN;
                    c = d;
                }
            } else if (c < v->speed) {
                v->swings |= V_DOWN;
                c = 0;
            } else
                c -= v->speed;
            v->swing = c;
        }
        s = (int16_t)c - (d >> 1);
        for (c = n; c < 0x60; c += 0x18)
            s <<= 1;
        p += s;
    }
    v->flags ^= F_ODD;
    if (v->flags & F_BEND) {
        if (v->bend_wait != 1)
            --v->bend_wait;
        else {
            v->bent += v->bend;
            p += v->bent;
        }
    }
    bits = mixer;
    if ((v->flags & (F_ODD | F_DRUM)) == (F_ODD | F_DRUM)) {
        noise_now = noise_note ^ 8;
        bits = 7;
    }
    bits = (chip_1[7] & ~v->mask) | (bits & v->mask);
    if (v->click & 0x80) {
        v->click &= 0x7F;
        bits &= ~(v->mask & 0x38);
        noise_now = 0x41;
    }
    chip_1[7] = bits;
    to[0] = (uint8_t)p;
    to[1] = p >> 8;
    return v->volume;
}

static uint8_t chance(void)
{
    uint8_t c, n, b;

    c = ((chaos[0] & 0x48) + 0x38) >> 6 & 1;
    for (n = 4; n; ) {
        b = chaos[--n];
        chaos[n] = b << 1 | c;
        c = b >> 7;
    }
    return chaos[0];
}

void effect_start(uint8_t n)
{
    uint16_t a;

    fx_on = 0;
    a = DATA16(EFFECTS + 2 * n);
    for (n = 0; n < 17; ++n)
        fx[n] = DATA(a + n);
    fx_time = fx[0];
    fx_step = fx[1];
    fx_a = fx[2] | (uint16_t)fx[3] << 8;
    fx_c = fx[4] | (uint16_t)fx[5] << 8;
    fx_noise = fx[2];
    chip_2[11] = 0;
    chip_2[12] = fx[6];
    chip_2[13] = fx[16];
    fx_on = 1;
}

static uint16_t slide(uint16_t v, uint8_t way, uint8_t *by)
{
    uint16_t d = by[0] | (uint16_t)by[1] << 8;

    if (!way)
        return v;
    return way & 0x80 ? v + d : v - d;
}

static void effect_tick(void)
{
    uint8_t n = chance();

    if (!fx_on)
        return;
    if (!fx_time) {
        fx_on = 0;
        for (n = 0; n < 13; ++n)
            chip_2[n] = 0;
        chip_2[7] = 0x3F;
        return;
    }
    --fx_time;
    if (!fx_step) {
        if (!fx[14])
            return;
        --fx[14];
        fx_step = fx[1];
        if (!fx[15])
            n = 0;
        fx_a = (uint8_t)(fx[2] + n) | (uint16_t)((fx[3] + n) & 15) << 8;
        fx_c = fx[4] | (uint16_t)fx[5] << 8;
    }
    --fx_step;
    fx_a = slide(fx_a, fx[12], fx + 8);
    fx_c = slide(fx_c, fx[13], fx + 10);
    fx_noise = (uint8_t)fx_a;
}

void sound_tick(void)
{
    uint8_t n;

    effect_tick();
    if (music_on) {
        noise_now = noise_note;
        if (!--beat) {
            for (n = 0; n < 3 && music_on; ++n)
                voice_step(&voices[n]);
            beat = speed;
        }
        if (music_on) {
            chip_1[8] = voice_tick(&voices[0], chip_1);
            chip_1[9] = voice_tick(&voices[1], chip_1 + 2);
            chip_1[10] = voice_tick(&voices[2], chip_1 + 4);
            chip_1[6] = noise_now;
        }
    }
    if (fx_on) {
        chip_2[0] = (uint8_t)fx_a;
        chip_2[1] = fx_a >> 8;
        chip_2[4] = (uint8_t)fx_c;
        chip_2[5] = fx_c >> 8;
        chip_2[6] = fx_noise;
        chip_2[7] = fx[7] | 0x12;
        chip_2[8] = 0x10;
        chip_2[9] = 0;
        chip_2[10] = 0x10;
    }
}
