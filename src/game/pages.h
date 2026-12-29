/* The game's 8K pages. src/spooge.h has those of the start-up, and
 * tools/map/tables.py gives out those that the original's data loads to.
 *
 * At the start everything loads. From then on the card is not needed.
 *
 * 48 to 50  the original's program, to take tables from
 * 51        tiles, a boss or the last picture, one after the other
 * 52, 53    the original's tables, texts and letters. They stay
 * 54        the sound's data. It stays
 * 56 to 63  finished pictures, before they are patterns or tiles
 * then:
 * 55 to 66  the levels, one after the other */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES      16      /* pages 32, 33 */
#define BANK_VIEW       17      /* pages 34, 35 */
#define BANK_FLOW       18      /* pages 36, 37 */

#define BANK_ACTS       19      /* pages 38, 39, at 0x0000 while the rules run */

#define PAGE_L2         18      /* 18 to 27: 320 x 256 */
#define PAGE_LEVEL      43      /* the level that is played, at 0x6000 */
#define PAGE_QUEUE      44      /* pictures that wait, at 0x4000. From 0x5000 on: the original's
                                   tables, and at 0x5480 the table of sprites (rules.h) */
#define PAGE_MAP        10      /* the tilemap, at the start of bank 5 */
#define PAGE_DEFS       11      /* its tiles */

#define PAGE_LEVELS     55      /* 55 to 66 */
#define PAGE_TILES      67      /* 67 to 78: 6 sets of 2 pages, a tile column by column */
#define PAGE_PATTERNS   79      /* 79 to 87: 4-bit patterns, 64 in a page */
#define PAGE_SCENERY    88      /* 88 to 95: one for each set of tiles, the title, the end */
#define PAGE_COLOURS    45      /* the palettes */
#define PAGE_ENDING     46      /* the last picture, packed */
#define PAGE_LAST       47      /* and as a screen of the Spectrum */

/* The places where other pages come in while the game plays. The ROM is not
 * needed then. rom_back() puts it there again for a load. */
#define WIN_TO          0x0000
#define WIN_FROM        0x2000

#define LEVEL_SIZE      0x1092
#define TILES_RAW       0x0400  /* the types and the blocks of a set */

/* What is in PAGE_LEVELS and on: 21 levels, 6 times the types and the blocks, 5
 * tables of sprites. */
#define STORE_TILES     (21UL * LEVEL_SIZE)
#define STORE_SPRITES   (STORE_TILES + 6UL * TILES_RAW)

/* An address as a pointer. sdcc knows a constant one as null, and warns. */
#define AT(address)     ((uint8_t *)(uint16_t)(address))

#endif
