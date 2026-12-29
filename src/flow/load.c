/* The start loads everything from the player's files, and puts it in the form
 * that the game uses. src/game/pages.h has the places. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "rules/rules.h"
#include "game/game.h"
#include "spooge.h"
#include "flow/inside.h"

#define LEVEL_1     39438UL     /* in side B: the first level, and then each 4864 */
#define LEVEL_STEP  4864
#define TILES_FIRST 0x0800      /* in a set of tiles: the types and the blocks */
#define PIXELS      56          /* the finished pictures of a set of tiles */
#define BOSS_TABLE  0x0D00      /* in a boss: its table of sprites */

/* The colours of a set go to a palette and from there to PAGE_COLOURS. */
static void colours_keep(uint8_t set, uint8_t select, uint8_t first, uint8_t count, uint16_t to)
{
    uint8_t n = count;

    load_palette(set, select);
    ZXN_WRITE_MMU0(PAGE_COLOURS);
    do {
        ZXN_WRITE_REG(0x43, select);
        ZXN_WRITE_REG(0x40, first++);
        *AT(to) = ZXN_READ_REG(0x41);
        *AT(to + 1) = ZXN_READ_REG(0x44) & 1;
        to += 2;
    } while (--n);
    ZXN_WRITE_MMU0(0xFF);
}

/* A pixel of the set is at (256 * row + tile) * 8 + column. The view wants the
 * 64 pixels of a tile together, column by column. */
static void tiles_turn(uint8_t set)
{
    uint8_t row, page;
    uint16_t t;
    uint8_t *from, *to;

    for (page = 0; page < 2; ++page)            /* 128 tiles in each */
        for (row = 0; row < 8; ++row) {
            ZXN_WRITE_MMU0(PIXELS + (row >> 2));
            ZXN_WRITE_MMU1(PAGE_TILES + (set << 1) + page);
            from = AT((((uint16_t)(row & 3) << 8) + ((uint16_t)page << 7)) << 3);
            to = AT(WIN_FROM + row);
            for (t = 128 * 8; t; --t) {
                *to = *from++;
                to += 8;
            }
        }
}

static void spare(uint8_t to, uint8_t page, uint16_t from, uint8_t n)
{
    page_copy(PAGE_LEVEL, to, page, from, n);
}

static void store_put(uint32_t at, uint8_t page, uint16_t from, uint16_t n)
{
    page_copy(PAGE_LEVELS + (uint8_t)(at >> 13), (uint16_t)at & 0x1FFF, page, from, n);
}

void load_all(void)
{
    static const uint8_t bosses[4] = { GROUP_BOSS1, GROUP_BOSS2, GROUP_BOSS3, GROUP_BOSS4 };
    static const uint8_t tiles[6] = { GROUP_TILES1, GROUP_TILES2, GROUP_TILES3, GROUP_TILES4, GROUP_TILES5, GROUP_TILES6 };
    uint8_t n;
    uint32_t at;

    load(GROUP_TABLES);
    load(GROUP_SOUND);
    memory_play();                      /* the tables go to the page of the queue */
    ZXN_WRITE_MMU0(DATA_TABLES);
    memcpy(orig_tab, AT(TAB_FIRST - 0xC000), TAB_LAST - TAB_FIRST);
    ZXN_WRITE_MMU0(DAT_PAGE(DATA_TABLES, DAT_MENU));
    memcpy(key_codes, AT(DAT_OFS(DAT_MENU)), 5);
    memcpy(stick_codes, AT(DAT_OFS(DAT_MENU) + 5), 5);
    memory_card();

    load(GROUP_THINGS);
    memory_play();
    ZXN_WRITE_MMU0(DAT_PAGE(DATA_PROGRAM, DAT_SPRITES));
    ZXN_WRITE_MMU1(DAT_PAGE(DATA_PROGRAM, DAT_SPRITES) + 1);
    memcpy(sprite_table, AT(DAT_OFS(DAT_SPRITES)), LEN_SPRITES);
    spare(0x00, DAT_PAGE(DATA_PROGRAM, DAT_HATCH), DAT_OFS(DAT_HATCH), LEN_HATCH);
    spare(0x10, DAT_PAGE(DATA_PROGRAM, DAT_SPAWN), DAT_OFS(DAT_SPAWN), LEN_SPAWN);
    spare(0x20, DAT_PAGE(DATA_PROGRAM, DAT_ARENA), DAT_OFS(DAT_ARENA), LEN_ARENA);
    spare(0x30, DAT_PAGE(DATA_TABLES, DAT_GIFTS), DAT_OFS(DAT_GIFTS), LEN_GIFTS);
    store_put(STORE_SPRITES, DAT_PAGE(DATA_PROGRAM, DAT_SPRITES), DAT_OFS(DAT_SPRITES), 256);
    view_n = 0;
    view(V_PACK);
    memory_card();
    colours_keep(SET_THINGS, 0x20, 0, 0, 6 * 512);

    for (n = 0; n < 4; ++n) {
        load(bosses[n]);
        memory_play();
        store_put(STORE_SPRITES + ((uint16_t)(n + 1) << 8), DATA_BOSS1, BOSS_TABLE, 256);
        store_get(sprite_table, STORE_SPRITES + ((uint16_t)(n + 1) << 8), 256);
        view_n = n + 1;
        view(V_PACK);
        memory_card();
        colours_keep(SET_BOSS1 + n, 0x20, 192, 64, 7 * 512 + ((uint16_t)n << 7));
    }
    memory_play();
    store_get(sprite_table, STORE_SPRITES, 256);
    memory_card();

    for (n = 0; n < 6; ++n) {
        load(tiles[n]);
        store_put(STORE_TILES + ((uint16_t)n << 10), DATA_TILES1, TILES_FIRST, TILES_RAW);
        tiles_turn(n);
        memory_card();
        colours_keep(SET_TILES1 + n, 0x10, 0, 0, (uint16_t)n << 9);
    }

    load(GROUP_ENDING);
    page_copy(PAGE_ENDING, 0, DATA_ENDING, 0, 0x1200 - 14);
    memory_card();
    for (n = 0, at = 0; n < 21; ++n, at += LEVEL_SIZE)
        card_read(1, LEVEL_1 + (uint32_t)n * LEVEL_STEP, LEVEL_SIZE, PAGE_LEVELS + (uint8_t)(at >> 13), (uint16_t)at & 0x1FFF);
}

/* The level, the types and the blocks of its tiles, and what the original takes
 * for the row above the map (ROW_0 in rules.h). */
void level_in(void)
{
    uint16_t a;

    store_get(AT(0x6E00), (uint32_t)g.level * LEVEL_SIZE, LEVEL_SIZE);
    store_get(AT(0x6A00), STORE_TILES + ((uint16_t)tile_set() << 10), TILES_RAW);
    a = ROW_0_AT - 0xC0 - 0x6000;
    page_copy(PAGE_LEVEL, 0x0040, DATA_PROGRAM + (uint8_t)(a >> 13), a & 0x1FFF, 0xC0 + 0x42);
}
