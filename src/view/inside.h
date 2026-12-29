/* What the files of the view share. */
#ifndef VIEW_INSIDE_H
#define VIEW_INSIDE_H

#include <stdint.h>
#include "game/game.h"

/* The window of the map on the display. */
#define LEFT    32
#define TOP     32
#define WIDE    256
#define HIGH    144

/* The tilemap: 40 x 32 tiles. The scenery has the rows 0 to 25, the panel the
 * rows from 26. A page of text has them all. */
#define PANEL_ROW   26
#define TILE_ICONS  176         /* 176 to 191: the panel's own */
#define TILE_LETTER 192         /* 192 to 255: characters 0x20 to 0x5F */
#define INK(n)      ((uint8_t)(((n) + 8) << 4))    /* the colours of a text: rows 8 to 15 */

/* A palette, by NextReg 0x43. */
#define PAL_L2      0x10
#define PAL_SPRITES 0x20
#define PAL_TILES   0x30

/* ring.c */
extern int16_t camera_x, camera_y;      /* after the last pass */
extern int16_t camera_now_x, camera_now_y;      /* of the picture that is made */
void ring_all(void);
void ring_pass(void);
void ring_scroll(frame_t *f, uint8_t part);     /* part of 24 */

/* things.c */
void things_pack(uint8_t n);            /* at the start: group n becomes patterns */
void things_first(void);
void things_boss(uint8_t n);
void things_none(void);
void things_pass(void);
void things_draw(frame_t *f, uint8_t part);
void words_set(void);

/* letters.c */
extern uint8_t text_page;               /* 1: a page of text. 0: the panel */
void letters_first(void);
void map_put(uint8_t x, uint8_t y, uint8_t tile, uint8_t colour);
void map_clear(uint8_t row, uint8_t rows);
void text_draw(uint16_t at);
void text_more(uint16_t at);
void text_letter(uint8_t c);
void panel_all(void);
void panel_new(void);
uint8_t *letter(uint8_t c);             /* 8 rows, in the original */

/* scene.c */
void scenery(void);                     /* that of the level */
void scenery_title(void);
void ending_draw(void);
void layer_clear(uint8_t v);
void layers_first(void);
void layers_play(void);
void layers_text(void);
void layers_title(void);
void palettes_play(void);
void palette_boss(uint8_t n);
void palette_9(uint8_t select, uint8_t first, const uint8_t *from, uint8_t n);

#endif
