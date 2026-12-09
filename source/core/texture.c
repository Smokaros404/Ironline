#include "texture.h"
#include "pixel.h"

uint32_t g_tex[TEX_COUNT][TEX_SIZE * TEX_SIZE];

static uint32_t hash2(uint32_t x, uint32_t y) {
    uint32_t h = x * 374761393u + y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

/* Deterministic per-texel noise in -amp..amp. */
static int noise(int x, int y, int amp) {
    return (int)(hash2((uint32_t)x, (uint32_t)y) & 255u) * 2 * amp / 255 - amp;
}

static uint32_t add_shade(uint32_t c, int delta) {
    int r = (int)((c >> 16) & 255u) + delta;
    int g = (int)((c >> 8) & 255u) + delta;
    int b = (int)(c & 255u) + delta;
    r = r < 0 ? 0 : (r > 255 ? 255 : r);
    g = g < 0 ? 0 : (g > 255 ? 255 : g);
    b = b < 0 ? 0 : (b > 255 ? 255 : b);
    return rgb(r, g, b);
}

static void gen_brick(uint32_t *t) {
    for (int y = 0; y < TEX_SIZE; y++)
        for (int x = 0; x < TEX_SIZE; x++) {
            int row = y / 16, yy = y % 16;
            int off = (row & 1) ? 16 : 0;             /* running bond */
            int xx = (x + off) % 32;
            int col = (x + off) / 32;
            uint32_t c;
            if (yy >= 14 || xx >= 30) {               /* mortar */
                c = add_shade(rgb(138, 132, 122), noise(x, y, 6));
            } else {
                c = rgb(158, 74, 56);
                c = add_shade(c, (int)(hash2((uint32_t)(row * 7 + col), 7u) & 31u) - 16);
                c = add_shade(c, noise(x, y, 10));
                if (yy < 2) c = add_shade(c, 14);     /* lit top edge */
                if (yy >= 11) c = add_shade(c, -12);  /* shadowed bottom */
            }
            t[y * TEX_SIZE + x] = c;
        }
}

static void gen_metal(uint32_t *t) {
    static const int RIVET[4][2] = { {4, 4}, {27, 4}, {4, 27}, {27, 27} };
    for (int y = 0; y < TEX_SIZE; y++)
        for (int x = 0; x < TEX_SIZE; x++) {
            int px = x % 32, py = y % 32;
            uint32_t c = rgb(96, 110, 126);
            if (px < 1 || py < 1) c = rgb(42, 48, 56);              /* seam */
            else if (px == 1 || py == 1) c = rgb(128, 142, 158);    /* bevel light */
            else if (px >= 30 || py >= 30) c = rgb(70, 82, 96);     /* bevel shade */
            c = add_shade(c, noise(x, y / 3, 7));                   /* brushed streaks */
            if (py > 24) c = add_shade(c, -6);                      /* grime at the base */
            for (int r = 0; r < 4; r++) {
                int dx = px - RIVET[r][0], dy = py - RIVET[r][1];
                if (dx * dx + dy * dy <= 2) c = rgb(190, 198, 208);
            }
            t[y * TEX_SIZE + x] = c;
        }
}

static void gen_floor(uint32_t *t) {
    for (int y = 0; y < TEX_SIZE; y++)
        for (int x = 0; x < TEX_SIZE; x++) {
            int px = x % 32, py = y % 32;
            int tile = (x / 32) + (y / 32) * 2;
            uint32_t c = add_shade(rgb(94, 88, 82), (int)(hash2((uint32_t)tile, 3u) & 15u) - 8);
            if (px == 0 || py == 0) c = rgb(54, 50, 48);           /* grout */
            c = add_shade(c, noise(x, y, 9));                       /* speckle */
            if ((hash2((uint32_t)x, (uint32_t)y) & 63u) == 0) c = add_shade(c, 18);  /* pebbles */
            t[y * TEX_SIZE + x] = c;
        }
}

static void gen_ceiling(uint32_t *t) {
    for (int y = 0; y < TEX_SIZE; y++)
        for (int x = 0; x < TEX_SIZE; x++) {
            int px = x % 32, py = y % 32;
            uint32_t c = add_shade(rgb(58, 62, 70), noise(x, y, 5));
            if (px == 0 || py == 0) c = rgb(30, 33, 40);           /* panel seams */
            if (py >= 14 && py <= 16 && px >= 4 && px <= 27) c = rgb(36, 38, 44);  /* vent slot */
            t[y * TEX_SIZE + x] = c;
        }
}

void tex_init(void) {
    gen_brick(g_tex[TEX_BRICK]);
    gen_metal(g_tex[TEX_METAL]);
    gen_floor(g_tex[TEX_FLOOR]);
    gen_ceiling(g_tex[TEX_CEIL]);
}
