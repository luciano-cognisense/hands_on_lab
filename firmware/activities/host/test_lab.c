#include "lab_menu.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static lab_action_t press(lab_menu_t *m, int k) { lab_menu_update(m, 0, 10); return lab_menu_update(m, (uint16_t)(1u << k), 10); }
int main(void) {
    static hol_canvas_t c; lab_menu_t m;
    lab_menu_init(&m, 0, 1u << 4);                        // A segurado ao ligar nao conta
    assert(lab_menu_update(&m, 1u << 4, 10) == LAB_NONE && m.view == LAB_SPLASH);
    for (int i = 0; i < 200; i++) lab_menu_update(&m, 0, 10);
    assert(m.view == LAB_CAROUSEL && m.block == 0);
    press(&m, 0); assert(m.block == 5);
    press(&m, 3); assert(m.block == 0);
    press(&m, 4); assert(m.view == LAB_ACTIVITY_LIST && m.row == 0);
    assert(press(&m, 4) == LAB_NONE);                     // bancada do bloco 1 nao abre
    for (int b = 0; b < 3; b++) assert(lab_menu_mode(b, lab_menu_rows(b) - 1) == 21 - b && lab_menu_bit(b, lab_menu_rows(b) - 1) == 24 + b);
    assert(press(&m, 9) == LAB_SAVE && m.done == 1);
    assert(press(&m, 9) == LAB_SAVE && m.done == 0);
    lab_menu_resume(&m, 4, 2);
    assert(press(&m, 4) == LAB_RUN && lab_menu_mode(4, 2) == 11);
    assert(lab_menu_mode(3, 0) == 4 && lab_menu_mode(5, 4) == 17);
    assert(lab_menu_bit(5, 4) == 23);
    lab_menu_init(&m, 0x7f | 3u << 24, 0); assert(m.block == 2);     // sugere o primeiro bloco incompleto
    srand(9);
    for (int i = 0; i < 40000; i++) {
        lab_menu_update(&m, (uint16_t)(rand() & rand() & 0x3ff), rand() % 100);
        assert(m.block >= 0 && m.block < 6 && m.row >= 0 && m.row < 5 && m.done < (1u << LAB_ACTIVITIES));
        if (i % 20 == 0) lab_menu_render(&m, &c);
    }
    for (int b = 0; b < 6; b++)                           // todas as telas, vazio e completo
        for (int full = 0; full < 2; full++) {
            lab_menu_init(&m, full ? (1u << LAB_ACTIVITIES) - 1 : 0, 0);
            m.view = LAB_CAROUSEL; m.block = b; lab_menu_render(&m, &c);
            for (int r = 0; r < lab_menu_rows(b); r++) { lab_menu_resume(&m, b, r); lab_menu_render(&m, &c); }
        }
    puts("lab: OK");
    return 0;
}
