/* The rules of the game. They change the state and never draw.
 * docs/map.md has the original's data and rules. These files also compile on a
 * computer with -DHOST, for test/rules. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define RULES_BANK 16

/* The original's bytes, at their own addresses. A level and its tiles are at
 * 0x6200 to 0x7E91. The tables of the program are a copy at 0x5000. */
#define TAB_FIRST 0xCEF0u
#define TAB_LAST  0xD340u         /* the last script ends at 0xD31D, and `other` in inside.h can reach 21 bytes on */
#ifdef HOST
extern uint8_t orig[65536];
#define ORIG(a) (orig + (a))
uint8_t *tab_at(uint16_t a);    /* stops at a place outside the copy */
#define TAB(a) (*tab_at(a))
#else
/* Two tables are in the page of the queue, after it (src/game/pages.h). */
#define orig_tab ((uint8_t *)0x5000)
#define sprite_table ((uint8_t *)0x5480)
#define ORIG(a) ((uint8_t *)(a))
#define TAB(a) orig_tab[(uint16_t)(a) - TAB_FIRST]
#endif
/* Small tables from other places of the program. */
#ifdef HOST
#define SPARE(at, a) (orig + (a))
#else
#define SPARE(at, a) ((uint8_t *)(at))
#endif
#define TAB_HATCH SPARE(0x6000, 0xB14E)         /* 6 pairs: what it is, what it does */
#define TAB_SPAWN SPARE(0x6010, 0xB244)         /* 5 lists of a boss that throws */
#define TAB_ARENA SPARE(0x6020, 0xB417)         /* 4 places, then 4 lists */
#define TAB_GIFTS SPARE(0x6030, 0xCABE)         /* 8 kinds */
/* The original counts the rows of the map down from the row, and 0 is 256: at the
 * top of the map it takes bytes of its own program for blocks. This is the place
 * of these, with 3 rows before it. The loader copies them for the width of the map. */
#define ROW_0_AT (0x6E02 + 256u * MAP_W)
#define ROW_0 SPARE(0x6100, ROW_0_AT)
#define TAB16(a) ((uint16_t)(TAB(a) | TAB((a) + 1) << 8))

#define TILE_TYPE  ORIG(0x6A00)         /* one byte for each tile */
#define TILE_BLOCK ORIG(0x6B00)         /* 4 tiles for each block */
#define MAP_W      (*ORIG(0x6E00))
#define MAP_H      (*ORIG(0x6E01))
#define MAP_CELLS  ORIG(0x6E02)
#define MAP_TIME   (*ORIG(0x7E02))
#define MAP_THINGS ORIG(0x7E03)

/* A thing that lives: 32 bytes. 0 is the player, 1 his weapon. The last 10 are
 * shots. x is in steps of 2 pixels, y in pixels; the place is the bottom centre. */
typedef struct {
    uint16_t x, y;
    uint8_t sx, sy;             /* the same, on the screen */
    uint16_t anim;              /* the address of a list of sprites */
    uint8_t step;               /* the place in that list */
    int8_t dx, dy;
    uint8_t left;               /* 1: looks to the left */
    uint8_t act;                /* what it does. 0: not there */
    uint8_t seen;               /* 1: on the screen */
    uint8_t tick;
    uint8_t fall;               /* the speed of a fall, signed. FALL_NONE: stands */
    uint8_t v16;
    int8_t mate;                /* the thing it rides, its rider, or a shot's owner. -1: none */
    uint8_t index;
    uint8_t shots;              /* its shots that fly */
    int8_t life;                /* -1: alive. 0, 1: its end plays */
    uint8_t v21, v22;
    uint8_t kind;               /* what it is */
    int8_t held;                /* a vehicle: 1 something hangs under it, -1 stands on it */
    int8_t wait;
    uint8_t v26, v27;
    uint8_t cx, cy, cw, ch;     /* its box: columns of 8 pixels, and pixels */
} thing_t;

#define THINGS 36
#define THINGS_LIVE 26
#define SHOTS 10
#define FALL_NONE 0x80

/* A place where something appears once: x, y, the distance, the script. */
typedef struct {
    uint16_t x, y;
    uint8_t near_x, near_y;
    uint8_t script;
} spot_t;
#define SPOTS 20

enum { WALK, RIDE, SWIM, DYING, LEVEL_NEW = 0xFF };

typedef struct {
    /* the camera: whole blocks, then pixels, then the half block, 1 to 3 */
    uint8_t tile_x, tile_y;
    uint16_t cam_x, cam_y;
    uint8_t half_x, half_y;
    uint8_t pan_x, pan_y, pan;  /* how long it moves, and where to */

    uint8_t state;              /* WALK ... */
    uint8_t died;               /* the state before DYING */
    uint8_t keys;               /* 0x10 fire, 8 up, 4 down, 2 right, 1 left */
    uint8_t rise, jump_from;    /* the jump */
    uint8_t jump;               /* 1 up, 0xFF down */
    uint8_t jump_held;
    uint8_t was_dy;
    uint8_t free;               /* 1: just let go of a vehicle */
    uint8_t fly;                /* 1: the vehicle stays in the air */
    uint8_t weapon;             /* 0 arrow, 1 bomb, 2 laser, 3 boomerang */
    uint8_t fire_wait;
    uint8_t flash;              /* odd or not 0: cannot be hurt */
    uint16_t flash_time;
    uint8_t stop;               /* the enemies stand still */
    uint8_t gift, gift_kills;
    uint8_t was_kind;           /* kept from one thing to the next, as in the original */

    uint16_t air;               /* 0x140 is full */
    uint8_t dive, sink, push, pushed, sunk;     /* currents in the water */

    uint8_t lives;
    uint8_t score[4], high[4];  /* two digits in each byte, the first is the highest */
    uint8_t extra;              /* the digit of the score that gives the next life */
    uint8_t score_new, high_new;

    uint8_t level;
    uint8_t time;
    uint8_t time_on;
    uint8_t clock;              /* fiftieths, counted down by the interrupt */
    uint8_t own_sprites;        /* the sprites of a boss are loaded */
    uint8_t boss;               /* 1 to 4 */
    uint8_t boss_lost;          /* the player died there, and starts there */
    uint8_t boss_thing;
    uint16_t again_x, again_y;  /* where the player starts again */
    uint8_t again_tx, again_ty;
    uint8_t tune;               /* the tune that plays */
    uint8_t music_off;
    uint8_t cheat;
} game_t;

extern thing_t things[THINGS];
extern spot_t spots[SPOTS];
extern game_t g;
extern uint16_t seed;

#define PLAYER (&things[0])
#define HAND   (&things[1])
#define SHOT   (&things[THINGS_LIVE])

/* What to draw, as the last pass moved it: pixels of the map. Thing 0 is in front. */
typedef struct {
    int16_t x, y;               /* the left and upper corner of the picture */
    uint8_t picture;            /* a sprite of the original, from 1. 0: nothing */
    uint8_t left;
    uint8_t act;                /* to know the thing again in the next pass */
} drawn_t;
extern drawn_t drawn[THINGS];

/* How a pass ends. */
enum { PASS_ON, PASS_DEAD, PASS_OVER, PASS_WON };

/* The rules, in their bank. */
void game_new(void);            /* the first level of the world in g.level */
void level_new(void);           /* before the level loads */
void level_again(void);         /* after a death, instead of level_new */
void level_start(void);         /* when it is loaded */
uint8_t pass(void);

/* The rest of the program, for the rules. */
uint8_t rnd(void);
void tune(uint8_t n);
void tune_stop(void);
uint8_t tune_plays(void);
void effect(uint8_t n);
void hurry(void);               /* words, and a second without a move */
void boss_load(uint8_t n);      /* the sprites of boss n, 1 to 4 */
#ifdef HOST
extern uint8_t sprite_table[];  /* 6 bytes: offset, width, height, middle, foot */
#endif

#endif
