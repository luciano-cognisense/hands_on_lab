#include "hol_gfx.h"
#include "hol_font.h"
#include <stdlib.h>
#include <string.h>
const uint32_t hol_palette_rgb[C_COUNT] = {
    0x06241c, 0x0c3a2c, 0x1b5440, 0x0e3a2d, 0x101416, 0xd9c06a, 0xf4efd8, 0x84b5a3,
    0x33300f, 0x7a4f14, 0xf0a830, 0xfff3c4, 0x0a3640, 0x14617c, 0x4cc4f0, 0xd8f6ff,
    0xf4efd8, 0xbcb8a4, 0x101416, 0x123b30,
    0xff5c7a, 0x6e2433, 0x3ee37a, 0x14582f, 0x55a0ff, 0x1c3c70, 0xffe04a, 0x6b5a10, 0xef7b32, 0x20242a,
    0xf43f5e, 0xf97316, 0xfacc15, 0x22c55e, 0x3b82f6, 0xa855f7,
    0x000000, 0x000000 };
const uint32_t hol_block_rgb[6] = {0x6c4dd9, 0x2878d4, 0x30a46c, 0xf2b824, 0xef7b32, 0xd94f8a};
static uint32_t mix(uint32_t a, uint32_t b, int pct) {   // pct = quanto de b
    uint32_t out = 0;
    for (int s = 0; s < 24; s += 8)
        out |= ((((a >> s) & 255) * (uint32_t)(100 - pct) + ((b >> s) & 255) * (uint32_t)pct) / 100) << s;
    return out;
}
void hol_block_palette(int block, uint32_t out[C_COUNT]) {
    uint32_t base = hol_block_rgb[(block < 1 || block > 6 ? 1 : block) - 1];
    memcpy(out, hol_palette_rgb, sizeof(hol_palette_rgb));
    out[C_BG] = mix(base, 0x000000, 84);
    out[C_TRACE] = mix(base, 0x000000, 70);
    out[C_PAD] = mix(base, 0x000000, 50);
    out[C_PANEL] = mix(base, 0x000000, 72);
    out[C_GRID] = mix(base, 0x000000, 60);
    out[C_MUTED] = mix(base, 0xffffff, 58);
    out[C_BASE] = base;
    out[C_ON_BASE] = block == 4 || block == 5 ? 0x20242a : 0xffffff;
}
void gfx_rect(hol_canvas_t *c, int x, int y, int w, int h, int color) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > HOL_W) w = HOL_W - x;
    if (y + h > HOL_H) h = HOL_H - y;
    if (w <= 0 || h <= 0) return;
    for (int j = 0; j < h; j++) memset(&c->px[(y + j) * HOL_W + x], color, w);
}
void gfx_round(hol_canvas_t *c, int x, int y, int w, int h, int r, int color) {
    for (int j = 0; j < h; j++) {
        int d = j < r ? r - j : j >= h - r ? j - (h - r - 1) : 0, in = 0;
        if (d) { while ((r - in) * (r - in) + d * d > r * r + r && in < r) in++; }
        gfx_rect(c, x + in, y + j, w - 2 * in, 1, color);
    }
}
void gfx_disc(hol_canvas_t *c, int cx, int cy, int r, int color) {
    for (int y = -r; y <= r; y++) {
        int x = r;
        while (x > 0 && x * x + y * y > r * r + r) x--;
        gfx_rect(c, cx - x, cy + y, 2 * x + 1, 1, color);
    }
}
void gfx_line(hol_canvas_t *c, int x0, int y0, int x1, int y1, int thick, int color) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        gfx_rect(c, x0 - thick / 2, y0 - thick / 2, thick, thick, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static uint16_t next_code(const char **s) {
    const unsigned char *p = (const unsigned char *)*s;
    if (p[0] >= 0xC0 && p[1]) { *s += 2; return (uint16_t)(((p[0] & 0x1F) << 6) | (p[1] & 0x3F)); }
    *s += 1;
    return (p[0] >= 'a' && p[0] <= 'z') ? p[0] - 32 : p[0];
}
int gfx_text_width(const char *s, int scale) {
    int n = 0;
    while (*s) { next_code(&s); n++; }
    return n ? (n * 6 - 1) * scale : 0;
}
void gfx_text(hol_canvas_t *c, int x, int y, const char *s, int scale, int color) {
    while (*s) {
        uint16_t code = next_code(&s);
        for (unsigned i = 0; i < sizeof(hol_font) / sizeof(hol_font[0]); i++) {
            if (hol_font[i].code != code) continue;
            for (int r = 0; r < 9; r++) {
                uint8_t bits = r < 2 ? hol_font[i].accent[r] : hol_font[i].rows[r - 2];
                int ry = r < 2 ? r - 3 : r - 2;
                for (int b = 0; b < 5; b++)
                    if (bits & (16 >> b)) gfx_rect(c, x + b * scale, y + ry * scale, scale, scale, color);
            }
            break;
        }
        x += 6 * scale;
    }
}
void gfx_text_center(hol_canvas_t *c, int cx, int y, const char *s, int scale, int color) {
    gfx_text(c, cx - gfx_text_width(s, scale) / 2, y, s, scale, color);
}
