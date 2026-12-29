#ifndef FLOW_INSIDE_H
#define FLOW_INSIDE_H
#include <stdint.h>
void load_all(void);            /* everything, once. Interrupts are off */
void level_in(void);            /* level g.level to its page */
#endif
