#include "act_vivo.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static hol_canvas_t c;
static void press(vivo_t *v, int k) { vivo_update(v, (uint16_t)(1u << k), 20); vivo_update(v, 0, 20); }
int main(void) {
    vivo_t v;
    vivo_init(&v, VIVO_CONTROLS);
    for (int i = 0; i < 13; i++) v.colors[i] = 0x100000 + i;
    assert(vivo_led_rgb(&v) == 0);
    vivo_update(&v, 1u << 4, 10); assert(v.last == 4 && vivo_led_rgb(&v) == 0x100004);
    vivo_update(&v, 1u << 4 | 1u << 5, 10); assert(v.last == 10);
    vivo_update(&v, 1u << 6 | 1u << 1, 10); assert(v.last == 12);
    for (int i = 0; i < 10; i++) press(&v, i);
    assert(vivo_done(&v));
    vivo_init(&v, VIVO_BRAIN);
    vivo_update(&v, 0, 100); assert(vivo_led_on(&v));
    vivo_update(&v, 0, 100); assert(!vivo_led_on(&v));
    assert(!vivo_done(&v)); press(&v, 4); assert(v.cycle < 100);
    vivo_update(&v, 0, 4000); assert(vivo_done(&v));
    vivo_init(&v, VIVO_ENERGY); assert(!vivo_done(&v));
    press(&v, 4); assert(v.open);
    for (int i = 0; i < 4; i++) press(&v, 3);
    assert(vivo_done(&v));
    srand(3);
    for (int m = VIVO_CONTROLS; m <= VIVO_ENERGY; m++) {
        vivo_init(&v, m); v.bat_mv = 3920;
        for (int i = 0; i < 3000; i++) {
            vivo_update(&v, (uint16_t)(rand() & rand() & 0x3ff), rand() % 200);
            if (i % 10 == 0) vivo_render(&v, &c);
        }
    }
    puts("vivo: OK");
}
