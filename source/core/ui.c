#include "ui.h"
#include "font.h"
#include "pixel.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ---- Bottom screen layout (320 x 240) ---- */
#define MM_X 8
#define MM_Y 8
#define MM_SIZE 120          /* 20 tiles x 6 px */
#define MM_CELL 6

#define MENU_BTN_X 250
#define MENU_BTN_Y 4
#define MENU_BTN_W 62
#define MENU_BTN_H 16

#define FIRE_CX 262
#define FIRE_CY 58
#define FIRE_R 34

#define RELOAD_X 140
#define RELOAD_Y 36
#define RELOAD_W 66
#define RELOAD_H 40

#define SLOT_X0 10
#define SLOT_STEP 60
#define SLOT_Y 168
#define SLOT_W 56
#define SLOT_H 62

/* Cheat panel: toggles in two columns, actions in a row. */
#define CP_COL_X0 8
#define CP_COL_STEP 158
#define CP_ROW_Y0 34
#define CP_ROW_STEP 32
#define CP_W 150
#define CP_H 26
#define CP_ACT_Y 166
#define CP_ACT_W 72
#define CP_ACT_STEP 78
#define CP_CLOSE_X 286
#define CP_CLOSE_Y 6
#define CP_CLOSE_W 26
#define CP_CLOSE_H 18

enum { ZONE_NONE = 0, ZONE_FIRE = 1, ZONE_RELOAD = 2, ZONE_SLOT0 = 3, ZONE_MENU = 8 };
#define MENU_CLOSE 100   /* cheat panel widget ids; toggles are 0..CHEAT_COUNT-1 */
#define MENU_ACT0 200

static const char *const ACTION_LABEL[CHEAT_ACTIONS] = { "REFILL", "KILL ALL", "RESPAWN", "HEAL" };

static bool inside(int x, int y, int rx, int ry, int rw, int rh) {
    return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

static int widget_at(int x, int y) {
    int dx = x - FIRE_CX, dy = y - FIRE_CY;
    if (dx * dx + dy * dy <= FIRE_R * FIRE_R) return ZONE_FIRE;
    if (inside(x, y, RELOAD_X, RELOAD_Y, RELOAD_W, RELOAD_H)) return ZONE_RELOAD;
    if (inside(x, y, MENU_BTN_X, MENU_BTN_Y, MENU_BTN_W, MENU_BTN_H)) return ZONE_MENU;
    if (y >= SLOT_Y && y < SLOT_Y + SLOT_H) {
        for (int i = 0; i < WEAPON_COUNT; i++) {
            int sx = SLOT_X0 + i * SLOT_STEP;
            if (x >= sx && x < sx + SLOT_W) return ZONE_SLOT0 + i;
        }
    }
    return ZONE_NONE;
}

static int menu_widget(int x, int y) {
    if (inside(x, y, CP_CLOSE_X, CP_CLOSE_Y, CP_CLOSE_W, CP_CLOSE_H)) return MENU_CLOSE;
    for (int r = 0; r < CHEAT_COUNT / 2; r++)
        for (int c = 0; c < 2; c++)
            if (inside(x, y, CP_COL_X0 + c * CP_COL_STEP, CP_ROW_Y0 + r * CP_ROW_STEP, CP_W, CP_H))
                return r * 2 + c;
    for (int i = 0; i < CHEAT_ACTIONS; i++)
        if (inside(x, y, CP_COL_X0 + i * CP_ACT_STEP, CP_ACT_Y, CP_ACT_W, 30)) return MENU_ACT0 + i;
    return -1;
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

/* ---- Input mapping ----
 * Circle pad moves, D-pad turns and looks, A fires, X reloads, L/R cycle weapons,
 * SELECT opens the cheat menu. Touch: tap a slot to equip it, hold FIRE to shoot,
 * RELOAD, MENU, and drag anywhere else to look around. */
void ui_read_input(Game *g, const RawInput *raw) {
    Input *in = &g->input;
    Touch *t = &g->touch;

    memset(in, 0, sizeof *in);
    in->select_slot = -1;
    in->cheat_toggle = -1;
    in->cheat_action = -1;

    t->was_down = t->down;
    t->down = raw->touch_on;
    if (t->down) { t->x = raw->tx; t->y = raw->ty; }
    bool edge = t->down && !t->was_down;

    if (raw->keys_down & IK_SELECT) in->toggle_menu = true;

    if (g->menu_open) {
        /* Paused: the bottom screen is the cheat panel. Only taps on it matter. */
        if (edge) {
            int w = menu_widget(t->x, t->y);
            if (w == MENU_CLOSE) in->toggle_menu = true;
            else if (w >= 0 && w < CHEAT_COUNT) in->cheat_toggle = w;
            else if (w >= MENU_ACT0 && w < MENU_ACT0 + CHEAT_ACTIONS) in->cheat_action = w - MENU_ACT0;
        }
        t->zone = ZONE_NONE;
        t->dragging_look = false;
        return;
    }

    in->move_x = raw->cpad_x;
    in->move_y = raw->cpad_y;
    if (raw->keys_held & IK_DLEFT)  in->turn -= 1.0f;
    if (raw->keys_held & IK_DRIGHT) in->turn += 1.0f;
    if (raw->keys_held & IK_DUP)    in->look_dy -= 3.0f;
    if (raw->keys_held & IK_DDOWN)  in->look_dy += 3.0f;
    if (raw->keys_held & IK_A)      in->fire = true;
    if (raw->keys_down & IK_X)      in->reload = true;
    if (raw->keys_down & IK_R)      in->next_weapon += 1;
    if (raw->keys_down & IK_L)      in->next_weapon -= 1;

    if (edge) {
        t->start_x = t->last_x = t->x;
        t->start_y = t->last_y = t->y;
        t->zone = widget_at(t->x, t->y);
        t->dragging_look = (t->zone == ZONE_NONE);
        if (t->zone == ZONE_RELOAD) in->reload = true;
        if (t->zone == ZONE_MENU) in->toggle_menu = true;
        if (t->zone >= ZONE_SLOT0 && t->zone < ZONE_MENU) in->select_slot = t->zone - ZONE_SLOT0;
    } else if (t->down) {
        if (t->dragging_look) {
            /* Stylus look: the camera follows the finger. */
            in->look_dx += (float)clampi(t->x - t->last_x, -40, 40);
            in->look_dy += (float)clampi(t->y - t->last_y, -40, 40);
        }
        t->last_x = t->x;
        t->last_y = t->y;
    } else {
        t->zone = ZONE_NONE;
        t->dragging_look = false;
    }
    if (t->down && t->zone == ZONE_FIRE) in->fire = true;
}

/* ---- Drawing helpers ---- */

static void draw_button(uint32_t *d, int x, int y, int w, int h, uint32_t top, uint32_t bot, uint32_t edge) {
    px_grad_rect(d, BOT_W, BOT_H, x, y, w, h, top, bot);
    px_rect(d, BOT_W, BOT_H, x + 1, y + 1, w - 2, 1, px_mix(top, 0xFFFFFFu, 80));   /* bevel */
    px_frame(d, BOT_W, BOT_H, x, y, w, h, 1, edge);
}

static void draw_background(uint32_t *d) {
    for (int y = 0; y < BOT_H; y++) {
        uint32_t c = px_mix(0x1A202Au, 0x090B0Fu, (y * 256) / BOT_H);
        px_rect(d, BOT_W, BOT_H, 0, y, BOT_W, 1, c);
    }
    /* Faint grid for depth. */
    for (int x = 0; x < BOT_W; x += 16)
        for (int y = 0; y < BOT_H; y++) d[y * BOT_W + x] = px_mix(d[y * BOT_W + x], 0xFFFFFFu, 12);
    for (int y = 0; y < BOT_H; y += 16)
        for (int x = 0; x < BOT_W; x++) d[y * BOT_W + x] = px_mix(d[y * BOT_W + x], 0xFFFFFFu, 12);
}

static void draw_minimap(uint32_t *d, const Game *g) {
    const Map *m = &g->map;
    const Player *p = &g->player;

    px_frame(d, BOT_W, BOT_H, MM_X - 2, MM_Y - 2, MM_SIZE + 4, MM_SIZE + 4, 2, rgb(70, 84, 102));
    px_rect(d, BOT_W, BOT_H, MM_X, MM_Y, MM_SIZE, MM_SIZE, rgb(12, 16, 22));

    for (int ty = 0; ty < MAP_H; ty++)
        for (int tx = 0; tx < MAP_W; tx++) {
            int t = m->cells[ty][tx];
            if (t) {
                uint32_t c = (t == TILE_BRICK) ? rgb(130, 116, 100) : rgb(78, 104, 134);
                px_rect(d, BOT_W, BOT_H, MM_X + tx * MM_CELL, MM_Y + ty * MM_CELL,
                        MM_CELL - 1, MM_CELL - 1, c);
            } else if (m->lamp[ty][tx]) {
                px_rect(d, BOT_W, BOT_H, MM_X + tx * MM_CELL + 2, MM_Y + ty * MM_CELL + 2,
                        2, 2, rgb(230, 210, 130));
            }
        }

    int cx = MM_X + (int)(p->x * MM_CELL);
    int cy = MM_Y + (int)(p->y * MM_CELL);

    /* Radar range ring, clipped to the minimap panel. */
    int R = (int)(RADAR_RANGE * MM_CELL);
    for (int yy = cy - R; yy <= cy + R; yy++)
        for (int xx = cx - R; xx <= cx + R; xx++) {
            if (xx < MM_X || yy < MM_Y || xx >= MM_X + MM_SIZE || yy >= MM_Y + MM_SIZE) continue;
            int d2 = (xx - cx) * (xx - cx) + (yy - cy) * (yy - cy);
            if (d2 <= R * R && d2 >= (R - 1) * (R - 1))
                px_put(d, BOT_W, BOT_H, xx, yy, rgb(40, 110, 70));
        }

    for (int s = -1; s <= 1; s += 2) {
        float a = p->angle + (float)s * 0.55f;
        px_line(d, BOT_W, BOT_H, cx, cy,
                cx + (int)(cosf(a) * 14.0f), cy + (int)(sinf(a) * 14.0f), rgb(120, 200, 140));
    }

    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *e = &g->enemies[i];
        if (!e->alive) continue;
        float dx = e->x - p->x, dy = e->y - p->y;
        if (!g->cheats.reveal_bots && dx * dx + dy * dy > RADAR_RANGE * RADAR_RANGE) continue;
        px_disc(d, BOT_W, BOT_H, MM_X + (int)(e->x * MM_CELL), MM_Y + (int)(e->y * MM_CELL),
                2, rgb(235, 70, 60));
    }

    px_line(d, BOT_W, BOT_H, cx, cy,
            cx + (int)(cosf(p->angle) * 7.0f), cy + (int)(sinf(p->angle) * 7.0f), rgb(255, 255, 255));
    px_disc(d, BOT_W, BOT_H, cx, cy, 3, rgb(90, 230, 120));
}

static void draw_buttons(uint32_t *d, const Game *g) {
    const Touch *t = &g->touch;
    bool fire_on = t->down && t->zone == ZONE_FIRE;
    bool reload_on = t->down && t->zone == ZONE_RELOAD;
    uint32_t fire_base = fire_on ? 0xFF8A3Cu : 0xC42C2Cu;

    px_disc(d, BOT_W, BOT_H, FIRE_CX, FIRE_CY + 4, FIRE_R, 0x280808u);          /* drop shadow */
    px_disc(d, BOT_W, BOT_H, FIRE_CX, FIRE_CY, FIRE_R, fire_base);
    px_disc(d, BOT_W, BOT_H, FIRE_CX - 6, FIRE_CY - 9, FIRE_R - 14, px_mix(fire_base, 0xFFFFFFu, 70));
    px_ring(d, BOT_W, BOT_H, FIRE_CX, FIRE_CY, FIRE_R, 0xFFC8B4u);
    font_text(d, BOT_W, BOT_H, FIRE_CX - font_width("FIRE", 2) / 2, FIRE_CY - 5,
              "FIRE", 0xFFFFFFu, 2);

    draw_button(d, RELOAD_X, RELOAD_Y, RELOAD_W, RELOAD_H,
                reload_on ? 0x5A82AAu : 0x2E4A6Cu, reload_on ? 0x3A5C84u : 0x1C2E46u, 0x7FA4C8u);
    font_text(d, BOT_W, BOT_H, RELOAD_X + (RELOAD_W - font_width("RELOAD", 2)) / 2, RELOAD_Y + 15,
              "RELOAD", 0xF0F5FFu, 2);
}

static void draw_menu_button(uint32_t *d, const Game *g) {
    bool on = g->touch.down && g->touch.zone == ZONE_MENU;
    draw_button(d, MENU_BTN_X, MENU_BTN_Y, MENU_BTN_W, MENU_BTN_H,
                on ? 0x5A6A80u : 0x35445Au, on ? 0x34404Eu : 0x1E2A3Au, 0x8294AEu);
    font_text(d, BOT_W, BOT_H, MENU_BTN_X + (MENU_BTN_W - font_width("MENU", 1)) / 2,
              MENU_BTN_Y + 5, "MENU", 0xFFFFFFu, 1);
}

static void draw_status(uint32_t *d, const Game *g) {
    const Player *p = &g->player;
    char buf[32];
    int hp = clampi(p->hp, 0, 100);

    snprintf(buf, sizeof buf, "HP %d", hp);
    font_text(d, BOT_W, BOT_H, 140, 84, buf, 0xC8DCD2u, 1);
    px_rect(d, BOT_W, BOT_H, 140, 94, 168, 6, 0x282E38u);
    px_grad_rect(d, BOT_W, BOT_H, 140, 94, (168 * hp) / 100, 6,
                 hp > 35 ? 0x7AE28Cu : 0xF08060u, hp > 35 ? 0x3E9A52u : 0xB8402Cu);

    if (p->weapons[p->current].reload_left > 0.0f) snprintf(buf, sizeof buf, "RELOADING");
    else weapon_ammo_text(g, p->current, buf, sizeof buf);
    font_text(d, BOT_W, BOT_H, 140, 110, buf, 0xFFE28Cu, 2);

    snprintf(buf, sizeof buf, "FRAGS %d", p->kills);
    font_text(d, BOT_W, BOT_H, 140, 126, buf, 0xAABED2u, 1);
    font_text(d, BOT_W, BOT_H, 214, 126, weapon_def(p->current)->name, 0xAABED2u, 1);
}

static void draw_gun_icon(uint32_t *d, int x, int y, int idx, uint32_t c) {
    uint32_t wood = 0x78502Cu;
    switch (idx) {
    case W_KNIFE:
        px_rect(d, BOT_W, BOT_H, x + 10, y + 8, 26, 3, c);
        px_rect(d, BOT_W, BOT_H, x + 4, y + 6, 8, 7, wood);
        break;
    case W_PISTOL:
        px_rect(d, BOT_W, BOT_H, x + 10, y + 5, 22, 6, c);
        px_rect(d, BOT_W, BOT_H, x + 16, y + 11, 6, 9, c);
        break;
    case W_SMG:
        px_rect(d, BOT_W, BOT_H, x + 6, y + 6, 28, 6, c);
        px_rect(d, BOT_W, BOT_H, x + 18, y + 12, 4, 9, c);
        px_rect(d, BOT_W, BOT_H, x + 2, y + 7, 5, 4, wood);
        break;
    case W_SHOTGUN:
        px_rect(d, BOT_W, BOT_H, x + 6, y + 5, 36, 3, c);
        px_rect(d, BOT_W, BOT_H, x + 18, y + 8, 10, 4, c);
        px_rect(d, BOT_W, BOT_H, x + 2, y + 6, 8, 8, wood);
        break;
    case W_RIFLE:
    default:
        px_rect(d, BOT_W, BOT_H, x + 2, y + 8, 42, 3, c);
        px_rect(d, BOT_W, BOT_H, x + 14, y + 4, 12, 3, c);
        px_rect(d, BOT_W, BOT_H, x + 2, y + 10, 10, 6, wood);
        break;
    }
}

static void draw_slots(uint32_t *d, const Game *g) {
    const Player *p = &g->player;
    const Touch *t = &g->touch;
    for (int i = 0; i < WEAPON_COUNT; i++) {
        int x = SLOT_X0 + i * SLOT_STEP;
        bool sel = (p->current == i);
        bool pressed = t->down && t->zone == ZONE_SLOT0 + i;
        uint32_t top = pressed ? 0x4C7092u : (sel ? 0x2C5478u : 0x1E2430u);
        uint32_t bot = pressed ? 0x304E6Cu : (sel ? 0x183450u : 0x12161Eu);
        px_grad_rect(d, BOT_W, BOT_H, x, SLOT_Y, SLOT_W, SLOT_H, top, bot);
        px_frame(d, BOT_W, BOT_H, x, SLOT_Y, SLOT_W, SLOT_H, sel ? 2 : 1,
                 sel ? 0x78C8FFu : 0x465060u);

        char key[2] = { (char)('1' + i), 0 };
        font_text(d, BOT_W, BOT_H, x + 3, SLOT_Y + 3, key, 0x8C96A5u, 1);
        draw_gun_icon(d, x + 6, SLOT_Y + 14, i, sel ? 0xE6ECF4u : 0x9AA0B0u);

        const char *label = weapon_def(i)->name;
        font_text(d, BOT_W, BOT_H, x + (SLOT_W - font_width(label, 1)) / 2, SLOT_Y + 38,
                  label, sel ? 0xFFFFFFu : 0xAAB4C4u, 1);

        char ammo[16];
        weapon_ammo_text(g, i, ammo, sizeof ammo);
        font_text(d, BOT_W, BOT_H, x + (SLOT_W - font_width(ammo, 1)) / 2, SLOT_Y + 50,
                  ammo, 0xFFE28Cu, 1);
    }
}

static void draw_touch_feedback(uint32_t *d, const Game *g) {
    const Touch *t = &g->touch;
    if (!t->down || !t->dragging_look) return;
    px_line(d, BOT_W, BOT_H, t->start_x, t->start_y, t->x, t->y, rgb(90, 160, 220));
    px_ring(d, BOT_W, BOT_H, t->x, t->y, 9, rgb(180, 220, 255));
    px_disc(d, BOT_W, BOT_H, t->x, t->y, 2, rgb(255, 255, 255));
}

/* ---- Cheat panel (shown while the game is paused) ---- */

static void draw_cheat_panel(uint32_t *d, const Game *g) {
    const Touch *t = &g->touch;
    font_text(d, BOT_W, BOT_H, 10, 9, "CHEAT MENU", 0xFFE28Cu, 2);

    draw_button(d, CP_CLOSE_X, CP_CLOSE_Y, CP_CLOSE_W, CP_CLOSE_H, 0x8A3030u, 0x5A1C1Cu, 0xD08080u);
    font_text(d, BOT_W, BOT_H, CP_CLOSE_X + (CP_CLOSE_W - font_width("X", 2)) / 2,
              CP_CLOSE_Y + 4, "X", 0xFFFFFFu, 2);

    int active = 0;
    for (int i = 0; i < CHEAT_COUNT; i++) {
        int r = i / 2, c = i % 2;
        int x = CP_COL_X0 + c * CP_COL_STEP, y = CP_ROW_Y0 + r * CP_ROW_STEP;
        bool on = cheat_on(g, i);
        active += on;
        bool pressed = t->down && t->zone == ZONE_NONE && menu_widget(t->x, t->y) == i;
        if (on)
            draw_button(d, x, y, CP_W, CP_H, pressed ? 0x3E8A5Au : 0x2A6A44u,
                        pressed ? 0x2A6A44u : 0x1A4A2Eu, 0x64DC8Cu);
        else
            draw_button(d, x, y, CP_W, CP_H, pressed ? 0x343E50u : 0x222A38u,
                        pressed ? 0x222A38u : 0x161C28u, 0x505C70u);
        px_frame(d, BOT_W, BOT_H, x + 7, y + 7, 12, 12, 1, on ? 0xB4FFCCu : 0x8090A4u);
        if (on) px_rect(d, BOT_W, BOT_H, x + 10, y + 10, 6, 6, 0xB4FFCCu);
        font_text(d, BOT_W, BOT_H, x + 27, y + 9, cheat_name(i), on ? 0xFFFFFFu : 0xAAB4C4u, 1);
    }

    for (int i = 0; i < CHEAT_ACTIONS; i++) {
        int x = CP_COL_X0 + i * CP_ACT_STEP;
        bool pressed = t->down && menu_widget(t->x, t->y) == MENU_ACT0 + i;
        draw_button(d, x, CP_ACT_Y, CP_ACT_W, 30,
                    pressed ? 0x4A6E9Au : 0x2E4A70u, pressed ? 0x2A4468u : 0x1C2E48u, 0x7FA4C8u);
        font_text(d, BOT_W, BOT_H, x + (CP_ACT_W - font_width(ACTION_LABEL[i], 1)) / 2,
                  CP_ACT_Y + 12, ACTION_LABEL[i], 0xFFFFFFu, 1);
    }

    char line[40];
    snprintf(line, sizeof line, "CHEATS ACTIVE: %d", active);
    font_text(d, BOT_W, BOT_H, 10, 206, line, 0xC8D2E0u, 1);
    font_text(d, BOT_W, BOT_H, 10, 220, "TAP A CHEAT TO TOGGLE", 0x7E8AA0u, 1);
    font_text(d, BOT_W, BOT_H, 10, 230 - 2, "PRESS SELECT TO RESUME", 0x7E8AA0u, 1);
}

/* ---- Entry point ---- */

void ui_render_bottom(uint32_t *d, const Game *g) {
    draw_background(d);
    if (g->menu_open) {
        draw_cheat_panel(d, g);
        return;
    }
    draw_minimap(d, g);
    draw_buttons(d, g);
    draw_menu_button(d, g);
    draw_status(d, g);

    const char *hint = "DRAG TO LOOK";
    font_text(d, BOT_W, BOT_H, (BOT_W - font_width(hint, 1)) / 2, 146, hint, 0x46566Au, 1);
    draw_touch_feedback(d, g);
    draw_slots(d, g);
}
