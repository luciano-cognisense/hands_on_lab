// Atividades do bloco 4 (modos 4 a 8): imagem de teste, cores, texto, desenho e galeria.
#pragma once
#include "hol_gfx.h"
#define TELA_TEXT 64
#define TELA_W 32
#define TELA_H 24
typedef struct {
    int mode;                      // 4..8
    uint16_t held;
    uint32_t t_ms, since;          // since: ms desde a ultima troca (transicoes)
    int index, seen;               // 4.2 cor, 4.5 imagem; seen: mascara do que ja foi visto
    int letter, idle;              // 4.3 letra ampliada
    int received;                  // 4.3 chegou mensagem do site
    int cursor, ink, repeat;       // 4.4
    char text[TELA_TEXT + 1];
    uint8_t cells[TELA_W * TELA_H];
} tela_t;
void tela_init(tela_t *t, int mode, const char *text);
void tela_set_text(tela_t *t, const char *text);
void tela_update(tela_t *t, uint16_t buttons, int dt_ms);
int  tela_backlight(const tela_t *t);   // 4.1: segurar A apaga a luz de fundo
int  tela_done(const tela_t *t);        // ha sinal claro de que a atividade foi feita
int  tela_painted(const tela_t *t);
void tela_render(const tela_t *t, hol_canvas_t *c);
