#include "render.h"
#include "font.h"
#include "pixel.h"
#include "texture.h"
#include <math.h>
#include <stdio.h>

#define FOV_K 0.66f          /* tan(half horizontal FOV), about 67 degrees */
#define FOG_COLOR 0x12161Eu
#define OUTLINE_COLOR 0x0C0A0Eu

static float g_off[TOP_W];   /* ray angle offset per screen column */
static float g_cos[TOP_W];   /* cos(offset), for fisheye correction */
static float g_zbuf[TOP_W];  /* perpendicular depth of the nearest wall per column */
static uint16_t g_vign[TOP_W * TOP_H];  /* 0..256 vignette brightness */
static uint16_t g_edge[TOP_W * TOP_H];  /* 0..256 screen-edge weight for the hurt tint */
static int g_inited = 0;
static int g_muzzle_x = 200, g_muzzle_y = 200;

/* Camera state for projecting world points to the top screen. */
typedef struct {
    float px, py, fx, fy, plx, ply, inv;
    int   horizon;
} Cam;

typedef struct { float phase; bool flash; bool corpse; } BotPose;
typedef struct { int x, y, w, h; uint32_t top, bot; } Part;

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static Cam make_cam(const Player *p, int horizon) {
    Cam c;
    c.px = p->x;
    c.py = p->y;
    c.fx = cosf(p->angle);
    c.fy = sinf(p->angle);
    c.plx = -c.fy * FOV_K;
    c.ply = c.fx * FOV_K;
    c.inv = 1.0f / (c.plx * c.fy - c.fx * c.ply);
    c.horizon = horizon;
    return c;
}

/* World point (wx, wy, height wz) to screen. Returns false when behind the camera. */
static bool cam_project(const Cam *c, float wx, float wy, float wz,
                        int *sx, int *sy, float *depth) {
    float dx = wx - c->px, dy = wy - c->py;
    float tx = c->inv * (c->fy * dx - c->fx * dy);
    float ty = c->inv * (-c->ply * dx + c->plx * dy);
    if (ty < 0.12f) return false;
    *sx = (int)((TOP_W / 2) * (1.0f + tx / ty));
    *sy = c->horizon - (int)((wz - 0.5f) * TOP_H / ty);
    *depth = ty;
    return true;
}

static int light_at(const Game *g, int tx, int ty) {
    return g->map.light[clampi(ty, 0, MAP_H - 1)][clampi(tx, 0, MAP_W - 1)];
}

void render_init(void) {
    tex_init();
    for (int x = 0; x < TOP_W; x++) {
        float cam = 2.0f * (float)x / (float)TOP_W - 1.0f;
        g_off[x] = atanf(cam * FOV_K);
        g_cos[x] = cosf(g_off[x]);
    }
    for (int y = 0; y < TOP_H; y++)
        for (int x = 0; x < TOP_W; x++) {
            float nx = (float)(x - TOP_W / 2) / (TOP_W / 2.0f);
            float ny = (float)(y - TOP_H / 2) / (TOP_H / 2.0f);
            float r2 = nx * nx * 0.7f + ny * ny;
            float vg = 1.0f - 0.45f * clampf((r2 - 0.40f) / 0.9f, 0.0f, 1.0f);
            float ed = clampf((r2 - 0.45f) / 0.6f, 0.0f, 1.0f);
            g_vign[y * TOP_W + x] = (uint16_t)(vg * 256.0f);
            g_edge[y * TOP_W + x] = (uint16_t)(ed * 256.0f);
        }
    g_inited = 1;
}

/* ---- Floor and ceiling: perspective-correct texture casting ---- */

static void draw_planes(uint32_t *d, const Game *g, int horizon) {
    const Player *p = &g->player;
    float fx = cosf(p->angle), fy = sinf(p->angle);
    float plx = -fy * FOV_K, ply = fx * FOV_K;
    float step = 2.0f / (float)TOP_W;

    for (int y = 0; y < TOP_H; y++) {
        int dy = y - horizon;
        bool ceiling = dy < 0;
        float rowd = (dy == 0) ? 40.0f : (TOP_H * 0.5f) / (float)(dy < 0 ? -dy : dy);
        if (rowd > 40.0f) rowd = 40.0f;

        /* World position of the leftmost column on this row, and the per-column step. */
        float wx = g->player.x + rowd * (fx - plx);
        float wy = g->player.y + rowd * (fy - ply);
        float sx = rowd * step * plx, sy = rowd * step * ply;
        int fogk = (int)(clampf(rowd / 14.0f, 0.0f, 1.0f) * 256.0f);
        int tex = ceiling ? TEX_CEIL : TEX_FLOOR;

        for (int x = 0; x < TOP_W; x++) {
            int tx = clampi((int)floorf(wx), 0, MAP_W - 1);
            int ty = clampi((int)floorf(wy), 0, MAP_H - 1);
            float u = wx - floorf(wx), v = wy - floorf(wy);
            uint32_t c = px_scale(tex_at(tex, u, v), g->map.light[ty][tx]);
            if (ceiling && g->map.lamp[ty][tx]) {
                float du = u - 0.5f, dv = v - 0.5f, r2 = du * du + dv * dv;
                if (r2 < 0.05f) c = 0xFFF6E2u;                       /* lamp fixture */
                else if (r2 < 0.10f) c = px_mix(c, 0xFFECBEu, 120);  /* glow halo */
            }
            d[y * TOP_W + x] = px_mix(c, FOG_COLOR, fogk);
            wx += sx;
            wy += sy;
        }
    }
}

/* ---- Walls ---- */

static void draw_walls(uint32_t *d, const Game *g, int horizon) {
    const Player *p = &g->player;
    for (int x = 0; x < TOP_W; x++) {
        float ang = p->angle + g_off[x];
        RayHit h = map_cast(&g->map, p->x, p->y, cosf(ang), sinf(ang));
        float perp = h.dist * g_cos[x];
        if (perp < 0.05f) perp = 0.05f;
        g_zbuf[x] = perp;

        float lh = (float)TOP_H / perp;
        int top = horizon - (int)(lh * 0.5f);
        int bottom = top + (int)lh;
        int y0 = clampi(top, 0, TOP_H), y1 = clampi(bottom, 0, TOP_H);

        int tex = (h.tile == TILE_METAL) ? TEX_METAL : TEX_BRICK;
        int light = light_at(g, h.lx, h.ly);
        if (h.side) light = light * 4 / 5;                  /* faces on y are a little darker */
        int fogk = (int)(clampf(perp / 15.0f, 0.0f, 1.0f) * 256.0f);

        for (int y = y0; y < y1; y++) {
            float v = (float)(y - top) / lh;
            uint32_t c = tex_at(tex, h.wallx, v);
            int k = light;
            if (v > 0.93f) k = k * 3 / 4;                   /* contact shadow at the base */
            c = px_mix(px_scale(c, k), FOG_COLOR, fogk);
            d[y * TOP_W + x] = c;
        }
    }
}

/* ---- Decals, particles, tracers ---- */

static void draw_decals(uint32_t *d, const Game *g, const Cam *cam) {
    for (int i = 0; i < MAX_DECALS; i++) {
        const Decal *dc = &g->decals[i];
        if (dc->life <= 0.0f) continue;
        int sx, sy;
        float depth;
        if (!cam_project(cam, dc->x, dc->y, 0.5f, &sx, &sy, &depth)) continue;
        if (sx < 0 || sx >= TOP_W || sy < 0 || sy >= TOP_H) continue;
        if (depth > g_zbuf[sx] + 0.03f) continue;     /* hidden behind nearer geometry */
        int r = clampi((int)(0.06f * TOP_H / depth), 1, 5);
        float fade = clampf(dc->life / DECAL_LIFE * 2.0f, 0.0f, 1.0f);
        px_disc(d, TOP_W, TOP_H, sx, sy, r, px_mix(0x2A2624u, 0x12161Eu, (int)((1.0f - fade) * 256)));
    }
}

static void draw_particles(uint32_t *d, const Game *g, const Cam *cam) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        const Particle *q = &g->particles[i];
        if (q->life <= 0.0f) continue;
        int sx, sy;
        float depth;
        if (!cam_project(cam, q->x, q->y, q->z, &sx, &sy, &depth)) continue;
        if (sx < 0 || sx >= TOP_W || sy < 0 || sy >= TOP_H) continue;
        if (depth > g_zbuf[sx] + 0.02f) continue;
        int r = clampi((int)(q->size * TOP_H / depth), 1, 4);
        int fade = (int)(clampf(q->life * 3.0f, 0.0f, 1.0f) * 256.0f);
        px_disc(d, TOP_W, TOP_H, sx, sy, r, px_scale(q->color, fade));
    }
}

static void draw_tracers(uint32_t *d, const Game *g, const Cam *cam) {
    for (int i = 0; i < MAX_TRACERS; i++) {
        const Tracer *t = &g->tracers[i];
        if (t->life <= 0.0f) continue;
        int sx, sy;
        float depth;
        if (!cam_project(cam, t->x, t->y, 0.5f, &sx, &sy, &depth)) continue;
        int fade = (int)(clampf(t->life / TRACER_LIFE, 0.0f, 1.0f) * 256.0f);
        px_line(d, TOP_W, TOP_H, g_muzzle_x, g_muzzle_y, sx, sy, px_scale(0xFFE8A8u, fade));
    }
}

/* ---- Bots ---- */

/* Bot silhouette in sprite space (u across, v down). Returns 0 where transparent. */
static uint32_t bot_sample(float u, float v, const BotPose *bp) {
    if (bp->corpse) {
        float du = (u - 0.9f) * 3.9f, dv = v - 0.5f;
        if (du * du + dv * dv < 0.09f) return 0xD9B08Cu;                       /* head */
        if (u >= 0.12f && u < 0.85f && v >= 0.36f && v < 0.64f)                /* torso */
            return bp->flash ? 0xFFE6DCu : 0xA3262Cu;
        if (u >= 0.02f && u < 0.14f && v >= 0.40f && v < 0.62f) return 0x2C2E42u;  /* legs */
        return 0;
    }
    float hu = (u - 0.5f) * 0.5f, hv = v - 0.14f;
    if (hu * hu + hv * hv < 0.0100f) return 0xE2B48Eu;                         /* head */
    if (v >= 0.27f && v < 0.62f && u >= 0.22f && u < 0.78f) {                  /* torso */
        if (bp->flash) return 0xFFE6DCu;
        if (v >= 0.56f) return 0x2A1E1Cu;                                      /* belt */
        return v < 0.36f ? 0xC8402Eu : 0xA8301Eu;
    }
    if (v >= 0.30f && v < 0.56f && ((u >= 0.12f && u < 0.22f) || (u >= 0.78f && u < 0.88f)))
        return 0xA8301Eu;                                                      /* arms */
    if (v >= 0.60f && v <= 1.0f) {                                             /* legs, walk cycle */
        float s = bp->phase * 0.05f;
        if (u >= 0.30f + s && u < 0.47f + s) return 0x2C2E42u;
        if (u >= 0.53f - s && u < 0.70f - s) return 0x2C2E42u;
    }
    return 0;
}

static void draw_bot(uint32_t *d, const Game *g, const Cam *cam, const Enemy *e) {
    BotPose bp = { sinf(e->anim), e->flash > 0.0f, !e->alive };
    int bx, by;
    float depth;
    if (!cam_project(cam, e->x, e->y, 0.0f, &bx, &by, &depth)) return;

    int sh, sw, top;
    if (bp.corpse) {
        sh = (int)(TOP_H * 0.22f / depth);
        sw = (int)(TOP_H * 0.90f / depth);
    } else {
        sh = (int)(TOP_H * 0.95f / depth);
        sw = sh / 2;
    }
    if (sh < 1) sh = 1;
    if (sw < 1) sw = 1;
    top = by - sh;

    /* Soft contact shadow on the floor under the bot. */
    int rx = sw * 55 / 100 + 1, ry = clampi(sh / 12, 2, 12);
    for (int y = by - ry; y <= by + ry; y++)
        for (int x = bx - rx; x <= bx + rx; x++) {
            if (x < 0 || x >= TOP_W || y < 0 || y >= TOP_H) continue;
            float ex = (float)(x - bx) / (float)rx, ey = (float)(y - by) / (float)ry;
            if (ex * ex + ey * ey > 1.0f) continue;
            uint32_t base = d[y * TOP_W + x];
            d[y * TOP_W + x] = bp.corpse ? px_mix(base, 0x5A0808u, 150) : px_scale(base, 150);
        }

    int light = light_at(g, (int)e->x, (int)e->y);
    int fogk = (int)(clampf(depth / 14.0f, 0.0f, 1.0f) * 256.0f);
    int x0 = bx - sw / 2, y0 = top;
    int xs = clampi(x0, 0, TOP_W), xe = clampi(x0 + sw, 0, TOP_W);
    int ys = clampi(y0, 0, TOP_H), ye = clampi(y0 + sh, 0, TOP_H);
    float du = 1.0f / (float)sw, dv = 1.0f / (float)sh;

    for (int x = xs; x < xe; x++) {
        if (depth >= g_zbuf[x]) continue;             /* behind a wall */
        float u = (float)(x - x0) / (float)sw;
        for (int y = ys; y < ye; y++) {
            float v = (float)(y - y0) / (float)sh;
            uint32_t c = bot_sample(u, v, &bp);
            if (!c) {
                /* One-pixel dark outline where the silhouette meets empty space. */
                bool edge = bot_sample(u + du, v, &bp) || bot_sample(u - du, v, &bp) ||
                            bot_sample(u, v + dv, &bp) || bot_sample(u, v - dv, &bp);
                if (!edge) continue;
                c = OUTLINE_COLOR;
            } else {
                c = px_scale(c, light);
            }
            d[y * TOP_W + x] = px_mix(c, FOG_COLOR, fogk);
        }
    }
}

static void draw_bots(uint32_t *d, const Game *g, const Cam *cam) {
    /* Far to near, so nearer bots paint over farther ones. */
    int order[MAX_ENEMIES];
    float dist[MAX_ENEMIES];
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *e = &g->enemies[i];
        float ex = e->x - g->player.x, ey = e->y - g->player.y;
        order[n] = i;
        dist[n] = ex * ex + ey * ey;
        n++;
    }
    for (int a = 1; a < n; a++) {
        int oi = order[a];
        float di = dist[a];
        int b = a - 1;
        while (b >= 0 && dist[b] < di) {
            order[b + 1] = order[b];
            dist[b + 1] = dist[b];
            b--;
        }
        order[b + 1] = oi;
        dist[b + 1] = di;
    }
    for (int k = 0; k < n; k++) draw_bot(d, g, cam, &g->enemies[order[k]]);
}

/* ---- First-person gun ---- */

static void add_part(Part *q, int *n, int x, int y, int w, int h, uint32_t top, uint32_t bot) {
    if (*n >= 16) return;
    q[*n].x = x; q[*n].y = y; q[*n].w = w; q[*n].h = h;
    q[*n].top = top; q[*n].bot = bot;
    (*n)++;
}

static void draw_viewmodel(uint32_t *d, const Game *g) {
    const Player *p = &g->player;
    int wi = p->current;
    const WeaponState *w = &p->weapons[wi];
    const WeaponDef *def = weapon_def(wi);

    int bob = (int)(sinf(p->bob) * 2.5f);
    int ox = (int)(cosf(p->bob * 0.5f) * 2.0f);
    int dip = 0;
    if (w->reload_left > 0.0f && def->reload > 0.0f) {
        float k = w->reload_left / def->reload;
        dip = (int)(sinf(k * IL_PI) * 36.0f);
    }
    int oy = (int)(p->recoil * 8.0f) + bob + dip;

    const uint32_t steelT = 0xBEC4CEu, steelB = 0x60667Au;
    const uint32_t darkT = 0x40444Eu, darkB = 0x1E2026u;
    const uint32_t woodT = 0xA46C3Eu, woodB = 0x603C1Eu;
    const uint32_t skinT = 0xD6A886u, skinB = 0xAA7854u;
    const uint32_t sleeveT = 0x3A4630u, sleeveB = 0x1E2618u;

    Part q[16];
    int n = 0;
    int mx = 0, my = 0, fr = 6;

    /* Forearm first, so the gun and hand sit on top of it. */
    add_part(q, &n, 292 + ox, 208 + oy, 108, 32, sleeveT, sleeveB);

    switch (wi) {
    case W_KNIFE:
        add_part(q, &n, 292 + ox, 186 + oy, 40, 5, steelT, steelB);
        add_part(q, &n, 326 + ox, 180 + oy, 22, 17, woodT, woodB);
        add_part(q, &n, 296 + ox, 194 + oy, 40, 16, skinT, skinB);
        mx = 292; my = 188;
        break;
    case W_PISTOL:
        add_part(q, &n, 262 + ox, 186 + oy, 70, 16, steelT, steelB);
        add_part(q, &n, 270 + ox, 200 + oy, 16, 26, darkT, darkB);
        add_part(q, &n, 266 + ox, 206 + oy, 26, 18, skinT, skinB);
        mx = 262; my = 194;
        break;
    case W_SMG:
        add_part(q, &n, 200 + ox, 180 + oy, 130, 20, steelT, steelB);
        add_part(q, &n, 248 + ox, 198 + oy, 14, 28, darkT, darkB);
        add_part(q, &n, 290 + ox, 198 + oy, 8, 14, darkT, darkB);
        add_part(q, &n, 160 + ox, 186 + oy, 42, 10, darkT, darkB);
        add_part(q, &n, 284 + ox, 206 + oy, 18, 14, skinT, skinB);
        mx = 200; my = 190;
        break;
    case W_SHOTGUN:
        add_part(q, &n, 120 + ox, 178 + oy, 200, 12, darkT, darkB);
        add_part(q, &n, 226 + ox, 190 + oy, 52, 10, woodT, woodB);
        add_part(q, &n, 70 + ox, 188 + oy, 60, 24, woodT, woodB);
        add_part(q, &n, 226 + ox, 192 + oy, 30, 12, skinT, skinB);
        mx = 120; my = 184; fr = 14;
        break;
    case W_RIFLE:
    default:
        add_part(q, &n, 96 + ox, 176 + oy, 230, 10, darkT, darkB);
        add_part(q, &n, 178 + ox, 166 + oy, 44, 9, steelT, steelB);
        add_part(q, &n, 236 + ox, 186 + oy, 16, 26, darkT, darkB);
        add_part(q, &n, 50 + ox, 184 + oy, 70, 26, woodT, woodB);
        add_part(q, &n, 236 + ox, 212 + oy, 22, 14, skinT, skinB);
        mx = 96; my = 181; fr = 8;
        break;
    }

    /* Dark outline pass, then the fills, so the model reads against bright walls. */
    for (int i = 0; i < n; i++)
        px_rect(d, TOP_W, TOP_H, q[i].x - 1, q[i].y - 1, q[i].w + 2, q[i].h + 2, OUTLINE_COLOR);
    for (int i = 0; i < n; i++)
        px_grad_rect(d, TOP_W, TOP_H, q[i].x, q[i].y, q[i].w, q[i].h, q[i].top, q[i].bot);

    g_muzzle_x = mx + ox;
    g_muzzle_y = my + oy;
    if (p->flash > 0.0f) {
        int fx0 = g_muzzle_x - 3, fy0 = g_muzzle_y;
        for (int k = 0; k < 5; k++) {          /* star-shaped flash spikes */
            float a = IL_PI + (float)(k - 2) * 0.32f;
            int len = fr * 2 + (k == 2 ? fr : 0);
            px_line(d, TOP_W, TOP_H, fx0, fy0,
                    fx0 + (int)(cosf(a) * (float)len), fy0 + (int)(sinf(a) * (float)len), 0xFFC850u);
        }
        px_disc(d, TOP_W, TOP_H, fx0, fy0, fr, 0xFFE68Cu);
        px_disc(d, TOP_W, TOP_H, fx0, fy0, fr / 2 + 1, 0xFFFAE6u);
    }
}

static void draw_crosshair(uint32_t *d, const Player *p, int horizon) {
    int cx = TOP_W / 2, cy = horizon;
    uint32_t c = 0xE6F0EBu;
    for (int s = 0; s < 2; s++) {
        int o = s ? 0 : 1;   /* outline first, then the light stroke */
        uint32_t col = s ? c : OUTLINE_COLOR;
        px_rect(d, TOP_W, TOP_H, cx - 7 - o, cy - 1 - o, 5 + 2 * o, 2 + 2 * o, col);
        px_rect(d, TOP_W, TOP_H, cx + 2 - o, cy - 1 - o, 5 + 2 * o, 2 + 2 * o, col);
        px_rect(d, TOP_W, TOP_H, cx - 1 - o, cy - 7 - o, 2 + 2 * o, 5 + 2 * o, col);
        px_rect(d, TOP_W, TOP_H, cx - 1 - o, cy + 2 - o, 2 + 2 * o, 5 + 2 * o, col);
    }
    if (p->hit_marker > 0.0f) {
        uint32_t r = 0xFF5A48u;
        px_line(d, TOP_W, TOP_H, cx - 9, cy - 9, cx - 4, cy - 4, r);
        px_line(d, TOP_W, TOP_H, cx + 9, cy - 9, cx + 4, cy - 4, r);
        px_line(d, TOP_W, TOP_H, cx - 9, cy + 9, cx + 4, cy + 4, r);
        px_line(d, TOP_W, TOP_H, cx + 9, cy + 9, cx - 4, cy + 4, r);
    }
}

/* ---- Post-processing and HUD ---- */

static void apply_post(uint32_t *d, const Player *p) {
    int hk = (int)(clampf(p->hurt / 0.3f, 0.0f, 1.0f) * 160.0f);
    for (int i = 0; i < TOP_W * TOP_H; i++) {
        uint32_t c = px_scale(d[i], g_vign[i]);
        if (hk > 0) {
            int k = (g_edge[i] * hk) >> 8;
            if (k) c = px_mix(c, 0xC01818u, k);
        }
        d[i] = c;
    }
}

static void draw_hud(uint32_t *d, const Game *g) {
    const Player *p = &g->player;
    char buf[48];
    int hp = clampi(p->hp, 0, 100);
    uint32_t text = 0xE6ECF0u;

    px_dim_rect(d, TOP_W, TOP_H, 4, 4, 112, 26, 110);
    px_rect(d, TOP_W, TOP_H, 10, 9, 100, 5, 0x2A2E36u);
    px_grad_rect(d, TOP_W, TOP_H, 10, 9, hp, 5,
                 hp > 35 ? 0x7AE28Cu : 0xF08060u, hp > 35 ? 0x3E9A52u : 0xB8402Cu);
    snprintf(buf, sizeof buf, "HP %d", hp);
    font_text(d, TOP_W, TOP_H, 10, 17, buf, text, 1);

    snprintf(buf, sizeof buf, "FRAGS %d  DEATHS %d", p->kills, p->deaths);
    int fw = font_width(buf, 1);
    px_dim_rect(d, TOP_W, TOP_H, TOP_W - 12 - fw, 4, fw + 12, 14, 110);
    font_text(d, TOP_W, TOP_H, TOP_W - 6 - fw, 8, buf, text, 1);

    bool any = false;
    for (int i = 0; i < CHEAT_COUNT; i++) any = any || cheat_on(g, i);
    if (any) {
        const char *tag = "CHEATS ON";
        int tw = font_width(tag, 1);
        px_dim_rect(d, TOP_W, TOP_H, (TOP_W - tw) / 2 - 6, 4, tw + 12, 14, 110);
        font_text(d, TOP_W, TOP_H, (TOP_W - tw) / 2, 8, tag, 0xFFD27Au, 1);
    }

    char ammo[16];
    weapon_ammo_text(g, p->current, ammo, sizeof ammo);
    snprintf(buf, sizeof buf, "%s  %s", weapon_def(p->current)->name, ammo);
    int aw = font_width(buf, 2);
    px_dim_rect(d, TOP_W, TOP_H, 4, TOP_H - 24, aw + 8, 20, 110);
    font_text(d, TOP_W, TOP_H, 8, TOP_H - 19, buf, 0xFFE28Cu, 2);
}

static void draw_death(uint32_t *d, const Player *p) {
    for (int i = 0; i < TOP_W * TOP_H; i++) d[i] = px_scale(d[i], 110);
    const char *title = "YOU DIED";
    font_text(d, TOP_W, TOP_H, (TOP_W - font_width(title, 3)) / 2, 92, title, 0xFF5A50u, 3);
    char buf[24];
    snprintf(buf, sizeof buf, "RESPAWN IN %d", (int)ceilf(p->respawn));
    font_text(d, TOP_W, TOP_H, (TOP_W - font_width(buf, 1)) / 2, 128, buf, 0xE6E6E6u, 1);
}

/* Cheat menu overlay on the top screen: the frozen scene dimmed, with each toggle's state. */
static void draw_pause(uint32_t *d, const Game *g) {
    for (int i = 0; i < TOP_W * TOP_H; i++) d[i] = px_scale(d[i], 140);
    const char *title = "PAUSED - CHEAT MENU";
    font_text(d, TOP_W, TOP_H, (TOP_W - font_width(title, 2)) / 2, 22, title, 0xFFE28Cu, 2);

    for (int i = 0; i < CHEAT_COUNT; i++) {
        int row = i / 2, col = i % 2;
        int x = 40 + col * 180, y = 60 + row * 40;
        bool on = cheat_on(g, i);
        font_text(d, TOP_W, TOP_H, x, y, cheat_name(i), 0xFFFFFFu, 2);
        font_text(d, TOP_W, TOP_H, x, y + 14, on ? "ON" : "OFF", on ? 0x6EE08Cu : 0xE0706Au, 2);
    }
    const char *hint = "TAP X OR PRESS SELECT TO RESUME";
    font_text(d, TOP_W, TOP_H, (TOP_W - font_width(hint, 1)) / 2, 226, hint, 0x9AA6B8u, 1);
}

void render_top(uint32_t *d, const Game *g) {
    if (!g_inited) render_init();
    const Player *p = &g->player;
    int horizon = TOP_H / 2 + (int)(p->pitch * 72.0f);
    Cam cam = make_cam(p, horizon);

    draw_planes(d, g, horizon);
    draw_walls(d, g, horizon);
    draw_decals(d, g, &cam);
    draw_bots(d, g, &cam);
    draw_particles(d, g, &cam);
    draw_viewmodel(d, g);
    draw_tracers(d, g, &cam);
    apply_post(d, p);
    draw_crosshair(d, p, horizon);
    draw_hud(d, g);
    if (p->respawn > 0.0f) draw_death(d, p);
    if (g->menu_open) draw_pause(d, g);
}
