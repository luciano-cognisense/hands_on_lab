// Previa no PC das atividades 5.1, 5.2 e 5.4. Quadros RGB24 em stdout; audio s16 mono 22050 em argv[1].
#include "act_som.h"
#include <assert.h>
#include <stdio.h>
static uint32_t pal[C_COUNT];
static const int notes[10] = {262,294,330,349,392,440,494,523,587,659};
static hol_canvas_t c;
static FILE *a;
static int phase;
static long written, frame;
static void out(int hz) {
    for (int i = 0; i < HOL_W * HOL_H; i++) {
        uint32_t v = pal[c.px[i]] & 0xf8fcf8;
        unsigned char rgb[3] = {v >> 16, v >> 8, v};
        fwrite(rgb, 1, 3, stdout);
    }
    frame++;
    for (long end = frame * 22050 / 30; written < end; written++) {
        int16_t v = 0;
        if (hz) { phase = (phase + hz) % 22050; v = phase < 11025 ? 1800 : -1800; }
        fwrite(&v, 2, 1, a);
    }
}
int main(int argc, char **argv) {
    hol_block_palette(5, pal);
    a = fopen(argc > 1 ? argv[1] : "audio.raw", "wb");
    assert(a);
    som_test_t t; test_init(&t);
    for (int f = 0; f < 90; f++) { int hz = test_update(&t, 0, 33); test_render(&t, &c); out(hz); }
    som_map_t m; map_init(&m, notes);
    static const int keys[] = {0, 2, 4, 7, 9, 5};
    for (int s = 0; s < 6; s++)
        for (int f = 0; f < 16; f++) {
            int hz = map_update(&m, (s && f < 5) || (!s && f > 8) ? (uint16_t)(1u << keys[s]) : 0, 33, notes);
            map_render(&m, &c); out(hz);
        }
    som_genius_t g; genius_init(&g, 1234);
    static const int key[4] = {4, 5, 9, 8};
    int wait = 0, round3 = 0;
    for (int f = 0; f < 420 && !round3; f++) {
        uint16_t b = 0;
        if (g.state == G_INPUT && ++wait > 14) {
            int a_ = g.seq[g.step];
            if (g.len == 3 && g.step == 1) a_ = (a_ + 1) % 4;   // um erro, para mostrar
            b = (uint16_t)(1u << key[a_]); wait = 0;
        }
        int hz = genius_update(&g, b, 33, notes); genius_render(&g, &c); out(hz);
        if (g.state == G_BAD && g.clock > 1100) round3 = 1;
    }
    fclose(a);
    return 0;
}
