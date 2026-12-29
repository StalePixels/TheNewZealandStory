/* The tunes and the effects, from the original's data. */
#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

void sound_first(void);         /* once */
void sound_tick(void);          /* 50 times a second */
void music_start(uint8_t n);
void music_stop(void);
void effect_start(uint8_t n);   /* 0 to 11 */
extern volatile uint8_t music_on;       /* 1 until the tune ends */

/* What the two sound chips get at each tick: registers 0 to 10 of the tune, and
 * 0 to 13 of the effect. The last one has 0xFF when it does not change. */
extern uint8_t chip_1[11], chip_2[14];

#endif
