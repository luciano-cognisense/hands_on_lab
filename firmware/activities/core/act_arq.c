#include "act_arq.h"
#include "hol_scene.h"
#include <stdio.h>
#include <string.h>
// controls.h: LEFT DOWN UP RIGHT A B SELECT START Y X
enum { K_LEFT = 0, K_DOWN, K_UP, K_RIGHT, K_A, K_B, K_SELECT, K_START };

static void copy(char *to, const char *from) { snprintf(to, ARQ_TEXT + 1, "%.64s", from ? from : ""); }
void arq_init(arq_t *a, int mode, const char *site, const char *draft, int sd_present, const char *sd_text) {
    memset(a, 0, sizeof(*a));
    a->mode = mode;
    a->sd_present = sd_present;
    copy(a->site, site);
    copy(a->draft, draft);
    copy(a->sd, sd_text);
}
void arq_set_site(arq_t *a, const char *site) {
    char next[ARQ_TEXT + 1];
    copy(next, site);
    if (!strcmp(next, a->site)) return;
    memcpy(a->site, next, sizeof(next));
    a->changed = 2500;
    a->received = 1;
}
void arq_saved(arq_t *a, int ok) { a->status = ok ? 1 : 2; a->changed = 2500; }
int arq_update(arq_t *a, uint16_t buttons, int dt) {
    uint16_t press = buttons & (uint16_t)~a->held;
    a->held = buttons;
    a->t_ms += (uint32_t)dt;
    if (a->changed > 0) a->changed -= dt;
    if (a->mode != 17 || (buttons & (1u << K_SELECT))) return 0;   // SELECT+START e a saida
#define HIT(k) (press & (1u << (k)))
    size_t n = strlen(a->draft);
    if (HIT(K_LEFT)) a->key = (a->key + ARQ_KEYS - 1) % ARQ_KEYS;
    else if (HIT(K_RIGHT)) a->key = (a->key + 1) % ARQ_KEYS;
    else if (HIT(K_UP)) a->key = (a->key + ARQ_KEYS - 9) % ARQ_KEYS;
    else if (HIT(K_DOWN)) a->key = (a->key + 9) % ARQ_KEYS;
    else if (HIT(K_A) && n < ARQ_TEXT) {
        a->draft[n] = a->key < 26 ? (char)('A' + a->key) : ' ';
        a->draft[n + 1] = 0;
        a->status = 0;
    } else if (HIT(K_B) && n) { a->draft[n - 1] = 0; a->status = 0; }
    else if (HIT(K_START)) return 1;
#undef HIT
    return 0;
}

// Quebra o texto em ate 'lines' linhas de 'cols' letras, de preferencia nos espacos.
static void wrap(hol_canvas_t *c, const char *s, int x, int y, int cols, int lines, int scale, int color) {
    for (int l = 0; l < lines && *s; l++) {
        int n = (int)strlen(s);
        if (n > cols) {
            n = cols;
            while (n > 0 && s[n] != ' ') n--;
            if (n == 0) n = cols;
        }
        char line[ARQ_TEXT + 1];
        snprintf(line, sizeof(line), "%.*s", n, s);
        gfx_text(c, x, y + l * 10 * scale, line, scale, color);
        s += n;
        while (*s == ' ') s++;
    }
}
static void flow(hol_canvas_t *c, int from, int to, uint32_t t, int color) {
    int span = to - from;
    for (int k = 0; k < 3; k++)
        gfx_rect(c, from + (int)((t / 18 + (uint32_t)(k * span / 3)) % (uint32_t)span), 47, 6, 6, color);
}
static void path(hol_canvas_t *c, const arq_t *a, const char *src, const char *role, const char *dst, const char *dst_role, int on) {
    const int wire[][2] = {{70, 50}, {252, 50}};
    scene_trace(c, wire, 2, C_AMBER1, C_AMBER2, on);
    if (on) { flow(c, 76, 122, a->t_ms, C_CYAN0); flow(c, 194, 240, a->t_ms, C_CYAN0); }
    scene_chip(c, 8, 68, src, role, on, C_AMBER2);
    scene_chip(c, 126, 68, "ESP32-S3", a->mode >= 16 ? "GRAVA" : "LÊ", on, C_CYAN2);
    scene_chip(c, 244, 68, dst, dst_role, on, C_AMBER2);
}
static void message(hol_canvas_t *c, const char *title, const char *text, int fresh) {
    if (fresh) gfx_round(c, 4, 78, 312, 90, 8, C_AMBER1);
    gfx_round(c, 6, 80, 308, 86, 6, C_PANEL);
    gfx_text(c, 16, 90, title, 1, C_MUTED);
    wrap(c, *text ? text : "(VAZIO)", 16, 110, 24, 3, 2, C_TEXT);
}
static void footer(hol_canvas_t *c, const char *a, const char *b, int color) {
    gfx_text_center(c, 160, 186, a, 1, C_TEXT);
    gfx_text_center(c, 160, 202, b, 1, color);
    gfx_text_center(c, 160, 226, "SELECT+START VOLTA AO MENU", 1, C_MUTED);
}
static void source_panel(hol_canvas_t *c, int x, const char *title, const char *text, int color) {
    gfx_round(c, x, 80, 150, 92, 6, C_PANEL);
    gfx_text_center(c, x + 75, 88, title, 1, color);
    wrap(c, text, x + 9, 104, 22, 6, 1, C_TEXT);
}
static void keyboard(hol_canvas_t *c, const arq_t *a) {
    gfx_round(c, 6, 74, 308, 62, 6, C_PANEL);
    wrap(c, a->draft, 16, 84, 24, 3, 2, C_TEXT);
    if (!a->draft[0]) gfx_text(c, 16, 84, "ESCREVA AQUI", 2, C_MUTED);
    for (int i = 0; i < ARQ_KEYS; i++) {
        int x = 7 + (i % 9) * 34, y = 141 + (i / 9) * 25, sel = i == a->key;
        gfx_round(c, x, y, 32, 23, 3, sel ? C_AMBER0 : C_CHIP);
        int ink = sel ? C_INK : C_TEXT;
        if (i < 26) {
            char letter[2] = {(char)('A' + i), 0};
            gfx_text_center(c, x + 16, y + 5, letter, 2, ink);
        } else {                                  // tecla de espaco
            gfx_rect(c, x + 7, y + 15, 18, 3, ink);
            gfx_rect(c, x + 7, y + 10, 3, 5, ink);
            gfx_rect(c, x + 22, y + 10, 3, 5, ink);
        }
    }
    gfx_text_center(c, 160, 219, "A ESCOLHE   B APAGA   START SALVA", 1, C_TEXT);
    const char *s = a->status == 1 ? "SALVO NA MEMÓRIA INTERNA!" : a->status == 2 ? "ERRO AO SALVAR" : "SELECT+START VOLTA AO MENU";
    gfx_text_center(c, 160, 231, s, 1, a->status == 1 ? C_GREEN : a->status == 2 ? C_RED : C_MUTED);
}
void arq_render(const arq_t *a, hol_canvas_t *c) {
    static const char *const title[5] = {"MEMÓRIA INTERNA", "CARTÃO SD", "DUAS ORIGENS", "DO SITE À PLACA", "DA PLACA AO SITE"};
    static const char *const code[5] = {"6.1", "6.2", "6.3", "6.4", "6.5"};
    int i = a->mode < 13 || a->mode > 17 ? 0 : a->mode - 13;
    scene_header(c, title[i], code[i]);
    switch (a->mode) {
    case 14:
        path(c, a, "CARTÃO SD", "ARQUIVO", "TELA", "MOSTRA", a->sd_present);
        if (a->sd_present) {
            message(c, "ARQUIVO TEST.TXT DO CARTÃO", a->sd[0] ? a->sd : "CARTÃO SEM O ARQUIVO TEST.TXT", 0);
            footer(c, "O CARTÃO FOI RECONHECIDO.", "ELE PODE SER RETIRADO E TROCADO.", C_GREEN);
        } else {
            message(c, "NENHUM CARTÃO", "SEM SD", 0);
            footer(c, "DESLIGUE ANTES DE COLOCAR O CARTÃO.", "O CONSOLE CONTINUA FUNCIONANDO.", C_AMBER0);
        }
        break;
    case 15: {
        const int w1[][2] = {{81, 66}, {81, 80}}, w2[][2] = {{239, 66}, {239, 80}};
        scene_trace(c, w1, 2, C_AMBER1, C_AMBER2, 1);
        scene_trace(c, w2, 2, C_AMBER1, C_AMBER2, a->sd_present);
        scene_chip(c, 47, 68, "FLASH", "NA PLACA", 1, C_CYAN2);
        scene_chip(c, 205, 68, "SD", "REMOVÍVEL", a->sd_present, C_AMBER2);
        source_panel(c, 6, "MEMÓRIA INTERNA", a->site, C_CYAN1);
        source_panel(c, 164, "CARTÃO SD", !a->sd_present ? "SEM SD" : a->sd[0] ? a->sd : "SEM TEST.TXT", C_AMBER0);
        footer(c, "TIRE O CARTÃO COM O CONSOLE DESLIGADO", "E LIGUE DE NOVO: O QUE CONTINUA?", C_AMBER0);
        break;
    }
    case 16:
        path(c, a, "SITE", "ENVIA", "FLASH", "GUARDA", a->changed > 0);
        message(c, a->received ? "CHEGOU PELO CABO USB!" : "ÚLTIMA MENSAGEM DO SITE", a->site, a->changed > 0);
        footer(c, "ESCREVA NO SITE E ENVIE.", "DEPOIS DESLIGUE E LIGUE: ELA FICA?", C_AMBER0);
        break;
    case 17:
        path(c, a, "BOTÕES", "ESCREVE", "FLASH", "GUARDA", a->status == 1 && a->changed > 0);
        keyboard(c, a);
        break;
    default:
        path(c, a, "FLASH", "GUARDA", "TELA", "MOSTRA", 1);
        message(c, "LIDO DA MEMÓRIA INTERNA", a->site, 0);
        footer(c, "DESLIGUE E LIGUE O CONSOLE.", "O TEXTO CONTINUA AQUI?", C_AMBER0);
    }
}
