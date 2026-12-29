/* The program: the title, the levels, the lives, the end. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "rules/rules.h"
#include "game/game.h"
#include "flow/inside.h"

/* Texts of the original. */
#define T_MENU      0xE05B
#define T_KEYS      0xE025
#define T_CHEAT     0xE118
#define T_KEY_NAMES 0xDFC6      /* a letter for each code of a key */
#define T_LEVEL     0xD1A2
#define T_NAMES     0xD1B7      /* 4 bytes for each level */
#define T_OVER      0xD178
#define T_HURRY     0xD186
#define T_SPELL_1   0xD656      /* the keys of the two cheats */
#define T_SPELL_2   0xD65D

#define CODE_MUSIC  0x02        /* M */
#define CODE_KEYS   0x0A        /* K */
#define CODE_ENTER  0x08
#define CODE_CAPS   0x38
#define CODE_SYMBOL 0x01

static int8_t part;             /* where the last picture was, of 24 */
static uint8_t cheat_2;

static void text(uint16_t at)
{
    text_at = at;
    view(V_TEXT);
}

static void picture(uint8_t n)
{
    view_n = n;
    view(V_FRAME);
}

/* Words over the game for a time, or while a tune plays. */
static void words(uint16_t at, uint8_t steps)
{
    text_at = at;
    view(V_WORDS);
    picture(24);
    if (steps)
        wait_steps(steps);
    else
        while (tune_plays())
            ;
    text_at = 0;
    view(V_WORDS);
}

/* --- the title -------------------------------------------------------------*/

static uint8_t used_key(uint8_t code, uint8_t n)
{
    while (n)
        if (key_codes[--n] == code)
            return 1;
    return 0;
}

static void keys_choose(void)
{
    uint8_t n, c;

    view(V_BLACK);
    text(T_KEYS);
    for (n = 0; n < 5; ++n) {
        text_x = 16;
        text_y = 8 + (n << 1);
        text_ink = 7;
        view_n = '?';
        view(V_LETTER);
        do {
            key_wait();
            c = key_any();
        } while (c == KEY_NONE || used_key(c, n));
        key_codes[n] = c;
        text_x = 16;
        text_ink = 2;
        view_n = text_byte(T_KEY_NAMES + c);
        view(V_LETTER);
    }
    while (key_any() != KEY_NONE)
        ;
}

static void title(void)
{
    uint16_t spell = g.cheat ? T_SPELL_2 : T_SPELL_1;
    uint8_t c;

    view(V_BLACK);
    view(V_TITLE);
    for (;;) {
        text(T_MENU);
        view(V_TITLE_ON);
        if (g.cheat)
            text(T_CHEAT);
        do {
            key_wait();
            ++seed;
            c = key_any();
        } while (c == KEY_NONE);
        if (c == text_byte(spell)) {
            if (text_byte(++spell) == 0xFF) {
                if (g.cheat)
                    cheat_2 = 1;
                g.cheat = 1;
                spell = T_SPELL_2;
            }
        } else
            spell = g.cheat ? T_SPELL_2 : T_SPELL_1;
        if (c == CODE_MUSIC)
            g.music_off ^= 1;
        else if (c == CODE_KEYS) {
            keys_choose();
            view(V_BLACK);
        } else if (stick() & 0x10)
            return;
    }
}

/* --- a level ---------------------------------------------------------------*/

#define QUIT 0xFF

static uint8_t play(void)
{
    uint8_t r;

    part = 0;
    for (;;) {
        if (cheat_2)
            g.weapon = 2;
        g.keys = stick();
        g.clock = g.clock > 4 ? g.clock - 4 : 0;
        r = rules(R_PASS);
        view(V_PASS);
        view(V_PANEL);
        while (part + (int8_t)step_part <= 24) {
            part += step_part;
            picture(part);
        }
        part -= 24;
        if (hurry_on) {
            hurry_on = 0;
            words(T_HURRY, 50);
        }
        if (r)
            return r;
        if (key_down(CODE_CAPS) && key_down(CODE_SYMBOL))
            return QUIT;
        if (g.cheat && key_down(CODE_ENTER))
            return PASS_WON;
    }
}

/* The name of the level, and then a key. */
static void ready(void)
{
    view(V_BLACK);
    text(T_LEVEL);
    text_at = T_NAMES + ((uint16_t)g.level << 2);
    view(V_MORE);
    key_wait();
    seed += frames;
}

static void ending(void)
{
    view(V_BLACK);
    view(V_ENDING);
    tune(2);
    key_wait();
    tune_stop();
}

/* From a new game to its end. */
static void game(void)
{
    uint8_t r;

    g.tune = 0;
    rules(R_NEW);
    for (;;) {
        if (!g.boss_lost && g.own_sprites) {
            g.own_sprites = 0;
            sprites_of(0);
        }
        tune_stop();
        level_in();
        ready();
        rules(R_START);
        view(V_LEVEL);
        rules(R_PASS);
        view(V_PASS);
        picture(24);
        wait_frame();
        view(V_ON);
        tune(g.tune);
        r = play();
        queue_wait();
        switch (r) {
        case PASS_DEAD:
            tune_stop();
            if (!g.boss && g.level == 20) {
                g.tune = 0;
                rules(R_LEVEL);
            } else
                rules(R_AGAIN);
            break;
        case PASS_WON:
            tune_stop();
            g.boss = 0;
            if (++g.level == 21) {
                ending();
                g.level = 0;
                return;
            }
            g.tune = 1;
            g.flash_time = 0;
            rules(R_LEVEL);
            break;
        case PASS_OVER:
            tune_stop();
            tune(5);
            words(T_OVER, 0);
            queue_wait();
            return;
        default:
            g.level = 0;
            return;
        }
    }
}

void *flow_entry(void *what)
{
    (void)what;
    load_all();
    memory_play();
    view(V_START);
    machine_on();
    for (;;) {
        title();
        game();
        tune_stop();
        if (g.own_sprites) {
            g.own_sprites = 0;
            sprites_of(0);
        }
    }
}
