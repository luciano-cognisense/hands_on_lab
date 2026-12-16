// Gerado por tools/gen_lab.py. Nao editar.
#pragma once
#include <stdint.h>
#define LAB_COLORS 255
typedef struct { uint16_t w,h; const uint8_t *rle; } lab_sprite_t;
extern const uint32_t lab_palette[LAB_COLORS];
extern const lab_sprite_t lab_sprites[];
enum { LAB_PAPER, LAB_WHITE, LAB_AMBER, LAB_RULE, LAB_ORANGE, LAB_BLOCK };
#define LAB_SPR_SPLASH 0
#define LAB_SPR_CARD 1
#define LAB_SPR_LIST 7
#define LAB_SPR_ROW 13
#define LAB_SPR_DONE 61
#define LAB_SPR_NEXT 63
#define LAB_SPR_BADGE_NEXT 75
#define LAB_SPR_BADGE_DONE 81
#define LAB_SPR_COUNT3 82
#define LAB_SPR_COUNT4 86
#define LAB_SPR_COUNT5 91
