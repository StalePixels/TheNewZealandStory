/* Things in the map: their place, their box, and what they stand on or hit. */
#include "rules/inside.h"

#ifdef HOST
#include "game/things.c"
#endif

thing_t *mate_of(thing_t *t)
{
    other = &things[(uint8_t)t->mate];
    return other;
}

/* The same, and `other` stays. */
#define ITS_MATE(t) (&things[(uint8_t)(t)->mate])

void halt_thing(thing_t *t)
{
    t->dx = 0;
    t->dy = 0;
}

void look(thing_t *t, uint16_t anim)
{
    t->anim = anim;
    t->step = 0;
}

void place(thing_t *t, thing_t *from)
{
    t->x = from->x;
    t->y = from->y;
}

uint8_t abs8(uint8_t v)
{
    return v & 0x80 ? (uint8_t)-v : v;
}

int16_t gap_x(thing_t *t) { return (int16_t)(PLAYER->x - t->x); }
int16_t gap_y(thing_t *t) { return (int16_t)(PLAYER->y - t->y); }

/* The clock of two passes that most things have. */
void tick_step(thing_t *t)
{
    t->tick ^= 1;
    if (!t->tick)
        ++t->step;
}

/* The tile at a place of the map in tiles. The map goes on at its other side. */
static uint8_t type_at(uint8_t col, uint8_t row)
{
    uint8_t w = MAP_W, h = MAP_H, bx = col >> 1, by = row >> 1;

    while (bx >= w)
        bx -= w;
    while (by >= h)
        by -= h;
    return TILE_TYPE[TILE_BLOCK[((uint16_t)MAP_CELLS[(uint16_t)by * w + bx] << 2) + ((row & 1) << 1) + (col & 1)]] & 7;
}

static uint8_t strongest_rows(uint8_t col, uint8_t row, uint8_t cols, uint8_t rows)
{
    uint8_t best = 0, c, i, v;

    for (; rows; --rows, ++row)
        for (c = col, i = cols; i; --i, ++c)
            if ((v = type_at(c, row)) > best)
                best = v;
    return best;
}

uint8_t strongest_in(thing_t *t, uint8_t height)
{
    uint8_t rows;

    if (!t->seen)
        return 0xFF;
    rows = height >> 3;
    if (height < 8 || (height & 7) >= 4)
        ++rows;
    return strongest_rows(t->cx + (uint8_t)(g.cam_x >> 3), (t->cy >> 3) + (uint8_t)(g.cam_y >> 3), t->cw, rows);
}

uint8_t strongest(thing_t *t)
{
    return strongest_in(t, t->ch);
}

/* A cell of the map: the tiles of a block, with where in the block. */
static uint8_t *cell;           /* the block in the map */

static uint8_t *tiles_of(uint8_t *c)
{
    return TILE_BLOCK + ((uint16_t)*c << 2);
}

static void cell_at(thing_t *t, int8_t dx, int8_t dy)
{
    uint8_t row = (uint8_t)((uint16_t)(t->y + dy) >> 4);

    cell = (row ? MAP_CELLS + (uint16_t)row * MAP_W : ROW_0) + (uint8_t)((uint16_t)(t->x + dx) >> 3);
}

/* Air stops nothing. Water stops only vehicles. Spikes stop nothing. */
static uint8_t solid(uint8_t *tile, uint8_t act)
{
    uint8_t v = TILE_TYPE[*tile] & 7;

    if (v < 2)
        return v;
    return act >= 0x18 && v != 7;
}

/* The row of cells at its foot, or at its head. For the foot, a cell counts
 * when the one above it is free: a thing stands on it. When it hits, y goes to
 * the edge of a tile and the move ends. */
static uint8_t level_hit(thing_t *t, uint8_t head, int8_t edge)
{
    uint8_t *p;
    uint8_t half, low, n, act = t->act, hit;

    half = (uint8_t)(((uint8_t)t->x + (uint8_t)edge) & 4) != 0;
    low = (((uint8_t)t->y + (uint8_t)t->dy) & 8) != 0;
    p = tiles_of(cell) + (low ? 2 : 0) + half;
    for (n = t->cw; ; ) {
        hit = solid(p, act);
        if (hit && !head) {
            if (low)
                hit = !solid(p - 2, act);
            else
                hit = !solid(tiles_of(cell - MAP_W) + 2 + half, act);
        }
        if (hit) {
            t->y = (t->y & 0xFF00) + ((uint8_t)t->y > 0xF8 ? 0x100 : 0) + (((uint8_t)t->y + 7) & 0xF8);
            t->dy = 0;
            return 1;
        }
        if (n == 1)
            return 0;
        if (half) {
            ++cell;
            p = tiles_of(cell) + (low ? 2 : 0);
            half = 0;
        } else {
            ++p;
            half = 1;
        }
        --n;
    }
}

uint8_t floor_hit(thing_t *t)
{
    int8_t edge = t->left ? -3 : -2;

    if (t->dy < 0)
        return 0;
    cell_at(t, edge, t->dy);
    return level_hit(t, 0, edge);
}

static uint8_t head_hit(thing_t *t)
{
    uint8_t rows = (t->ch >> 3) + ((t->ch & 7) != 0) + 1;

    cell_at(t, t->dx, t->dy);
    cell -= (uint16_t)(rows >> 1) * MAP_W;
    return level_hit(t, 1, -1);
}

uint8_t roof_hit(thing_t *t)
{
    return t->dy < 0 ? head_hit(t) : 0;
}

static uint8_t side_half, side_low;

static uint8_t *side_cell(thing_t *t)
{
    cell_at(t, (t->left ? -4 : 2) + t->dx, -1);
    side_low = (((uint8_t)t->y + (uint8_t)t->dy) & 8) == 0;
    side_half = (((uint8_t)t->x + (uint8_t)t->dx) & 4) == 0;
    return tiles_of(cell) + side_half + (side_low ? 2 : 0);
}

uint8_t wall_hit(thing_t *t)
{
    return t->dx ? solid(side_cell(t), t->act) : 0;
}

/* The same for each tile up to its head. */
uint8_t wall_hit_tall(thing_t *t)
{
    uint8_t *p, n;

    if (!t->dx)
        return 0;
    p = side_cell(t);
    n = t->ch >> 3;
    n = n > 2 ? n - 1 : 1;
    for (;;) {
        if (solid(p, t->act))
            return 1;
        if (!--n)
            return 0;
        if (side_low) {
            p -= 2;
            side_low = 0;
        } else {
            cell -= MAP_W;
            p = tiles_of(cell) + 2 + side_half;
            side_low = 1;
        }
    }
}

/* The same tests for what a thing rides. */
uint8_t mate_floor(thing_t *t)
{
    return t->dy < 0 || t->mate < 0 ? 0 : floor_hit(ITS_MATE(t));
}

uint8_t mate_roof(thing_t *t)
{
    return t->dy >= 0 || t->mate < 0 ? 0 : head_hit(ITS_MATE(t));
}

uint8_t mate_wall(thing_t *t)
{
    return !t->dx || t->mate < 0 ? 0 : wall_hit_tall(ITS_MATE(t));
}

/* Do two spans meet? a is before b by d, or after it. */
static uint8_t span(uint8_t d, uint8_t a_size, uint8_t b_size)
{
    return d & 0x80 ? (uint8_t)-d < a_size : d < b_size;
}

/* a is the original's second thing: its sizes count when it comes first. */
uint8_t touch(thing_t *a, thing_t *b)
{
    return a->seen && span(b->cx - a->cx, b->cw, a->cw) && span(b->cy - a->cy, b->ch, a->ch);
}

/* Columns only. */
uint8_t touch_y(thing_t *a, thing_t *b)
{
    return a->seen && span(b->cx - a->cx, b->cw, a->cw);
}

/* Where the two will be after the next move. */
uint8_t touch_next(thing_t *a, thing_t *b)
{
    return a->seen && span(b->cx + b->dx - a->cx - a->dx, b->cw, a->cw)
        && span(b->cy + b->dy - a->cy - a->dy, b->ch, a->ch);
}

/* The weight of a fall: n more each time, up to 3. */
uint8_t weight(thing_t *t, uint8_t n)
{
    uint8_t v = t->fall + n;

    if (!(v & 0x80) && v >= 4)
        v -= n;
    t->fall = v;
    v += 4;
    t->dy = (int8_t)v;
    return v;
}

uint8_t bounce(thing_t *t)
{
    if (t->fall == FALL_NONE)
        return 0;
    weight(t, 2);
    if (wall_hit(t))
        t->dx = 0;
    if (floor_hit(t)) {
        t->fall = FALL_NONE;
        halt_thing(t);
    }
    return 1;
}

void clear_thing(thing_t *t)
{
    uint8_t *p = (uint8_t *)t, n;

    for (n = sizeof(thing_t); n; --n)
        *p++ = 0;
    t->left = 1;
    t->kind = 1;
    t->fall = FALL_NONE;
    t->mate = -1;
    t->life = -1;
    t->anim = 0xCF8F;
}

static thing_t *first_free(thing_t *t, uint8_t n)
{
    uint8_t i;

    for (i = 0; i < n; ++i, ++t)
        if (!t->act) {
            clear_thing(t);
            t->index = i;
            other = t;
            return t;
        }
    other = t;
    return 0;
}

thing_t *thing_free(void) { return first_free(things, THINGS_LIVE); }
thing_t *shot_free(uint8_t n) { return first_free(SHOT, n); }

/* a + b + carry in two decimal digits. */
static uint8_t carry;
static uint8_t digits(uint8_t a, uint8_t b)
{
    uint8_t low = (a & 15) + (b & 15) + carry, high = (a >> 4) + (b >> 4);

    if (low > 9) {
        low -= 10;
        ++high;
    }
    carry = 0;
    if (high > 9) {
        high -= 10;
        carry = 1;
    }
    return high << 4 | low;
}

void score_add(uint8_t high, uint8_t low)
{
    score_add3(0, high, low);
}

void score_add3(uint8_t top, uint8_t high, uint8_t low)
{
    carry = 0;
    g.score[3] = digits(g.score[3], low);
    g.score[2] = digits(g.score[2], high);
    g.score[1] = digits(g.score[1], top);
    g.score[0] = digits(g.score[0], 0);
    g.score_new = 1;
    if ((g.score[1] & 15) != g.extra)
        return;
    ++g.lives;
    g.extra += 2;
    if (g.extra == 9)
        g.extra = 0;
    tune(11);
}

void air_add(int8_t n)
{
    int16_t v = (int16_t)g.air + n;

    if (n < 0 && v < 0)
        v = 0;
    if (v > 0x140)
        v = 0x140;
    g.air = v;
}

void camera_pixels(void)
{
    g.cam_x = (uint16_t)g.tile_x << 4;
    g.cam_y = (uint16_t)g.tile_y << 4;
}
