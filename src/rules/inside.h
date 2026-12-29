/* What the files of the rules share. */
#ifndef RULES_INSIDE_H
#define RULES_INSIDE_H

#include "rules/rules.h"

#define PLACE_MASK 0x3FF

extern uint8_t ended;           /* what pass() returns */

/* space.c */
/* The last other thing that the rules looked at. The original keeps it in a
 * register, and in one place it writes to it when it means a new shot. */
extern thing_t *other;
extern uint16_t cell_top;
thing_t *mate_of(thing_t *t);
void halt_thing(thing_t *t);
void look(thing_t *t, uint16_t anim);           /* from the start of the list */
void place(thing_t *t, thing_t *from);
uint8_t strongest(thing_t *t);                  /* tile types under its box. 0xFF: not seen */
uint8_t strongest_in(thing_t *t, uint8_t height);
uint8_t floor_hit(thing_t *t);
uint8_t roof_hit(thing_t *t);
uint8_t wall_hit(thing_t *t);
uint8_t wall_hit_tall(thing_t *t);
uint8_t mate_floor(thing_t *t);
uint8_t mate_roof(thing_t *t);
uint8_t mate_wall(thing_t *t);
uint8_t touch(thing_t *a, thing_t *b);
uint8_t touch_y(thing_t *a, thing_t *b);
uint8_t touch_next(thing_t *a, thing_t *b);
uint8_t weight(thing_t *t, uint8_t n);
uint8_t bounce(thing_t *t);                     /* 1: it is in the air, do nothing more */
void tick_step(thing_t *t);
thing_t *thing_free(void);
thing_t *shot_free(uint8_t n);
void clear_thing(thing_t *t);
uint8_t abs8(uint8_t v);
int16_t gap_x(thing_t *t);                      /* the player's place less its own */
int16_t gap_y(thing_t *t);
void score_add(uint8_t high, uint8_t low);
void score_add3(uint8_t top, uint8_t high, uint8_t low);
void level_look(void);
void air_add(int8_t n);
void camera_pixels(void);

/* player.c */
void player_first(void);
void player_run(thing_t *t);
void hand_run(thing_t *t);
void player_hurt(void);
void let_go(void);
void commit(thing_t *t);

/* shot.c */
void shots_run(void);
void shots_hit(void);
uint8_t shot_end(thing_t *t);
thing_t *shoot(thing_t *t);
uint8_t may_shoot(thing_t *t);
thing_t *shoot_on(thing_t *t, thing_t *last);  /* one of a row. last: when there is none */

/* foe.c */
void foe_run(thing_t *t);
void die(thing_t *t);
void hatch(thing_t *q, thing_t *from, uint8_t n);
uint8_t bites(thing_t *t);
uint8_t is_near(thing_t *t);
void vehicle_carry(thing_t *t, uint8_t drop);

/* level.c */
uint8_t thing_make(uint8_t kind, uint8_t bx, uint8_t by, uint8_t v);
extern thing_t *made, *made_mate;
spot_t *spot_free(void);
void spots_run(void);
void script_run(thing_t *t);
void boss_run(thing_t *t);
void boss_arm_run(thing_t *t);
void cage_run(thing_t *t);
uint8_t boss_of(void);

#endif
