/* What flies: arrows, bombs, lasers, and what the enemies throw. */
#include "rules/inside.h"

/* May it shoot now? Most have one shot at a time. */
uint8_t may_shoot(thing_t *t)
{
    return t->shots <= (t->kind == 0x0F ? 7 : 0);
}

/* A new shot of the kind that this thing has. */
thing_t *shoot(thing_t *t)
{
    thing_t *q = shot_free(9);
    uint8_t n;
    uint16_t a;

    if (!q)
        return 0;
    ++t->shots;
    place(q, t);
    q->left = t->left;
    q->dx = t->left ? -3 : 3;
    q->mate = t->index;
    q->act = 2;
    for (a = 0xCF35, n = 16; n; --n, a += 2)
        if (TAB(a) == t->kind) {
            q->act += TAB(a + 1);
            break;
        }
    look(q, TAB16(0xCF15 + 2 * q->act));
    return q;
}

/* One shot of a row of 8. */
thing_t *shoot_on(thing_t *t, thing_t *last)
{
    thing_t *q;

    if (t->v22 & 0x80 || !may_shoot(t)) {
        t->v21 = 0;
        return last;
    }
    --t->v22;
    q = shoot(t);
    if (!q) {
        t->v21 = 0;
        return SHOT + 9;
    }
    q->dx = q->dx < 0 ? -8 : 8;
    return q;
}

/* The shot is gone. 1: its owner had no shots on the list. */
uint8_t shot_end(thing_t *t)
{
    thing_t *o;

    t->act = 0;
    if (t->mate < 0)
        return 0;
    o = &things[(uint8_t)t->mate];
    if (!o->shots)
        return 1;
    --o->shots;
    return 0;
}

static uint8_t fly(thing_t *t)
{
    ++t->step;
    return strongest(t) ? shot_end(t) : 0;
}

/* One of the player's shots takes this one away. */
static uint8_t shot_down(thing_t *t)
{
    thing_t *q = SHOT;
    uint8_t n;

    for (n = SHOTS; n; --n, ++q)
        if (q->seen && !q->mate && touch(t, q)) {
            score_add(0, 0x50);
            shot_end(t);
            return 1;
        }
    return 0;
}

static void roll(thing_t *t)
{
    if (shot_down(t))
        return;
    ++t->step;
    if (!t->dy) {
        t->dx = t->left ? -3 : 3;
        if (wall_hit(t)) {
            shot_end(t);
            return;
        }
        if (floor_hit(t))
            return;
        t->x = (t->x + t->dx) & PLACE_MASK;
    }
    t->dy = 4;
    t->dx = 0;
    floor_hit(t);
}

/* It comes back to who threw it. */
static void boomerang(thing_t *t)
{
    thing_t *o = 0;
    uint8_t v = ++t->v21, gone;

    if (!(v & 0x80)) {
        if (!v) {
            t->dx = -t->dx;
            t->left ^= 1;
        }
        if (t->mate < 0)
            return;
        if (mate_of(t)->act == 6 && v >= 10) {
            shot_end(t);
            gone = 1;
        } else
            gone = fly(t);
    } else
        gone = fly(t);
    if (!gone || t->mate < 0)
        return;
    o = mate_of(t);
    if (!o->act)
        return;
    o->held = 0;
    o->step = 0;
}

static void yoyo(thing_t *t)
{
    uint8_t v;

    if (t->seen) {
        v = ++t->v21;
        if (v & 0x80)
            goto air;
        if (!v) {
            t->dy = -t->dy;
            t->step = 1;
        }
        if (t->v21 < 10) {
air:
            if (!strongest(t))
                return;
        }
    }
    if (t->mate >= 0)
        mate_of(t)->step = 0;
    shot_end(t);
}

static void aimed(thing_t *t)
{
    uint8_t v;

    if (!t->v21) {
        t->v21 = 3;
        t->dx = t->dx < 0 ? -3 : 3;
        v = PLAYER->sy - t->sy;
        t->dy = v & 0x80 ? -3 : 3;
        if (abs8(v) < 8)
            t->dy = 0;
    }
    fly(t);
}

static void laser(thing_t *t)
{
    if (t->kind == 0x2C || t->mate < 0)
        return;
    t->y = mate_of(t)->y;
}

/* An egg flies up, opens, and an enemy comes out. */
static void egg(thing_t *t)
{
    thing_t *q;
    uint8_t v;

    t->dy = -8;
    t->step ^= 1;
    if (!t->v22) {
        if (!(--t->v21 & 0x80))
            return;
        ++t->v21;
        t->v22 = 2;
        t->step = 2;
        return;
    }
    q = thing_free();
    if (q) {
        v = rnd() & 3;
        if (v == 3)
            q->held = 1;
        hatch(q, t, v);
    }
    shot_end(t);
}

/* The shots of the bosses. */
static void boss_shot(thing_t *t)
{
    uint8_t kind = things[g.boss_thing].kind;

    tick_step(t);
    if (kind != 0x1E && kind != 0x20 && shot_down(t))
        return;
    if (kind == 0x1D) {
        t->dy = (uint8_t)(PLAYER->sy - t->sy) & 0x80 ? -1 : 1;
        return;
    }
    if (kind == 0x1E)
        return;
    weight(t, 1);
    t->v21 ^= 1;
    if (t->v21)
        return;
    if (--t->dx < 0)
        ++t->dx;
}

static void bomb(thing_t *t)
{
    bounce(t);
    if (t->dy < 0)
        return;
    if (t->dx) {
        if (!t->v21)
            t->v21 = 2;
        return;
    }
    if (t->v21 == 2)
        effect(8);
    t->anim = 0xD11C;
    t->dy = 0;
    ++t->step;
    if (t->tick)
        return;
    if (!(--t->v21 & 0x80))
        return;
    shot_end(t);
}

static void skip(thing_t *t)
{
    int8_t dy;

    ++t->step;
    if (--t->v21 & 0x80) {
        shot_end(t);
        return;
    }
    if (wall_hit(t)) {
        if (!t->dy)
            t->dy = -4;
        t->dx = -t->dx;
    }
    dy = t->dy;
    if (floor_hit(t))
        t->dy = -dy;
    dy = t->dy;
    if (roof_hit(t))
        t->dy = -dy;
}

/* The water that a swimmer spits. */
static void water(thing_t *t)
{
    thing_t *o;

    if (t->mate < 0) {
        shot_end(t);
        return;
    }
    o = mate_of(t);
    if (t->seen) {
        if (!strongest(t) && !o->v22) {
            t->dx = t->left ? -8 : 8;
            t->dy = -8;
            return;
        }
        o->v21 = 3;
        halt_thing(t);
        if (!(--t->wait & 0x80))
            return;
    }
    if (!t->step)
        o->v16 = 0;
    shot_end(t);
}

void shots_run(void)
{
    thing_t *t = SHOT;
    uint8_t n;

    for (n = SHOTS; n; --n, ++t) {
        if (!t->act)
            continue;
        if (t->act != 0x12 && t->act != 7 && !t->seen) {
            shot_end(t);
            continue;
        }
        switch (t->act) {
        case 3: roll(t); break;
        case 5: boomerang(t); break;
        case 7:
        case 10: yoyo(t); break;
        case 8:
            t->dx = t->dx < 0 ? -6 : 6;
            t->dy = 1;
            fly(t);
            break;
        case 9: aimed(t); break;
        case 12: laser(t); break;
        case 13: egg(t); break;
        case 15: boss_shot(t); break;
        case 16: bomb(t); break;
        case 17: skip(t); break;
        case 18: water(t); break;
        default: fly(t); break;
        }
    }
}

/* A shot t meets v. */
static void hit(thing_t *t, thing_t *v)
{
    thing_t *o;
    uint8_t a = t->act, k = t->kind;
    int8_t mate;

    if (a == 0x10) {
        if (t->dx) {
            halt_thing(t);
            effect(8);
            t->v21 = 2;
        }
    } else if (a != 0x0C && a != 0x11 && a != 0x12) {
        if (a == 5 && t->mate != -1) {
            o = mate_of(t);
            o->step = 0;
            o->held = 0;
        }
        shot_end(t);
    }
    if (v->act < 2) {
        player_hurt();
        return;
    }
    if (a != 0x0C && a != 0x11 && a != 0x10 && (v->act == 0x1C || v->act == 0x1D || v->act == 0x1F))
        return;
    if (v->kind >= 0x1C && v->kind < 0x21) {
        if (v->kind == 0x20) {
            if (v->act != 0x22)
                return;
            v = &things[g.boss_thing];
        }
        effect(8);
        if ((--v->v16) & 0x80)
            ++v->v16;
        return;
    }
    if (v->act == 0x1B) {
        if (v->step)
            return;
        if (v->v16 + 1 != 4) {
            ++v->v16;
            ++v->step;
            effect(7);
            if (!g.was_kind)
                score_add(1, 0);
            return;
        }
    } else if (!v->mate && g.flash)
        return;
    die(v);
    v->life = 0;
    g.was_kind = (uint8_t)t->mate;
    if (!t->mate) {
        k = rnd() & 3;
        ++k;
        k += rnd() & 1;
        score_add(k, 0);
    }
    mate = v->mate;
    if (mate < 0)
        return;
    if (!mate)
        let_go();
    v->mate = -1;
    v = &things[(uint8_t)mate];
    v->held = 0;
    v->mate = -1;
    if (v->act < 3 || v->act >= 0x18)
        return;
    die(v);
    v->life = 0;
    if (!g.was_kind)
        score_add(0x10, 0);
}

void shots_hit(void)
{
    thing_t *t = SHOT, *v;
    uint8_t n, i;

    if (g.state >= DYING)
        return;
    for (n = SHOTS; n; --n, ++t) {
        if (!t->seen)
            continue;
        for (v = things, i = THINGS_LIVE; i; --i, ++v) {
            if (!v->seen || v->life >= 0)
                continue;
            if (v->act == 2 || v->act == 0x20 || (v->act >= 0x14 && v->act <= 0x17))
                continue;
            if (!t->mate && v->act < 3)         /* the player's own shot */
                continue;
            if (v->mate == t->mate || t->mate == (int8_t)v->index)
                continue;
            if (t->mate && v->kind && (v->act < 0x18 || v->mate > 0))
                continue;
            if (touch(t, v))
                hit(t, v);
        }
    }
}
