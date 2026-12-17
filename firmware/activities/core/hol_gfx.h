// Desenho portatil 320x240 em 8 bits indexados. Sem dependencia de ESP-IDF:
// o mesmo codigo roda no console, nos testes do PC e (depois) na web.
#pragma once
#include <stdint.h>
#define HOL_W 320
#define HOL_H 240
typedef enum {
    C_BG, C_TRACE, C_PAD, C_PANEL, C_CHIP, C_PIN, C_TEXT, C_MUTED,
    C_AMBER3, C_AMBER2, C_AMBER1, C_AMBER0, C_CYAN3, C_CYAN2, C_CYAN1, C_CYAN0,
    C_KEY, C_KEYSHADE, C_INK, C_GRID,
    C_RED, C_RED_D, C_GREEN, C_GREEN_D, C_BLUE, C_BLUE_D, C_YELLOW, C_YELLOW_D, C_BASE, C_ON_BASE,
    C_HUE0, C_HUE1, C_HUE2, C_HUE3, C_HUE4, C_HUE5,
    C_LED, C_LED_DIM, C_COUNT   // LED virtual: cor trocada em tempo de execucao   // as seis cores da atividade 4.2
} hol_color_t;
extern const uint32_t hol_palette_rgb[C_COUNT];
// Cores base dos blocos 1 a 6, as mesmas do manual (blockColors em manual/v1b/v1b.js).
extern const uint32_t hol_block_rgb[6];
// Paleta das telas de atividade de um bloco (1 a 6): o fundo de placa assume a cor do bloco.
void hol_block_palette(int block, uint32_t out[C_COUNT]);
typedef struct { uint8_t px[HOL_W * HOL_H]; } hol_canvas_t;
void gfx_rect(hol_canvas_t *c, int x, int y, int w, int h, int color);
void gfx_round(hol_canvas_t *c, int x, int y, int w, int h, int r, int color);
void gfx_disc(hol_canvas_t *c, int cx, int cy, int r, int color);
void gfx_line(hol_canvas_t *c, int x0, int y0, int x1, int y1, int thick, int color);
int  gfx_text_width(const char *utf8, int scale);
void gfx_text(hol_canvas_t *c, int x, int y, const char *utf8, int scale, int color);
void gfx_text_center(hol_canvas_t *c, int cx, int y, const char *utf8, int scale, int color);
