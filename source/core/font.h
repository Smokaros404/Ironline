/* 3x5 bitmap font: digits, A-Z and a few symbols. */
#ifndef IRONLINE_FONT_H
#define IRONLINE_FONT_H

#include <stdint.h>

void font_text(uint32_t *dst, int w, int h, int x, int y, const char *s, uint32_t color, int scale);
int  font_width(const char *s, int scale);

#endif
