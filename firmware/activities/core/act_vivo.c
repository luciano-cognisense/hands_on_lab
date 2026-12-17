#include "act_vivo.h"
#include "hol_scene.h"
#include <stdio.h>
#include <string.h>
// controls.h: LEFT DOWN UP RIGHT A B SELECT START Y X
enum { K_LEFT = 0, K_DOWN, K_UP, K_RIGHT, K_A, K_B, K_SELECT, K_START, K_Y, K_X };
#define BIT(k) (1u << (k))
#define WELCOME 900                      // 3 piscadas de 150 ms, como no boot
static const char *const NAME[13] = {"ESQUERDA", "BAIXO", "CIMA", "DIREITA", "A", "B", "SELECT", "START", "Y", "X",
    "A + B", "SELECT + CIMA", "SELECT + BAIXO"};
static const int GPIO[VIVO_BUTTONS] = {4, 6, 7, 21, 14, 15, 16, 17, 18, 8};   // controls.c

void vivo_init(vivo_t *v, int mode) {
    memset(v, 0, sizeof(*v));
    v->mode = mode;
    v->last = -1;
    v->on_ms = v->off_ms = 500;
    v->led_rgb = 0x26c8af;
    if (mode == VIVO_ENERGY) v->seen = 1;
}
static int combo(uint16_t h) {
    if ((h & BIT(K_SELECT)) && (h & BIT(K_UP))) return 11;
    if ((h & BIT(K_SELECT)) && (h & BIT(K_DOWN))) return 12;
    if ((h & BIT(K_A)) && (h & BIT(K_B))) return 10;
    return -1;
}
void vivo_update(vivo_t *v, uint16_t buttons, int dt) {
    uint16_t press = buttons & (uint16_t)~v->held;
    v->held = buttons;
    v->t_ms += (uint32_t)dt;
    v->cycle += (uint32_t)dt;
    if (v->mode == VIVO_CONTROLS) {
        v->seen |= buttons & 0x3ff;
        int c = combo(buttons);
        if (c >= 0) v->last = c;                        // a combinacao tem prioridade
        else if (press) for (int i = 0; i < VIVO_BUTTONS; i++) if (press & BIT(i)) { v->last = i; break; }
        return;
    }
    if (buttons & BIT(K_SELECT)) return;                // SELECT+START e a saida
    if (v->mode == VIVO_BRAIN) {
        if (press & BIT(K_A)) { v->cycle = 0; v->restarts++; }
    } else {
        int side = press & BIT(K_RIGHT) ? 1 : press & BIT(K_LEFT) ? -1 : 0;
        if (side) { v->step = (v->step + VIVO_STEPS + side) % VIVO_STEPS; v->seen |= (uint16_t)BIT(v->step); }
        if (press & BIT(K_A)) v->open = !v->open;
    }
}
int vivo_led_on(const vivo_t *v) {
    if (v->mode == VIVO_CONTROLS) return (v->held & 0x3ff) != 0;
    if (v->cycle < WELCOME) return (v->cycle % 300) < 150;
    int period = v->on_ms + v->off_ms;
    return period > 0 && (int)((v->cycle - WELCOME) % (uint32_t)period) < v->on_ms;
}
uint32_t vivo_led_rgb(const vivo_t *v) {
    if (!vivo_led_on(v)) return 0;
    if (v->mode != VIVO_CONTROLS) return v->led_rgb;
    return v->last >= 0 ? v->colors[v->last] : 0;
}
int vivo_done(const vivo_t *v) {
    if (v->mode == VIVO_CONTROLS) return v->seen == 0x3ff;
    if (v->mode == VIVO_BRAIN) return v->restarts > 0 && v->cycle > 3000;
    return v->seen == (1 << VIVO_STEPS) - 1;
}

static void virtual_led(const vivo_t *v, hol_canvas_t *c, int x, int y) {
    int on = vivo_led_rgb(v) != 0;
    if (on) gfx_disc(c, x, y, 24, C_LED_DIM);
    gfx_round(c, x - 15, y - 15, 30, 30, 4, C_TEXT);
    gfx_disc(c, x, y, 11, on ? C_LED : C_CHIP);
}

// Controles ---------------------------------------------------------------
static void key(const vivo_t *v, hol_canvas_t *c, int k, int x, int y, const char *label) {
    int on = (v->held >> k) & 1;
    gfx_disc(c, x, y, 13, on ? C_AMBER0 : C_CHIP);
    gfx_text_center(c, x, y - 3, label, 1, on ? C_INK : C_TEXT);
}
static void controls(const vivo_t *v, hol_canvas_t *c) {
    gfx_round(c, 6, 28, 308, 122, 22, C_PANEL);
    key(v, c, K_UP, 58, 56, "^"); key(v, c, K_DOWN, 58, 108, "v");
    key(v, c, K_LEFT, 32, 82, "<"); key(v, c, K_RIGHT, 84, 82, ">");
    key(v, c, K_X, 262, 56, "X"); key(v, c, K_B, 262, 108, "B");
    key(v, c, K_Y, 236, 82, "Y"); key(v, c, K_A, 288, 82, "A");
    key(v, c, K_SELECT, 122, 130, "SE"); key(v, c, K_START, 198, 130, "ST");
    gfx_round(c, 106, 34, 108, 78, 8, C_BG);
    virtual_led(v, c, 160, 66);
    gfx_text_center(c, 160, 98, v->last < 0 ? "APERTE UM BOTÃO" : NAME[v->last], 1, C_TEXT);
    for (int i = 0; i < VIVO_BUTTONS; i++) {             // o que o programa le em cada pino
        static const char *const s[VIVO_BUTTONS] = {"<", "v", "^", ">", "A", "B", "SE", "ST", "Y", "X"};
        int x = 6 + i * 31, on = (v->held >> i) & 1;
        gfx_round(c, x, 156, 29, 46, 4, on ? C_AMBER0 : C_CHIP);
        int ink = on ? C_INK : C_TEXT;
        char n[4];
        gfx_text_center(c, x + 14, 161, s[i], 1, ink);
        snprintf(n, sizeof(n), "%d", GPIO[i]);
        gfx_text_center(c, x + 14, 173, n, 1, on ? C_INK : C_MUTED);
        gfx_text_center(c, x + 14, 185, on ? "0" : "1", 2, ink);
    }
    gfx_text_center(c, 160, 207, "PINO GPIO E VALOR LIDO: APERTADO = 0", 1, C_MUTED);
    int seen = 0;
    for (int i = 0; i < VIVO_BUTTONS; i++) seen += (v->seen >> i) & 1;
    char info[40];
    snprintf(info, sizeof(info), "BOTÕES TESTADOS: %d DE 10", seen);
    gfx_text_center(c, 160, 218, info, 1, seen == 10 ? C_GREEN : C_AMBER0);
    gfx_text_center(c, 160, 230, "SELECT+START SEGURADOS VOLTAM AO MENU", 1, C_MUTED);
}

// Cerebro -----------------------------------------------------------------
static void brain(const vivo_t *v, hol_canvas_t *c) {
    for (int i = 0; i < 9; i++) { gfx_rect(c, 2, 36 + i * 11, 6, 4, C_PIN); gfx_rect(c, 182, 36 + i * 11, 6, 4, C_PIN); }
    gfx_round(c, 7, 28, 176, 114, 6, C_CHIP);
    gfx_text_center(c, 95, 34, "ESP32-S3", 1, C_TEXT);
    static const char *const role[2] = {"USB", "TELA"};
    for (int k = 0; k < 2; k++) {
        int x = 15 + k * 82;
        gfx_round(c, x, 46, 78, 40, 4, C_PANEL);
        gfx_text_center(c, x + 39, 52, k ? "NÚCLEO 1" : "NÚCLEO 0", 1, C_TEXT);
        gfx_text_center(c, x + 39, 64, role[k], 1, C_AMBER0);
        for (int q = 0; q < 6; q++)
            gfx_rect(c, x + 15 + q * 9, 76, 5, 5, (int)((v->t_ms / (k ? 90 : 140)) % 6) == q ? C_CYAN0 : C_GRID);
    }
    char s[40];
    snprintf(s, sizeof(s), "RELÓGIO: %d MHZ", v->mhz); gfx_text(c, 16, 94, s, 1, C_TEXT);
    snprintf(s, sizeof(s), "FLASH: %d MB", v->flash_mb); gfx_text(c, 16, 106, s, 1, C_TEXT);
    snprintf(s, sizeof(s), "RAM LIVRE: %d KB", v->free_kb); gfx_text(c, 16, 118, s, 1, C_TEXT);
    snprintf(s, sizeof(s), "LIGADO HÁ %u S", (unsigned)(v->t_ms / 1000)); gfx_text(c, 16, 130, s, 1, C_MUTED);
    gfx_round(c, 192, 28, 122, 114, 6, C_PANEL);
    gfx_text_center(c, 253, 34, "LED (NA TELA)", 1, C_MUTED);
    virtual_led(v, c, 253, 76);
    gfx_text_center(c, 253, 108, v->cycle < WELCOME ? "INICIANDO" : "BLINK", 1, C_TEXT);
    snprintf(s, sizeof(s), "%d / %d MS", v->on_ms, v->off_ms);
    gfx_text_center(c, 253, 124, s, 1, C_AMBER0);
    gfx_round(c, 6, 148, 308, 60, 6, C_PANEL);             // linha do tempo: 6 segundos
    gfx_text(c, 14, 153, "ACESO", 1, C_TEXT);
    gfx_text(c, 14, 196, "APAGADO", 1, C_MUTED);
    vivo_t past = *v;
    int prev = 0;
    for (int x = 0; x < 240; x++) {
        int back = (239 - x) * 25;
        if (back > (int)v->cycle) continue;
        past.cycle = v->cycle - (uint32_t)back;
        int on = vivo_led_on(&past), y = on ? 164 : 188;
        gfx_rect(c, 66 + x, y, 1, 3, on ? C_AMBER0 : C_MUTED);
        if (on != prev && x && back + 25 <= (int)v->cycle) gfx_rect(c, 66 + x, 164, 1, 27, C_GRID);
        prev = on;
    }
    gfx_text_center(c, 160, 214, "A: REINICIAR O PROGRAMA (SIMULAÇÃO)", 1, C_TEXT);
    gfx_text_center(c, 160, 228, "SELECT+START VOLTA AO MENU", 1, C_MUTED);
}

// Energia -----------------------------------------------------------------
static void stage(hol_canvas_t *c, int x, int y, int w, const char *a, const char *b, int live, int sel) {
    if (sel) gfx_round(c, x - 3, y - 3, w + 6, 38, 6, C_TEXT);
    gfx_round(c, x, y, w, 32, 3, C_CHIP);
    gfx_text_center(c, x + w / 2, y + 7, a, 1, live ? C_TEXT : C_MUTED);
    gfx_text_center(c, x + w / 2, y + 20, b, 1, live ? C_AMBER0 : C_MUTED);
}
static void current(const vivo_t *v, hol_canvas_t *c, const int (*pt)[2], int n, int live) {
    scene_trace(c, pt, n, C_AMBER1, C_AMBER2, live);
    if (!live) return;
    for (int i = 0; i + 1 < n; i++) {
        int dx = pt[i + 1][0] - pt[i][0], dy = pt[i + 1][1] - pt[i][1];
        int len = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
        for (int d = (int)(v->t_ms / 20 % 18); d < len; d += 18)
            gfx_rect(c, pt[i][0] + dx * d / len - 2, pt[i][1] + dy * d / len - 2, 5, 5, C_TEXT);
    }
}
static void energy(const vivo_t *v, hol_canvas_t *c) {
    const int on = !v->open, s = v->step;
    const int w1[][2] = {{82, 50}, {118, 50}}, w2[][2] = {{198, 50}, {232, 50}};
    const int w3[][2] = {{272, 66}, {272, 82}, {82, 82}, {82, 96}}, w4[][2] = {{272, 82}, {238, 82}, {238, 96}};
    const int w5[][2] = {{82, 128}, {82, 142}}, w6[][2] = {{238, 128}, {238, 142}};
    current(v, c, w1, 2, 1); current(v, c, w2, 2, 1);
    current(v, c, w3, 4, on); current(v, c, w4, 3, on);
    current(v, c, w5, 2, on); current(v, c, w6, 2, on);
    stage(c, 8, 34, 74, "BATERIA", "18650", 1, s == 0);
    stage(c, 118, 34, 80, "TP4056", "CARREGA", 1, s == 1);
    stage(c, 232, 34, 80, "CHAVE", v->open ? "ABERTA" : "FECHADA", 1, s == 2);
    stage(c, 40, 96, 84, "REGULADOR", "3,3 V", on, s == 3);
    stage(c, 196, 96, 84, "REGULADOR", "5 V", on, s == 3);
    stage(c, 40, 142, 84, "PLACA", on ? "3,3 V OK" : "SEM ENERGIA", on, s == 4);
    stage(c, 196, 142, 84, "PLACA", on ? "5 V OK" : "SEM ENERGIA", on, s == 4);
    static const char *const text[VIVO_STEPS][2] = {
        {"GUARDA A ENERGIA.", "A TENSÃO CAI CONFORME ELA É USADA."},
        {"CUIDA DA CARGA DA BATERIA", "QUANDO O CABO USB É LIGADO."},
        {"ABERTA, INTERROMPE O CIRCUITO.", "EXPERIMENTE COM O BOTÃO A."},
        {"A ENTRADA VARIA, A SAÍDA NÃO:", "DUAS TENSÕES ESTÁVEIS."},
        {"CADA PEÇA RECEBE A TENSÃO", "PARA A QUAL FOI FEITA."}};
    gfx_text_center(c, 160, 181, text[s][0], 1, C_TEXT);
    gfx_text_center(c, 160, 192, text[s][1], 1, C_TEXT);
    char b[40];
    if (v->bat_mv >= 2800 && v->bat_mv <= 4350)
        snprintf(b, sizeof(b), "BATERIA AGORA: %d,%02d V", v->bat_mv / 1000, v->bat_mv % 1000 / 10);
    else snprintf(b, sizeof(b), "SEM LEITURA DA BATERIA");
    gfx_text_center(c, 160, 205, b, 1, C_GREEN);
    gfx_text_center(c, 160, 217, "< > ETAPAS   A CHAVE (SIMULAÇÃO)", 1, C_AMBER0);
    gfx_text_center(c, 160, 229, "SELECT+START VOLTA AO MENU", 1, C_MUTED);
}

void vivo_render(const vivo_t *v, hol_canvas_t *c) {
    if (v->mode == VIVO_CONTROLS) { scene_header(c, "BOTÕES AO VIVO", "3.4"); controls(v, c); }
    else if (v->mode == VIVO_BRAIN) { scene_header(c, "DENTRO DO ESP32", "2.4"); brain(v, c); }
    else { scene_header(c, "ROTA DA ENERGIA", "1.5"); energy(v, c); }
}
