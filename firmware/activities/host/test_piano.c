#include "act_piano.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
    int notes[10] = {262,294,330,349,392,440,494,523,587,659};
    static hol_canvas_t c; piano_t p; piano_init(&p);
    assert(piano_update(&p, 0, 33, notes) == 0);
    assert(piano_update(&p, 1u << 0, 33, notes) == 262);
    assert(piano_update(&p, (1u << 0) | (1u << 4), 33, notes) == 392); // mais nova vence
    assert(piano_update(&p, 1u << 0, 33, notes) == 262);               // volta a segurada
    assert(piano_update(&p, 0, 33, notes) == 0);                       // soltar silencia
    assert(!strcmp(piano_note_name(440), "LÁ") && !strcmp(piano_note_name(1000), "NOTA"));
    srand(7);
    for (int i = 0; i < 20000; i++) {   // entradas e frequencias aleatorias nos limites do protocolo
        for (int k = 0; k < 10; k++) notes[k] = 100 + rand() % 1901;
        int hz = piano_update(&p, (uint16_t)(rand() & rand() & 0x3ff), rand() % 80, notes);
        assert(hz == 0 || (hz >= 100 && hz <= 2000));
        assert(p.count >= 0 && p.count <= 10);
        if (i % 7 == 0) piano_render(&p, &c);
        for (int q = 0; q < HOL_W * HOL_H; q += 97) assert(c.px[q] < C_COUNT);
    }
    puts("piano: OK");
    return 0;
}
