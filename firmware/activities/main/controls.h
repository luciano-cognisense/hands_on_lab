#pragma once
#include <stdint.h>
#include <stdbool.h>
#define HOL_BUTTON_COUNT 10
#define HOL_COMBO_COUNT 3
#define HOL_COLOR_COUNT 13
// Order: LEFT DOWN UP RIGHT A B SELECT START Y X, then A+B, SELECT+UP, SELECT+DOWN.
extern const int hol_button_gpio[HOL_BUTTON_COUNT];
extern const char *hol_button_names[HOL_COLOR_COUNT];
typedef enum {HOL_BLINK=0,HOL_RANDOM=1,HOL_BUTTON_COLORS=2,HOL_COMBOS=3,HOL_DISPLAY_TEST=4,HOL_DISPLAY_COLORS=5,HOL_DISPLAY_TEXT=6,HOL_DISPLAY_DRAW=7,HOL_DISPLAY_GALLERY=8,HOL_SOUND_TEST=9,HOL_SOUND_MAP=10,HOL_SOUND_PIANO=11,HOL_SOUND_GENIUS=12} hol_mode_t;
int hol_pick_button(uint16_t pressed,hol_mode_t mode);
uint32_t hol_random_color(uint32_t random);
