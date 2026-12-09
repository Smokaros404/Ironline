/* Nintendo 3DS entry point (libctru).
 * Reads HID state, runs the shared core, and copies both screens into the
 * GSP framebuffers. Framebuffers are column-major and rotated 90 degrees, and
 * pixels are stored BGR8, so the blit below walks columns. */
#include <3ds.h>
#include <string.h>
#include "game.h"
#include "render.h"
#include "ui.h"

static uint32_t top_px[TOP_W * TOP_H];   /* static: keeps big buffers off the stack */
static uint32_t bot_px[BOT_W * BOT_H];
static Game game;

static void blit_rotated(uint8_t *fb, const uint32_t *src, int w, int h) {
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint32_t c = src[y * w + x];
            uint8_t *p = fb + (x * h + (h - 1 - y)) * 3;
            p[0] = (uint8_t)(c & 0xFF);          /* B */
            p[1] = (uint8_t)((c >> 8) & 0xFF);   /* G */
            p[2] = (uint8_t)((c >> 16) & 0xFF);  /* R */
        }
    }
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    gfxInitDefault();
    gfxSet3D(false);
    render_init();
    game_init(&game, 0x3DA5C0DEu);

    while (aptMainLoop()) {
        RawInput raw;
        memset(&raw, 0, sizeof raw);

        hidScanInput();
        raw.keys_down = hidKeysDown();
        raw.keys_held = hidKeysHeld();
        if (raw.keys_down & IK_START) break;

        circlePosition cp;
        hidCircleRead(&cp);
        raw.cpad_x = (float)cp.dx / 156.0f;   /* circle pad range is about +-156 */
        raw.cpad_y = (float)cp.dy / 156.0f;

        raw.touch_on = (raw.keys_held & IK_TOUCH) != 0;
        if (raw.touch_on) {
            touchPosition tp;
            hidTouchRead(&tp);
            raw.tx = tp.px;
            raw.ty = tp.py;
        }

        game_frame(&game, &raw, 1.0f / 60.0f);
        render_top(top_px, &game);
        ui_render_bottom(bot_px, &game);

        uint8_t *fb_top = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL);
        uint8_t *fb_bot = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, NULL, NULL);
        blit_rotated(fb_top, top_px, TOP_W, TOP_H);
        blit_rotated(fb_bot, bot_px, BOT_W, BOT_H);

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}
