#include "font.h"
#include "pixel.h"
#include <string.h>

#define GLYPH_SPACE 40

/* Order must match GLYPH[]. Each glyph is 5 rows of 3 pixels, row-major. */
static const char GLYPH_SET[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/-:. ";

static const char *const GLYPH[41] = {
    "111101101101111", /* 0 */
    "010110010010111", /* 1 */
    "111001111100111", /* 2 */
    "111001111001111", /* 3 */
    "101101111001001", /* 4 */
    "111100111001111", /* 5 */
    "111100111101111", /* 6 */
    "111001001001001", /* 7 */
    "111101111101111", /* 8 */
    "111101111001111", /* 9 */
    "010101111101101", /* A */
    "110101110101110", /* B */
    "011100100100011", /* C */
    "110101101101110", /* D */
    "111100110100111", /* E */
    "111100110100100", /* F */
    "011100101101011", /* G */
    "101101111101101", /* H */
    "111010010010111", /* I */
    "001001001101010", /* J */
    "101101110101101", /* K */
    "100100100100111", /* L */
    "101111111101101", /* M */
    "110101101101101", /* N */
    "010101101101010", /* O */
    "110101110100100", /* P */
    "010101101110011", /* Q */
    "110101110101101", /* R */
    "011100010001110", /* S */
    "111010010010010", /* T */
    "101101101101111", /* U */
    "101101101101010", /* V */
    "101101111111101", /* W */
    "101101010101101", /* X */
    "101101010010010", /* Y */
    "111001010100111", /* Z */
    "001001010100100", /* / */
    "000000111000000", /* - */
    "000010000010000", /* : */
    "000000000000010", /* . */
    "000000000000000", /* space */
};

static int glyph_index(char c) {
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    if (c == '\0') return GLYPH_SPACE;
    const char *p = strchr(GLYPH_SET, c);
    return p ? (int)(p - GLYPH_SET) : GLYPH_SPACE;
}

void font_text(uint32_t *dst, int w, int h, int x, int y, const char *s, uint32_t color, int scale) {
    int pen = x;
    for (; *s; s++) {
        const char *g = GLYPH[glyph_index(*s)];
        for (int r = 0; r < 5; r++)
            for (int c = 0; c < 3; c++)
                if (g[r * 3 + c] == '1')
                    px_rect(dst, w, h, pen + c * scale, y + r * scale, scale, scale, color);
        pen += 4 * scale;
    }
}

int font_width(const char *s, int scale) {
    int n = (int)strlen(s);
    return n > 0 ? n * 4 * scale - scale : 0;
}
