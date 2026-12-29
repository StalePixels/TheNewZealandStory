/* The player: he walks and jumps, rides, swims and dies. */
#include "rules/inside.h"

/* The lists of sprites. */
#define A_STAND 0xCF5F
#define A_WALK  0xCF7A
#define A_RISE  0xCF7E
#define A_FALL  0xCF82
#define A_DROP  0xCF86

/* He leaves what he rode, and floats down. */
void let_go(void)
{
    thing_t *p = PLAYER;

    g.fly = 0;
    g.state = WALK;
    halt_thing(p);
    g.jump_from = 1;
    g.free = 1;
    g.jump = 0xFF;
}

/* Ends his move. A fault of the original: an enemy that walks off an edge comes
 * here too, and moves the player if he is on his way up. */
void commit(thing_t *t)
{
    thing_t *p = PLAYER;

    if (p->dx) {
        p->x = (p->x + p->dx) & PLACE_MASK;
        if (!g.jump || g.jump & 0x80)
            t->dx = 0;
    }
    g.was_dy = p->dy;
    if (!p->dy)
        return;
    p->y = (p->y + p->dy) & PLACE_MASK;
    t->dy = 0;
}

static void stay_in(thing_t *p)
{
    if ((uint8_t)(p->sy + p->dy) >= 0x90)
        p->dy = 0;
}

void player_hurt(void)
{
    thing_t *p = PLAYER, *v;

    if (g.state >= DYING || g.flash)
        return;
    g.again_tx = g.tile_x;
    g.again_ty = g.tile_y;
    g.again_x = p->x;
    g.again_y = p->y;
    g.died = g.state;
    let_go();
    g.state = DYING;
    if (g.time < 20)
        g.time += 25;
    g.time += 20;
    g.time_on = 0;
    g.gift = 0;
    g.gift_kills = 0;
    g.weapon = 0;
    g.keys = 0;
    p->step = 0;
    p->shots = 0;
    p->v21 = 0;
    if (p->mate < 0)
        return;
    v = mate_of(p);
    if (v->act == 0x18)
        look(v, 0xD128);
    if (v->act == 0x1E)
        look(v, 0xD12C);
    v->mate = -1;
}

/* Down lets go of what he rides. 1: he did. */
static uint8_t dismount(void)
{
    thing_t *p = PLAYER, *v;
    int8_t n;

    if (!(g.keys & 4))
        return 0;
    let_go();
    n = p->mate;
    p->mate = -1;
    if (n < 0)
        return 0;
    v = &things[(uint8_t)n];
    v->mate = -1;
    v->held = 0;
    halt_thing(v);
    look(v, TAB16(0xCFE9 + 2 * v->kind));
    return 1;
}

static void walk(thing_t *p)
{
    uint16_t anim = A_STAND;
    uint8_t v;

    if (p->sx < 4)
        p->dx = 0;
    if (p->sx >= 0x7F)
        p->dx = 0;
    if (g.jump == 1)
        goto up;
    if (g.keys & 1) {
        if (p->left != 1)
            p->left = 1;
        else {
            anim = A_WALK;
            ++p->step;
            if (p->sx >= 4) {
                p->dx = -2;
                goto moved;
            }
        }
    }
    if (g.keys & 2) {
        if (p->left)
            p->left = 0;
        else {
            ++p->step;
            anim = A_WALK;
            if (p->sx < 0x7F) {
                p->dx = 2;
                goto moved;
            }
        }
    }
    goto up;
moved:
    if (wall_hit(p))
        p->dx = 0;
    if (!floor_hit(p)) {
        if (g.jump != 0xFF) {
            g.rise = 0;
            g.jump_from = p->sy;
        }
        goto air;
    }
up:
    if (g.jump != 0xFF && !g.jump_held) {
        if (!(g.keys & 8))
            goto done;
        g.jump = 1;
        g.jump_held = 1;
        effect(1);
        g.jump_from = p->sy;
    }
air:
    if (!(g.keys & 8))
        g.rise = 0;
    anim = A_RISE;
    p->step = 0;
    if (wall_hit(p))
        p->dx = 0;
    v = g.rise + 2;
    if (!(v & 0x80) && v >= 4)
        v -= 2;
    g.rise = v;
    p->dy = (int8_t)(v + 4);
    if (!(v & 0x80)) {
        g.jump = 0xFF;
        anim = g.jump_from >= p->sy ? A_FALL : A_DROP;
        if (floor_hit(p)) {
            g.jump = 0;
            g.jump_held = 0;
            g.free = 0;
            g.rise = 0xEC;
        }
    }
done:
    p->anim = anim;
    stay_in(p);
    commit(p);
}

static void ride(thing_t *p)
{
    thing_t *v = mate_of(p);
    uint8_t was, hit;
    int8_t dy;

    p->dx = 0;
    p->dy = 4;
    ++p->step;
    other = v;
    if (g.fly || v->act == 0x1F)
        p->dy = 0;
    if (g.keys & 1) {
        p->dx = -2;
        p->left = 1;
        if (p->sx < 4)
            p->dx = 0;
    }
    if (g.keys & 2) {
        p->dx = 2;
        p->left = 0;
        if (p->sx >= 0x7F)
            p->dx = 0;
    }
    if (g.keys & 8)
        p->dy = -4;
    if ((g.fly || v->act == 0x1F) && g.keys & 4)
        p->dy = 4;
    stay_in(p);
    was = v->left;
    g.was_kind = was;
    v->left = p->left;
    v->dx = p->dx;
    v->dy = p->dy;
    if (mate_wall(p))
        p->dx = 0;
    v->left = was;
    v->dx = 0;

    if (v->act == 0x18) {
        if (mate_floor(p)) {
            p->dy = 0;
            if (dismount())
                return;
        }
        v->dy = p->dy;
        hit = mate_roof(p);
        v->dy = 0;
        g.was_dy = p->dy;
        if (hit) {
            g.was_dy = 0;
            p->dy = 0;
        }
    } else if ((uint8_t)(p->sy - v->sy) & 0x80) {       /* he stands on it */
        v->dy = p->dy;
        if (mate_floor(p)) {
            p->y = v->y - TAB(0xD158 + v->act - 0x18);
            p->dy = 0;
            if (dismount())
                return;
        }
        hit = mate_roof(p);
        v->dy = 0;
        g.was_dy = p->dy;
        if (hit) {
            g.was_dy = 0;
            p->dy = 0;
        }
    } else {                                            /* he hangs under it */
        if (wall_hit(p))
            p->dx = 0;
        if (floor_hit(p) && dismount())
            return;
        dy = p->dy;
        v->dy = dy;
        hit = mate_floor(p);
        if (hit) {
            v->dy = 0;
            if (dismount())
                return;
        } else {
            hit = mate_roof(p);
            v->dy = 0;
            g.was_dy = p->dy;
        }
        if (hit) {
            p->y = v->y + (uint8_t)-TAB(0xD14F + v->act - 0x18);
            p->dy = 0;
            g.was_dy = 0;
        }
    }
    commit(p);
}

/* A shot of water. 1: it left, and he does nothing more. */
static uint8_t spit(thing_t *p)
{
    thing_t *q;

    if (strongest_in(p, 0x10) >= 2)
        return 0;
    air_add(4);
    p->v22 = p->v21;
    if (p->v21 >= 3)
        return 0;
    if (!p->v16) {
        effect(9);
        air_add(0x32);
    }
    p->v22 = 0;
    look(p, 0xCF70);
    q = shot_free(9);
    if (!q) {
        p->v16 = 0;
        p->v21 = 0;
        return 0;
    }
    q->left = p->left;
    place(q, p);
    q->act = 0x12;
    q->mate = p->index;
    ++p->v21;
    q->anim = 0xCF98;
    p->v16 = 1;
    q->step = 1;
    q->wait = 3 - p->v21;
    if (p->v21 == 1)
        q->step = 0;
    return 1;
}

static void surface(thing_t *p)
{
    halt_thing(p);
    g.state = WALK;
    g.jump = 0;
    p->x &= 0xFFFE;
    look(p, A_WALK);
}

static void swim(thing_t *p)
{
    uint8_t e, v;

    if (g.air >= 0x50)
        p->anim = 0xCF75;
    else if (!g.air) {
        player_hurt();
        return;
    } else
        p->anim = 0xCF72;
    air_add(strongest_in(p, 0x0D) < 2 ? 1 : -1);
    v = p->tick + 1;
    if (v == 2) {
        v = 0;
        ++p->step;
    }
    p->tick = v;

    if (!g.dive) {
        if (p->fall == FALL_NONE)
            goto swims;
        p->step = 0;
        g.jump = 1;
        weight(p, 1);
        if (p->dy < 0)
            goto steer;
    }
    e = strongest_in(p, 0x15);
    if (e != 2) {
        p->dy = (int8_t)g.sink;
        g.dive = g.sink;
        g.jump = g.sink;
        if (e == 3 || !floor_hit(p))
            goto steer;
        surface(p);
        return;
    }
    g.dive = 0;
    p->fall = FALL_NONE;
swims:
    halt_thing(p);
    g.jump = 0;
    if (p->v21 || (!p->v16 && g.keys & 0x10))
        if (spit(p))
            return;
    p->v21 = 0;
    if (g.keys & 8)
        p->dy = -2;
    if (g.keys & 4)
        p->dy = 2;
steer:
    p->dx = 0;
    if (!g.pushed) {
        if (g.keys & 1) {
            p->dx = -1;
            p->left = 1;
        }
        if (g.keys & 2) {
            p->dx = 1;
            p->left = 0;
        }
    } else
        p->dx = (int8_t)g.push;
    if (wall_hit_tall(p)) {
        p->dx = 0;
        if (g.pushed) {
            g.push = -g.push;
            p->left ^= 1;
        }
    }
    if (floor_hit(p) && !g.pushed && strongest(p) < 2) {
        surface(p);
        return;
    }
    if (!g.dive) {
        if (p->fall != FALL_NONE)
            goto still;
        p->ch = 8;
        roof_hit(p);
    }
    p->ch = 0x20;
    e = strongest(p);
    if (e == 3) {
        g.dive = 7;
        g.sink = 7;
        g.pushed = 0;
        p->dx = 0;
        if (!g.sunk) {
            p->dx = p->left ? -4 : 4;
            g.sunk = 1;
        }
    } else if (e == 4) {
        if (!g.pushed) {
            g.push = p->left ? 0xFC : 4;
            g.pushed = g.push;
            g.dive = 0;
        }
    } else {
        if (!g.dive) {
            p->ch = 0x15;
            if (strongest(p) != 2) {
                p->fall = 0xF6;
                g.pushed = 0;
            }
        }
still:
        g.sink = 4;
    }
    g.sunk = 1;
    commit(p);
}

static void dying(thing_t *p)
{
    p->anim = g.died == SWIM ? 0xCF5D : 0xCF5A;
    tick_step(p);
    if (!p->v21) {
        p->fall = g.died < SWIM ? 0xF0 : g.died;
        p->v21 = 30;
        p->wait = 30;
        tune(7);
        return;
    }
    if (!--p->wait || (g.died < SWIM && p->fall == FALL_NONE)) {
        if (!g.cheat && !--g.lives) {
            ended = PASS_OVER;
            return;
        }
        ended = PASS_DEAD;
        return;
    }
    if (g.died >= SWIM) {
        p->dy = 1;
        floor_hit(p);
    } else
        bounce(p);
    commit(p);
}

/* p is the player, but for a player that a plant has: see plant_run. */
void player_run(thing_t *p)
{

    switch (g.state) {
    case WALK:
        walk(p);
        break;
    case RIDE:
        ride(p);
        break;
    case SWIM:
        swim(p);
        break;
    case DYING:
        dying(p);
        break;
    }
}

/* What the cell under him does: water, spikes. */
void player_first(void)
{
    thing_t *p = PLAYER, *v;
    uint8_t e;

    if (g.state == RIDE || (g.state >= DYING && g.state != LEVEL_NEW))
        return;
    if (g.state == LEVEL_NEW)
        return;
    e = strongest(p);
    if (e == 7) {
        player_hurt();
        return;
    }
    if (g.state >= SWIM)
        return;
    if (e & 0x80) {
        g.state = WALK;
        return;
    }
    if (e < 2 || e >= 5) {
        air_add(4);
        return;
    }
    if (e == 2 && !(g.jump & 0x80))
        p->y -= 0x20;
    g.jump = 0;
    g.free = 0;
    g.dive = 0;
    g.push = 0;
    g.pushed = 0;
    g.sunk = 0;
    g.state = SWIM;
    p->fall = FALL_NONE;
    effect(6);
    if (p->mate < 0)
        return;
    v = mate_of(p);
    p->mate = -1;
    v->mate = -1;
    v->held = 0;
}

/* The fire key, with a wait of 5 passes while it is down. */
static uint8_t fires(void)
{
    if (!(g.keys & 0x10)) {
        g.fire_wait = 0;
        return 0;
    }
    if (g.fire_wait && --g.fire_wait)
        return 0;
    g.fire_wait = 5;
    return 1;
}

/* The weapon goes with the player and fires. */
void hand_run(thing_t *t)
{
    thing_t *p = PLAYER, *q, *v;
    uint8_t w;

    halt_thing(t);
    t->step = 0;
    if (g.state >= DYING || (g.state == SWIM && !g.jump))
        return;
    place(t, p);
    if (!t->v21) {
        if (g.weapon == 3 && p->shots >= 2)
            return;
        if (!fires())
            return;
        t->v22 = 8;
        t->v21 = 1;
        t->shots = 0;
    }
    if (p->mate >= 0) {
        v = mate_of(p);
        other = v;
        if (v->act == 0x1F) {                   /* the vehicle has its own */
            t->kind = 0x0F;
            t->left = p->left;
            q = shoot_on(t, v);
            t->kind = 0;
            q->mate = 0;
            q->y -= (int8_t)g.was_dy;
            effect(4);
            return;
        }
    }
    q = shot_free(SHOTS);
    if (!q)
        return;
    w = g.weapon;
    effect(w + 2);
    t->v21 = 0;
    q->mate = 0;
    t->step = 1;
    ++p->shots;
    place(q, t);
    q->left = p->left;
    t->left = p->left;
    q->dx = q->left ? -3 : 3;
    q->step = 0;
    if (w == 0) {
        q->act = 2;
        q->kind = 0x2B;
        q->anim = 0xCF8F;
    } else if (w == 1) {
        q->act = 0x10;
        q->kind = 0x2A;
        q->v21 = 2;
        q->fall = 0xF4;
        t->step = 0;
        q->anim = 0xCF91;
    } else if (w == 2) {
        q->dx = q->left ? -8 : 8;
        q->act = 0x0C;
        q->kind = 0x2C;
        t->step = 2;
        q->anim = 0xCF93;
    } else {
        q->dx = q->left ? -4 : 4;
        q->act = 0x11;
        q->v21 = 0x32;
        q->kind = 0x2D;
        t->step = 3;
        t->dy = -5;
        q->y = p->y - 5;
        q->x = p->x + 6;
        if (q->left) {
            t->dx = -6;
            q->x = p->x - 6;
        }
        q->anim = 0xCF95;
    }
}
