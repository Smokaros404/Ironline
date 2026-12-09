/* Rough speed check on the host CPU. It is not a 3DS measurement. The 3DS's
 * ARM11 is much slower, so treat this as a relative guide only. */
#include <stdio.h>
#include <time.h>
#include "game.h"
#include "render.h"
#include "ui.h"

static uint32_t top_px[TOP_W * TOP_H];
static uint32_t bot_px[BOT_W * BOT_H];
static Game game;

int main(void) {
    render_init();
    game_init(&game, 7u);
    RawInput r;
    for (int i = 0; i < 60; i++) {                 /* warm-up */
        for (int k = 0; k < (int)sizeof r; k++) ((unsigned char *)&r)[k] = 0;
        r.cpad_y = 1.0f;
        game_frame(&game, &r, 1.0f / 60.0f);
        render_top(top_px, &game);
        ui_render_bottom(bot_px, &game);
    }
    const int frames = 600;
    clock_t t0 = clock();
    for (int i = 0; i < frames; i++) {
        for (int k = 0; k < (int)sizeof r; k++) ((unsigned char *)&r)[k] = 0;
        r.cpad_y = 1.0f;
        r.cpad_x = (i % 120 < 60) ? 0.4f : -0.4f;  /* walk and turn around the map */
        game_frame(&game, &r, 1.0f / 60.0f);
        render_top(top_px, &game);
        ui_render_bottom(bot_px, &game);
    }
    double ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC / frames;
    printf("host CPU: %.2f ms per frame (game + both screens, 1 core)\n", ms);
    return 0;
}
