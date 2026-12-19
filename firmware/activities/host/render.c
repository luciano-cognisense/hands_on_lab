// Previa no PC: roda o mesmo nucleo do console com uma sequencia de botoes.
// Saida: quadros RGB24 em stdout; audio (s16 mono 22050) no arquivo argv[1].
#include "act_piano.h"
#include <stdio.h>
static uint32_t pal[C_COUNT];
#include <assert.h>
int main(int argc, char **argv) {
    hol_block_palette(5, pal);
    static const int notes[10] = {262,294,330,349,392,440,494,523,587,659};
    static const int song[] = {-1,-1, 0,1,2,0,-1, 0,1,2,0,-1, 2,3,4,-1,-1, 2,3,4,-1,-1, 4,5,4,3,2,0,-1, 7,8,9,-1,-1};
    static hol_canvas_t c; static piano_t p;
    piano_init(&p);
    FILE *a = fopen(argc > 1 ? argv[1] : "audio.raw", "wb");
    assert(a);
    int phase = 0; long written = 0, frame = 0;
    for (unsigned s = 0; s < sizeof(song) / sizeof(song[0]); s++)
        for (int f = 0; f < 10; f++, frame++) {
            uint16_t b = (song[s] >= 0 && f < 8) ? (uint16_t)(1u << song[s]) : 0;
            int hz = piano_update(&p, b, 33, notes);
            piano_render(&p, &c);
            for (int i = 0; i < HOL_W * HOL_H; i++) {
                uint32_t v = pal[c.px[i]] & 0xf8fcf8;
                unsigned char rgb[3] = {v >> 16, v >> 8, v};
                fwrite(rgb, 1, 3, stdout);
            }
            for (long end = (frame + 1) * 22050 / 30; written < end; written++) {
                int16_t v = 0;
                if (hz) { phase = (phase + hz) % 22050; v = phase < 11025 ? 1800 : -1800; }
                fwrite(&v, 2, 1, a);
            }
        }
    fclose(a);
    return 0;
}
