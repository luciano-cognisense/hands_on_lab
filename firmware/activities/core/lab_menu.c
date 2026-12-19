#include "lab_menu.h"
#include <string.h>
// controls.h: LEFT DOWN UP RIGHT A B SELECT START Y X
enum { K_LEFT = 0, K_DOWN, K_UP, K_RIGHT, K_A, K_B, K_X = 9 };
static const int ROWS[LAB_BLOCKS] = {5, 4, 4, 5, 4, 5};
static const int FIRST[LAB_BLOCKS] = {0, 4, 7, 10, 15, 19};
// Blocos 1 a 3: bancada com o LED (display desligado); o ultimo item e a revisita na tela (modos 21, 20, 19).
static const int MODE[LAB_BLOCKS] = {-1, -1, -1, 4, 9, 13};

int lab_menu_rows(int b) { return ROWS[b]; }
// O item "na tela" tem bit proprio, para nao mudar o progresso ja gravado.
int lab_menu_bit(int b, int r) { return b < 3 && r == ROWS[b] - 1 ? 24 + b : FIRST[b] + r; }
int lab_menu_mode(int b, int r) { return b < 3 ? (r == ROWS[b] - 1 ? 21 - b : -1) : MODE[b] + r; }
static int first_row(int b) { int n = 0; while (b--) n += ROWS[b]; return n; }
static int is_done(const lab_menu_t *m, int b, int r) { return (m->done >> lab_menu_bit(b, r)) & 1; }
static int count_done(const lab_menu_t *m, int b) {
    int n = 0;
    for (int r = 0; r < ROWS[b]; r++) n += is_done(m, b, r);
    return n;
}
static int next_block(const lab_menu_t *m) {
    for (int b = 0; b < LAB_BLOCKS; b++)
        if (count_done(m, b) < ROWS[b]) return b;
    return -1;
}
static int next_row(const lab_menu_t *m, int b) {
    for (int r = 0; r < ROWS[b]; r++)
        if (!is_done(m, b, r)) return r;
    return -1;
}
void lab_menu_init(lab_menu_t *m, uint32_t done, uint16_t held) {
    memset(m, 0, sizeof(*m));
    m->done = done;
    m->held = held;
    int b = next_block(m);
    m->block = b < 0 ? 0 : b;
}
void lab_menu_resume(lab_menu_t *m, int block, int row) {
    if (block < 0 || block >= LAB_BLOCKS || row < 0 || row >= ROWS[block]) return;
    m->view = LAB_ACTIVITY_LIST;
    m->block = block;
    m->row = row;
}
lab_action_t lab_menu_update(lab_menu_t *m, uint16_t buttons, int dt) {
    uint16_t press = buttons & (uint16_t)~m->held;
    m->held = buttons;
#define HIT(k) (press & (1u << (k)))
    if (m->view == LAB_SPLASH) {
        m->clock += dt;
        if (press || m->clock >= 1800) m->view = LAB_CAROUSEL;
    } else if (m->view == LAB_CAROUSEL) {
        if (HIT(K_LEFT)) m->block = (m->block + LAB_BLOCKS - 1) % LAB_BLOCKS;
        else if (HIT(K_RIGHT)) m->block = (m->block + 1) % LAB_BLOCKS;
        else if (HIT(K_A)) {
            int r = next_row(m, m->block);
            m->row = r < 0 ? 0 : r;
            m->view = LAB_ACTIVITY_LIST;
        }
    } else {
        int n = ROWS[m->block];
        if (HIT(K_UP)) m->row = (m->row + n - 1) % n;
        else if (HIT(K_DOWN)) m->row = (m->row + 1) % n;
        else if (HIT(K_B)) m->view = LAB_CAROUSEL;
        else if (HIT(K_X)) { m->done ^= 1u << lab_menu_bit(m->block, m->row); return LAB_SAVE; }
        else if (HIT(K_A) && lab_menu_mode(m->block, m->row) >= 0) return LAB_RUN;
    }
#undef HIT
    return LAB_NONE;
}
static void sprite(hol_canvas_t *c, int id, int x, int y) {
    const lab_sprite_t *s = &lab_sprites[id];
    const uint8_t *p = s->rle;
    for (int at = 0, total = s->w * s->h; at < total; p += 2)
        for (int k = 0; k < p[0]; k++, at++) {
            int px = x + at % s->w, py = y + at / s->w;
            if (px >= 0 && px < HOL_W && py >= 0 && py < HOL_H) c->px[py * HOL_W + px] = p[1];
        }
}
void lab_menu_render(const lab_menu_t *m, hol_canvas_t *c) {
    int b = m->block;
    if (m->view == LAB_SPLASH) { sprite(c, LAB_SPR_SPLASH, 0, 0); return; }
    if (m->view == LAB_CAROUSEL) {
        sprite(c, LAB_SPR_CARD + b, 0, 0);
        int done = count_done(m, b), n = ROWS[b];
        if (done == n) sprite(c, LAB_SPR_BADGE_DONE, 188, 51);
        else if (b == next_block(m)) sprite(c, LAB_SPR_BADGE_NEXT + b, 188, 51);
        for (int q = 0; q < n; q++)
            gfx_disc(c, 160 - (n * 11) / 2 + q * 11 + 5, 172, 3, q < done ? LAB_BLOCK + b : LAB_RULE);
        for (int q = 0; q < LAB_BLOCKS; q++) {
            int size = q == b ? 5 : 3;
            gfx_rect(c, 140 + q * 7, 195 + (5 - size) / 2, size, size, q == b ? LAB_BLOCK + b : LAB_RULE);
        }
        return;
    }
    sprite(c, LAB_SPR_LIST + b, 0, 0);
    int count = ROWS[b] == 4 ? LAB_SPR_COUNT4 : LAB_SPR_COUNT5;
    sprite(c, count + count_done(m, b), 244, 41);
    int next = next_row(m, b);
    for (int r = 0; r < ROWS[b]; r++) {
        int y = 66 + r * 22, sel = r == m->row;
        sprite(c, LAB_SPR_ROW + (first_row(b) + r) * 2 + sel, 16, y);
        if (is_done(m, b, r)) sprite(c, LAB_SPR_DONE + sel, 144, y + 4);
        else if (r == next) sprite(c, LAB_SPR_NEXT + b * 2 + sel, 144, y + 4);
    }
}
