/* Bottom screen: touch input mapping and the touch UI renderer. */
#ifndef IRONLINE_UI_H
#define IRONLINE_UI_H

#include "game.h"

void ui_read_input(Game *g, const RawInput *raw);
void ui_render_bottom(uint32_t *dst, const Game *g);

#endif
