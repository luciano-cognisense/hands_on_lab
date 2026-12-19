// Atividades do bloco 6 (modos 13 a 17): memoria interna, cartao SD, site e teclado.
#pragma once
#include "hol_gfx.h"
#define ARQ_TEXT 64
#define ARQ_KEYS 27           // A a Z e espaco
typedef struct {
    int mode;                 // 13..17
    uint16_t held;
    uint32_t t_ms;
    int sd_present, changed;  // changed: ms de destaque apos chegar mensagem nova
    int received;             // chegou mensagem do site nesta execucao
    int key, status;          // status: 0 nada, 1 salvo, 2 erro
    char site[ARQ_TEXT + 1], sd[ARQ_TEXT + 1], draft[ARQ_TEXT + 1];
} arq_t;
void arq_init(arq_t *a, int mode, const char *site, const char *draft, int sd_present, const char *sd_text);
void arq_set_site(arq_t *a, const char *site);
// Devolve 1 quando o rascunho deve ser salvo na memoria interna (atividade 6.5).
int  arq_update(arq_t *a, uint16_t buttons, int dt_ms);
void arq_saved(arq_t *a, int ok);
void arq_render(const arq_t *a, hol_canvas_t *c);
