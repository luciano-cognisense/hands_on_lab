#include "act_tela.h"
#include "hol_scene.h"
#include <stdio.h>
#include <string.h>
// controls.h: LEFT DOWN UP RIGHT A B SELECT START Y X
enum { K_LEFT = 0, K_DOWN, K_UP, K_RIGHT, K_A, K_B, K_SELECT, K_START, K_Y, K_X };
#define BIT(k) (1u << (k))
#define COLORS 6
#define IMAGES 3
static const uint8_t INKS[5] = {C_HUE0, C_HUE3, C_HUE4, C_HUE2, C_TEXT};

static void copy(char *to, const char *from) { snprintf(to, TELA_TEXT + 1, "%.64s", from ? from : ""); }
void tela_init(tela_t *t, int mode, const char *text) {
    memset(t, 0, sizeof(*t));
    t->mode = mode;
    t->since = 1000;
    t->seen = 1;
    t->cursor = 12 * TELA_W + 16;
    copy(t->text, text);
}
void tela_set_text(tela_t *t, const char *text) {
    char next[TELA_TEXT + 1];
    copy(next, text);
    if (!strcmp(next, t->text)) return;
    memcpy(t->text, next, sizeof(next));
    t->received = 1;
    t->letter = 0;
    t->idle = 0;
    t->since = 0;
}
int tela_painted(const tela_t *t) {
    int n = 0;
    for (int i = 0; i < TELA_W * TELA_H; i++) n += t->cells[i] != 0;
    return n;
}
int tela_backlight(const tela_t *t) { return !(t->mode == 4 && (t->held & BIT(K_A))); }
int tela_done(const tela_t *t) {
    switch (t->mode) {
    case 5: return t->seen == (1 << COLORS) - 1;
    case 6: return t->received;
    case 7: return tela_painted(t) >= 10;
    case 8: return t->seen == (1 << IMAGES) - 1;
    default: return 0;
    }
}
static int letters(const char *s) {
    int n = 0;
    for (; *s; s++) n += *s != ' ';
    return n;
}
void tela_update(tela_t *t, uint16_t buttons, int dt) {
    uint16_t press = buttons & (uint16_t)~t->held;
    t->held = buttons;
    t->t_ms += (uint32_t)dt;
    if (t->since < 100000) t->since += (uint32_t)dt;
    if (buttons & BIT(K_SELECT)) return;               // SELECT+START e a saida
    int side = press & BIT(K_RIGHT) ? 1 : press & BIT(K_LEFT) ? -1 : 0;
    if (t->mode == 5 || t->mode == 8) {
        int n = t->mode == 5 ? COLORS : IMAGES;
        if (side) { t->index = (t->index + n + side) % n; t->seen |= 1 << t->index; t->since = 0; }
    } else if (t->mode == 6) {
        int n = letters(t->text);
        t->idle += dt;
        if (side && n) { t->letter = (t->letter + n + side) % n; t->idle = -2000; }
        else if (t->idle >= 900 && n) { t->letter = (t->letter + 1) % n; t->idle = 0; }
    } else if (t->mode == 7) {
        uint16_t dirs = buttons & (BIT(K_LEFT) | BIT(K_DOWN) | BIT(K_UP) | BIT(K_RIGHT));
        int move = 0;
        if (press & dirs) { move = 1; t->repeat = -250; }
        else if (dirs) { t->repeat += dt; if (t->repeat >= 90) { move = 1; t->repeat = 0; } }
        if (move) {
            int x = t->cursor % TELA_W, y = t->cursor / TELA_W;
            if ((dirs & BIT(K_LEFT)) && x > 0) x--;
            if ((dirs & BIT(K_RIGHT)) && x < TELA_W - 1) x++;
            if ((dirs & BIT(K_UP)) && y > 0) y--;
            if ((dirs & BIT(K_DOWN)) && y < TELA_H - 1) y++;
            t->cursor = y * TELA_W + x;
        }
        if (press & BIT(K_X)) t->ink = (t->ink + 1) % 5;
        if (buttons & BIT(K_A)) t->cells[t->cursor] = INKS[t->ink];
        if (buttons & BIT(K_B)) t->cells[t->cursor] = 0;
    }
}

static void exit_hint(hol_canvas_t *c) { gfx_text_center(c, 160, 228, "SELECT+START VOLTA AO MENU", 1, C_MUTED); }

// 4.1 ---------------------------------------------------------------------
static void test_image(const tela_t *t, hol_canvas_t *c) {
    static const uint8_t bars[7] = {C_RED, C_GREEN, C_BLUE, C_YELLOW, C_CYAN1, C_HUE5, C_TEXT};
    const int wire[][2] = {{96, 44}, {224, 44}};
    scene_trace(c, wire, 2, C_AMBER1, C_AMBER2, 1);
    for (int k = 0; k < 6; k++)                        // bits viajando pelo SPI
        gfx_rect(c, 100 + (int)((t->t_ms / 12 + (uint32_t)k * 20) % 118), 41, k % 3 ? 4 : 8, 6, C_CYAN0);
    gfx_round(c, 18, 28, 78, 32, 3, C_CHIP);
    gfx_text_center(c, 57, 35, "ESP32-S3", 1, C_TEXT);
    gfx_text_center(c, 57, 48, "ENVIA", 1, C_MUTED);
    gfx_round(c, 224, 28, 78, 32, 3, C_CHIP);
    gfx_text_center(c, 263, 35, "DISPLAY", 1, C_TEXT);
    gfx_text_center(c, 263, 48, "320 X 240", 1, C_MUTED);
    gfx_text_center(c, 160, 52, "SPI", 1, C_AMBER0);
    for (int i = 0; i < 7; i++) gfx_rect(c, 20 + i * 40, 68, 40, 24, bars[i]);
    gfx_round(c, 6, 98, 308, 80, 6, C_PANEL);
    gfx_text(c, 16, 108, "TEXTO PEQUENO: 1 PIXEL", 1, C_TEXT);
    gfx_text(c, 16, 122, "TEXTO MÉDIO", 2, C_TEXT);
    gfx_text(c, 16, 144, "GRANDE", 4, C_AMBER0);
    for (int i = 0; i < 20; i++) gfx_rect(c, 250 + i * 2, 110, 1, 28, C_TEXT);      // linhas de 1 px
    for (int y = 0; y < 28; y++) for (int x = (y & 1); x < 40; x += 2) gfx_rect(c, 250 + x, 144 + y, 1, 1, C_TEXT);
    int p = (int)((t->t_ms / 8) % 560);
    gfx_disc(c, 20 + (p < 280 ? p : 560 - p), 188, 6, C_AMBER1);
    gfx_text_center(c, 160, 200, "^ ESTE LADO É PARA CIMA ^", 1, C_TEXT);
    gfx_text_center(c, 160, 214, "SEGURE A: APAGA A LUZ DE FUNDO", 1, C_AMBER0);
    static const int corner[4][4] = {{2, 24, 1, 1}, {317, 24, -1, 1}, {2, 237, 1, -1}, {317, 237, -1, -1}};
    for (int i = 0; i < 4; i++) {
        int x = corner[i][0], y = corner[i][1];
        gfx_line(c, x, y, x + 10 * corner[i][2], y, 2, C_TEXT);
        gfx_line(c, x, y, x, y + 10 * corner[i][3], 2, C_TEXT);
    }
    exit_hint(c);
}

// 4.2 ---------------------------------------------------------------------
static void color_screen(const tela_t *t, hol_canvas_t *c) {
    static const char *const name[COLORS] = {"VERMELHO", "LARANJA", "AMARELO", "VERDE", "AZUL", "ROXO"};
    int i = t->index;
    uint32_t rgb = hol_palette_rgb[C_HUE0 + i];
    int v[3] = {(int)(rgb >> 16) & 255, (int)(rgb >> 8) & 255, (int)rgb & 255};
    gfx_round(c, 6, 30, 176, 128, 8, C_PANEL);
    int r = t->since >= 250 ? 140 : (int)t->since * 140 / 250;      // a cor nova se espalha
    for (int y = 36; y < 152; y++) for (int x = 12; x < 176; x++) {
        int dx = x - 94, dy = y - 94;
        gfx_rect(c, x, y, 1, 1, dx * dx + dy * dy <= r * r ? C_HUE0 + i : C_HUE0 + (i + COLORS - 1) % COLORS);
    }
    static const char *const ch[3] = {"R", "G", "B"};
    static const uint8_t bar[3] = {C_RED, C_GREEN, C_BLUE};
    for (int k = 0; k < 3; k++) {
        int x = 194 + k * 42, h = v[k] * 92 / 255;
        gfx_round(c, x, 30, 34, 128, 5, C_PANEL);
        gfx_rect(c, x + 8, 46, 18, 92, C_CHIP);
        gfx_rect(c, x + 8, 138 - h, 18, h, bar[k]);
        gfx_text_center(c, x + 17, 35, ch[k], 1, C_TEXT);
        char n[4];
        snprintf(n, sizeof(n), "%d", v[k]);
        gfx_text_center(c, x + 17, 144, n, 1, C_TEXT);
    }
    gfx_text(c, 8, 166, name[i], 3, C_TEXT);
    char code[24];
    snprintf(code, sizeof(code), "RGB565: %04X", ((v[0] & 0xf8) << 8) | ((v[1] & 0xfc) << 3) | (v[2] >> 3));
    gfx_text(c, 194, 170, code, 1, C_MUTED);
    for (int k = 0; k < COLORS; k++) {
        int x = 46 + k * 38;
        if (k == i) gfx_round(c, x - 3, 190, 34, 22, 5, C_TEXT);
        gfx_round(c, x, 193, 28, 16, 3, C_HUE0 + k);
        if (t->seen & (1 << k)) gfx_disc(c, x + 14, 217, 2, C_AMBER0);
    }
    gfx_text(c, 14, 197, "<", 2, C_TEXT);
    gfx_text(c, 296, 197, ">", 2, C_TEXT);
    exit_hint(c);
}

// 4.3 ---------------------------------------------------------------------
static void text_screen(const tela_t *t, hol_canvas_t *c) {
    char pick[2] = {0, 0};
    gfx_round(c, 6, 28, 308, 82, 6, C_PANEL);
    const char *s = t->text;
    int n = 0, col = 0, line = 0;
    while (*s && line < 3) {                              // quebra nos espacos, 24 por linha
        if (*s == ' ') { s++; if (col) col++; continue; }
        int word = 0;
        while (s[word] && s[word] != ' ') word++;
        if (col && col + word > 24 && word <= 24) { col = 0; line++; continue; }
        if (col >= 24) { col = 0; line++; continue; }
        char one[2] = {*s, 0};
        int x = 16 + col * 12, y = 40 + line * 22, sel = n == t->letter;
        if (sel) { gfx_rect(c, x - 2, y - 2, 14, 18, C_AMBER1); pick[0] = *s; }
        gfx_text(c, x, y, one, 2, sel ? C_INK : C_TEXT);
        s++; col++; n++;
    }
    if (!t->text[0]) gfx_text(c, 16, 40, "SEM MENSAGEM", 2, C_MUTED);
    gfx_round(c, 6, 116, 90, 96, 6, C_PANEL);             // letra ampliada: grade 5 x 7
    if (pick[0]) gfx_text(c, 26, 128, pick, 10, C_AMBER0);
    for (int i = 0; i <= 5; i++) gfx_rect(c, 26 + i * 10, 128, 1, 71, C_GRID);
    for (int j = 0; j <= 7; j++) gfx_rect(c, 26, 128 + j * 10, 51, 1, C_GRID);
    gfx_text(c, 108, 122, "CADA LETRA É UM DESENHO", 1, C_TEXT);
    gfx_text(c, 108, 136, "DE 5 X 7 PONTOS.", 1, C_TEXT);
    char info[40];
    snprintf(info, sizeof(info), "CARACTERES: %d DE 64", (int)strlen(t->text));
    gfx_text(c, 108, 158, info, 1, C_AMBER0);
    gfx_text(c, 108, 178, t->received ? "NOVA MENSAGEM DO SITE!" : "ESCREVA NO SITE E SALVE", 1, t->received ? C_GREEN : C_MUTED);
    gfx_text(c, 108, 196, "< > ESCOLHE A LETRA", 1, C_MUTED);
    exit_hint(c);
}

// 4.4 ---------------------------------------------------------------------
static void draw_screen(const tela_t *t, hol_canvas_t *c) {
    gfx_rect(c, 3, 27, 258, 194, C_PAD);
    for (int i = 0; i < TELA_W * TELA_H; i++)
        gfx_rect(c, 4 + (i % TELA_W) * 8, 28 + (i / TELA_W) * 8, 7, 7, t->cells[i] ? t->cells[i] : C_CHIP);
    int x = t->cursor % TELA_W, y = t->cursor / TELA_W, px = 4 + x * 8, py = 28 + y * 8;
    int cc = (t->t_ms / 300) & 1 ? C_TEXT : C_AMBER1;
    gfx_rect(c, px - 2, py - 2, 11, 2, cc); gfx_rect(c, px - 2, py + 7, 11, 2, cc);
    gfx_rect(c, px - 2, py, 2, 7, cc); gfx_rect(c, px + 7, py, 2, 7, cc);
    gfx_round(c, 264, 27, 54, 194, 5, C_PANEL);
    char n[12];
    snprintf(n, sizeof(n), "X %d", x); gfx_text(c, 271, 34, n, 1, C_TEXT);
    snprintf(n, sizeof(n), "Y %d", y); gfx_text(c, 271, 46, n, 1, C_TEXT);
    gfx_text_center(c, 291, 64, "COR", 1, C_MUTED);
    gfx_round(c, 279, 75, 24, 16, 3, INKS[t->ink]);
    gfx_text_center(c, 291, 101, "PINTADOS", 1, C_MUTED);
    snprintf(n, sizeof(n), "%d", tela_painted(t));
    gfx_text_center(c, 291, 113, n, 2, C_TEXT);
    gfx_text_center(c, 291, 138, "REAL", 1, C_MUTED);             // o mesmo desenho, 1 pixel por celula
    gfx_rect(c, 274, 149, 34, 26, C_PAD);
    for (int i = 0; i < TELA_W * TELA_H; i++)
        gfx_rect(c, 275 + i % TELA_W, 150 + i / TELA_W, 1, 1, t->cells[i] ? t->cells[i] : C_CHIP);
    gfx_text_center(c, 291, 190, "32 X 24", 1, C_TEXT);
    gfx_text_center(c, 291, 204, "768 B", 1, C_MUTED);
    gfx_text_center(c, 160, 228, "A PINTA  B APAGA  X COR  SELECT+START SAI", 1, C_TEXT);
}

// 4.5 ---------------------------------------------------------------------
// Imagens de 192 x 144 (4:3) calculadas ponto a ponto.
static int image_pixel(int index, int u, int v) {
    if (index == 0) {                                     // paisagem
        if ((u - 140) * (u - 140) + (v - 36) * (v - 36) <= 20 * 20) return C_YELLOW;
        int a = v - 40 - (u > 60 ? u - 60 : 60 - u), b = v - 62 - (u > 134 ? u - 134 : 134 - u) * 3 / 4;
        if (v >= 108) return (v + u / 3) % 12 < 6 ? C_HUE3 : C_GREEN_D;
        if (a >= 0) return a < 14 && v < 62 ? C_TEXT : C_HUE5;
        if (b >= 0) return C_BLUE_D;
        return v < 40 ? C_HUE4 : v < 74 ? C_BLUE : C_CYAN1;
    }
    if (index == 1) {                                     // o chip
        int dx = u - 96, dy = v - 72, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        if (ax <= 40 && ay <= 40) {
            if (ax <= 22 && ay <= 22) return dx * dx + dy * dy <= 12 * 12 ? C_AMBER1 : C_CYAN3;
            return C_CHIP;
        }
        if ((ax <= 36 && ay <= 56 && (u + 4) % 14 < 6) || (ay <= 36 && ax <= 56 && (v + 4) % 14 < 6)) return C_PIN;
        return ((u / 24) + (v / 24)) & 1 ? C_GREEN_D : C_TRACE;
    }
    int dx = u - 96, dy = v - 72, d = dx * dx + dy * dy;  // alvo: o circulo denuncia a deformacao
    if (d <= 64 * 64) { int ring = d <= 16 * 16 ? 0 : d <= 32 * 32 ? 1 : d <= 48 * 48 ? 2 : 3; return ring & 1 ? C_TEXT : C_HUE0; }
    return (u % 24 == 0 || v % 24 == 0) ? C_TEXT : C_CHIP;
}
static void gallery(const tela_t *t, hol_canvas_t *c) {
    static const char *const name[IMAGES] = {"PAISAGEM", "CIRCUITO", "ALVO"};
    int wide = (t->held & BIT(K_A)) != 0;
    int w = wide ? 300 : 192, h = wide ? 104 : 144, x0 = (320 - w) / 2, y0 = 32 + (144 - h) / 2;
    gfx_rect(c, x0 - 3, y0 - 3, w + 6, h + 6, C_TEXT);
    int cut = t->since >= 300 ? w : (int)t->since * w / 300, prev = (t->index + IMAGES - 1) % IMAGES;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
        gfx_rect(c, x0 + x, y0 + y, 1, 1, image_pixel(x < cut ? t->index : prev, x * 192 / w, y * 144 / h));
    gfx_text_center(c, 160, 186, name[t->index], 2, C_TEXT);
    gfx_text(c, 14, 186, "<", 2, C_TEXT);
    gfx_text(c, 296, 186, ">", 2, C_TEXT);
    gfx_text_center(c, 160, 205, wide ? "300 X 104: DEFORMADA!" : "192 X 144: PROPORÇÃO 4:3", 1, wide ? C_RED : C_GREEN);
    gfx_text_center(c, 160, 216, "SEGURE A PARA ESTICAR", 1, C_AMBER0);
    exit_hint(c);
}

void tela_render(const tela_t *t, hol_canvas_t *c) {
    static const char *const title[5] = {"IMAGEM DE TESTE", "CORES", "TEXTOS", "PIXELS", "IMAGENS"};
    static const char *const code[5] = {"4.1", "4.2", "4.3", "4.4", "4.5"};
    int i = t->mode < 4 || t->mode > 8 ? 0 : t->mode - 4;
    scene_header(c, title[i], code[i]);
    switch (t->mode) {
    case 5: color_screen(t, c); break;
    case 6: text_screen(t, c); break;
    case 7: draw_screen(t, c); break;
    case 8: gallery(t, c); break;
    default: test_image(t, c);
    }
}
