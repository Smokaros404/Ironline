#include "game.h"
#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define SPAWN_X 3.5f
#define SPAWN_Y 17.5f
#define PLAYER_RADIUS 0.22f
#define ENEMY_RADIUS 0.25f
#define BOT_RESPAWN 4.0f
#define PLAYER_RESPAWN 3.0f

static const WeaponDef WEAPONS[WEAPON_COUNT] = {
    /* name      dmg  rate    mag  res  spread  range  reload pellets melee */
    { "KNIFE",    60, 0.55f,   0,   0, 0.000f,  1.4f,  0.0f,  1, true  },
    { "PISTOL",   24, 0.28f,  12,  72, 0.012f, 40.0f,  1.1f,  1, false },
    { "SMG",      13, 0.085f, 30, 150, 0.035f, 40.0f,  1.7f,  1, false },
    { "SHOTGUN",  11, 0.85f,   6,  30, 0.100f, 14.0f,  2.2f,  8, false },
    { "RIFLE",    65, 0.90f,  10,  40, 0.004f, 60.0f,  2.4f,  1, false },
};

static const float ENEMY_SPAWNS[MAX_ENEMIES][2] = {
    {6.5f, 14.5f}, {16.5f, 12.5f}, {15.5f, 2.5f},
    {3.5f, 9.5f},  {10.5f, 16.5f}, {17.5f, 17.5f},
};

/* Order matches the cheat menu (row-major, two columns) and the render overlay. */
static const char *const CHEAT_NAMES[CHEAT_COUNT] = {
    "GOD MODE", "INFINITE AMMO", "ONE SHOT KILL", "NOCLIP",
    "SPEED X2", "FREEZE BOTS", "RAPID FIRE", "REVEAL BOTS",
};

const WeaponDef *weapon_def(int idx) {
    if (idx < 0 || idx >= WEAPON_COUNT) idx = 0;
    return &WEAPONS[idx];
}

const char *cheat_name(int idx) {
    return (idx >= 0 && idx < CHEAT_COUNT) ? CHEAT_NAMES[idx] : "";
}

bool cheat_on(const Game *g, int idx) {
    const Cheats *c = &g->cheats;
    switch (idx) {
    case 0: return c->god;
    case 1: return c->infinite_ammo;
    case 2: return c->one_shot;
    case 3: return c->noclip;
    case 4: return c->fast;
    case 5: return c->freeze_bots;
    case 6: return c->rapid_fire;
    case 7: return c->reveal_bots;
    default: return false;
    }
}

void weapon_ammo_text(const Game *g, int idx, char *buf, int n) {
    const WeaponDef *d = weapon_def(idx);
    const WeaponState *w = &g->player.weapons[idx];
    if (d->melee)                 snprintf(buf, n, "--");
    else if (g->cheats.infinite_ammo) snprintf(buf, n, "%d/INF", w->mag);
    else                          snprintf(buf, n, "%d/%d", w->mag, w->reserve);
}

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

static float wrap_angle(float a) {
    while (a > IL_PI) a -= 2.0f * IL_PI;
    while (a < -IL_PI) a += 2.0f * IL_PI;
    return a;
}

static uint32_t rng_next(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}
static float rng_unit(uint32_t *s) { return (float)rng_next(s) / 16777216.0f; }
static float rng_sym(uint32_t *s)  { return rng_unit(s) * 2.0f - 1.0f; }

/* Moves a body axis by axis so it slides along walls. Returns false if blocked. */
static bool move_body(const Map *m, float *x, float *y, float dx, float dy, float r) {
    bool clear = true;
    float nx = *x + dx, ny = *y + dy;
    if (!map_blocked(m, nx, *y, r)) *x = nx; else clear = false;
    if (!map_blocked(m, *x, ny, r)) *y = ny; else clear = false;
    return clear;
}

static bool enemy_step(Game *g, Enemy *e, float dist) {
    return move_body(&g->map, &e->x, &e->y,
                     cosf(e->angle) * dist, sinf(e->angle) * dist, ENEMY_RADIUS);
}

void game_init(Game *g, uint32_t seed) {
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 1u;
    map_load(&g->map, MAP_ROWS);

    Player *p = &g->player;
    p->x = SPAWN_X;
    p->y = SPAWN_Y;
    p->angle = -IL_PI * 0.25f;
    p->hp = 100;
    p->current = W_PISTOL;
    for (int i = 0; i < WEAPON_COUNT; i++) {
        p->weapons[i].mag = WEAPONS[i].mag;
        p->weapons[i].reserve = WEAPONS[i].reserve;
    }

    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g->enemies[i];
        e->spawn_x = e->x = ENEMY_SPAWNS[i][0];
        e->spawn_y = e->y = ENEMY_SPAWNS[i][1];
        e->angle = rng_unit(&g->rng) * 2.0f * IL_PI - IL_PI;
        e->hp = 100;
        e->alive = true;
    }
}

void game_debug_place(Game *g, float x, float y, float angle) {
    g->player.x = x;
    g->player.y = y;
    g->player.angle = angle;
}

/* ---- Effects ---- */

static void spawn_particle(Game *g, float x, float y, float z, float vx, float vy, float vz,
                           float life, uint32_t color, float size) {
    int idx = -1;
    for (int i = 0; i < MAX_PARTICLES; i++)
        if (g->particles[i].life <= 0.0f) { idx = i; break; }
    if (idx < 0) {                       /* pool full: recycle the oldest slot */
        idx = g->particle_next;
        g->particle_next = (g->particle_next + 1) % MAX_PARTICLES;
    }
    Particle *q = &g->particles[idx];
    q->x = x; q->y = y; q->z = z;
    q->vx = vx; q->vy = vy; q->vz = vz;
    q->life = life; q->color = color; q->size = size;
}

static void spray(Game *g, float x, float y, float z, int n, float power,
                  uint32_t color, float life, float size) {
    for (int i = 0; i < n; i++) {
        float a = rng_unit(&g->rng) * 2.0f * IL_PI;
        float s = (0.4f + rng_unit(&g->rng)) * power;
        spawn_particle(g, x, y, z, cosf(a) * s, sinf(a) * s, 0.8f + rng_unit(&g->rng) * 1.6f,
                       life * (0.7f + rng_unit(&g->rng) * 0.5f), color, size);
    }
}

static void add_tracer(Game *g, float x, float y) {
    Tracer *t = &g->tracers[g->tracer_next];
    g->tracer_next = (g->tracer_next + 1) % MAX_TRACERS;
    t->x = x; t->y = y; t->life = TRACER_LIFE;
}

static void add_decal(Game *g, float x, float y) {
    Decal *d = &g->decals[g->decal_next];
    g->decal_next = (g->decal_next + 1) % MAX_DECALS;
    d->x = x; d->y = y; d->life = DECAL_LIFE;
}

static void update_fx(Game *g, float dt) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *q = &g->particles[i];
        if (q->life <= 0.0f) continue;
        q->life -= dt;
        q->vz -= 7.0f * dt;
        q->z += q->vz * dt;
        if (q->z < 0.0f) {               /* bounce, then slide to a stop */
            q->z = 0.0f;
            q->vz = -q->vz * 0.25f;
            q->vx *= 0.6f;
            q->vy *= 0.6f;
        }
        q->x += q->vx * dt;
        q->y += q->vy * dt;
    }
    for (int i = 0; i < MAX_TRACERS; i++)
        if (g->tracers[i].life > 0.0f) g->tracers[i].life -= dt;
    for (int i = 0; i < MAX_DECALS; i++)
        if (g->decals[i].life > 0.0f) g->decals[i].life -= dt;
}

/* ---- Player ---- */

static void start_reload(Player *p) {
    WeaponState *w = &p->weapons[p->current];
    const WeaponDef *d = weapon_def(p->current);
    if (d->melee || w->reload_left > 0.0f || w->mag >= d->mag || w->reserve <= 0) return;
    w->reload_left = d->reload;
}

static void switch_weapon(Player *p, int idx) {
    if (idx < 0 || idx >= WEAPON_COUNT || idx == p->current) return;
    p->weapons[p->current].reload_left = 0.0f;   /* swapping cancels a reload */
    p->current = idx;
}

static void shoot(Game *g) {
    Player *p = &g->player;
    WeaponState *w = &p->weapons[p->current];
    const WeaponDef *d = weapon_def(p->current);
    if (w->cooldown > 0.0f || w->reload_left > 0.0f) return;
    if (!d->melee && !g->cheats.infinite_ammo) {
        if (w->mag <= 0) { start_reload(p); return; }
        w->mag--;
    }
    w->cooldown = g->cheats.rapid_fire ? 0.03f : d->rate;
    p->flash = 0.06f;
    p->recoil = 1.0f;
    int dmg = g->cheats.one_shot ? 999 : d->damage;

    bool hit_any = false;
    for (int k = 0; k < d->pellets; k++) {
        float a = p->angle + rng_sym(&g->rng) * d->spread;
        float dx = cosf(a), dy = sinf(a);
        RayHit wall = map_cast(&g->map, p->x, p->y, dx, dy);
        float limit = wall.dist < d->range ? wall.dist : d->range;

        int target = -1;
        float best = limit;
        for (int i = 0; i < MAX_ENEMIES; i++) {
            const Enemy *e = &g->enemies[i];
            if (!e->alive) continue;
            float ex = e->x - p->x, ey = e->y - p->y;
            float t = ex * dx + ey * dy;
            if (t <= 0.0f || t >= best) continue;
            float off = fabsf(ex * dy - ey * dx);
            if (off < 0.30f) { target = i; best = t; }
        }

        float reach;
        if (target >= 0) {
            Enemy *e = &g->enemies[target];
            reach = best;
            e->hp -= dmg;
            e->flash = 0.12f;
            hit_any = true;
            spray(g, e->x, e->y, 0.9f, 7, 1.1f, 0xA00C0Cu, 0.6f, 0.030f);
            if (e->hp <= 0) {
                e->alive = false;
                e->respawn = BOT_RESPAWN;
                p->kills++;
                spray(g, e->x, e->y, 0.6f, 14, 1.6f, 0x8A0A0Au, 0.9f, 0.036f);
            }
        } else if (wall.dist < d->range) {
            reach = wall.dist;
            float hx = p->x + dx * reach, hy = p->y + dy * reach;
            add_decal(g, hx, hy);
            spray(g, hx, hy, 0.5f, 4, 0.6f, 0x9A8E7Eu, 0.35f, 0.018f);
        } else {
            reach = d->range;
        }
        add_tracer(g, p->x + dx * reach, p->y + dy * reach);
    }
    if (hit_any) p->hit_marker = 0.20f;
}

static void update_player(Game *g, float dt) {
    Player *p = &g->player;
    const Input *in = &g->input;

    p->flash -= dt;         if (p->flash < 0.0f) p->flash = 0.0f;
    p->hit_marker -= dt;    if (p->hit_marker < 0.0f) p->hit_marker = 0.0f;
    p->recoil -= dt * 5.0f; if (p->recoil < 0.0f) p->recoil = 0.0f;
    p->hurt -= dt;          if (p->hurt < 0.0f) p->hurt = 0.0f;

    for (int i = 0; i < WEAPON_COUNT; i++) {
        WeaponState *w = &p->weapons[i];
        if (w->cooldown > 0.0f) w->cooldown -= dt;
        if (w->reload_left > 0.0f) {
            w->reload_left -= dt;
            if (w->reload_left <= 0.0f) {
                w->reload_left = 0.0f;
                int need = WEAPONS[i].mag - w->mag;
                int take = need < w->reserve ? need : w->reserve;
                w->mag += take;
                w->reserve -= take;
            }
        }
    }

    if (p->respawn > 0.0f) {
        p->respawn -= dt;
        if (p->respawn <= 0.0f) {
            p->respawn = 0.0f;
            p->hp = 100;
            p->x = SPAWN_X;
            p->y = SPAWN_Y;
            p->angle = -IL_PI * 0.25f;
        }
        return;
    }

    if (in->select_slot >= 0) switch_weapon(p, in->select_slot);
    if (in->next_weapon != 0)
        switch_weapon(p, (p->current + WEAPON_COUNT + in->next_weapon) % WEAPON_COUNT);
    if (in->reload) start_reload(p);

    p->angle = wrap_angle(p->angle + in->turn * 2.4f * dt + in->look_dx * 0.0035f);
    p->pitch = clampf(p->pitch - in->look_dy * 0.0025f, -1.0f, 1.0f);

    if (in->fire) shoot(g);

    float speed = 3.0f * (g->cheats.fast ? 2.0f : 1.0f) * dt;
    float fx = cosf(p->angle), fy = sinf(p->angle);
    float rx = -fy, ry = fx;                  /* right-hand vector */
    float mx = (fx * in->move_y + rx * in->move_x) * speed;
    float my = (fy * in->move_y + ry * in->move_x) * speed;
    if (g->cheats.noclip) {
        p->x = clampf(p->x + mx, 0.3f, MAP_W - 0.3f);
        p->y = clampf(p->y + my, 0.3f, MAP_H - 0.3f);
    } else {
        move_body(&g->map, &p->x, &p->y, mx, my, PLAYER_RADIUS);
    }
    if (in->move_x != 0.0f || in->move_y != 0.0f) p->bob += dt * 9.0f;
}

/* ---- Bots ---- */

static void update_enemies(Game *g, float dt) {
    Player *p = &g->player;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g->enemies[i];
        if (!e->alive) {
            e->respawn -= dt;
            if (e->respawn <= 0.0f) {
                e->alive = true;
                e->hp = 100;
                e->x = e->spawn_x;
                e->y = e->spawn_y;
                e->fire_cd = 0.0f;
            }
            continue;
        }
        if (e->flash > 0.0f) e->flash -= dt;
        if (e->fire_cd > 0.0f) e->fire_cd -= dt;
        if (g->cheats.freeze_bots) continue;

        float dx = p->x - e->x, dy = p->y - e->y;
        float dist = sqrtf(dx * dx + dy * dy);
        bool sees = p->respawn <= 0.0f && dist < 11.0f &&
                    map_line_clear(&g->map, e->x, e->y, p->x, p->y);

        if (sees) {
            float diff = wrap_angle(atan2f(dy, dx) - e->angle);
            e->angle = wrap_angle(e->angle + clampf(diff, -3.0f * dt, 3.0f * dt));
            if (dist > 2.5f && fabsf(diff) < 0.6f && enemy_step(g, e, 1.2f * dt))
                e->anim += dt * 9.0f;
            if (e->fire_cd <= 0.0f) {
                e->fire_cd = 0.9f + rng_unit(&g->rng) * 0.5f;
                e->flash = 0.08f;
                float chance = clampf(0.75f - dist * 0.045f, 0.08f, 0.75f);
                if (rng_unit(&g->rng) < chance && !g->cheats.god) {
                    p->hp -= 9;
                    p->hurt = 0.3f;
                }
            }
        } else {
            e->turn_timer -= dt;
            if (e->turn_timer <= 0.0f) {
                e->angle = wrap_angle(e->angle + rng_sym(&g->rng) * 2.0f);
                e->turn_timer = 1.5f + rng_unit(&g->rng) * 2.0f;
            }
            if (enemy_step(g, e, 0.9f * dt)) e->anim += dt * 6.0f;
            else e->turn_timer = 0.0f;
        }
        if (e->anim > 6.2831853f) e->anim -= 6.2831853f;
    }
}

/* ---- Cheats ---- */

static void cheat_flip(Game *g, int idx) {
    Cheats *c = &g->cheats;
    switch (idx) {
    case 0: c->god = !c->god; break;
    case 1: c->infinite_ammo = !c->infinite_ammo; break;
    case 2: c->one_shot = !c->one_shot; break;
    case 3: c->noclip = !c->noclip; break;
    case 4: c->fast = !c->fast; break;
    case 5: c->freeze_bots = !c->freeze_bots; break;
    case 6: c->rapid_fire = !c->rapid_fire; break;
    case 7: c->reveal_bots = !c->reveal_bots; break;
    default: break;
    }
}

static void cheat_run(Game *g, int action) {
    Player *p = &g->player;
    switch (action) {
    case 0:                                   /* REFILL: every weapon back to full */
        for (int i = 0; i < WEAPON_COUNT; i++) {
            p->weapons[i].mag = WEAPONS[i].mag;
            p->weapons[i].reserve = WEAPONS[i].reserve;
            p->weapons[i].reload_left = 0.0f;
        }
        break;
    case 1:                                   /* KILL ALL: not counted as frags */
        for (int i = 0; i < MAX_ENEMIES; i++) {
            Enemy *e = &g->enemies[i];
            if (e->alive) { e->alive = false; e->respawn = BOT_RESPAWN; }
        }
        break;
    case 2:                                   /* RESPAWN: bring every bot back to its spawn */
        for (int i = 0; i < MAX_ENEMIES; i++) {
            Enemy *e = &g->enemies[i];
            e->alive = true;
            e->hp = 100;
            e->respawn = 0.0f;
            e->x = e->spawn_x;
            e->y = e->spawn_y;
        }
        break;
    case 3:                                   /* HEAL */
        if (p->respawn <= 0.0f) p->hp = 100;
        break;
    default:
        break;
    }
}

/* ---- Frame ---- */

static void game_update(Game *g, float dt) {
    g->time += dt;
    update_player(g, dt);
    update_enemies(g, dt);
    update_fx(g, dt);
    Player *p = &g->player;
    if (p->hp <= 0 && p->respawn <= 0.0f) {
        p->hp = 0;
        p->deaths++;
        p->respawn = PLAYER_RESPAWN;
    }
}

void game_frame(Game *g, const RawInput *raw, float dt) {
    ui_read_input(g, raw);                    /* touch and buttons -> g->input */
    const Input *in = &g->input;
    if (in->toggle_menu) g->menu_open = !g->menu_open;
    if (in->cheat_toggle >= 0 && in->cheat_toggle < CHEAT_COUNT) cheat_flip(g, in->cheat_toggle);
    if (in->cheat_action >= 0 && in->cheat_action < CHEAT_ACTIONS) cheat_run(g, in->cheat_action);
    if (g->menu_open) return;                 /* paused while the cheat menu is open */
    game_update(g, dt);
}
