/* Desktop preview harness. Drives the real core with scripted touch and button
 * input, renders both 3DS screens into memory and writes PPM frames.
 * tools/make_screenshots.py turns those frames into PNG screenshots. */
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "map.h"
#include "render.h"
#include "ui.h"

#define FIRE_TOUCH_X 262
#define FIRE_TOUCH_Y 58
#define SLOT_TOUCH_Y 198
#define SLOT_TOUCH(i) (10 + (i) * 60 + 28)
#define MENU_TOUCH_X 281
#define MENU_TOUCH_Y 12
#define MENU_CLOSE_X 299
#define MENU_CLOSE_Y 15

static uint32_t top_px[TOP_W * TOP_H];
static uint32_t bot_px[BOT_W * BOT_H];
static Game game;
static const char *outdir = "shots/raw";

static void dump_ppm(const char *base, const char *suffix, const uint32_t *px, int w, int h) {
    char path[300];
    snprintf(path, sizeof path, "%s/%s_%s.ppm", outdir, base, suffix);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return; }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        unsigned char c3[3] = { (unsigned char)(px[i] >> 16),
                                (unsigned char)(px[i] >> 8),
                                (unsigned char)px[i] };
        fwrite(c3, 1, 3, f);
    }
    fclose(f);
}

static void snap(const char *name) {
    const Player *p = &game.player;
    int alive = 0, on = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) alive += game.enemies[i].alive;
    for (int i = 0; i < CHEAT_COUNT; i++) on += cheat_on(&game, i);
    printf("%-18s weapon=%-8s hp=%3d kills=%d bots_alive=%d cheats_on=%d menu=%s\n",
           name, weapon_def(p->current)->name, p->hp, p->kills, alive, on,
           game.menu_open ? "open" : "closed");
    dump_ppm(name, "top", top_px, TOP_W, TOP_H);
    dump_ppm(name, "bottom", bot_px, BOT_W, BOT_H);
}

static void frame(const RawInput *raw) {
    game_frame(&game, raw, 1.0f / 60.0f);   /* fixed 60 Hz step */
    render_top(top_px, &game);
    ui_render_bottom(bot_px, &game);
}

static void idle(int frames) {
    RawInput r;
    memset(&r, 0, sizeof r);
    for (int i = 0; i < frames; i++) frame(&r);
}

/* Stylus drag from (x0,y0) to (x1,y1) over n frames, then lift. */
static void drag(int x0, int y0, int x1, int y1, int n, const char *snapname) {
    RawInput r;
    for (int i = 0; i <= n; i++) {
        memset(&r, 0, sizeof r);
        r.touch_on = true;
        r.tx = x0 + (x1 - x0) * i / n;
        r.ty = y0 + (y1 - y0) * i / n;
        frame(&r);
        if (snapname && i == n / 2) snap(snapname);
    }
    memset(&r, 0, sizeof r);
    frame(&r);
}

/* Short stylus tap on a widget, then lift. */
static void tap(int x, int y, int frames) {
    RawInput r;
    for (int i = 0; i < frames; i++) {
        memset(&r, 0, sizeof r);
        r.touch_on = true;
        r.tx = x;
        r.ty = y;
        frame(&r);
    }
    memset(&r, 0, sizeof r);
    frame(&r);
}

/* Hold FIRE, snapshotting on the first frame a shot shows its flash. */
static void hold_fire(int max_frames, const char *snapname) {
    RawInput r;
    bool done = false;
    for (int i = 0; i < max_frames; i++) {
        memset(&r, 0, sizeof r);
        r.touch_on = true;
        r.tx = FIRE_TOUCH_X;
        r.ty = FIRE_TOUCH_Y;
        frame(&r);
        if (!done && game.player.flash > 0.04f) { snap(snapname); done = true; }
    }
    memset(&r, 0, sizeof r);
    frame(&r);
}

int main(int argc, char **argv) {
    if (argc > 1) outdir = argv[1];

    for (int y = 0; y < MAP_H; y++)
        if ((int)strlen(MAP_ROWS[y]) != MAP_W) {
            fprintf(stderr, "map row %d is %d wide, expected %d\n", y, (int)strlen(MAP_ROWS[y]), MAP_W);
            return 1;
        }

    render_init();
    game_init(&game, 0x3DA5C0DEu);

    /* 1. Spawn view: both screens, pistol equipped, no cheats. */
    idle(45);
    snap("01_spawn");

    /* 2. Camera by stylus: drag across empty space on the bottom screen. */
    drag(60, 150, 230, 128, 48, "02_stylus_look");

    /* 3. Equip the SMG from the touch bar and fire at the nearest bot. */
    tap(SLOT_TOUCH(2), SLOT_TOUCH_Y, 6);
    game_debug_place(&game, 3.5f, 17.5f, -IL_PI * 0.25f);
    hold_fire(60, "03_firing_smg");
    idle(60);

    /* 4. Minimap with bots inside radar range. */
    game_debug_place(&game, 13.5f, 9.5f, IL_PI * 0.25f);
    idle(12);
    snap("04_minimap_radar");

    /* 5. Equip the rifle from the inventory bar. */
    tap(SLOT_TOUCH(4), SLOT_TOUCH_Y, 6);
    idle(10);
    snap("05_inventory_rifle");

    /* 6. Open the cheat menu and switch on GOD MODE, INFINITE AMMO, ONE SHOT KILL and REVEAL BOTS. */
    tap(MENU_TOUCH_X, MENU_TOUCH_Y, 4);
    tap(40, 47, 4);     /* GOD MODE */
    tap(200, 47, 4);    /* INFINITE AMMO */
    tap(40, 79, 4);     /* ONE SHOT KILL */
    tap(200, 143, 4);   /* REVEAL BOTS */
    snap("06_cheat_menu");

    /* 7. Close the menu, equip the SMG and fire at a bot with the cheats on. */
    tap(MENU_CLOSE_X, MENU_CLOSE_Y, 4);
    tap(SLOT_TOUCH(2), SLOT_TOUCH_Y, 6);
    game_debug_place(&game, 3.5f, 17.5f, -IL_PI * 0.25f);
    hold_fire(90, "07_cheats_firing");
    idle(30);

    return 0;
}
