/* A pass of the rules, and the start of a game and a level. */
#include "rules/inside.h"


static uint8_t picture;

/* What cannot be hurt is there in every second pass only. */
static void draw(thing_t *t, uint8_t middle)
{
    drawn_t *d = &drawn[t - things];

    if (!t->kind || (t->act >= 0x18 && !t->mate))
        if (g.flash && !(g.flash & 1))
            return;
    d->picture = picture;
    d->left = t->left;
    d->act = t->act;
    d->x = (int16_t)(t->x + ((int8_t)-middle >> 1)) * 2;
    d->y = (int16_t)(t->y - sprite_table[6 * (uint16_t)(picture - 1) + 5]);
}

/* Where a thing is on the screen, and its box there. The picture of the thing
 * gives the box. 0: it is not in view. */
static uint8_t box(thing_t *t)
{
    uint8_t *s, v, w, h, y, row;
    int8_t col;

    for (;;) {
        v = TAB(t->anim + t->step);
        if (v < 0x8C)
            break;
        if (v == 0xFD)
            --t->step;
        else if (v == 0xFE) {
            ++t->step;
            t->left ^= 1;
        } else
            t->step = 0;
    }
    if (!v)
        return 0;
    picture = v;
    s = sprite_table + 6 * (uint16_t)(v - 1);
    w = s[2];
    h = s[3];
    y = t->sy;
    row = y - s[5];
    if (row >= 0x90) {                  /* it starts above the window */
        if ((uint8_t)(row + h) >= row)
            return 0;
        h = row + h;
        row = 0;
    }
    v = row + h - 1 - 0x90;
    if (!(v & 0x80) && (uint8_t)(row + h - 1) >= 0x90) {
        ++v;
        if (v >= h)
            return 0;
        h -= v;
    }
    t->ch = h;
    v = t->left ? (uint8_t)(w << 3) - s[4] : s[4];
    col = (int8_t)(t->sx - 0x40 + ((int8_t)-v >> 1)) >> 2;
    if (col >= 0) {
        if (col >= 16)
            return 0;
        if ((uint8_t)(16 - col) <= w)
            w = 16 - col;
    } else if (col < -16) {
        if ((int8_t)(col + w) < 0) {
            if ((uint8_t)(col + w) < 0xF1)
                return 0;
            w = col + w + 16;
            col = -16;
        }
    }
    t->cw = w;
    t->cy = row;
    t->cx = col + 16;
    draw(t, v);
    return 1;
}

/* Moves one thing and finds its place on the screen. */
static uint8_t in_view(thing_t *t)
{
    int16_t v;

    if (t->act != 1)
        t->y = (t->y + t->dy) & PLACE_MASK;
    v = (int16_t)((t->y - g.cam_y) & PLACE_MASK);
    if (v >= 0xC8)
        return 0;
    t->sy = (uint8_t)v;
    if (t->act != 1)
        t->x = (t->x + t->dx) & PLACE_MASK;
    v = (int16_t)(t->x - (g.cam_x >> 1));
    t->sx = (uint8_t)v;
    if (v < -0x40 || v >= 0xC0)
        return 0;
    if (!box(t))
        return 0;
    t->seen = 1;
    return 1;
}

static void move_all(void)
{
    thing_t *t = &things[THINGS - 1], *o;
    uint8_t n, view, a;

    for (n = THINGS; n; --n, --t) {
        t->seen = 0;
        drawn[n - 1].picture = 0;
        if (!t->act)
            continue;
        view = in_view(t);
        a = t->act;
        if (view) {
            if (a != 1 && a != 2 && a != 0x15)
                t->v26 = 100;
            continue;
        }
        /* What is out of view too long is gone. */
        if (a == 0x15 || a == 0x16 || a == 0x12 || a == 0x13 || a == 0x10 || !t->v26)
            continue;
        if (--t->v26)
            continue;
        t->act = 0;
        if (t->mate < 0)
            continue;
        o = mate_of(t);
        o->act = 0;
        o->mate = -1;
        t->mate = -1;
    }
}

/* The camera: 8 pixels in a pass. */
static void scroll(void)
{
    if (g.pan_x)
        --g.pan_x;
    if (!g.pan_x)
        g.pan &= ~3;
    if (g.pan_y)
        --g.pan_y;
    if (!g.pan_y)
        g.pan &= ~12;
    if (g.pan & 1) {
        if (g.tile_x >= (uint8_t)(MAP_W - 16))
            g.pan &= ~1;
        else {
            g.cam_x = (g.cam_x + 8) & PLACE_MASK;
            if (++g.half_x == 4) {
                g.half_x = 2;
                g.tile_x = (g.tile_x + 1) & 63;
            }
        }
    }
    if (g.pan & 2) {
        if (!g.tile_x)
            g.pan &= ~2;
        else {
            g.cam_x = (g.cam_x - 8) & PLACE_MASK;
            if (!--g.half_x) {
                g.half_x = 2;
                g.tile_x = (g.tile_x - 1) & 63;
            }
        }
    }
    if (g.pan & 8) {
        if (g.tile_y >= (uint8_t)(MAP_H - 9))
            g.pan &= ~8;
        else {
            g.cam_y = (g.cam_y + 8) & PLACE_MASK;
            if (++g.half_y == 4) {
                g.half_y = 2;
                g.tile_y = (g.tile_y + 1) & 63;
            }
        }
    } else if (g.pan & 4) {
        if (!g.tile_y)
            g.pan &= ~4;
        else {
            g.cam_y = (g.cam_y - 8) & PLACE_MASK;
            if (!--g.half_y) {
                g.half_y = 2;
                g.tile_y = (g.tile_y - 1) & 63;
            }
        }
    }
}

/* Which way the camera goes next: it keeps the player in the middle. */
static void follow(void)
{
    thing_t *t = PLAYER, *v;
    uint8_t c = 0;
    int8_t n;

    if (g.state == DYING || g.boss)
        return;
    if (t->mate >= 0) {
        v = mate_of(t);
        n = v->held;
        if (g.was_dy) {
            if (!(g.was_dy & 0x80))
                n = -n;
            if (n >= 0)
                t = v;
        }
    }
    if (t->sx < 0x20)
        c = 2;
    else if (t->sx >= 0x5F)
        c = 1;
    if (c) {
        g.pan = c;
        g.pan_x = 14;
    }
    if (t->sy < 0x2D)
        c |= 4;
    else if (t->sy >= 0x81)
        c |= 8;
    else
        return;
    g.pan = c;
    g.pan_y = 8;
}

/* The end of a thing: its list plays once. Then an enemy is a gift. 1: it does
 * nothing else. */
static uint8_t ends(thing_t *t)
{
    uint8_t a, v;

    if (t->life < 0)
        return 0;
    if (!t->life) {
        halt_thing(t);
        t->tick = 1;
        t->life = 1;
    }
    if (--t->tick & 0x80) {
        t->tick = 1;
        ++t->step;
    }
    if (TAB(t->anim + t->step) < 0x8C)
        return 1;
    a = t->act;
    t->act = 0;
    if (a < 0x18 && a != 0x11 && !(a == 0x0F && t->v16 & 0x80)) {
        look(t, 0xD132 + ((rnd() & 3) << 1));
        t->left = 0;
        t->v21 = 0x30;
        t->kind = 0x35;
        t->act = 0x17;
        g.gift_kills = (g.gift_kills + 1) & 7;
        if (g.gift_kills == 7) {
            v = TAB_GIFTS[g.gift];
            t->kind = v;
            look(t, TAB16(0xCFE9 + 2 * v));
            g.gift = (g.gift + 1) & 7;
        }
    }
    t->life = -1;
    return 1;
}

static void things_run(void)
{
    thing_t *t = things;
    uint8_t n, a;

    for (n = THINGS_LIVE; n; --n, ++t) {
        a = t->act;
        if (!a)
            continue;
        if (a > 2 && a != 0x14 && a != 0x15 && a < 0x16) {
            if (g.stop) {
                halt_thing(t);
                ends(t);
                continue;
            }
            if (!t->seen && t->mate != -1)
                other = mate_of(t);
            if (!t->seen && (t->mate == -1 || !other->seen)) {
                halt_thing(t);
                if (t->kind == 0x15 && t->v26) {
                    t->act = 0;
                    if (t->mate >= 0)
                        mate_of(t)->act = 0;
                }
                continue;
            }
        }
        if (!ends(t))
            foe_run(t);
        if (ended)
            return;
    }
}

/* The time that is left. At its end a ghost comes. */
static void time_run(void)
{
    if (!g.time_on || g.stop || g.clock)
        return;
    if (g.time)
        --g.time;
    if (!g.time) {
        if (!thing_make(0x1B, g.tile_x, g.tile_y, 0x14))
            g.time_on = 0;
        return;
    }
    if (g.time == 20) {
        tune(3);
        hurry();
    }
    g.clock = 50;
}

static void high_run(void)
{
    uint8_t i;

    for (i = 0; i < 4; ++i)
        if (g.score[i] != g.high[i]) {
            if (g.score[i] < g.high[i])
                return;
            for (i = 0; i < 4; ++i)
                g.high[i] = g.score[i];
            g.high_new = 1;
            return;
        }
}

uint8_t pass(void)
{
    ended = PASS_ON;
    if (g.state != DYING && !g.music_off && g.tune != 6 && !tune_plays())
        tune(1);
    scroll();
    follow();
    move_all();
    shots_hit();
    player_first();
    spots_run();
    shots_run();
    things_run();
    if (ended)
        return ended;
    high_run();
    if (g.flash) {
        g.flash ^= 1;
        if (!--g.flash_time) {
            if (g.flash & 4)
                tune(1);
            g.flash = 0;
        }
    }
    if (g.stop)
        --g.stop;
    if (!g.stop && g.tune == 10)
        tune(1);
    time_run();
    return ended;
}

void level_look(void)
{
    g.half_x = 2;
    g.half_y = 2;
    HAND->act = 2;
    PLAYER->act = 1;
    g.jump_held = 0;
    PLAYER->left = 0;
    PLAYER->sy = 0xFF;
    g.score_new = 1;
    g.high_new = 1;
}

/* The start of a game: the world of the last level that was played. */
void game_new(void)
{
    uint8_t i;

    if (g.level >= 0x10)
        --g.level;
    g.level &= 0xFC;
    if (g.level >= 0x10)
        ++g.level;
    for (i = 0; i < 4; ++i)
        g.score[i] = 0;
    g.lives = 5;
    level_new();
}

void level_new(void)
{
    g.time_on = 0;
    g.state = LEVEL_NEW;
    clear_thing(PLAYER);
    clear_thing(HAND);
    g.extra = 5;
    g.dive = 0;
    g.jump = 0;
    g.boss = 0;
    g.boss_lost = 0;
}

/* The player died, and starts again where he was. */
void level_again(void)
{
    g.tune = 0;
    PLAYER->x = g.again_x;
    PLAYER->y = g.again_y;
    g.tile_x = g.again_tx;
    g.tile_y = g.again_ty;
    let_go();
    g.boss_lost = g.boss;
}

void level_start(void)
{
    thing_t *t = things;
    uint8_t *p, n;

    if (g.state & 0x80)
        g.time = MAP_TIME;
    for (n = 0; n < THINGS; ++n, ++t) {
        t->index = n;
        t->shots = 0;
        t->act = 0;
        t->mate = -1;
    }
    g.air = 0x140;
    /* what the original has from 0x615B on starts at 0 */
    g.died = 0;
    g.sink = 0;
    g.push = 0;
    g.pushed = 0;
    g.sunk = 0;
    g.fly = 0;
    g.free = 0;
    g.keys = 0;
    g.weapon = 0;
    g.flash = 0;
    g.flash_time = 0;
    g.stop = 0;
    g.pan_x = 0;
    g.pan_y = 0;
    g.pan = 0;
    for (p = (uint8_t *)spots, n = 0; n < sizeof spots; ++n)
        *p++ = 0;
    g.rise = 0xEC;
    if (!g.tune) {
        g.flash = 2;
        g.flash_time = 0x40;
    }
    level_look();
    for (p = MAP_THINGS; p[0] != 0xFF; p += 4)
        if (thing_make(p[0], p[1], p[2], p[3]))
            break;
    if (g.level == 0x0F || g.level == 0x10 || g.level == 8) {
        g.jump = 0xFF;
        PLAYER->dy = 4;
    }
    if (g.state & 0x80) {
        g.again_tx = g.tile_x;
        g.again_ty = g.tile_y;
        g.again_x = PLAYER->x;
        g.again_y = PLAYER->y;
    }
    PLAYER->kind = 0;
    HAND->kind = 0;
    g.state = WALK;
    camera_pixels();
    look(HAND, 0xCF8A);
    place(HAND, PLAYER);
    g.time_on = 1;
}
