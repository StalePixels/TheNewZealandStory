/* The original's code and our rules side by side: the same keys, the same random
 * numbers, and after each pass the same state.
 * usage: compare MEMORY LEVELS LEVEL SEED PASSES [WARP]
 * BOSS=1: the player goes to the cage, and the boss has one hit left after 90 passes.
 * WARP: every so many passes both players go to a new place of the map. */
#include <stdio.h>
#include <string.h>
#include "z80.h"
#include "rules/inside.h"

uint8_t orig[65536], sprite_table[840];
uint16_t seed;
static uint8_t image[65536], files[33][4608];
static uint32_t rs;
static uint8_t rnds[4096];
static int rnd_n, rnd_at, bad, pass_n, plays, verbose = 12;
static uint8_t keys;
static char log_a[4000], log_b[4000];

static uint8_t port_in(uint16_t p) { (void)p; return 0xFF; }
static void port_out(uint16_t p, uint8_t v) { (void)p; (void)v; }
static unsigned chance(unsigned n) { rs = rs * 1103515245u + 12345; return (rs >> 16) % n; }
/* Silence twice is silence. */
static void note(char *l, const char *k, int n) { size_t u = strlen(l); if (*k == 's' && u > 4 && !strcmp(l + u - 6 + (u < 6 ? 6 - u : 0), "stop0 ")) return; if (u < 3900) snprintf(l + u, 4000 - u, "%s%d ", k, n); }

/* The rest of the program, for our rules. */
uint8_t rnd(void) { if (rnd_at < rnd_n) return rnds[rnd_at++]; ++rnd_at; return 0; }
void tune(uint8_t n) { if (n < 2 && g.music_off) { tune_stop(); return; } g.tune = n; note(log_b, "t", n); }
void tune_stop(void) { note(log_b, "stop", 0); }
uint8_t tune_plays(void) { return plays; }
void effect(uint8_t n) { note(log_b, "e", n); }
void hurry(void) { }
void boss_load(uint8_t n) { memcpy(sprite_table, files[0x1A + n] + 14 + 0xD00, 256); }
static void load(uint8_t n)
{
    static const uint8_t at[21] = { 1,0,0,0, 2,0,0,0, 3,0,0,0, 4,0,0,0,0, 5,0, 6,0 };
    int i, s = 0;
    memcpy(orig + 0x6E00, files[n] + 14, 0x1092);
    for (i = 0; i <= n; ++i) if (at[i]) s = at[i];
    memcpy(orig + 0x6200, files[0x14 + s] + 14, 0xC00);
}

uint8_t *tab_at(uint16_t a)
{
    if (a < TAB_FIRST || a >= TAB_LAST) { printf("  pass %d: %04X is not in the copy of the tables\n", pass_n, a); exit(3); }
    return orig + a;
}

static void begin(void)
{
    if (g.own_sprites && !g.boss_lost) { memcpy(sprite_table, image + 0x9AFA, 840); g.own_sprites = 0; }
    load(g.level);
    level_start();
    tune(g.tune);
}

/* One value: compared, or taken from the original. */
static int take;
static void val(const char *n, int i, uint8_t *v, uint16_t a)
{
    if (take) { *v = mem[a]; return; }
    if (*v != mem[a]) {
        if (bad++ < verbose) printf("  pass %d %s %d: %02X, original %02X\n", pass_n, n, i, *v, mem[a]);
        *v = mem[a];
    }
}
static void state(void)
{
    static const char *const names[32] = { "x", "x+", "y", "y+", "sx", "sy", "anim", "anim+", "step", "dx", "dy", "left", "act", "seen", "tick",
        "fall", "v16", "mate", "index", "shots", "life", "v21", "v22", "kind", "held", "wait", "v26", "v27", "cx", "cy", "cw", "ch" };
    char b[40];
    int i, k;
    for (i = 0; i < THINGS; ++i) {
        uint16_t a = 0x5CB2 + 32 * i;
        uint8_t *p = (uint8_t *)&things[i];
        val("act", i, p + 12, a + 12);
        if (!things[i].act) { for (k = 0; k < 32; ++k) p[k] = mem[a + k]; continue; }
        for (k = 0; k < 32; ++k) {
            if (i > 1 && i < 26 && k >= 26 && k < 28 && 0) continue;
            snprintf(b, sizeof b, "%s(act %d kind %02X)", names[k], things[i].act, things[i].kind);
            val(b, i, p + k, a + k);
        }
    }
    for (i = 0; i < SPOTS; ++i) for (k = 0; k < 7; ++k)
        if (k < 4 || spots[i].x || spots[i].y) val("spot", i, (uint8_t *)&spots[i] + k, 0x616F + 7 * i + k);
#define V(f, a) val(#f, 0, (uint8_t *)&g.f, a)
#define W(f, a) V(f, a); val(#f "+", 0, (uint8_t *)&g.f + 1, (a) + 1)
    V(tile_x, 0x5CA6); V(tile_y, 0x5CA7); W(cam_x, 0x5CA2); W(cam_y, 0x5CA4); V(half_x, 0x5CAB); V(half_y, 0x5CAC);
    V(pan_x, 0x616A); V(pan_y, 0x616B); V(pan, 0x616C); V(state, 0x5CAA); V(died, 0x615B); V(rise, 0x5CB0); V(jump_from, 0x5CB1);
    V(jump, 0x6158); V(jump_held, 0xC3CD); V(was_dy, 0x613E); V(free, 0x6163); V(fly, 0x6162); V(weapon, 0x6165); V(fire_wait, 0x6133);
    V(flash, 0x6166); W(flash_time, 0x6167); V(stop, 0x6169); V(gift, 0x6141); V(gift_kills, 0x6142); W(air, 0x6143);
    V(dive, 0x6157); V(sink, 0x615C); V(push, 0x615D); V(pushed, 0x615E); V(sunk, 0x615F); V(lives, 0x6145);
    for (i = 0; i < 4; ++i) { V(score[i], 0x614A - 4 + i); V(high[i], 0x614A + i); }
    V(extra, 0xA698); V(level, 0xA3E7); V(time, 0x6155); V(time_on, 0x6156); V(clock, 0x5C80); V(boss, 0x6159); V(boss_lost, 0x615A);
    W(again_x, 0x614E); W(again_y, 0x6150); V(again_tx, 0x6152); V(again_ty, 0x6153); V(tune, 0x5C91); V(was_kind, 0x613D);
    if (!take && strcmp(log_a, log_b) && bad++ < verbose) printf("  pass %d sounds: %s, original %s\n", pass_n, log_b, log_a);
    if (!take && rnd_at != rnd_n && bad++ < verbose) printf("  pass %d random numbers: %d, original %d\n", pass_n, rnd_at, rnd_n);
}

static void ret(void) { pc = mem[sp] | mem[(uint16_t)(sp + 1)] << 8; sp += 2; }

/* Runs the original to the next start of a pass. */
static uint16_t iy_at;
static int original(void)
{
    long n = 0;
    uint16_t w;
    log_a[0] = 0; rnd_n = 0;
    do {
        switch (pc) {
        case 0xA49C:                    /* a call in bank 1 */
            w = r8[H] << 8 | r8[L];
            if (w == 0xC000) note(log_a, "t", r8[A]);
            else if (w == 0xC1A3) note(log_a, "stop", 0);
            else if (w == 0xC640) note(log_a, "e", r8[A]);
            else if (w == 0xCF1F) {
                uint8_t v = r8[A];
                if (v >= 0x1A) { memcpy(mem + 0x7E92, files[v] + 14, 0xD00); memcpy(mem + 0x9AFA, files[v] + 14 + 0xD00, 256); }
                else { uint8_t keep[65536]; memcpy(keep, orig, 65536); load(v); memcpy(mem + 0x6200, orig + 0x6200, 0x1C92); memcpy(orig, keep, 65536); }
                mem[0x6154] = 0;
            }
            ret(); break;
        case 0xA449: r8[A] = (uint8_t)plays; ret(); break;
        case 0xD5B2: case 0xD5BE: case 0xD5AF: case 0xD3C1: case 0xD4C2: ret(); break;  /* a key, the title, the picture */
        case 0xD906: case 0xD9F6: if (fast) ret(); break;    /* the picture */
        case 0xD517: rnds[rnd_n++ & 4095] = r8[A]; break;
        case 0xBC99: if (getenv("SEE") && pass_n == atoi(getenv("SEE"))) printf("  stale write to %d by %d, set after: %04X\n", (iy - 0x5CB2) / 32, (ix - 0x5CB2) / 32, iy_at); break;
        case 0xAF7E: if (getenv("SEE") && pass_n == atoi(getenv("SEE"))) printf("  laser %d takes y %02X%02X of %d\n", (ix - 0x5CB2) / 32, mem[iy + 3], mem[iy + 2], (iy - 0x5CB2) / 32); break;
        case 0xA5BE: mem[0x5C80] = 0; break;
        case 0xC956: pc = 0xC961; break;
        case 0xA230: pc = 0xA247; break;
        }
        if (pc == 0x76) return 0;
        if (mem[pc] == 0x76) { ++pc; continue; }
        { uint16_t was = iy, at = pc; step(); if (iy != was) iy_at = at; }
        if (++n > 6000000) { printf("  the original hangs at %04X\n", pc); return 0; }
    } while (pc != 0xA34A);
    return 1;
}

int main(int c, char **v)
{
    FILE *f = fopen(v[1], "rb");
    int fight = 0, boss_down = 0, passes = atoi(v[5]), warp = c > 6 ? atoi(v[6]) : 0, hold = 0, r, i;
    int ends_[4] = { 0 }, acts[40] = { 0 };
    static int hist[64];
    uint64_t t0 = 0, sum = 0, most = 0;
    if (!f || fread(image, 1, 65536, f) != 65536) return 2;
    fclose(f);
    f = fopen(v[2], "rb");
    if (!f || fread(files, 1, sizeof files, f) != sizeof files) return 2;
    fclose(f);
    rs = atoi(v[4]) * 7919 + atoi(v[3]) * 31 + 1;
    memcpy(orig, image, 65536); memcpy(mem, image, 65536); memcpy(sprite_table, image + 0x9AFA, 840);
    memcpy(mem + 0xA154, image + 0xE12E, 0xAC); memcpy(mem + 0xFBC0, image + 0xE133, 0x3C);
    mem[0xA271] = 0; memset(mem + 0x6146, 0, 8); mem[0xA205] = 0x47; mem[0xA206] = 0xA2; mem[0xE12C] = 0x34; mem[0xE12D] = (uint8_t)rs;
    fast = getenv("TIMES") == 0; sp = 0; pc = 0xA247; mem[0xA3E7] = 0; plays = 1;
    while (pc != 0xA2A2 && pc != 0xA2A5) {      /* past the choice of the first level */
        if (pc == 0xA49C || pc == 0xD5BE) ret(); else step();
        if (pc == 0xA29D) break;
    }
    mem[0xA3E7] = (uint8_t)atoi(v[3]); mem[0x5C91] = 1; mem[0x6145] = 5;
    if (!original()) return 1;
    memset(&g, 0, sizeof g);
    g.level = (uint8_t)atoi(v[3]); g.lives = 5; g.tune = 1;
    level_new(); begin();
    g.jump_from = mem[0x5CB1]; g.was_dy = mem[0x613E]; g.was_kind = mem[0x613D]; things[1].v21 = mem[0x5CD2 + 21];
    log_a[0] = log_b[0] = 0; rnd_at = rnd_n = 0;
    state();
    for (pass_n = 1; pass_n <= passes && bad < 200; ++pass_n) {
        if (!hold--) {
            hold = 3 + chance(30);
            keys = "\0\1\2\1\2\2\1\3"[chance(8)];
            if (!chance(3)) keys |= 8;
            if (!chance(3)) keys |= 4;
        }
        if (!chance(4)) keys ^= 16;
        if (!chance(20)) keys ^= 8;
        if (warp && pass_n % warp == 0 && !g.boss && g.state < DYING) {
            uint8_t w = mem[0x6E00], h = mem[0x6E01], x = chance(w), y = 1 + chance(h - 1);
            for (i = 0; i < 400 && mem[0x6A00 + mem[0x6B00 + 4 * mem[0x6E02 + y * w + x]]] & 7; ++i) { x = chance(w); y = 1 + chance(h - 1); }
            if (pass_n % (4 * warp) == 0) for (uint8_t *q = mem + 0x7E03; *q != 0xFF; q += 4) if (*q == 0x10) { x = q[1]; y = q[2] - 1; }
            i = x * 8 + 4; mem[0x5CB2] = i; mem[0x5CB3] = i >> 8; i = y * 16; mem[0x5CB4] = i; mem[0x5CB5] = i >> 8;
            mem[0x5CA6] = x < 8 ? 0 : x - 8 > w - 16 ? w - 16 : x - 8; mem[0x5CA7] = y < 5 ? 0 : y - 5 > h - 9 ? h - 9 : y - 5;
            mem[0x5CAB] = mem[0x5CAC] = 2; mem[0x616C] = 0;
            i = mem[0x5CA6] * 16; mem[0x5CA2] = i; mem[0x5CA3] = i >> 8; i = mem[0x5CA7] * 16; mem[0x5CA4] = i; mem[0x5CA5] = i >> 8;
            pc = 0xD972; sp -= 2; mem[sp] = 0x4A; mem[(uint16_t)(sp + 1)] = 0xA3; while (pc != 0xA34A) step();
        }
        if (getenv("BOSS")) {
            uint16_t q = mem[0x6160] | mem[0x6161] << 8;
            for (uint8_t *b = mem + 0x7E03; *b != 0xFF && pass_n == 5; b += 4) if (*b == 0x10) {
                i = b[1] * 8 + 4; mem[0x5CB2] = i; mem[0x5CB3] = i >> 8; i = b[2] * 16; mem[0x5CB4] = i; mem[0x5CB5] = i >> 8;
                i = mem[0x6E00]; mem[0x5CA6] = b[1] < 8 ? 0 : b[1] - 8 > i - 16 ? i - 16 : b[1] - 8;
                i = mem[0x6E01]; mem[0x5CA7] = b[2] < 5 ? 0 : b[2] - 5 > i - 9 ? i - 9 : b[2] - 5;
                mem[0x5CAB] = mem[0x5CAC] = 2; mem[0x616C] = 0;
                i = mem[0x5CA6] * 16; mem[0x5CA2] = i; mem[0x5CA3] = i >> 8; i = mem[0x5CA7] * 16; mem[0x5CA4] = i; mem[0x5CA5] = i >> 8;
                pc = 0xD972; sp -= 2; mem[sp] = 0x4A; mem[(uint16_t)(sp + 1)] = 0xA3; while (pc != 0xA34A) step();
            }
            if (mem[0x6159]) ++fight;
            if (fight == 90) mem[q + 16] = 1;
            if (fight > 90 && !boss_down && mem[0x5CAA] < 3) { mem[0x6166] = 4; mem[0x6167] = 0x40; }  /* no harm, so that he can win */
            if (fight == 260) mem[q + 16] = 0;
            if (fight > 300) { i = things[3].x; for (int k = 2; k < 26; ++k) if (mem[0x5CB2 + 32 * k + 12] == 0x16) memcpy(mem + 0x5CB2, mem + 0x5CB2 + 32 * k, 4); }
        }
        for (i = 0; i < 4; ++i) if (mem[0x5C80]) --mem[0x5C80];
        plays = chance(50) != 0;
        take = 1; state(); take = 0;
        mem[0x5C86] = keys; g.keys = keys;
        log_b[0] = 0; rnd_at = 0;
        if (getenv("SEE") && abs(pass_n - atoi(getenv("SEE"))) < 2)
            printf("  before %d: keys %02X state %d jump %02X rise %02X held %d dive %02X sink %02X push %02X pushed %02X sunk %02X x %03X y %03X dx %d dy %d left %d fall %02X mate %d box %d %d %d %d under %d\n", pass_n, keys, g.state, g.jump, g.rise,
                g.jump_held, g.dive, g.sink, g.push, g.pushed, g.sunk, PLAYER->x, PLAYER->y, PLAYER->dx, PLAYER->dy, PLAYER->left, PLAYER->fall, PLAYER->mate, PLAYER->cx, PLAYER->cy, PLAYER->cw, PLAYER->ch, strongest(PLAYER));
        t0 = now;
        if (!original()) { printf("  stopped at %04X in pass %d\n", pc, pass_n); return 1; }
        t0 = now - t0; sum += t0; if (getenv("TIMES")) ++hist[t0 / 17472 > 63 ? 63 : t0 / 17472]; if (t0 > most) most = t0;
        r = pass(); ++ends_[r];
        if (r == PASS_DEAD) { tune_stop(); g.tune = 0; if (!g.boss && g.level == 20) level_new(); else level_again(); begin(); }
        else if (r == PASS_WON) {
            tune_stop(); g.boss = 0;
            if (g.level == 20) { printf("  the end\n"); break; }
            ++g.level; g.tune = 1; g.flash_time = 0; level_new(); begin();
        } else if (r == PASS_OVER) { printf("  game over at pass %d\n", pass_n); break; }
        for (i = 0; i < THINGS; ++i) if (things[i].act < 40 && things[i].seen) ++acts[things[i].act];
        state();
    }
    printf("level %s seed %s: %d differences in %d passes; dead %d won %d; T per pass %llu, most %llu; seen", v[3], v[4], bad, pass_n - 1, ends_[1], ends_[3],
        (unsigned long long)(sum / (pass_n > 1 ? pass_n - 1 : 1)), (unsigned long long)most);
    for (i = 1; i < 40; ++i) if (acts[i]) printf(" %d", i);
    printf("\n");
    if (getenv("TIMES")) { for (i = 0; i < 64; ++i) if (hist[i]) printf(" %.2f:%d", i / 4.0, hist[i]); printf("\n"); }
    return bad != 0;
}
