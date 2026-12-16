#include "act_som.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static const int notes[10] = {262,294,330,349,392,440,494,523,587,659};
static const int key[4] = {4, 5, 9, 8};
static int run(som_genius_t *g, int ms) { int hz = 0; for (int t = 0; t < ms; t += 10) hz = genius_update(g, 0, 10, notes); return hz; }
static void until(som_genius_t *g, genius_state_t st) { for (int i = 0; i < 3000 && g->state != st; i++) genius_update(g, 0, 10, notes); assert(g->state == st); }
int main(void) {
    static hol_canvas_t c;
    som_test_t t; test_init(&t);
    int seen440 = 0, seen660 = 0, hz = 0;
    for (int i = 0; i < 300; i++) { hz = test_update(&t, 0, 10); seen440 += hz == 440; seen660 += hz == 660; }
    assert(seen440 >= 55 && seen660 >= 55 && hz == 0);
    test_update(&t, 1u << 4, 10);                       // A repete
    for (int i = 0; i < 60; i++) hz = test_update(&t, 0, 10);
    assert(hz == 440);

    som_map_t m; map_init(&m, notes);
    assert(map_update(&m, 0, 33, notes) == 0);
    assert(map_update(&m, 1u << 9, 33, notes) == 659);
    for (int i = 0; i < 20; i++) hz = map_update(&m, 1u << 9, 33, notes);
    assert(hz == 0);                                    // toque curto, mesmo segurando

    som_genius_t g; genius_init(&g, 1234);
    for (int round = 1; round <= 16; round++) {         // acerta tudo ate o fim
        until(&g, G_INPUT);
        assert(g.len == round);
        for (int i = 0; i < round; i++) {
            assert(genius_update(&g, (uint16_t)(1u << key[g.seq[i]]), 10, notes) == notes[key[g.seq[i]]]);
            run(&g, 20);
        }
        until(&g, G_GOOD);
        genius_render(&g, &c);
    }
    until(&g, G_INPUT);
    assert(g.len == 1);                                 // recomeca depois de 16
    genius_update(&g, (uint16_t)(1u << key[(g.seq[0] + 1) % 4]), 10, notes);
    until(&g, G_BAD);
    until(&g, G_INPUT);
    assert(g.len == 1 && g.step == 0);

    srand(3);
    for (int i = 0; i < 30000; i++) {                   // entradas aleatorias
        uint16_t b = (uint16_t)(rand() & rand() & 0x3ff);
        int dt = rand() % 80;
        hz = genius_update(&g, b, dt, notes); assert(hz == 0 || (hz >= 100 && hz <= 2000));
        assert(g.len >= 1 && g.len <= 16 && g.step >= 0 && g.step <= g.len);
        map_update(&m, b, dt, notes); test_update(&t, b, dt);
        if (i % 11 == 0) { genius_render(&g, &c); map_render(&m, &c); test_render(&t, &c); }
    }
    puts("som: OK");
    return 0;
}
