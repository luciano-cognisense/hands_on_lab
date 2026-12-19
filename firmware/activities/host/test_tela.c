#include "act_tela.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static hol_canvas_t c;
static void press(tela_t *t, int k) { tela_update(t, 1u << k, 20); tela_update(t, 0, 20); }
int main(void) {
    tela_t t;
    tela_init(&t, 4, ""); assert(tela_backlight(&t));
    tela_update(&t, 1u << 4, 20); assert(!tela_backlight(&t));
    tela_update(&t, 0, 20); assert(tela_backlight(&t) && !tela_done(&t));
    tela_init(&t, 5, ""); press(&t, 0); assert(t.index == 5);
    for (int i = 0; i < 6; i++) press(&t, 3);
    assert(tela_done(&t));
    tela_init(&t, 6, "OLA"); assert(!tela_done(&t));
    tela_set_text(&t, "OLA"); assert(!t.received);
    tela_set_text(&t, "UMA FRASE BEM COMPRIDA PARA TESTAR A QUEBRA DE LINHAS NA TELA!!!"); assert(tela_done(&t));
    for (int i = 0; i < 200; i++) { tela_update(&t, 0, 500); tela_render(&t, &c); }
    tela_init(&t, 7, "");
    for (int i = 0; i < 100; i++) tela_update(&t, 1u << 0 | 1u << 2, 100);
    assert(t.cursor == 0);
    for (int i = 0; i < 100; i++) tela_update(&t, 1u << 3 | 1u << 1 | 1u << 4, 100);
    assert(t.cursor == TELA_W * TELA_H - 1 && tela_painted(&t) >= 10 && tela_done(&t));
    tela_render(&t, &c);
    press(&t, 5); assert(!t.cells[t.cursor]);
    int before = t.cursor; tela_update(&t, 1u << 6 | 1u << 0, 20); assert(t.cursor == before);
    tela_init(&t, 8, ""); press(&t, 3); press(&t, 3); assert(tela_done(&t)); press(&t, 3); assert(t.index == 0);
    tela_update(&t, 1u << 4, 400); tela_render(&t, &c);
    for (int m = 4; m <= 8; m++) { tela_init(&t, m, ""); tela_render(&t, &c); }
    puts("tela: OK");
}
