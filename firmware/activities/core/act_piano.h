// Atividade 5.3 - piano de dez teclas. Entradas: mascara de botoes, tempo e notas.
// Saidas: frequencia a tocar e o quadro desenhado.
#pragma once
#include "hol_gfx.h"
#define PIANO_KEYS 10
typedef struct {
    int key;                  // tecla que soa, -1 = silencio
    int last_key;             // ultima tocada (o nome fica na tela)
    int hz;                   // frequencia da ultima tecla
    uint16_t held;            // botoes no quadro anterior
    uint8_t order[PIANO_KEYS];// pilha de teclas seguradas (a mais nova vence)
    int count;
    uint32_t t_ms;
    int glow[PIANO_KEYS];     // 0..255, apaga suavemente
    int energy;               // 0..255, brilho do caminho do som
} piano_t;
void piano_init(piano_t *p);
// Devolve a frequencia que deve soar agora (0 = silencio).
int  piano_update(piano_t *p, uint16_t buttons, int dt_ms, const int notes[PIANO_KEYS]);
void piano_render(const piano_t *p, hol_canvas_t *c);
const char *piano_note_name(int hz);
