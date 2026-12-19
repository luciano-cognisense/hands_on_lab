// Launcher do Laboratorio: splash, carrossel de blocos e lista de atividades. Sem travas, so destaques.
#pragma once
#include "hol_gfx.h"
#include "lab_art.h"
#define LAB_BLOCKS 6
#define LAB_ACTIVITIES 27   // 24 a 26: "Ver na tela" dos blocos 1 a 3
typedef enum { LAB_SPLASH, LAB_CAROUSEL, LAB_ACTIVITY_LIST } lab_view_t;
typedef enum { LAB_NONE, LAB_RUN, LAB_SAVE } lab_action_t;
typedef struct { lab_view_t view; int block, row, clock; uint16_t held; uint32_t done; } lab_menu_t;
void lab_menu_init(lab_menu_t *m, uint32_t done, uint16_t held);
void lab_menu_resume(lab_menu_t *m, int block, int row);   // volta de uma atividade
// buttons: mesma ordem de controls.h. Devolve o que o console deve fazer.
lab_action_t lab_menu_update(lab_menu_t *m, uint16_t buttons, int dt_ms);
void lab_menu_render(const lab_menu_t *m, hol_canvas_t *c);
int  lab_menu_mode(int block, int row);    // modo do firmware, ou -1 se nao abre com o display
int  lab_menu_bit(int block, int row);     // posicao no registro de progresso
int  lab_menu_rows(int block);
