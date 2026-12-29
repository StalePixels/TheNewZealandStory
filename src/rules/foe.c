/* The enemies, the vehicles and the gifts. */
#include "rules/inside.h"

/* The end of a thing: its list of sprites and its sound. */
void die(thing_t *t)
{
    uint8_t n, v = 1;
    uint16_t a;

    for (a = 0xD0DE, n = 20; n; --n, a += 2)
        if (TAB(a) == t->kind) {
            v = TAB(a + 1);
            break;
        }
    if (!(t->v16 & 0x80))
        effect(v == 2 ? 7 : 10);
    look(t, TAB16(0xD106 + 2 * v));
}

/* q comes out of `from`. */
void hatch(thing_t *q, thing_t *from, uint8_t n)
{
    q->kind = TAB_HATCH[2 * n];
    q->act = TAB_HATCH[2 * n + 1];
    look(q, TAB16(0xCFE9 + 2 * q->kind));
    place(q, from);
}

/* It touches the player and hurts him. */
uint8_t bites(thing_t *t)
{
    other = PLAYER;
    if (g.state >= DYING || g.flash || !touch(t, PLAYER))
        return 0;
    player_hurt();
    return 1;
}

/* Is the player at its height? */
uint8_t is_near(thing_t *t)
{
    int16_t v = gap_y(t);

    if (v < 0)
        v = -v;
    return v < 256 && (uint8_t)v <= PLAYER->ch;
}

static uint16_t far_x(thing_t *t)
{
    int16_t v = gap_x(t);

    return v < 0 ? -v : v;
}

static uint16_t far_y(thing_t *t)
{
    int16_t v = gap_y(t);

    return v < 0 ? -v : v;
}

static thing_t *try_shoot(thing_t *t)
{
    return may_shoot(t) ? shoot(t) : 0;
}

/* It walks. turns: at every edge. drops: it walks off. 1: it turned. */
static uint8_t walk_on(thing_t *t, uint8_t turns, int8_t speed, uint8_t drops)
{
    t->dx = t->left ? -speed : speed;
    t->tick = speed;
    if (floor_hit(t)) {
        if (!wall_hit(t))
            return 0;
    } else if (!turns && (drops || t->left == (PLAYER->sx < t->sx))) {
        t->dy = 0;
        commit(t);
        t->dx = 0;
        t->fall = 0;
        return 0;
    }
    t->left ^= 1;
    t->dx = -t->dx;
    return 1;
}

static uint8_t patrol(thing_t *t, uint8_t turns, int8_t speed, uint8_t drops)
{
    ++t->step;
    return walk_on(t, turns, speed, drops);
}

/* Towards q, but not nearer than n. */
static void chase_x(thing_t *t, thing_t *q, uint8_t n)
{
    int16_t v = (int16_t)(t->x - q->x);

    if (v < 0) {
        t->dx = 2;
        t->left = 0;
        v = -v;
    } else {
        t->dx = -2;
        t->left = 1;
    }
    if (v < n)
        t->dx = 0;
}

static uint8_t chase_y(thing_t *t, thing_t *q, uint8_t n)
{
    int16_t v = (int16_t)(t->y - q->y);

    if (v < 0) {
        t->dy = 4;
        v = -v;
    } else if (v)
        t->dy = -4;
    if (v >= n)
        return 0;
    t->dy = 0;
    return 1;
}

/* It moves with its vehicle. */
static void drive(thing_t *t)
{
    thing_t *v, *q;
    int8_t dx, dy;
    uint8_t n;

    if (t->mate < 0)
        return;
    v = mate_of(t);
    if (wall_hit(t))
        t->dx = 0;
    if (v->act == 0x18) {
        if (mate_roof(t))
            t->dy = 0;
    } else
        roof_hit(t);
    if (mate_wall(t))
        t->dx = 0;
    v->dy = t->dy;
    n = mate_floor(t);
    v->dy = 0;
    if (n) {
        t->y = v->y - TAB(0xD158 + v->act - 0x18);
        t->dy = 0;
    }
    dx = t->dx;
    dy = t->dy;
    v->dx = dx;
    v->dy = dy;
    for (q = things, n = THINGS_LIVE; n; --n, ++q)
        if (q != v && q->act >= 0x18 && touch_next(v, q)) {
            halt_thing(t);
            break;
        }
    other = q;
    halt_thing(v);
}

static void drive_after_player(thing_t *t)
{
    chase_x(t, PLAYER, 32);
    chase_y(t, PLAYER, 32);
    drive(t);
}

/* A thing on foot that throws after a wait. */
static void aim(thing_t *t)
{
    look(t, 0xD0D9);
    if (--t->v22 & 0x80) {
        --t->v21;
        t->v22 = 0;
    }
    t->left = PLAYER->sx < t->sx;
    try_shoot(t);
}

static void get_ready(thing_t *t)
{
    t->v21 = 40;
    t->v22 = 10;
    look(t, 0xD0D7);
}

static uint8_t stands(thing_t *t)
{
    if (t->fall != FALL_NONE) {
        look(t, 0xD0D7);
        if (bounce(t))
            return 0;
    }
    t->dx = 0;
    if (t->v21 == 20) {
        aim(t);
        return 0;
    }
    if (!(--t->v21 & 0x80))
        return 0;
    t->v21 = 0;
    return 1;
}

static void walker(thing_t *t)
{
    if (!stands(t))
        return;
    t->anim = 0xD0CD;
    patrol(t, 0, 2, 0);
    if (is_near(t) && !(rnd() & 31))
        get_ready(t);
}

static void snail(thing_t *t)
{
    uint8_t v;

    if (!stands(t))
        return;
    t->anim = 0xD0D2;
    patrol(t, 1, 1, 0);
    v = t->left == t->v16;
    t->v16 = t->left;
    if (!v) {
        if (++t->held == 3) {
            t->fall = 0;
            t->dx = 0;
        }
        return;
    }
    t->held = 0;
    if (!(rnd() & 31))
        get_ready(t);
}

/* Riders: they follow the player and throw when their list ends. */
static void throw_soon(thing_t *t)
{
    if (!(--t->wait & 0x80))
        return;
    ++t->wait;
    ++t->step;
    if (TAB(t->anim + t->step) != 0xFD)
        return;
    t->v21 = 0xFD;
    try_shoot(t);
}

static void throwing(thing_t *t)
{
    if (!t->shots && t->v21) {
        t->v21 = 0;
        t->step = 0;
        return;
    }
    throw_soon(t);
}

static void rider(thing_t *t)
{
    uint8_t flaps = t->act == 9;

    other = PLAYER;
    halt_thing(t);
    if (t->step >= (flaps ? 2 : 1)) {
        throwing(t);
        return;
    }
    if (flaps)
        t->step ^= 1;
    drive_after_player(t);
    if (flaps && !t->dx && !t->dy)
        t->step = 0;
    if (t->act == 5) {
        if (!is_near(t))
            return;
    } else if (rnd() & (flaps ? 15 : 7))
        return;
    if (!may_shoot(t))
        return;
    t->step = flaps ? 2 : t->step + 1;
    t->wait = 5;
    throw_soon(t);
}

/* On foot, with a boomerang. */
static void hunter(thing_t *t)
{
    halt_thing(t);
    if (t->held) {
        if (t->v22) {
            if (!t->shots)
                t->held = 0;
            return;
        }
        ++t->step;
        if (TAB(t->anim + t->step) != 0xFD)
            return;
        t->v22 = 1;
        if (is_near(t) && !try_shoot(t))
            return;
        other->v21 = 0xF6;          /* the new shot, or by a fault the last thing */
        return;
    }
    t->anim = 0xD09B;
    if (bounce(t))
        return;
    if (patrol(t, 0, 2, 0) || !(t->fall & 0x80)) {
        t->fall = (uint8_t)(PLAYER->sy - t->sy) & 0x80 ? 0xEC : 1;
    } else if (is_near(t) && !(rnd() & 15) && may_shoot(t)) {
        t->dx = 0;
        t->left = ((uint8_t)(PLAYER->sx - t->sx) & 0x80) != 0;
        t->v22 = 0;
        t->held = 1;
        look(t, 0xD09E);
        return;
    }
    if (t->step >= 2)
        t->step = 0;
}

static void yoyo_rider(thing_t *t)
{
    thing_t *q;
    int16_t v;
    uint8_t w, close;

    other = PLAYER;
    halt_thing(t);
    if (t->step) {
        ++t->step;
        if (!t->shots)
            t->step = 0;
        return;
    }
    if (!may_shoot(t))
        return;
    v = -gap_y(t);
    t->dy = 4;
    if (v >= 0) {
        w = (uint8_t)(v >> 8) | (uint8_t)v;     /* the original does the same */
        if (w == 0x40)
            t->dy = 0;
        else if (w > 0x40)
            t->dy = -4;
    }
    chase_x(t, PLAYER, 16);
    close = far_x(t) < 16;
    drive(t);
    if (!close || rnd() & 15)
        return;
    ++t->step;
    q = shoot(t);
    if (!q)
        return;
    q->dx = 0;
    q->dy = -8;
    q->v21 = 0xF6;
}

/* It splits in two when the player is at its height. */
static void twin(thing_t *t)
{
    thing_t *q;
    int16_t v;

    if (bites(t))
        return;
    t->dx = 0;
    if (!t->v16) {
        if (bounce(t))
            return;
        t->anim = 0xD0BF;
        if (!(--t->wait & 0x80))
            goto walks;
        ++t->wait;
        if (PLAYER->sy != t->sy)
            goto turns;
    }
    if (t->held)
        goto turns;
    if (t->v16) {
        if (++t->step != 2)
            return;
        look(t, 0xD0BF);
        goto turns;
    }
    q = thing_free();
    if (!q)
        goto turns;
    q->kind = t->kind;
    t->v16 = 1;
    q->held = 1;
    look(t, 0xD0C3);
    look(q, 0xD0BF);
    q->act = t->act;
    q->y = t->y;
    q->left = t->left;
    q->x = t->left ? t->x - 6 : t->x + 6;
    return;
turns:
    t->step = 1;
    if (!(--t->v22 & 0x80))
        return;
    t->v22 = 3;
    t->left ^= 1;
    if (!(--t->v21 & 0x80))
        return;
    t->v21 = 3;
    t->wait = 0x15;
    t->left = ((uint8_t)(PLAYER->sx - t->sx) & 0x80) != 0;
walks:
    t->v16 = 0;
    v = gap_y(t);
    if (v < 0 && !t->wait) {
        t->fall = 0xEC;
        look(t, 0xD0C6);
        return;
    }
    patrol(t, v <= 0, 2, 1);
}

static void bat(thing_t *t)
{
    uint8_t v;

    if (bites(t))
        return;
    tick_step(t);
    chase_x(t, PLAYER, 32);
    if (chase_y(t, PLAYER, 32) && abs8(t->sx - PLAYER->sx) < 8) {
        v = t->sy - PLAYER->sy;
        t->dy = v & 0x80 ? 4 : -4;
    }
    drive(t);
}

static void to_side(thing_t *t, uint8_t n)
{
    t->wait = n;
    t->dx = gap_x(t) < 0 ? -2 : 2;
    drive(t);
}

static void dropper(thing_t *t)
{
    thing_t *q;
    int16_t v;

    if (t->shots) {
        halt_thing(t);
        return;
    }
    drive(t);
    other = PLAYER;
    t->step = 0;
    v = gap_y(t);
    t->dy = -4;
    if (v >= 0 && (uint8_t)v >= 0x20)
        t->dy = (uint8_t)v < 0x30 ? 0 : 4;
    if (!t->dx || --t->wait < 0) {
        to_side(t, 15);
        return;
    }
    if (t->dy)
        return;
    q = try_shoot(t);
    if (!q)
        return;
    t->step = 1;
    q->dy = 8;
    q->dx = 0;
    q->v21 = 0x80;
}

/* Rows of 8 shots. */
static void gunner(thing_t *t)
{
    uint8_t n;

    drive(t);
    other = PLAYER;
    if (t->v21)
        shoot_on(t, t);
    else if (!(rnd() & 15) && is_near(t)) {
        t->wait = 0;
        t->v21 = 1;
        t->left = ((uint8_t)(PLAYER->sx - t->sx) & 0x80) != 0;
        if (t->left)                /* a fault: to the right it does not shoot */
            t->v22 = 8;
        shoot_on(t, t);
    }
    if (t->shots) {
        halt_thing(t);
        return;
    }
    n = t->wait;
    if (t->dx) {
        if (!t->dy)
            t->dy = -t->v16;
        if (!(--t->wait & 0x80))
            return;
        t->dy = gap_y(t) < 0 ? -4 : 4;
        t->v16 = t->dy;
        n = 30;
    }
    to_side(t, n);
    t->left = t->dx < 0;
}

static void jumper(thing_t *t)
{
    thing_t *q;

    halt_thing(t);
    if (bounce(t))
        return;
    if (!(--t->v21 & 0x80))
        return;
    ++t->v21;
    t->anim = 0xD0A4;
    patrol(t, 1, 2, 1);
    if (!(--t->wait & 0x80))
        return;
    t->wait = 0x19;
    if (far_y(t) >= 0x40) {
        look(t, 0xD0A7);
        t->fall = 0xEC;
    }
    t->left = gap_x(t) < 0;
    if (t->fall != FALL_NONE || rnd() & 1)
        return;
    t->v21 = 10;
    q = try_shoot(t);
    if (!q)
        return;
    q->dx = 0;
    q->v21 = 5;
}

/* A stone that falls, and leaves others behind it. */
static void shell(thing_t *t)
{
    thing_t *q;

    if (bites(t))
        return;
    tick_step(t);
    if (wall_hit(t)) {
        t->shots = -t->shots;
        t->dx = 0;
    }
    if (!(--t->v21 & 0x80))
        return;
    ++t->v21;
    halt_thing(t);
    if (bounce(t))
        return;
    if (!floor_hit(t)) {
        t->fall = 0;
        return;
    }
    if (t->held) {
        if (!(--t->v22 & 0x80))
            return;
        t->life = 0;
        t->v16 = 0xFF;
        die(t);
        return;
    }
    if (!(--t->wait & 0x80))
        return;
    t->wait = 10;
    q = thing_free();
    if (!q)
        return;
    hatch(q, t, 4);
    q->v22 = 70;
    q->held = 1;
    t->v21 = 3;
    if (!t->v16) {
        t->v16 = 1;
        t->shots = gap_x(t) < 0 ? 0xFE : 2;
    }
    t->dx = (int8_t)t->shots;
}

static uint8_t bounces(thing_t *t)
{
    if (t->kind == 0x1A)                /* a fish stays in the water */
        return strongest(t) != 2;
    return t->dy < 0 ? roof_hit(t) : floor_hit(t);
}

static void bouncer(thing_t *t)
{
    if (bites(t))
        return;
    if (!t->v16) {
        t->v21 = 0xFF;
        t->v22 = 2;
        t->v16 = 2;
    }
    tick_step(t);
    t->dx = (int8_t)t->v21;
    t->dy = (int8_t)t->v22;
    if (wall_hit(t)) {
        t->v21 = -t->v21;
        t->dx = (int8_t)t->v21;
        t->left ^= 1;
    }
    if (bounces(t)) {
        t->v22 = -t->v22;
        t->dy = (int8_t)t->v22;
    }
}

/* It crosses the screen and lets go of what it carries above the player. */
static void carrier(thing_t *t)
{
    int8_t n;

    if (!t->v21) {
        t->v21 = 1;
        t->left = gap_x(t) < 0;
        t->dx = t->left ? -2 : 2;
    }
    tick_step(t);
    if (far_x(t) >= 8)
        return;
    n = t->mate;
    t->mate = -1;
    if (n >= 0)
        things[(uint8_t)n].mate = -1;
}

/* A plant. Its tongue takes the player: then the two change places in the list. */
static void plant(thing_t *t)
{
    thing_t *q, *p = PLAYER, spare;
    uint16_t v;

    if (t->v21) {
        if (t->mate < 0)
            return;
        q = mate_of(t);
        if (!q->v22) {
            t->act = 0;
            q->held = 0;
            q->step = 0;
            return;
        }
        if (bites(t)) {
            g.died = 3;
            p->x = t->x;
            p->y = t->y - 12;
            spare = *p;
            *p = *t;
            *t = spare;
            return;
        }
        if (!(--t->tick & 0x80))
            return;
        t->tick = 2;
        ++t->step;
        return;
    }
    t->v22 = 0;
    t->anim = 0xD07F;
    if (far_x(t) >= 0x14)
        return;
    if (--t->tick & 0x80) {
        t->tick = 2;
        t->step ^= 1;
    }
    v = far_y(t);
    if (v < 0x20 || v >= 0x48)
        return;
    t->v22 = 1;
    t->step = 2;
    if (t->held)
        return;
    q = thing_free();
    if (!q)
        return;
    t->held = 1;
    place(q, t);
    q->act = t->act;
    q->mate = t->index;
    q->kind = t->kind;
    q->v21 = 1;
    look(q, 0xD083);
}

static void crab(thing_t *t)
{
    if (bites(t))
        return;
    if (--t->wait & 0x80) {
        t->wait = 1;
        ++t->step;
    }
    walk_on(t, 1, 1, 0);
}

static void ghost(thing_t *t)
{
    thing_t *p = PLAYER;

    if (bites(t) || t->v21)
        return;
    tick_step(t);
    chase_x(t, p, 1);
    chase_y(t, p, 1);
    if (!touch(t, p))
        return;
    t->v21 = 1;
    halt_thing(t);
}

static void weapon_get(uint8_t n)
{
    g.weapon = n;
}

/* The gift that hits everything on the screen. */
static void hit_all(void)
{
    thing_t *t = &things[2], *m;
    uint8_t n;

    for (n = THINGS_LIVE - 2; n; --n, ++t) {
        if (!t->seen || !t->mate || t->life >= 0 || (t->act >= 0x14 && t->act <= 0x17))
            continue;
        if (t->mate != -1) {
            m = mate_of(t);
            t->mate = -1;
            m->dx = 0;
            m->life = 0;
            die(m);
        }
        t->dx = 0;
        t->life = 0;
        die(t);
    }
}

static void gift(thing_t *t)
{
    uint8_t v = 0;

    if (!t->seen || --t->v21 & 0x80) {
        t->act = 0;
        return;
    }
    t->dy = 4;
    floor_hit(t);
    if (!touch(t, PLAYER))
        return;
    t->act = 0;
    switch (t->kind) {
    case 0x35:
        if (!(rnd() & 7))
            v = ((rnd() & 7) + 1) << 4;
        v |= (rnd() & 7) + 1;
        score_add(v, 0);
        effect(11);
        return;
    case 0x2A: weapon_get(1); break;
    case 0x2B: weapon_get(0); break;
    case 0x2C: weapon_get(2); break;
    case 0x2D: weapon_get(3); break;
    case 0x31:
        g.stop = 0x70;
        tune(10);
        return;
    case 0x30:
        g.fly = 1;
        break;
    case 0x32:
        hit_all();
        tune(9);
        return;
    case 0x33:
        g.flash = 4;
        g.flash_time = 0x1C0;
        tune(8);
        break;
    }
    score_add(0x10, 0);
    effect(0);
}

/* The place of what is ridden comes from who rides it. */
void vehicle_carry(thing_t *t, uint8_t drop)
{
    thing_t *o = mate_of(t);

    t->x = o->x;
    t->y = o->y + (int8_t)drop;
    if (t->mate) {
        t->x += o->dx;
        t->y += o->dy;
    }
    if (t->act == 0x18 || t->act == 0x1E || t->act == 0x1F)
        t->left = o->left;
}

static void vehicle_dies(thing_t *t)
{
    thing_t *o;
    int8_t n;

    if (t->act == 0x1C || t->act == 0x1F || strongest(t) != 7)
        return;
    if (!t->mate && g.flash)
        return;
    if (t->act == 0x1B) {
        if (t->step)
            return;
        if (t->v16 + 1 != 4) {
            ++t->v16;
            ++t->step;
            return;
        }
    }
    die(t);
    t->held = 0;
    t->life = 0;
    n = t->mate;
    t->mate = -1;
    if (n < 0)
        return;
    if (!n) {
        let_go();
        PLAYER->mate = -1;
        return;
    }
    o = &things[(uint8_t)n];
    o->held = 0;
    o->life = 0;
    o->mate = -1;
    die(o);
}

/* The player gets on, or takes hold of it. */
static void board(thing_t *t, uint8_t drop)
{
    thing_t *p = PLAYER, *o;
    uint16_t anim = 0xCF5F;

    if (t->mate >= 0) {
        o = mate_of(t);
        o->mate = -1;
        die(o);
        o->life = 0;
        g.was_kind = (uint8_t)t->mate;
    }
    p->x = t->x;
    p->y = t->y + (int8_t)-drop;
    p->mate = t->index;
    halt_thing(t);
    t->mate = 0;
    p->dx = 0;
    if (g.state != SWIM && g.jump && !(g.jump & 0x80))
        anim = 0xCF67;
    if (t->act == 0x1E)
        anim = 0xCF63;
    if (t->act == 0x1F)
        anim = 0xCF65;
    if (t->act == 0x18)
        anim = 0xCF58;
    g.state = RIDE;
    look(p, anim);
}

static void vehicle(thing_t *t)
{
    thing_t *p = PLAYER;
    uint8_t n = t->act - 0x18, drop;

    if (!t->mate) {
        if (t->act == 0x18)
            look(t, 0xD130);
        if (t->act == 0x1E)
            look(t, 0xD12E);
    }
    vehicle_dies(t);
    if (t->step)
        tick_step(t);
    drop = TAB((t->held > 0 ? 0xD14F : 0xD158) + n);
    if (t->mate >= 0)
        vehicle_carry(t, drop);
    if (g.free || p->mate >= 0 || g.state == 4)
        return;
    if (g.state == SWIM || g.jump & 0x80) {
        other = p;
        if (t->held)
            drop = TAB((t->held > 0 ? 0xD14F : 0xD158) + 2 * n);
        if (!touch_y(t, p) || abs8(p->sy + drop - t->sy) >= 9)
            return;
        t->held = -1;
    } else {
        if (!g.jump || (t->act != 0x19 && t->act != 0x1B && t->act != 0x1C))
            return;
        other = p;
        drop = TAB(0xD14F + n);
        if (!touch_y(t, p) || abs8(p->sy + drop - t->sy) >= 9)
            return;
        t->held = 1;
    }
    board(t, drop);
}

/* A chick falls out of what carried it. */
static void falls(thing_t *t)
{
    if (bites(t))
        return;
    if (t->mate >= 0) {
        vehicle_carry(t, 0);
        return;
    }
    t->dy = 4;
    if (floor_hit(t))
        t->life = 0;
}

void foe_run(thing_t *t)
{
    switch (t->act) {
    case 1: player_run(t); break;
    case 2: hand_run(t); break;
    case 3: walker(t); break;
    case 4: snail(t); break;
    case 5:
    case 8:
    case 9: rider(t); break;
    case 6: hunter(t); break;
    case 7: yoyo_rider(t); break;
    case 10: twin(t); break;
    case 11: bat(t); break;
    case 12: dropper(t); break;
    case 13: gunner(t); break;
    case 14: jumper(t); break;
    case 15: shell(t); break;
    case 16: bouncer(t); break;
    case 17: carrier(t); break;
    case 18: plant(t); break;
    case 19: crab(t); break;
    case 20: ghost(t); break;
    case 21: script_run(t); break;
    case 22: cage_run(t); break;
    case 23: gift(t); break;
    case 32: falls(t); break;
    case 33: boss_run(t); break;
    case 34: boss_arm_run(t); break;
    default: vehicle(t); break;
    }
}
