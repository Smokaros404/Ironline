/* Procedurally generated 64x64 surface textures. Everything is made in code at
 * start-up, so the game ships no image assets. */
#ifndef IRONLINE_TEXTURE_H
#define IRONLINE_TEXTURE_H

#include <stdint.h>

#define TEX_SIZE 64

enum { TEX_BRICK = 0, TEX_METAL, TEX_FLOOR, TEX_CEIL, TEX_COUNT };

extern uint32_t g_tex[TEX_COUNT][TEX_SIZE * TEX_SIZE];

void tex_init(void);

/* u and v are texture-space coordinates, wrapped into 0..1. */
static inline uint32_t tex_at(int id, float u, float v) {
    int x = (int)(u * TEX_SIZE) & (TEX_SIZE - 1);
    int y = (int)(v * TEX_SIZE) & (TEX_SIZE - 1);
    return g_tex[id][y * TEX_SIZE + x];
}

#endif
