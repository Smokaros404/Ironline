/* Top screen: first-person raycaster, sprites, viewmodel and HUD. */
#ifndef IRONLINE_RENDER_H
#define IRONLINE_RENDER_H

#include "game.h"

void render_init(void);
void render_top(uint32_t *dst, const Game *g);

#endif
