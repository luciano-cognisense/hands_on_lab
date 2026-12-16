#include "hol_scene.h"
void scene_trace(hol_canvas_t *c, const int (*pt)[2], int n, int core, int halo, int lit) {
    if (lit) for (int i = 0; i + 1 < n; i++) gfx_line(c, pt[i][0], pt[i][1], pt[i + 1][0], pt[i + 1][1], 7, halo);
    for (int i = 0; i + 1 < n; i++) gfx_line(c, pt[i][0], pt[i][1], pt[i + 1][0], pt[i + 1][1], 3, lit ? core : C_PAD);
}
void scene_chip(hol_canvas_t *c, int x, int w, const char *name, const char *role, int lit, int accent) {
    for (int i = 0; i < 4; i++) {
        gfx_rect(c, x + 7 + i * ((w - 18) / 3), 30, 4, 4, C_PIN);
        gfx_rect(c, x + 7 + i * ((w - 18) / 3), 66, 4, 4, C_PIN);
    }
    if (lit) gfx_round(c, x - 2, 32, w + 4, 36, 5, accent);
    gfx_round(c, x, 34, w, 32, 3, C_CHIP);
    gfx_text_center(c, x + w / 2, 41, name, 1, C_TEXT);
    gfx_text_center(c, x + w / 2, 54, role, 1, C_MUTED);
}
static void background(hol_canvas_t *c) {
    gfx_rect(c, 0, 0, HOL_W, HOL_H, C_BG);
    uint32_t r = 12345;
    for (int i = 0; i < 46; i++) {       // trilhas decorativas fixas
        r = r * 1103515245u + 12345u;
        int x = (int)((r >> 8) % 40) * 8, y = 24 + (int)((r >> 16) % 17) * 8, len = 12 + (int)(r % 3) * 8;
        gfx_line(c, x, y, x + len, y, 1, C_TRACE);
        gfx_line(c, x + len, y, x + len + 7, y + 7, 1, C_TRACE);
        gfx_disc(c, x, y, 2, C_PAD);
    }
}
static void speaker(hol_canvas_t *c, int on, uint32_t t) {
    int pump = on ? (int)((t / 60) & 1) * 2 : 0;
    gfx_rect(c, 272, 43, 8, 14, C_PIN);
    for (int i = 0; i < 9 + pump; i++) gfx_rect(c, 280 + i, 43 - i, 1, 14 + 2 * i, C_TEXT);
    if (!on) return;
    for (int w = 0; w < 3; w++) {        // ondas que se afastam
        int ph = (int)((t / 14 + (uint32_t)w * 8) % 24), x = 292 + ph, h = 6 + ph / 2;
        int col = ph < 10 ? C_AMBER0 : ph < 18 ? C_AMBER1 : C_AMBER2;
        gfx_line(c, x, 50 - h, x + 3, 50, 2, col);
        gfx_line(c, x + 3, 50, x, 50 + h, 2, col);
    }
}
void scene_header(hol_canvas_t *c, const char *title, const char *code) {
    background(c);
    gfx_rect(c, 0, 0, HOL_W, 22, C_BASE);
    gfx_text(c, 8, 6, title, 2, C_ON_BASE);
    gfx_text(c, 278, 6, code, 2, C_ON_BASE);
}
void scene_chain(hol_canvas_t *c, int lit, int playing, uint32_t t) {
    const int wire[][2] = {{62, 50}, {272, 50}};
    scene_trace(c, wire, 2, C_AMBER1, C_AMBER2, lit);
    if (playing) {
        // dados digitais (quadrados) ate o conversor; sinal continuo (discos) depois
        for (int x = 72; x < 110; x += 12) { int q = 72 + (int)((x - 72 + t / 20) % 36); gfx_rect(c, q, 47, 6, 6, C_CYAN0); }
        for (int k = 0; k < 2; k++) gfx_disc(c, 176 + (int)((t / 20 + (uint32_t)k * 9) % 18), 50, 3, C_AMBER0);
        for (int k = 0; k < 2; k++) gfx_disc(c, 254 + (int)((t / 20 + (uint32_t)k * 9) % 18), 50, 3, C_AMBER0);
    }
    scene_chip(c, 8, 60, "ESP32-S3", "DIGITAL", lit, C_CYAN2);
    scene_chip(c, 112, 60, "PCM5102A", "CONVERTE", lit, C_AMBER2);
    scene_chip(c, 192, 60, "PAM8403", "AMPLIFICA", lit, C_AMBER2);
    speaker(c, playing, t);
}
void scene_scope(hol_canvas_t *c, int hz, uint32_t t) {
    gfx_round(c, 6, 82, 308, 80, 6, C_PANEL);
    for (int x = 118; x <= 306; x += 19) gfx_rect(c, x, 88, 1, 62, C_GRID);
    gfx_rect(c, 114, 119, 194, 1, C_GRID);
    gfx_text(c, 114, 153, "ONDA EM 10 MILISSEGUNDOS", 1, C_MUTED);
    if (hz <= 0) { gfx_rect(c, 114, 118, 194, 3, C_PAD); return; }
    // Onda quadrada, como a que o firmware envia: 190 px = 10 ms.
    int px = 114, py = 0;
    uint32_t scroll = t / 25;
    for (int x = 0; x <= 190; x++) {
        uint32_t phase = ((uint32_t)(x + (int)scroll) * (uint32_t)hz) % 19000u;
        int y = phase < 9500 ? 96 : 142;
        if (x && y != py) gfx_line(c, px, py, px, y, 3, C_CYAN1);
        gfx_rect(c, 114 + x, y - 3, 2, 7, C_CYAN2);
        gfx_rect(c, 114 + x, y - 1, 2, 3, C_CYAN0);
        px = 114 + x; py = y;
    }
}
