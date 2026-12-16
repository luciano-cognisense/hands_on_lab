// Atividades 5.1 (teste), 5.2 (sons por botao) e 5.4 (Genius).
// Entradas: mascara de botoes, tempo e notas. Saidas: frequencia a tocar e o quadro.
#pragma once
#include "hol_gfx.h"
#define SOM_KEYS 10
#define GENIUS_MAX 16
typedef struct { uint16_t held; uint32_t t_ms; int clock; } som_test_t;
typedef struct { uint16_t held; uint32_t t_ms; int key, last_key, left, hz; int notes[SOM_KEYS]; } som_map_t;
typedef enum { G_INTRO, G_PLAY, G_INPUT, G_WAIT, G_GOOD, G_BAD } genius_state_t;
typedef struct {
    uint16_t held; uint32_t t_ms;
    genius_state_t state;
    int clock, len, step, pad, flash, wrong;
    uint8_t seq[GENIUS_MAX];
} som_genius_t;
void test_init(som_test_t *s);
int  test_update(som_test_t *s, uint16_t buttons, int dt_ms);
void test_render(const som_test_t *s, hol_canvas_t *c);
void map_init(som_map_t *s, const int notes[SOM_KEYS]);
int  map_update(som_map_t *s, uint16_t buttons, int dt_ms, const int notes[SOM_KEYS]);
void map_render(const som_map_t *s, hol_canvas_t *c);
void genius_init(som_genius_t *s, uint32_t seed);
int  genius_update(som_genius_t *s, uint16_t buttons, int dt_ms, const int notes[SOM_KEYS]);
void genius_render(const som_genius_t *s, hol_canvas_t *c);
