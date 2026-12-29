/* The original's player and ours, tick by tick: what the chip gets.
 * usage: compare BANK1 */
#include <stdio.h>
#include <string.h>
#include "../rules/z80.h"
#include "game/sound.h"

uint8_t sound_data[4096];
static uint8_t reg, chip[16];
static uint8_t port_in(uint16_t p) { (void)p; return 0xFF; }
static void port_out(uint16_t p, uint8_t v) { if ((p & 0xC002) == 0xC000) reg = v & 15; else if ((p & 0xC002) == 0x8000) chip[reg] = v; }
static void call(uint16_t a, uint8_t v)
{
    long n = 0;
    sp = 0xBF00; mem[0xBF00] = 0x34; mem[0xBF01] = 0x12; pc = a; r8[A] = v;
    while (pc != 0x1234 && ++n < 400000) step();
    if (pc != 0x1234) { printf("hangs at %04X\n", pc); exit(2); }
}
int main(int c, char **v)
{
    FILE *f = fopen(v[1], "rb");
    int n, t, i, bad = 0, all = 0;
    if (c < 2 || !f || fread(sound_data, 1, 4096, f) != 4096) return 2;
    fast = 1;
    for (n = 0; n < 12; ++n) {
        int long_ = 0, first = -1;
        memcpy(mem + 0xC000, sound_data, 4096); sound_first(); call(0xC1A3, 0); music_stop();
        call(0xC000, n); music_start(n);
        for (t = 0; t < 12000 && (music_on || mem[0xC63E]); ++t) {
            call(0xC0D3, 0); sound_tick(); ++long_;
            if (music_on != mem[0xC63E]) { ++bad; if (first < 0) first = t, printf("tune %d tick %d: plays %d, original %d\n", n, t, music_on, mem[0xC63E]); break; }
            if (!music_on) break;
            for (i = 0; i < 11; ++i) if (chip_1[i] != chip[i] && (i > 5 || chip[8 + i / 2]))      /* a silent voice has any period */
                { ++bad; if (first < 0) { first = t; printf("tune %d tick %d register %d: %02X, original %02X\n", n, t, i, chip_1[i], chip[i]); } }
        }
        printf("tune %d: %d ticks%s\n", n, long_, long_ == 12000 ? ", repeats" : ""); all += long_;
    }
    for (n = 0; n < 12; ++n) {
        static const uint8_t regs[] = { 0, 1, 4, 5, 6, 8, 10, 12, 13 };
        int first = -1;
        memcpy(mem + 0xC000, sound_data, 4096); sound_first(); call(0xC1A3, 0); music_stop();
        call(0xC640, n); effect_start(n);
        for (t = 0; t < 1000; ++t) {
            call(0xC0D3, 0); sound_tick();
            if (!mem[0xC63F]) break;
            for (i = 0; i < 9; ++i) if (chip_2[regs[i]] != chip[regs[i]]) { ++bad; if (first < 0) { first = t; printf("effect %d tick %d register %d: %02X, original %02X\n", n, t, regs[i], chip_2[regs[i]], chip[regs[i]]); } }
            if ((chip_2[7] ^ chip[7]) & 0x2D) { ++bad; if (first < 0) { first = t; printf("effect %d tick %d mixer %02X, original %02X\n", n, t, chip_2[7], chip[7]); } }
        }
        printf("effect %d: %d ticks\n", n, t);
    }
    printf("%d differences\n", bad);
    return bad != 0;
}
