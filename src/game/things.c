/* The state of the rules. It is in main memory: the view reads it too. */
#include "rules/inside.h"

thing_t things[THINGS];
spot_t spots[SPOTS];
game_t g;
drawn_t drawn[THINGS];
uint8_t ended;
thing_t *other = things;
thing_t *made, *made_mate;      /* the last thing made, and the one it started with */
