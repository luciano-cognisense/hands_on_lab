// Telas "ao vivo" dos blocos 1 a 3 (modos 19 a 21): revisita na tela depois do bloco 4.
#pragma once
#include "hol_gfx.h"
#define VIVO_CONTROLS 19
#define VIVO_BRAIN    20
#define VIVO_ENERGY   21
#define VIVO_BUTTONS  10
#define VIVO_STEPS    5
typedef struct {
    // configurado uma vez
    uint32_t colors[13];                 // cores salvas: 10 botoes, A+B, SELECT+UP, SELECT+DOWN
    uint32_t led_rgb; int on_ms, off_ms; // blink salvo pelo aluno
    int mhz, flash_mb;
    // atualizado pelo console
    int free_kb, bat_mv;
    // estado
    int mode;
    uint16_t held, seen;                 // seen: botoes (19) ou etapas (21) ja vistos
    uint32_t t_ms, cycle;                // cycle: tempo desde o ultimo reinicio (20)
    int last, restarts, step, open;
} vivo_t;
void vivo_init(vivo_t *v, int mode);
void vivo_update(vivo_t *v, uint16_t buttons, int dt_ms);
int  vivo_led_on(const vivo_t *v);
uint32_t vivo_led_rgb(const vivo_t *v);  // cor do LED virtual (0 = apagado)
int  vivo_done(const vivo_t *v);
void vivo_render(const vivo_t *v, hol_canvas_t *c);
