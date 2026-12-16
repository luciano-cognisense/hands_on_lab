#include "act_som.h"
#include "hol_scene.h"
#include <stdio.h>
#include <string.h>
// Mesma ordem de controls.h: LEFT DOWN UP RIGHT A B SELECT START Y X
static const char *const LABEL[SOM_KEYS] = {"<", "_", "^", ">", "A", "B", "SE", "ST", "Y", "X"};

// ---- 5.1: dois sons de teste (440 e 660 Hz); o botao A repete ----
enum { T1_ON = 500, T1_OFF = 1100, T2_ON = 1300, T2_OFF = 1900 };
void test_init(som_test_t *s) { memset(s, 0, sizeof(*s)); }
static int test_hz(int clock) {
    if (clock >= T1_ON && clock < T1_OFF) return 440;
    if (clock >= T2_ON && clock < T2_OFF) return 660;
    return 0;
}
int test_update(som_test_t *s, uint16_t buttons, int dt) {
    uint16_t press = buttons & (uint16_t)~s->held;
    s->held = buttons;
    s->t_ms += (uint32_t)dt;
    if (s->clock < T2_OFF) s->clock += dt;
    else if (press & (1u << 4)) s->clock = 0;
    return test_hz(s->clock);
}
void test_render(const som_test_t *s, hol_canvas_t *c) {
    int hz = test_hz(s->clock), done = s->clock >= T2_OFF;
    scene_header(c, "TESTE DE SOM", "5.1");
    scene_chain(c, hz > 0, hz > 0, s->t_ms);
    scene_scope(c, hz, s->t_ms);
    if (hz) {
        char t[8];
        snprintf(t, sizeof(t), "%d", hz);
        gfx_text_center(c, 60, 96, t, 4, C_AMBER0);
        gfx_text_center(c, 60, 133, "HZ", 2, C_CYAN1);
    } else {
        gfx_text_center(c, 60, 106, done ? "FIM" : "OUÇA", 3, C_TEXT);
    }
    static const struct { const char *name, *value; int on, off; } step[2] = {
        {"1. MAIS GRAVE", "440 HZ", T1_ON, T1_OFF}, {"2. MAIS AGUDO", "660 HZ", T2_ON, T2_OFF}};
    for (int i = 0; i < 2; i++) {
        int x = 6 + i * 158, now = s->clock >= step[i].on && s->clock < step[i].off;
        int past = s->clock >= step[i].off;
        if (now) gfx_round(c, x - 2, 170, 154, 46, 7, C_AMBER1);
        gfx_round(c, x, 172, 150, 42, 6, C_PANEL);
        gfx_text_center(c, x + 75, 180, step[i].name, 1, now || past ? C_TEXT : C_MUTED);
        gfx_text_center(c, x + 75, 195, step[i].value, 2, now ? C_AMBER0 : past ? C_CYAN1 : C_MUTED);
    }
    gfx_text_center(c, 160, 225, done ? "APERTE A PARA OUVIR DE NOVO" : "O SOM SAI PELOS ALTO-FALANTES?", 1, C_TEXT);
}

// ---- 5.2: cada botao toca a nota configurada no site ----
void map_init(som_map_t *s, const int notes[SOM_KEYS]) {
    memset(s, 0, sizeof(*s));
    s->key = s->last_key = -1;
    memcpy(s->notes, notes, sizeof(s->notes));
}
int map_update(som_map_t *s, uint16_t buttons, int dt, const int notes[SOM_KEYS]) {
    uint16_t press = buttons & (uint16_t)~s->held;
    s->held = buttons;
    s->t_ms += (uint32_t)dt;
    memcpy(s->notes, notes, sizeof(s->notes));
    if (s->left > 0) s->left -= dt;
    if (s->left <= 0) { s->left = 0; s->key = -1; }
    for (int i = 0; i < SOM_KEYS; i++)
        if (press & (1u << i)) { s->key = s->last_key = i; s->left = 300; s->hz = notes[i]; break; }
    return s->key >= 0 ? s->hz : 0;
}
void map_render(const som_map_t *s, hol_canvas_t *c) {
    int on = s->key >= 0;
    scene_header(c, "UM SOM POR BOTÃO", "5.2");
    scene_chain(c, on, on, s->t_ms);
    scene_scope(c, on ? s->hz : 0, s->t_ms);
    if (s->last_key < 0) {
        gfx_text_center(c, 60, 100, "APERTE", 2, C_TEXT);
        gfx_text_center(c, 60, 122, "UM BOTÃO", 1, C_MUTED);
    } else {
        char t[8];
        snprintf(t, sizeof(t), "%d", s->hz);
        gfx_text_center(c, 60, 92, t, 4, on ? C_AMBER0 : C_MUTED);
        gfx_text_center(c, 60, 126, "HZ", 1, C_CYAN1);
        gfx_text_center(c, 60, 142, s->hz < 350 ? "GRAVE" : s->hz < 600 ? "MÉDIO" : "AGUDO", 2, C_TEXT);
    }
    gfx_text(c, 8, 167, "FREQUÊNCIA DE CADA BOTÃO", 1, C_MUTED);
    int top = 100;                       // barras proporcionais a maior frequencia
    for (int i = 0; i < SOM_KEYS; i++)
        if (s->notes[i] > top) top = s->notes[i];
    for (int i = 0; i < SOM_KEYS; i++) {
        int x = 5 + i * 31, hz = s->notes[i] < 100 ? 100 : s->notes[i] > 2000 ? 2000 : s->notes[i];
        int h = hz > top ? 46 : hz * 46 / top, sel = s->key == i;
        if (sel) gfx_round(c, x - 1, 220 - h - 3, 31, h + 6, 4, C_AMBER2);
        gfx_round(c, x + 2, 220 - h, 25, h, 3, sel ? C_AMBER0 : s->last_key == i ? C_CYAN1 : C_CYAN2);
        gfx_disc(c, x + 14, 230, 8, sel ? C_AMBER1 : C_INK);
        gfx_text_center(c, x + 15, 227, LABEL[i], 1, sel ? C_INK : C_TEXT);
    }
}

// ---- 5.4: Genius ----
static const int PAD_KEY[4] = {4, 5, 9, 8};                 // A, B, X, Y
static const int PAD_X[4] = {284, 222, 222, 160};
static const int PAD_Y[4] = {132, 194, 70, 132};
static const int PAD_ON[4] = {C_RED, C_GREEN, C_BLUE, C_YELLOW};
static const int PAD_OFF[4] = {C_RED_D, C_GREEN_D, C_BLUE_D, C_YELLOW_D};
enum { G_INTRO_MS = 900, G_STEP_MS = 500, G_NOTE_MS = 350, G_FLASH_MS = 250, G_GOOD_MS = 900, G_BAD_MS = 1300 };

static void go(som_genius_t *s, genius_state_t st) { s->state = st; s->clock = 0; }
void genius_init(som_genius_t *s, uint32_t seed) {
    memset(s, 0, sizeof(*s));
    for (int i = 0; i < GENIUS_MAX; i++) {
        seed = seed * 1664525u + 1013904223u;
        s->seq[i] = (uint8_t)(seed >> 30);
    }
    s->len = 1;
    s->pad = -1;
}
// Pad aceso neste instante (-1 = nenhum).
static int lit_pad(const som_genius_t *s) {
    if (s->state == G_PLAY) return s->clock % G_STEP_MS < G_NOTE_MS ? s->seq[s->clock / G_STEP_MS] : -1;
    return s->flash > 0 ? s->pad : -1;
}
int genius_update(som_genius_t *s, uint16_t buttons, int dt, const int notes[SOM_KEYS]) {
    uint16_t press = buttons & (uint16_t)~s->held;
    s->held = buttons;
    s->t_ms += (uint32_t)dt;
    s->clock += dt;
    if (s->flash > 0) s->flash -= dt;
    switch (s->state) {
    case G_INTRO:
        if (s->clock >= G_INTRO_MS) go(s, G_PLAY);
        break;
    case G_PLAY:
        if (s->clock >= s->len * G_STEP_MS) { go(s, G_INPUT); s->step = 0; }
        break;
    case G_INPUT:
        for (int a = 0; a < 4; a++) {
            if (!(press & (1u << PAD_KEY[a]))) continue;
            s->pad = a;
            s->flash = G_FLASH_MS;
            s->wrong = a != s->seq[s->step];
            if (s->wrong || ++s->step == s->len) go(s, G_WAIT);
            break;
        }
        break;
    case G_WAIT:
        if (s->clock >= G_FLASH_MS + 100) go(s, s->wrong ? G_BAD : G_GOOD);
        break;
    case G_GOOD:
        if (s->clock >= G_GOOD_MS) { s->len = s->len < GENIUS_MAX ? s->len + 1 : 1; s->step = 0; go(s, G_INTRO); }
        break;
    case G_BAD:
        if (s->clock >= G_BAD_MS) { s->len = 1; s->step = 0; go(s, G_INTRO); }
        break;
    }
    int lit = lit_pad(s);
    return lit >= 0 ? notes[PAD_KEY[lit]] : 0;
}
void genius_render(const som_genius_t *s, hol_canvas_t *c) {
    int lit = lit_pad(s);
    scene_header(c, "GENIUS", "5.4");
    // ligacoes da placa ate os quatro botoes
    for (int a = 0; a < 4; a++) {
        const int w[][2] = {{222, 132}, {PAD_X[a], PAD_Y[a]}};
        scene_trace(c, w, 2, PAD_ON[a], PAD_OFF[a], lit == a);
    }
    gfx_round(c, 204, 116, 36, 32, 3, C_CHIP);
    gfx_text_center(c, 222, 129, "ESP32", 1, C_TEXT);
    for (int a = 0; a < 4; a++) {
        int on = lit == a, x = PAD_X[a], y = PAD_Y[a];
        if (on) gfx_disc(c, x, y, 34, PAD_OFF[a]);
        gfx_disc(c, x, y, on ? 30 : 28, on ? PAD_ON[a] : PAD_OFF[a]);
        if (on) gfx_disc(c, x - 9, y - 10, 5, C_TEXT);
        gfx_text_center(c, x + 1, y - 9, LABEL[PAD_KEY[a]], 3, on ? C_INK : PAD_ON[a]);
    }
    gfx_round(c, 6, 32, 112, 200, 6, C_PANEL);
    char t[8];
    snprintf(t, sizeof(t), "%d", s->len);
    gfx_text_center(c, 62, 44, "RODADA", 2, C_MUTED);
    gfx_text_center(c, 62, 66, t, 5, C_TEXT);
    const char *l1 = "PRESTE", *l2 = "ATENÇÃO";
    int color = C_TEXT;
    if (s->state == G_PLAY) { l1 = "OUÇA E"; l2 = "OLHE"; color = C_CYAN1; }
    else if (s->state == G_INPUT || s->state == G_WAIT) { l1 = "SUA"; l2 = "VEZ!"; color = C_AMBER0; }
    else if (s->state == G_GOOD) { l1 = "CERTO!"; l2 = "MAIS UM"; color = C_GREEN; }
    else if (s->state == G_BAD) { l1 = "OPS!"; l2 = "DE NOVO"; color = C_RED; }
    gfx_text_center(c, 62, 118, l1, 2, color);
    gfx_text_center(c, 62, 140, l2, 2, color);
    // um ponto por passo da sequencia; acende conforme toca ou conforme o acerto
    int done = s->state == G_PLAY ? s->clock / G_STEP_MS + 1
             : s->state == G_INPUT || s->state == G_WAIT ? s->step
             : s->state == G_GOOD ? s->len : 0;
    for (int i = 0; i < s->len; i++) {
        int x = 26 + (i % 4) * 24, y = 170 + (i / 4) * 17;
        gfx_disc(c, x, y, 6, i < done ? (s->state == G_GOOD ? C_GREEN : C_AMBER0) : C_PAD);
    }
}
