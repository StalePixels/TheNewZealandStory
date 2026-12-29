/* fast.asm: loops that the interrupt and the view run. */
#ifndef FAST_H
#define FAST_H

#include <stdint.h>

/* n sprites of 5 bytes to the port of the sprites, from the one it is at. */
void sprites_out(const void *from, uint8_t n) __z88dk_callee __preserves_regs(iyl,iyh);
/* n sprites that do not show. */
void sprites_off(uint8_t n) __z88dk_fastcall __preserves_regs(d,e,iyl,iyh);
/* 128 bytes of a pattern to the port of the patterns. */
void pattern_out(const void *from) __z88dk_fastcall __preserves_regs(d,e,iyl,iyh);
/* A tile of 8 columns of 8 bytes to Layer 2, a column in each 256 bytes. */
void tile_out(void *to, const void *from) __z88dk_callee __preserves_regs(iyl,iyh);

#endif
