/* The map on Layer 2. The layer is 320 x 256, and the window is 256 x 144. A
 * pixel of the map is at its place modulo 320 and 256, so a move of the camera
 * draws only the tiles that come in. */
#include <stdint.h>
#include <arch/zxn.h>

#include "rules/rules.h"
#include "game/fast.h"
#include "view/inside.h"

#define COLUMNS 33              /* that the window can touch */
#define ROWS    19

int16_t camera_x, camera_y;
int16_t camera_now_x, camera_now_y;
static int16_t from_x, from_y;  /* the camera a pass before */
static uint8_t set_page;
static uint8_t map_w, map_h;

/* The column of the layer of each column of the map. */
static uint8_t slot_of(uint8_t col)
{
    while (col >= 40)
        col -= 40;
    return col;
}

static void draw(uint8_t col, uint8_t row)
{
    uint8_t s = slot_of(col), t, bx = col >> 1, by = row >> 1;

    while (bx >= map_w)
        bx -= map_w;
    while (by >= map_h)
        by -= map_h;
    t = TILE_BLOCK[((uint16_t)MAP_CELLS[(uint16_t)by * map_w + bx] << 2) + ((row & 1) << 1) + (col & 1)];
    ZXN_WRITE_MMU0(PAGE_L2 + (s >> 2));
    ZXN_WRITE_MMU1(set_page + (t >> 7));
    tile_out(AT(((uint16_t)(s & 3) << 11) + (uint8_t)(row << 3)), AT(WIN_FROM + ((uint16_t)(t & 127) << 6)));
}

static void column(uint8_t col, uint8_t row)
{
    uint8_t n;

    for (n = ROWS; n; --n, ++row)
        draw(col, row & 127);
}

static void line(uint8_t col, uint8_t row)
{
    uint8_t n;

    for (n = COLUMNS; n; --n, ++col)
        draw(col, row & 127);
}

void ring_all(void)
{
    uint8_t n, row;

    set_page = PAGE_TILES + (tile_set() << 1);
    map_w = MAP_W;
    map_h = MAP_H;
    camera_x = from_x = g.cam_x;
    camera_y = from_y = g.cam_y;
    row = (uint8_t)(g.cam_y >> 3);
    for (n = 0; n < ROWS; ++n)
        line((uint8_t)(g.cam_x >> 3), row + n);
}

void ring_pass(void)
{
    int16_t dx, dy;
    uint8_t col = (uint8_t)(g.cam_x >> 3), row = (uint8_t)(g.cam_y >> 3);

    from_x = camera_x;
    from_y = camera_y;
    camera_x = g.cam_x;
    camera_y = g.cam_y;
    dx = camera_x - from_x;
    dy = camera_y - from_y;
    if (dx > 8 || dx < -8 || dy > 8 || dy < -8) {       /* another place */
        ring_all();
        return;
    }
    if (dx)
        column(dx > 0 ? col + COLUMNS - 1 : col, row);
    if (dy)
        line(col, dy > 0 ? row + ROWS - 1 : row);
}

void ring_scroll(frame_t *f, uint8_t part)
{
    int16_t x = from_x + (camera_x - from_x) * part / 24, y = from_y + (camera_y - from_y) * part / 24;
    uint16_t v = x + (320 * 4 - LEFT);

    camera_now_x = x;
    camera_now_y = y;
    while (v >= 320)
        v -= 320;
    f->l2_x = (uint8_t)v;
    f->l2_x9 = v >> 8;
    f->l2_y = (uint8_t)(y - TOP);
    /* The scenery is far away: it moves at a quarter of the speed, and up and
     * down through its 208 lines with the height of the map. */
    v = (x >> 2) + (320 - LEFT);
    while (v >= 320)
        v -= 320;
    f->tm_x = (uint8_t)v;
    f->tm_x9 = v >> 8;
    v = (map_h - 9) << 4;
    f->tm_y = (uint8_t)((uint32_t)(uint16_t)y * (PANEL_ROW * 8 - HIGH) / v) - TOP;
}
