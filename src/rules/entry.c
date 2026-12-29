/* The way into the bank of the rules. */
#include "rules/inside.h"
#include "game/game.h"

void *rules_entry(void *what)
{
    switch ((uint8_t)(uint16_t)what) {
    case R_NEW: game_new(); break;
    case R_LEVEL: level_new(); break;
    case R_AGAIN: level_again(); break;
    case R_START: level_start(); break;
    case R_PASS: rules_end = pass(); break;
    }
    return 0;
}
