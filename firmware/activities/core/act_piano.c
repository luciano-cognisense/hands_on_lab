#include "act_piano.h"
#include <stdio.h>
#include <string.h>
// Mesma ordem de controls.h: LEFT DOWN UP RIGHT A B SELECT START Y X
static const char *const LABEL[PIANO_KEYS] = {"<", "_", "^", ">", "A", "B", "SE", "ST", "Y", "X"};
void piano_init(piano_t *p) { memset(p, 0, sizeof(*p)); p->key = p->last_key = -1; }
const char *piano_note_name(int hz) {
    static const struct { int hz; const char *name; } T[] = {
        {262, "DÓ"}, {294, "RÉ"}, {330, "MI"}, {349, "FÁ"}, {392, "SOL"},
        {440, "LÁ"}, {494, "SI"}, {523, "DÓ"}, {587, "RÉ"}, {659, "MI"}};
    for (int i = 0; i < 10; i++) {
        int d = hz - T[i].hz;
        if (d < 0) d = -d;
        if (d * 100 <= T[i].hz) return T[i].name;
    }
    return "NOTA";
}
int piano_update(piano_t *p, uint16_t buttons, int dt, const int notes[PIANO_KEYS]) {
    p->t_ms += (uint32_t)dt;
    for (int i = 0; i < PIANO_KEYS; i++) {
        int now = (buttons >> i) & 1, before = (p->held >> i) & 1;
        if (now && !before && p->count < PIANO_KEYS) p->order[p->count++] = (uint8_t)i;
        if (!now && before)
            for (int k = 0; k < p->count; k++)
                if (p->order[k] == i) {
                    memmove(&p->order[k], &p->order[k + 1], (size_t)(p->count - k - 1));
                    p->count--;
                    break;
                }
    }
    p->held = buttons;
    p->key = p->count ? p->order[p->count - 1] : -1;
    if (p->key >= 0) { p->last_key = p->key; }
    if (p->last_key >= 0) p->hz = notes[p->last_key];
    for (int i = 0; i < PIANO_KEYS; i++) {
        if ((buttons >> i) & 1) p->glow[i] = 255;
        else if ((p->glow[i] -= dt) < 0) p->glow[i] = 0;
    }
    if (p->key >= 0) p->energy = 255;
    else if ((p->energy -= dt) < 0) p->energy = 0;
    return p->key >= 0 ? p->hz : 0;
}

static int key_x(int i) { return 5 + i * 31; }

static void trace(hol_canvas_t *c, const int (*pt)[2], int n, int core, int halo, int lit) {
    if (lit) for (int i = 0; i + 1 < n; i++) gfx_line(c, pt[i][0], pt[i][1], pt[i + 1][0], pt[i + 1][1], 7, halo);
    for (int i = 0; i + 1 < n; i++) gfx_line(c, pt[i][0], pt[i][1], pt[i + 1][0], pt[i + 1][1], 3, lit ? core : C_PAD);
}
static void chip(hol_canvas_t *c, int x, int w, const char *name, const char *role, int lit, int accent) {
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
static void speaker(hol_canvas_t *c, const piano_t *p) {
    int on = p->key >= 0, pump = on ? (int)((p->t_ms / 60) & 1) * 2 : 0;
    gfx_rect(c, 272, 43, 8, 14, C_PIN);
    for (int i = 0; i < 9 + pump; i++) gfx_rect(c, 280 + i, 43 - i, 1, 14 + 2 * i, C_TEXT);
    if (!on) return;
    for (int w = 0; w < 3; w++) {        // ondas que se afastam
        int ph = (int)((p->t_ms / 14 + (uint32_t)w * 8) % 24), x = 292 + ph, h = 6 + ph / 2;
        int col = ph < 10 ? C_AMBER0 : ph < 18 ? C_AMBER1 : C_AMBER2;
        gfx_line(c, x, 50 - h, x + 3, 50, 2, col);
        gfx_line(c, x + 3, 50, x, 50 + h, 2, col);
    }
}
static void scope(hol_canvas_t *c, const piano_t *p) {
    gfx_round(c, 6, 82, 308, 80, 6, C_PANEL);
    for (int x = 118; x <= 306; x += 19) gfx_rect(c, x, 88, 1, 62, C_GRID);
    gfx_rect(c, 114, 119, 194, 1, C_GRID);
    if (p->last_key < 0) {
        gfx_text_center(c, 60, 100, "APERTE", 2, C_TEXT);
        gfx_text_center(c, 60, 122, "UM BOTÃO", 1, C_MUTED);
    } else {
        char hz[16];
        gfx_text_center(c, 60, 96, piano_note_name(p->hz), 4, p->key >= 0 ? C_AMBER0 : C_MUTED);
        snprintf(hz, sizeof(hz), "%d HZ", p->hz);
        gfx_text_center(c, 60, 133, hz, 2, C_CYAN1);
    }
    gfx_text(c, 114, 153, "ONDA EM 10 MILISSEGUNDOS", 1, C_MUTED);
    if (p->key < 0) { gfx_rect(c, 114, 118, 194, 3, C_PAD); return; }
    // Onda quadrada, como a que o firmware envia: 190 px = 10 ms.
    int px = 114, py = 0;
    uint32_t scroll = p->t_ms / 25;
    for (int x = 0; x <= 190; x++) {
        uint32_t phase = ((uint32_t)(x + (int)scroll) * (uint32_t)p->hz) % 19000u;
        int y = phase < 9500 ? 96 : 142;
        if (x && y != py) gfx_line(c, px, py, px, y, 3, C_CYAN1);
        gfx_rect(c, 114 + x, y - 3, 2, 7, C_CYAN2);
        gfx_rect(c, 114 + x, y - 1, 2, 3, C_CYAN0);
        px = 114 + x; py = y;
    }
}
static void keyboard(hol_canvas_t *c, const piano_t *p) {
    for (int i = 0; i < PIANO_KEYS; i++) {
        int x = key_x(i), down = (p->held >> i) & 1, y = down ? 181 : 178;
        if (p->glow[i] > 0) gfx_round(c, x - 2, y - 3, 33, 62, 6, p->glow[i] > 150 ? C_AMBER1 : C_AMBER2);
        gfx_round(c, x, y - 1, 29, 58, 4, down ? C_AMBER0 : C_KEY);
        if (!down) gfx_rect(c, x + 2, y + 52, 25, 3, C_KEYSHADE);
        gfx_disc(c, x + 14, y + 40, 9, C_INK);
        gfx_text_center(c, x + 15, y + 37, LABEL[i], 1, C_TEXT);
    }
}
void piano_render(const piano_t *p, hol_canvas_t *c) {
    static const char *const names[PIANO_KEYS] = {"DÓ","RÉ","MI","FÁ","SOL","LÁ","SI","DÓ","RÉ","MI"};
    background(c);
    gfx_rect(c, 0, 0, HOL_W, 22, C_PANEL);
    gfx_text(c, 8, 5, "PIANO DE DEZ TECLAS", 2, C_TEXT);
    gfx_text(c, 278, 5, "5.3", 2, C_AMBER1);
    int lit = p->energy > 0;
    const int wire[][2] = {{62, 50}, {272, 50}};
    trace(c, wire, 2, C_AMBER1, C_AMBER2, lit);
    if (p->key >= 0) {
        // dados digitais (quadrados) ate o conversor; sinal continuo (discos) depois
        for (int x = 72; x < 110; x += 12) { int q = 72 + (int)((x - 72 + p->t_ms / 20) % 36); gfx_rect(c, q, 47, 6, 6, C_CYAN0); }
        for (int k = 0; k < 2; k++) gfx_disc(c, 176 + (int)((p->t_ms / 20 + (uint32_t)k * 9) % 18), 50, 3, C_AMBER0);
        for (int k = 0; k < 2; k++) gfx_disc(c, 254 + (int)((p->t_ms / 20 + (uint32_t)k * 9) % 18), 50, 3, C_AMBER0);
    }
    chip(c, 8, 60, "ESP32-S3", "DIGITAL", lit, C_CYAN2);
    chip(c, 112, 60, "PCM5102A", "CONVERTE", lit, C_AMBER2);
    chip(c, 192, 60, "PAM8403", "AMPLIFICA", lit, C_AMBER2);
    speaker(c, p);
    scope(c, p);
    // trilha da tecla que soa ate a tela da onda
    if (p->key >= 0) {
        int x = key_x(p->key) + 14;
        const int up[][2] = {{x, 176}, {x, 169}, {38, 169}, {38, 162}};
        trace(c, up, 4, C_AMBER1, C_AMBER2, 1);
        gfx_line(c, 20, 82, 20, 68, 3, C_AMBER1);
    }
    keyboard(c, p);
    for (int i = 0; i < PIANO_KEYS; i++)
        gfx_text_center(c, key_x(i) + 15, ((p->held >> i) & 1) ? 190 : 187, names[i], 1, C_INK);
}
