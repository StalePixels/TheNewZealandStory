/* The ways to the banks, and what the rules ask of the rest. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "rules/rules.h"
#include "game/game.h"
#include "spooge.h"

/* The set of tiles of a level. The original loads one with levels 1, 5, 9, 13, 18
 * and 20. */
uint8_t tile_set(void)
{
    static const uint8_t last[5] = { 3, 7, 11, 16, 18 };
    uint8_t n;

    for (n = 0; n < 5; ++n)
        if (g.level <= last[n])
            break;
    return n;
}

void view(uint8_t what)
{
    sp_far16_ptr(view_entry, (void *)(uint16_t)what, SP_BANK16(BANK_VIEW));
}

/* The rules are in two banks, and both are there: acts at 0x0000. */
uint8_t rules(uint8_t what)
{
    ZXN_WRITE_MMU0(2 * BANK_ACTS);
    ZXN_WRITE_MMU1(2 * BANK_ACTS + 1);
    sp_far16_ptr(rules_entry, (void *)(uint16_t)what, SP_BANK16(BANK_RULES));
    return rules_end;
}

/* The original's formula. Its interrupt adds the state of the program to the
 * number: here it is the video line. */
uint8_t rnd(void)
{
    uint16_t v = seed;

    v = (uint16_t)(uint8_t)((uint8_t)v + (uint8_t)(v >> 8)) << 8 | (uint8_t)v;
    v += 0xABCD;
    seed = v;
    return (uint8_t)v ^ (uint8_t)(v >> 8);
}

void tune(uint8_t n)
{
    if (n < 2 && g.music_off) {
        tune_stop();
        return;
    }
    g.tune = n;
    want_tune = n;
    while (want_tune != 0xFF)           /* the interrupt starts it */
        ;
}

void tune_stop(void)
{
    want_tune = 0xFE;
    while (want_tune != 0xFF)
        ;
}

uint8_t tune_plays(void) { return music_on; }

void effect(uint8_t n)
{
    want_effect = n;
}

void hurry(void)
{
    hurry_on = 1;
}

/* From what the start put in PAGE_LEVELS and on. `to` is not in 0x0000 to 0x3FFF. */
void store_get(void *to, uint32_t at, uint16_t n)
{
    uint8_t s0 = sp_mmu_slot_get(0), s1 = sp_mmu_slot_get(1), page = PAGE_LEVELS + (uint8_t)(at >> 13);

    ZXN_WRITE_MMU0(page);
    ZXN_WRITE_MMU1(page + 1);
    memcpy(to, AT((uint16_t)at & 0x1FFF), n);
    ZXN_WRITE_MMU0(s0);
    ZXN_WRITE_MMU1(s1);
}

/* The sprites of boss n take the first 42 places of the table. 0: the others again. */
void sprites_of(uint8_t n)
{
    store_get(sprite_table, STORE_SPRITES + ((uint16_t)n << 8), 256);
    view_n = n;
    view(V_BOSS);
}

/* The rules call this, so their pages come back. */
void boss_load(uint8_t n)
{
    sprites_of(n);
    ZXN_WRITE_MMU0(2 * BANK_ACTS);
    ZXN_WRITE_MMU1(2 * BANK_ACTS + 1);
}

uint8_t load(uint8_t group)
{
    uint8_t r = load_group(group);

    if (r != SPO_OK) {
        ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
        for (;;)
            ;
    }
    return r;
}

void card_read(uint8_t file, uint32_t pos, uint16_t len, uint8_t page, uint16_t off)
{
    static orig_read_t r;

    r.file = file;
    r.pos = pos;
    r.len = len;
    r.page = page;
    r.off = off;
    if ((uint8_t)(uint16_t)sp_far8_ptr(orig_read, &r, SPO_PAGE_DISK) != SPO_OK) {
        ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
        for (;;)
            ;
    }
}

/* With pages at 0x0000 to 0x7FFF. `from` and `to` are places in their pages, and
 * can run on into the next one. */
void page_copy(uint8_t to_page, uint16_t to, uint8_t from_page, uint16_t from, uint16_t n)
{
    uint8_t s0 = sp_mmu_slot_get(0), s1 = sp_mmu_slot_get(1), s2 = sp_mmu_slot_get(2), s3 = sp_mmu_slot_get(3);
    uint8_t on = sp_irq_save();

    ZXN_WRITE_MMU0(to_page);
    ZXN_WRITE_MMU1(to_page + 1);
    ZXN_WRITE_MMU2(from_page);
    ZXN_WRITE_MMU3(from_page + 1);
    memcpy(AT(to), AT(0x4000 + from), n);
    ZXN_WRITE_MMU0(s0);
    ZXN_WRITE_MMU1(s1);
    ZXN_WRITE_MMU2(s2);
    ZXN_WRITE_MMU3(s3);
    sp_irq_restore(on);
}

uint8_t text_byte(uint16_t at)
{
    uint8_t s = sp_mmu_slot_get(1), v;

    ZXN_WRITE_MMU1(DATA_TABLES + (uint8_t)((at - 0xC000) >> 13));
    v = *AT(WIN_FROM + ((at - 0xC000) & 0x1FFF));
    ZXN_WRITE_MMU1(s);
    return v;
}
