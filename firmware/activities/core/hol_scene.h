// Pecas visuais comuns das atividades de som: fundo, cabecalho, caminho do sinal e onda.
#pragma once
#include "hol_gfx.h"
void scene_header(hol_canvas_t *c, const char *title, const char *code);
void scene_chain(hol_canvas_t *c, int lit, int playing, uint32_t t_ms);
void scene_chip(hol_canvas_t *c, int x, int w, const char *name, const char *role, int lit, int accent);
void scene_scope(hol_canvas_t *c, int hz, uint32_t t_ms);   // hz <= 0: linha parada
void scene_trace(hol_canvas_t *c, const int (*pt)[2], int n, int core, int halo, int lit);
