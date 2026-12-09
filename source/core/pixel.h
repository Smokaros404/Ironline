/* Tiny software-raster helpers. Colours are 0xRRGGBB, buffers are row-major. */
#ifndef IRONLINE_PIXEL_H
#define IRONLINE_PIXEL_H

#include <stdint.h>
#include <stdlib.h>

static inline uint32_t rgb(int r, int g, int b) {
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static inline void px_put(uint32_t *dst, int w, int h, int x, int y, uint32_t c) {
    if (x >= 0 && y >= 0 && x < w && y < h) dst[y * w + x] = c;
}

static inline void px_rect(uint32_t *dst, int w, int h, int x, int y, int rw, int rh, uint32_t c) {
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + rw) > w ? w : (x + rw);
    int y1 = (y + rh) > h ? h : (y + rh);
    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++)
            dst[yy * w + xx] = c;
}

static inline void px_frame(uint32_t *dst, int w, int h, int x, int y, int rw, int rh, int t, uint32_t c) {
    px_rect(dst, w, h, x, y, rw, t, c);
    px_rect(dst, w, h, x, y + rh - t, rw, t, c);
    px_rect(dst, w, h, x, y, t, rh, c);
    px_rect(dst, w, h, x + rw - t, y, t, rh, c);
}

static inline void px_disc(uint32_t *dst, int w, int h, int cx, int cy, int r, uint32_t c) {
    int r2 = r * r;
    for (int y = cy - r; y <= cy + r; y++)
        for (int x = cx - r; x <= cx + r; x++) {
            int dx = x - cx, dy = y - cy;
            if (dx * dx + dy * dy <= r2) px_put(dst, w, h, x, y, c);
        }
}

static inline void px_ring(uint32_t *dst, int w, int h, int cx, int cy, int r, uint32_t c) {
    int ro = r * r, ri = (r - 1) * (r - 1);
    for (int y = cy - r; y <= cy + r; y++)
        for (int x = cx - r; x <= cx + r; x++) {
            int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
            if (d2 <= ro && d2 >= ri) px_put(dst, w, h, x, y, c);
        }
}

static inline void px_line(uint32_t *dst, int w, int h, int x0, int y0, int x1, int y1, uint32_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        px_put(dst, w, h, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* Multiply a colour by k/256 (k in 0..256). */
static inline uint32_t px_scale(uint32_t c, int k) {
    uint32_t r = (((c >> 16) & 255u) * (uint32_t)k) >> 8;
    uint32_t g = (((c >> 8) & 255u) * (uint32_t)k) >> 8;
    uint32_t b = ((c & 255u) * (uint32_t)k) >> 8;
    return (r << 16) | (g << 8) | b;
}

/* Linear blend from a to b, t in 0..256. */
static inline uint32_t px_mix(uint32_t a, uint32_t b, int t) {
    int ar = (int)((a >> 16) & 255u), ag = (int)((a >> 8) & 255u), ab = (int)(a & 255u);
    int br = (int)((b >> 16) & 255u), bg = (int)((b >> 8) & 255u), bb = (int)(b & 255u);
    int r = ar + (((br - ar) * t) >> 8);
    int g = ag + (((bg - ag) * t) >> 8);
    int bl = ab + (((bb - ab) * t) >> 8);
    return rgb(r, g, bl);
}

/* Vertical gradient fill: top colour at y, bottom colour at the last row. */
static inline void px_grad_rect(uint32_t *dst, int w, int h, int x, int y, int rw, int rh,
                                uint32_t top, uint32_t bot) {
    for (int i = 0; i < rh; i++)
        px_rect(dst, w, h, x, y + i, rw, 1, px_mix(top, bot, (i * 256) / (rh > 1 ? rh - 1 : 1)));
}

/* Darkens existing pixels in a rectangle (translucent panel), k in 0..256. */
static inline void px_dim_rect(uint32_t *dst, int w, int h, int x, int y, int rw, int rh, int k) {
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = (x + rw) > w ? w : (x + rw), y1 = (y + rh) > h ? h : (y + rh);
    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++)
            dst[yy * w + xx] = px_scale(dst[yy * w + xx], k);
}

#endif
