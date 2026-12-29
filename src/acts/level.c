/* What a level starts with, what comes out of its doors, and the end of it. */
#include "rules/inside.h"

spot_t *spot_free(void)
{
    spot_t *s = spots;
    uint8_t n;

    for (n = SPOTS; n; --n, ++s)
        if (!s->x)
            return s;
    return 0;
}

/* Makes a thing of the level's list: what it is, the block, and what it does.
 * Some come with a vehicle. 1: there is no room. */
uint8_t thing_make(uint8_t kind, uint8_t bx, uint8_t by, uint8_t v)
{
    thing_t *t = PLAYER, *w;
    spot_t *s;
    uint16_t x, y, a;
    uint8_t n;

    made = t;
    x = ((uint16_t)bx << 3) + 4;
    y = (uint16_t)by << 4;
    if (!kind) {
        if (g.state != LEVEL_NEW)
            return 0;
        g.tile_x = (bx & 0x80 || bx < 3 ? 0 : bx - 3) & 63;
        g.tile_y = (by & 0x80 || by < 9 ? 0 : by - 9) & 63;
    } else {
        if (g.boss && kind != 0x10 && (kind < 0x1C || kind == 0x1F || kind >= 0x21))
            return 0;
        t = thing_free();
        if (!t)
            return 1;
        made = t;
    }
    made_mate = t;
    t->x = x;
    t->y = y;
    if (kind == 0x1F) {
        s = spot_free();
        if (!s)
            return 1;
        s->x = x;
        s->y = y;
        if (v < 0x12) {
            a = TAB16(0xD20B + 2 * v);
            s->near_x = TAB(a);
            s->near_y = TAB(a + 1);
            s->script = v;
        }
        return 0;
    }
    t->act = v;
    t->kind = kind;
    g.was_kind = kind;
    look(t, TAB16(0xCFE9 + 2 * kind));
    for (a = 0xCFD5, n = 10; n; --n, a += 2)
        if (TAB(a) == kind)
            break;
    if (!n)
        return 0;
    v = TAB(a + 1);
    w = thing_free();
    if (!w) {
        t->act = 0;
        return 1;
    }
    made = w;
    w->x = x;
    w->y = y;
    if (kind == 0x0A)
        w->held = 1;
    w->act = v + 0x18;
    w->mate = t->index;
    w->kind = v + 0x21;
    look(w, TAB16(0xCFE9 + 2 * w->kind));
    t->mate = w->index;
    return 0;
}

/* Is the player this near to a place? */
static uint8_t within(uint16_t x, uint16_t y, uint8_t near_x, uint8_t near_y)
{
    int16_t v = (int16_t)(PLAYER->x - x);

    if (v < 0)
        v = -v;
    if (v >= near_x)
        return 0;
    v = (int16_t)(PLAYER->y - y);
    if (v < 0)
        v = -v;
    return v < near_y;
}

/* A door opens when the player is near. */
void spots_run(void)
{
    spot_t *s = spots;
    thing_t *t;
    uint16_t a;
    uint8_t n;

    for (n = SPOTS; n; --n, ++s) {
        if (!s->x || !within(s->x, s->y, s->near_x, s->near_y))
            continue;
        t = thing_free();
        if (!t)
            continue;
        t->x = s->x;
        t->y = s->y;
        t->act = 0x15;
        t->kind = s->script + 1;
        a = TAB16(0xD20B + 2 * s->script);
        t->v26 = (uint8_t)a;
        t->v27 = a >> 8;
        s->x = 0;
        look(t, 0xD069);
    }
}

/* The script of a door. A byte below 0x80 makes a thing. */
void script_run(thing_t *t)
{
    uint16_t a = t->v26 | (uint16_t)t->v27 << 8;
    uint8_t v;
    spot_t *s;

    other = (thing_t *)&TAB(a);         /* see `other` */
    if (t->fall == FALL_NONE) {
        t->v16 = TAB(a);
        t->shots = TAB(a + 1);
        if (!within(t->x, t->y, t->v16, t->shots))
            return;
        a += 2;
        t->fall = 0;
        t->tick = 0;
    }
    v = TAB(a);
    if (!(v & 0x80)) {
        if (!thing_make(TAB(a + 1), 0, 0, v)) {
            made->x = t->x;
            made->y = t->y;
            if (made->mate >= 0) {
                made_mate->x = t->x;
                made_mate->y = t->y;
            }
        }
        look(t, 0xD06E);
        t->tick = 0;
        while (TAB(a++) != 0xFF)
            ;
    } else if (v == 0xFB || v == 0xFC) {
        ++t->step;
        if (TAB(t->anim + t->step) == 0xFD)
            ++a;
    } else if (v == 0xFD) {
        if (!t->v21) {
            t->v21 = TAB(a + 1);
            t->wait = t->v21;
        }
        if (--t->wait & 0x80)
            goto waited;
    } else if (v == 0xFE && !within(t->x, t->y, t->v16, t->shots)) {
        s = spot_free();
        if (s) {
            s->x = t->x;
            s->y = t->y;
            s->near_x = t->v16;
            s->near_y = t->shots;
            s->script = t->kind - 1;
            t->act = 0;
            other = (thing_t *)s;
            return;
        }
    }
    goto done;
waited:
    t->wait = 0;
    t->v21 = 0;
    a += 2;
done:
    other = (thing_t *)&TAB(a);
    t->v26 = (uint8_t)a;
    t->v27 = a >> 8;
}

/* The boss of this level, 0 to 3. 0xFF: none. */
uint8_t boss_of(void)
{
    switch (g.level) {
    case 3: return 0;
    case 7: return 1;
    case 11: return 2;
    case 20: return 3;
    }
    return 0xFF;
}

static void boss_start(thing_t *t)
{
    thing_t *b, *arm;
    uint8_t n = g.boss - 1, kind;

    look(t, 0xD071);
    if (!g.own_sprites) {
        boss_load(g.boss);
        g.own_sprites = 1;
    }
    if (g.state == 4)
        g.state = WALK;
    g.boss_lost = 0;
    tune(4);
    kind = (n == 3 ? 4 : n) + 0x1C;
    g.tile_x = TAB_ARENA[2 * n];
    g.tile_y = TAB_ARENA[2 * n + 1];
    level_look();
    thing_make(kind, g.tile_x - 8, g.tile_y + 4, 0x21);
    b = made;
    g.boss_thing = b - things;
    b->v16 = 40;
    if (kind != 0x1C) {
        thing_make(kind, g.tile_x - 8, g.tile_y + 4, 0x22);
        arm = made;
        arm->v16 = 40;
        n = 2 * ((kind - 0x1D) & 3) + 8;
        look(arm, TAB_ARENA[n] | (uint16_t)TAB_ARENA[n + 1] << 8);
        arm->mate = b->index;
        b->mate = arm->index;
    }
    camera_pixels();
}

/* The cage at the end. A boss comes first, in some levels. */
void cage_run(thing_t *t)
{
    thing_t *q;
    uint8_t n;

    if (g.state == DYING)
        return;
    if (!t->v21) {
        if (!g.boss_lost && g.boss) {
            if (things[g.boss_thing].v16)
                return;
            n = boss_of() + 1;
            if (n)
                score_add3(n, 0, 0);
        } else {
            if (!g.boss_lost) {
                other = PLAYER;
                if (!touch(t, PLAYER))
                    return;
                tune_stop();
            }
            g.time_on = 0;
            g.boss = 0;
            g.pan = 0;
            for (q = &things[2], n = THINGS - 2; n; --n, ++q)
                if (q->act != 0x16 && q->mate)
                    q->act = 0;
            n = boss_of();
            if (n != 0xFF) {
                g.boss = n + 1;
                boss_start(t);
                return;
            }
        }
        t->anim = 0xD066;
        g.state = 5;
        tune(6);
        t->v21 = 32;
        ++t->step;
    }
    t->tick ^= 1;
    if (t->tick)
        t->left ^= 1;
    if (--t->v21)
        return;
    ++t->v21;
    if (!tune_plays())
        ended = PASS_WON;
}

/* What a boss throws starts at its place. */
static void boss_shoots(thing_t *t)
{
    thing_t *q = shoot(t);
    uint8_t *p;

    if (!q)
        return;
    p = TAB_SPAWN + 2 * (uint8_t)(t->kind - 0x1C);
    look(q, p[0] | (uint16_t)p[1] << 8);
    q->dx = 2;
    q->fall = 0xF1;
    effect(11);
    if (t->kind == 0x1C || t->kind == 0x20)
        q->dx = (rnd() & 7) + 2;
}

void boss_run(thing_t *t)
{
    if (bites(t))
        return;
    if (!t->v16) {                      /* it lost */
        t->dy = 8;
        t->left ^= 1;
        if (!t->seen)
            t->act = 0;
        return;
    }
    if (!t->v21) {
        t->v21 = 0x23;
        t->v22 = 15;
        t->left = 0;
    }
    if (t->v21 != 0xFF) {               /* it comes in */
        t->dx = 3;
        if (--t->v21)
            return;
    }
    t->dx = 0;
    t->v21 = 0xFF;
    if (!t->dy)
        t->dy = -3;
    if (++t->v22 >= 30)
        t->v22 = 0;
    if (!t->v22) {
        t->dy = -t->dy;
        return;
    }
    if (t->kind != 0x1C) {
        if (t->kind == 0x1E) {
            if (rnd() & 7)
                return;
            t->step = 0;
        }
        if (t->shots >= 4)
            return;
    } else if (rnd() & 7)
        return;
    if (t->kind == 0x1E)
        t->step = 4;
    boss_shoots(t);
}

/* Its second part goes with it. */
void boss_arm_run(thing_t *t)
{
    thing_t *b;

    if (bites(t))
        return;
    b = &things[g.boss_thing];
    place(t, b);
    t->left = b->left;
    t->dx = b->dx;
    t->dy = b->dy;
}
