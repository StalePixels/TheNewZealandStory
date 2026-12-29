/* What the banks share. All of it is in main memory. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "game/pages.h"
#include "game/sound.h"
#include "spooge.h"

/* --- machine.c -------------------------------------------------------------*/

extern volatile uint8_t frames;         /* counts in the interrupt */
extern uint8_t step_part;               /* sixths of 1/50 s in a frame: 6, or 5 at 60 Hz */
extern uint16_t late;                   /* frames with no new picture, for the tests */
void machine_on(void);
void wait_frame(void);
void wait_steps(uint8_t n);             /* n fiftieths of a second */
void memory_play(void);                 /* the pages of the game in slots 0 to 3 */
void memory_card(void);                 /* those that a load needs. Interrupts go off */
uint8_t key_row(uint8_t high);          /* a half row, 1 for each key that is down */

/* The keys of the original: a number for each, the row by 8 and the place. The
 * rows are 7F BF DF EF F7 FB FD FE, then the joystick. */
#define KEY_NONE 0xFF
extern uint8_t key_codes[5];            /* fire, up, down, right, left */
extern uint8_t stick_codes[5];
uint8_t key_down(uint8_t code);
uint8_t key_any(void);                  /* a code, or KEY_NONE */
uint8_t stick(void);                    /* as g.keys */
void key_wait(void);                    /* until a new key */

/* --- pictures in the queue --------------------------------------------------
 *
 * The view makes a picture ahead, and the interrupt shows one in each frame. */
#define QUEUE       8
#define SPRITES     100
typedef struct {
    uint8_t l2_x, l2_x9, l2_y;          /* the scroll of the map */
    uint8_t tm_x9, tm_x, tm_y;          /* and of the scenery */
    uint8_t count;                      /* sprites */
    uint8_t sprites[SPRITES * 5];
} frame_t;
extern volatile uint8_t queue_in, queue_out;
frame_t *queue_next(void);              /* waits for a free one. It is at 0x4000 on */
void queue_push(void);
void queue_wait(void);                  /* until all of them have been shown */
extern uint8_t queue_most;

/* --- the banks -------------------------------------------------------------*/

enum {
    V_PACK,                     /* the pictures of the things, or of boss view_n, become patterns */
    V_START,                    /* once: letters, layers */
    V_LEVEL,                    /* a new level or a new life: all from nothing */
    V_PASS,                     /* the rules have done a pass */
    V_FRAME,                    /* the next picture: view_n of 24 parts of the way */
    V_ON,                       /* the layers of the game show */
    V_PANEL,                    /* what changed in the panel */
    V_BOSS,                     /* boss view_n is there. 0: the others again */
    V_BLACK,                    /* a page of text: nothing but the letters */
    V_TEXT,                     /* the text of the original at text_at */
    V_MORE,                     /* the letters at text_at, after the last text */
    V_LETTER,                   /* the letter view_n at text_x, text_y */
    V_WORDS,                    /* the text at text_at over the game. 0: none */
    V_TITLE,                    /* the scenery of the title, hidden */
    V_TITLE_ON,                 /* it shows, with the letters over it */
    V_ENDING                    /* the last picture */
};
void view(uint8_t what);
void *view_entry(void *what);
extern uint8_t view_n;
extern uint16_t text_at;
extern uint8_t text_x, text_y, text_ink;

enum { R_NEW, R_LEVEL, R_AGAIN, R_START, R_PASS };
uint8_t rules(uint8_t what);
void *rules_entry(void *what);
extern uint8_t rules_end;

void *flow_entry(void *what);           /* the program. It does not return */

/* Any bytes of a page, from a bank. */
uint8_t load(uint8_t group);            /* load_group. No return after an error */
void card_read(uint8_t file, uint32_t pos, uint16_t len, uint8_t page, uint16_t off);
void page_copy(uint8_t to_page, uint16_t to, uint8_t from_page, uint16_t from, uint16_t n);
uint8_t tile_set(void);                 /* of the level: 0 to 5 */
void store_get(void *to, uint32_t at, uint16_t n);
void sprites_of(uint8_t n);
uint8_t text_byte(uint16_t at);         /* of the original, 0xC000 to 0xFDFF */

extern pic_t spare_pic;
extern volatile uint8_t want_tune, want_effect;
extern uint8_t hurry_on;

#endif
