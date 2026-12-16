#include "act_piano.h"
#include "hol_scene.h"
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
    scene_header(c, "PIANO DE DEZ TECLAS", "5.3");
    scene_chain(c, p->energy > 0, p->key >= 0, p->t_ms);
    scene_scope(c, p->key >= 0 ? p->hz : 0, p->t_ms);
    if (p->last_key < 0) {
        gfx_text_center(c, 60, 100, "APERTE", 2, C_TEXT);
        gfx_text_center(c, 60, 122, "UM BOTÃO", 1, C_MUTED);
    } else {
        char hz[16];
        gfx_text_center(c, 60, 96, piano_note_name(p->hz), 4, p->key >= 0 ? C_AMBER0 : C_MUTED);
        snprintf(hz, sizeof(hz), "%d HZ", p->hz);
        gfx_text_center(c, 60, 133, hz, 2, C_CYAN1);
    }
    // trilha da tecla que soa ate a tela da onda
    if (p->key >= 0) {
        int x = key_x(p->key) + 14;
        const int up[][2] = {{x, 176}, {x, 169}, {38, 169}, {38, 162}};
        scene_trace(c, up, 4, C_AMBER1, C_AMBER2, 1);
        gfx_line(c, 20, 82, 20, 68, 3, C_AMBER1);
    }
    keyboard(c, p);
    for (int i = 0; i < PIANO_KEYS; i++)
        gfx_text_center(c, key_x(i) + 15, ((p->held >> i) & 1) ? 190 : 187, names[i], 1, C_INK);
}
